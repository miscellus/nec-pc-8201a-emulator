#include "cpu_8085.h"

#include <stdint.h>
#include <stdbool.h>

#ifdef TARGET_WEB
#define assert(...)
#else
#include <assert.h>
#endif

// The 4 main opcode groups (Bits 6-7)
typedef uint8_t InstructionGroup;
enum {
    GRP_CTRL_MEM = 0, // Control, Immediate, and Direct Memory instructions
    GRP_MOV_HLT  = 1, // Register-to-Register MOVs and HLT
    GRP_ALU      = 2, // Register/Memory ALU Operations
    GRP_BRANCH   = 3  // Jumps, Calls, Returns, Stack, and Immediates
};

// 8-bit Registers (Bits 0-2 or 3-5)
typedef struct { uint8_t v; } Reg8;
enum {
    REG_B = 0,
    REG_C = 1,
    REG_D = 2,
    REG_E = 3,
    REG_H = 4,
    REG_L = 5,
    REG_M = 6, // Memory pseudo-register (HL pointer)
    REG_A = 7  // Accumulator
};

// 16-bit Register Pairs (Bits 4-5)
typedef struct { uint8_t v; } Reg16;
#define REG_BC_ 0
#define REG_DE_ 1
#define REG_HL_ 2
#define REG_SP_PSW_ 3
#define REG_BC     ((Reg16){REG_BC_})
#define REG_DE     ((Reg16){REG_DE_})
#define REG_HL     ((Reg16){REG_HL_})
#define REG_SP_PSW ((Reg16){REG_SP_PSW_}) // Stack Pointer (or Program Status Word for PUSH/POP)

// ALU Operations (Bits 3-5 in Group 2 & Group 3 Immediates)
typedef struct { uint8_t v; } AluOp;
enum {
    ALU_ADD = 0,
    ALU_ADC = 1,
    ALU_SUB = 2,
    ALU_SBB = 3,
    ALU_ANA = 4,
    ALU_XRA = 5,
    ALU_ORA = 6,
    ALU_CMP = 7
};

typedef struct { uint8_t v; } AccCyOp;
enum {
    ACC_CY_RLC = 0,
    ACC_CY_RRC = 1,
    ACC_CY_RAL = 2,
    ACC_CY_RAR = 3,
    ACC_CY_DAA = 4,
    ACC_CY_CMA = 5,
    ACC_CY_STC = 6,
    ACC_CY_CMC = 7
};

// Branch Conditions (Bits 3-5 in Group 3)
typedef struct { uint8_t v; } ConditionKind;
enum {
    COND_NZ = 0, // Not Zero
    COND_Z  = 1, // Zero
    COND_NC = 2, // No Carry
    COND_C  = 3, // Carry
    COND_PO = 4, // Parity Odd
    COND_PE = 5, // Parity Even
    COND_P  = 6, // Plus (Positive)
    COND_M  = 7  // Minus (Negative)
};

// Z-Categories for Group 0 (Bits 0-2)
typedef uint8_t Group0Op;
enum {
    G0_MISC_CTRL    = 0, // NOP, RIM, SIM
    G0_LXI_DAD      = 1, // LXI, DAD
    G0_LD_ST_A      = 2, // STAX, LDAX, SHLD, LHLD, STA, LDA
    G0_INC_DEC_16   = 3, // INX, DCX
    G0_INC_8        = 4, // INR
    G0_DEC_8        = 5, // DCR
    G0_MVI          = 6, // MVI
    G0_ACC_CTRL     = 7  // RLC, RRC, RAL, RAR, DAA, CMA, STC, CMC
};

// Z-Categories for Group 3 (Bits 0-2)
typedef uint8_t Group3Op;
enum {
    G3_RET_COND     = 0, // Rcc
    G3_POP_RET_MISC = 1, // POP, RET, PCHL, SPHL
    G3_JMP_COND     = 2, // Jcc
    G3_JMP_MISC     = 3, // JMP, IN, OUT, XTHL, XCHG, DI, EI
    G3_CALL_COND    = 4, // Ccc
    G3_PUSH_CALL    = 5, // PUSH, CALL
    G3_ALU_IMM      = 6, // ADI, ACI, SUI, SBI, ANI, XRI, ORI, CPI
    G3_RST          = 7  // RST n
};

// Specific static opcodes for clarity
typedef uint8_t SpecialOpcode;
enum {
    OP_NOP  = 0x00,
    OP_RIM  = 0x20,
    OP_SIM  = 0x30,
    OP_HLT  = 0x76,
    OP_EI   = 0xFB,
    OP_CALL = 0xCD
};

// Masking constants for decoding RST hardware interrupts
typedef uint8_t RstVectorMask;
enum {
    RST_BASE_OPCODE = 0xC7, // 11000111 in binary
    RST_OPCODE_MASK = 0xC7, // Mask to check if bits 6,7 and 0,1,2 match RST pattern
    RST_ADDR_MASK   = 0x38  // 00111000 (Extracts 'n * 8' directly from the opcode)
};

// Execution timing (T-states) for hardware interrupt acknowledgment
typedef uint32_t IntrAckTiming;
enum {
    T_STATES_INTR_ACK_RST  = 12, // Standard RST acknowledgment timing
    T_STATES_INTR_ACK_CALL = 18  // 3-byte CALL acknowledgment timing
};

enum {
    FLAG_CY = (1 << 0),
    FLAG_P  = (1 << 2),
    FLAG_AC = (1 << 4),
    FLAG_Z  = (1 << 6),
    FLAG_S  = (1 << 7),
};

static inline uint8_t flags_pack(Flags flags) {
    uint8_t packed_flags = 0;
    if (flags.cy) packed_flags |= FLAG_CY;
    if (flags.p)  packed_flags |= FLAG_P;
    if (flags.ac) packed_flags |= FLAG_AC;
    if (flags.z)  packed_flags |= FLAG_Z;
    if (flags.s)  packed_flags |= FLAG_S;
    return packed_flags;
}

static inline Flags flags_unpack(uint8_t packed_flags) {
    Flags flags = {0};
    flags.cy = (packed_flags & FLAG_CY) != 0;
    flags.p  = (packed_flags & FLAG_P)  != 0;
    flags.ac = (packed_flags & FLAG_AC) != 0;
    flags.z  = (packed_flags & FLAG_Z)  != 0;
    flags.s  = (packed_flags & FLAG_S)  != 0;
    return flags;
}

//
// Memory & Hardware Abstractions
//

static inline uint8_t mem_read_byte(Cpu8085* cpu, uint16_t address) {
    uint8_t data = 0xff;
    cpu->mem_cb(cpu, address, false, &data);
    return data;
}

static inline void mem_write_byte(Cpu8085* cpu, uint16_t address, uint8_t data) {
    cpu->mem_cb(cpu, address, true, &data);
}

static inline uint16_t mem_read_word(Cpu8085 *cpu, uint16_t address) {
    uint16_t lo = mem_read_byte(cpu, address);
    uint16_t hi = mem_read_byte(cpu, address + 1);
    return (hi << 8) | lo;
}

static inline void mem_write_word(Cpu8085* cpu, uint16_t address, uint16_t val) {
    mem_write_byte(cpu, address, (uint8_t)val);
    mem_write_byte(cpu, address + 1, (uint8_t)(val >> 8));
}

static inline uint8_t fetch_byte(Cpu8085 *cpu) {
    uint8_t result = mem_read_byte(cpu, cpu->pc);
    cpu->pc += 1;
    return result;
}

static inline uint16_t fetch_word(Cpu8085 *cpu) {
    uint16_t result = mem_read_word(cpu, cpu->pc);
    cpu->pc += 2;
    return result;
}

static inline void stack_push(Cpu8085 *cpu, uint16_t val) {
    cpu->sp -= 2;
    mem_write_word(cpu, cpu->sp, val);
}

static inline uint16_t stack_pop(Cpu8085 *cpu) {
    uint16_t val = mem_read_word(cpu, cpu->sp);
    cpu->sp += 2;
    return val;
}

static inline void stack_push_ret_addr(Cpu8085 *cpu, uint16_t val)
{
    stack_push(cpu, val);
    if (cpu->call_depth < CALL_STACK_MAX_DEPTH) {
        cpu->call_stack[cpu->call_depth++] = val;
    }
}

static inline uint16_t stack_pop_ret_addr(Cpu8085 *cpu)
{
    uint16_t val = stack_pop(cpu);
    if (cpu->call_depth > 0) {
        uint16_t expected_val = cpu->call_stack[--cpu->call_depth];
        if (val != expected_val) {
            cpu->call_depth = 0;
        }
    }
    return val;
}

//
// Register & Flag Management
//

static inline void flags_update_szp(Cpu8085 *cpu, uint8_t result) {
    cpu->flags.z = result == 0;
    cpu->flags.s = (result & 0x80) != 0;

    // Bitwise parity check
    result ^= result >> 4;
    result ^= result >> 2;
    result ^= result >> 1;
    cpu->flags.p = (result & 1) != 0;
}

static uint8_t reg8_read(Cpu8085 *cpu, Reg8 reg_index) {
    switch (reg_index.v) {
        case REG_B: return cpu->b;
        case REG_C: return cpu->c;
        case REG_D: return cpu->d;
        case REG_E: return cpu->e;
        case REG_H: return cpu->h;
        case REG_L: return cpu->l;
        case REG_M: return mem_read_byte(cpu, (cpu->h << 8) | cpu->l);
        case REG_A: return cpu->a;
        default: assert(0 && "Invalid reg8");
    }
    return 0;
}

static void reg8_write(Cpu8085 *cpu, Reg8 reg_index, uint8_t val) {
    switch (reg_index.v) {
        case REG_B: cpu->b = val; break;
        case REG_C: cpu->c = val; break;
        case REG_D: cpu->d = val; break;
        case REG_E: cpu->e = val; break;
        case REG_H: cpu->h = val; break;
        case REG_L: cpu->l = val; break;
        case REG_M: mem_write_byte(cpu, (cpu->h << 8) | cpu->l, val); break;
        case REG_A: cpu->a = val; break;
        default: assert(0 && "Invalid reg8");
    }
}

static uint16_t reg16_read(Cpu8085 *cpu, Reg16 rp_index, bool is_psw) {
    switch (rp_index.v) {
        case REG_BC_: return (cpu->b << 8) | cpu->c;
        case REG_DE_: return (cpu->d << 8) | cpu->e;
        case REG_HL_: return (cpu->h << 8) | cpu->l;
        case REG_SP_PSW_: return is_psw ? ((cpu->a << 8) | flags_pack(cpu->flags)) : cpu->sp;
        default: assert(0 && "Invalid reg16");
    }
    return 0;
}

static void reg16_write(Cpu8085 *cpu, Reg16 rp_index, uint16_t val, bool is_psw) {
    uint8_t hi = (uint8_t)(val >> 8);
    uint8_t lo = (uint8_t)val;
    switch (rp_index.v) {
        case 0: cpu->b = hi; cpu->c = lo; break;
        case 1: cpu->d = hi; cpu->e = lo; break;
        case 2: cpu->h = hi; cpu->l = lo; break;
        case 3:
            if (is_psw) {
                cpu->a = hi;
                // 8085 HW enforcing: Bit 1 is 1, Bits 3/5 are 0
                cpu->flags = flags_unpack((lo & 0xD7) | 0x02);
            }
            else {
                cpu->sp = val;
            }
            break;
        default: assert(0 && "Invalid reg16");
    }
}

static inline uint8_t io_read(Cpu8085* cpu, uint16_t address) {
    uint8_t data = 0xFF;

    if (cpu->io_cb && cpu->io_cb(cpu, (uint8_t)address, /*is_write*/ false, &data)) {
        return data;
    }

    return 0xFF;
}

static inline void io_write(Cpu8085* cpu, uint16_t address, uint8_t data) {
    if (cpu->io_cb) {
        cpu->io_cb(cpu, (uint8_t)address, /*is_write*/ true, &data);
    }
}


//
// ALU Core
//

static bool check_condition(Cpu8085 *cpu, ConditionKind cond) {
    switch (cond.v) {
        case COND_NZ: return !cpu->flags.z;
        case COND_Z:  return  cpu->flags.z;
        case COND_NC: return !cpu->flags.cy;
        case COND_C:  return  cpu->flags.cy;
        case COND_PO: return !cpu->flags.p;
        case COND_PE: return  cpu->flags.p;
        case COND_P:  return !cpu->flags.s;
        case COND_M:  return  cpu->flags.s;
    }
    return false;
}

static inline void alu_add(Cpu8085 *cpu, uint8_t operand, uint8_t cy_in) {
    uint16_t res = cpu->a + operand + cy_in;
    cpu->flags.ac = ((cpu->a & 0x0F) + (operand & 0x0F) + cy_in) > 0x0F;
    cpu->flags.cy = res > 0xFF;
    cpu->a = (uint8_t)res;
    flags_update_szp(cpu, cpu->a);
}

static inline void alu_sub(Cpu8085 *cpu, uint8_t operand, uint8_t borrow_in, bool update_acc) {
    uint8_t inv_operand = ~operand;
    uint8_t carry_in = borrow_in ? 0 : 1;
    uint16_t internal_res = cpu->a + inv_operand + carry_in;

    // The AC flag is the carry out of bit 3 from this internal addition
    cpu->flags.ac = ((cpu->a & 0x0F) + (inv_operand & 0x0F) + carry_in) > 0x0F;
    cpu->flags.cy = !(internal_res > 0xFF); // True borrow is inverted internal carry

    if (update_acc) cpu->a = (uint8_t)internal_res;
    flags_update_szp(cpu, (uint8_t)internal_res);
}

static void execute_alu_op(Cpu8085 *cpu, AluOp op, uint8_t operand) {
    switch (op.v) {
        case ALU_ADD: alu_add(cpu, operand, 0); break;
        case ALU_ADC: alu_add(cpu, operand, cpu->flags.cy ? 1 : 0); break;
        case ALU_SUB: alu_sub(cpu, operand, 0, true); break;
        case ALU_SBB: alu_sub(cpu, operand, cpu->flags.cy ? 1 : 0, true); break;
        case ALU_ANA:
            cpu->a &= operand;
            cpu->flags.cy = false;
            cpu->flags.ac = true; // Documented Intel standard for ANA
            flags_update_szp(cpu, cpu->a);
            break;
        case ALU_XRA:
            cpu->a ^= operand;
            cpu->flags.cy = false;
            cpu->flags.ac = false;
            flags_update_szp(cpu, cpu->a);
            break;
        case ALU_ORA:
            cpu->a |= operand;
            cpu->flags.cy = false;
            cpu->flags.ac = false;
            flags_update_szp(cpu, cpu->a);
            break;
        case ALU_CMP: alu_sub(cpu, operand, 0, false); break;
    }
}

static void execute_acc_op(Cpu8085 *cpu, AccCyOp op_index) {
    uint8_t a = cpu->a;
    switch (op_index.v) {
        case ACC_CY_RLC: {
            uint8_t bit7 = (a >> 7) & 1;
            cpu->a = (a << 1) | bit7;
            cpu->flags.cy = bit7;
            break;
        }
        case ACC_CY_RRC: {
            uint8_t bit0 = a & 1;
            cpu->a = (a >> 1) | (bit0 << 7);
            cpu->flags.cy = bit0 != 0;
            break;
        }
        case ACC_CY_RAL: {
            uint8_t cy = cpu->flags.cy ? 1 : 0;
            cpu->flags.cy = ((a >> 7) & 1) != 0;
            cpu->a = (a << 1) | cy;
            break;
        }
        case ACC_CY_RAR: {
            uint8_t cy = cpu->flags.cy ? 1 : 0;
            cpu->flags.cy = (a & 1) != 0;
            cpu->a = (a >> 1) | (cy << 7);
            break;
        }
        case ACC_CY_DAA: {
            uint16_t res = a;
            uint8_t correction = 0;
            if ((a & 0x0F) > 9 || cpu->flags.ac) {
                correction |= 0x06;
                cpu->flags.ac = true;
            } else {
                cpu->flags.ac = false;
            }
            if (a > 0x99 || cpu->flags.cy) {
                correction |= 0x60;
                cpu->flags.cy = true;
            }
            res += correction;
            cpu->a = (uint8_t)res;
            flags_update_szp(cpu, cpu->a);
            break;
        }
        case ACC_CY_CMA: {
            cpu->a = ~a;
            break;
        }
        case ACC_CY_STC: {
            cpu->flags.cy = true;
            break;
        }
        case ACC_CY_CMC: {
            cpu->flags.cy = !cpu->flags.cy;
            break;
        }
    }
}

static void op_sim(Cpu8085 *cpu) {
    uint8_t a = cpu->a;

    // 1. Update Interrupt Masks
    // Only apply the new masks if the Mask Set Enable (MSE) bit 3 is high
    if (a & 0x08) {
        cpu->rst55_mask = (a & 0x01) != 0; // Bit 0
        cpu->rst65_mask = (a & 0x02) != 0; // Bit 1
        cpu->rst75_mask = (a & 0x04) != 0; // Bit 2
    }

    // 2. Reset RST 7.5 Latch
    // If the Reset R7.5 bit 4 is high, clear the pending edge-triggered latch
    if (a & 0x10) {
        cpu->rst75_latch = false;
    }

    // 3. Serial Output Enable (SOE)
    // If SOE (bit 6) is high, process the Serial Output Data (SOD, bit 7)
    if (a & 0x40) {
        // Serial output data
        bool sod_bit = (a & 0x80) != 0;
        if (cpu->serial_cb) cpu->serial_cb(cpu, true, &sod_bit);
    }
}

static void op_rim(Cpu8085 *cpu) {
    uint8_t result = 0;

    // 1. Current Mask Status (Bits 0-2)
    if (cpu->rst55_mask) result |= 0x01;
    if (cpu->rst65_mask) result |= 0x02;
    if (cpu->rst75_mask) result |= 0x04;

    // 2. Global Interrupt Enable Status (Bit 3)
    // Represents the internal IE flip-flop state
    if (cpu->interrupts_enabled) {
        result |= 0x08;
    }

    // 3. Pending Interrupt Status (Bits 4-6)
    // Reflects the physical pins and latches before the CPU acknowledges them
    if (cpu->rst55_asserted) result |= 0x10; // Bit 4
    if (cpu->rst65_asserted) result |= 0x20; // Bit 5
    if (cpu->rst75_latch)    result |= 0x40; // Bit 6

    // 4. Serial Input Data (SID) - Bit 7
    // Read the physical SID pin state if your emulator supports it
    // bool sid_bit = cpu->serial_in_cb ? cpu->serial_in_cb(cpu) : false;
    // if (sid_bit) result |= 0x80;

    // Finally, load the constructed status byte into the Accumulator
    cpu->a = result;
}

/* -------------------------------------------------------------------------- */
/* Main Core Cycle Hook                                                       */
/* -------------------------------------------------------------------------- */

#define SET_PC(V) do { \
    uint16_t new_pc = (V); \
    (void)("PC = ...\n"); \
    cpu->pc = new_pc; \
} while(0)

// Define the hardware vectors for clarity
#define VECTOR_TRAP  0x0024 // RST 4.5
#define VECTOR_RST75 0x003C
#define VECTOR_RST65 0x0034
#define VECTOR_RST55 0x002C

static uint32_t service_interrupts(Cpu8085 *cpu) {
    // 1. TRAP (NMI) - Highest Priority
    if (cpu->trap_asserted) {
        cpu->trap_asserted = false; // Acknowledge
        cpu->interrupts_enabled = false;
        cpu->halt = false;

        stack_push(cpu, cpu->pc);
        cpu->pc = VECTOR_TRAP;
        return 12; // M1=6, M2=3, M3=3
    }

    // Guard check for all maskable interrupts
    if (!cpu->interrupts_enabled || cpu->ei_delay_active) {
        return 0; // Proceed with normal execution
    }

    // 2. RST 7.5 - Edge triggered (latched)
    if (cpu->rst75_latch && !cpu->rst75_mask) {
        cpu->rst75_latch = false; // Clear latch on service
        cpu->interrupts_enabled = false;
        cpu->halt = false;

        stack_push(cpu, cpu->pc);
        SET_PC(VECTOR_RST75);
        return 12;
    }

    // 3. RST 6.5 - Level triggered
    if (cpu->rst65_asserted && !cpu->rst65_mask) {
        cpu->interrupts_enabled = false;
        cpu->halt = false;

        stack_push(cpu, cpu->pc);
        SET_PC(VECTOR_RST65);
        return 12;
    }

    // 4. RST 5.5 - Level triggered
    if (cpu->rst55_asserted && !cpu->rst55_mask) {
        cpu->interrupts_enabled = false;
        cpu->halt = false;

        stack_push(cpu, cpu->pc);
        SET_PC(VECTOR_RST55);
        return 12;
    }

    // 5. INTR - Lowest Priority
    if (cpu->intr_asserted) {
        // Do not clear cpu->intr_asserted here! INTR is level-triggered.
        // The external device should drop the line once it receives INTA.
        cpu->interrupts_enabled = false;
        cpu->halt = false;

        uint8_t vector_op = cpu->intr_vector_opcode;

        // Handle standard 1-byte RST n instructions (e.g., 0xFF = RST 7)
        if ((vector_op & RST_OPCODE_MASK) == RST_BASE_OPCODE) {
            stack_push(cpu, cpu->pc);
            SET_PC((vector_op & RST_ADDR_MASK));
            return 12; // M1(INTA)=6, M2(MW)=3, M3(MW)=3
        }

        // Handle 3-byte hardware CALL instruction (0xCD)
        else if (vector_op == 0xCD) {
            stack_push(cpu, cpu->pc);

            // To fetch the next two bytes, the CPU issues two more INTA pulses.
            // Since we bypass the normal memory fetch (PC is not incremented),
            // you must provide a way for the peripheral to supply the address.

            // OPTION A: Using a callback to the peripheral bus
            // uint8_t addr_lo = cpu->inta_read_cb(cpu);
            // uint8_t addr_hi = cpu->inta_read_cb(cpu);
            // SET_PC((addr_hi << 8) | addr_lo);

            // OPTION B: Assuming the peripheral pre-loaded the full 16-bit address
            // into the VM struct alongside the opcode (Fastest for WebAssembly)
            SET_PC(cpu->intr_call_address);

            return 18; // M1(INTA)=6, M2(INTA)=3, M3(INTA)=3, M4(MW)=3, M5(MW)=3
        }

        // Failsafe: If a peripheral injects an invalid or unsupported opcode,
        // clear the interrupt state to prevent a deadlock and resume normal execution.
        else {
            cpu->intr_asserted = false;
            cpu->interrupts_enabled = true; // Re-enable to avoid lock-out
            return 0;
        }
    }

    return 0; // No interrupts firing
}

static uint32_t cpu8085_step(Cpu8085 *cpu) {
    uint32_t t_states = service_interrupts(cpu);

    if (t_states) {
        // We return early because an interrupt was handled instead of normal instruction flow.
        return t_states;
    }

    if (cpu->halt) {
        return 4; // Return minimum execution state timing if halted
    }

    // CLEAR THE SHADOW: By default, the delay shadow expires at the start of the next instruction.
    cpu->ei_delay_active = false;

    uint8_t opcode = fetch_byte(cpu);

    // Unpack the raw opcode into our distinct, aliased byte slots
    struct {
        uint8_t x;
        union { uint8_t y; Reg8 dest; AluOp alu_op; AccCyOp acc_cy_op; ConditionKind cond; };
        union { uint8_t z; Reg8 src; };
        Reg16 reg16;
    } op = {
        .x     = (opcode >> 6) & 0x03,
        .y     = (opcode >> 3) & 0x07,
        .z     =  opcode       & 0x07,
        .reg16 = {(opcode >> 4) & 0x03},
    };

    switch (op.x) {
        // ---------------------------------------------------------------------
        // GROUP 0: Immediates, Increment/Decrement, Direct Addressing
        // ---------------------------------------------------------------------
        case GRP_CTRL_MEM:
            switch (op.z) {
                case G0_MISC_CTRL:
                    if      (opcode == OP_NOP) { t_states = 4; }
                    else if (opcode == OP_RIM) { op_rim(cpu); t_states = 4; }
                    else if (opcode == OP_SIM) { op_sim(cpu); t_states = 4; }
                    break;
                case G0_LXI_DAD:
                    if ((op.y & 1) == 0) { // LXI
                        reg16_write(cpu, op.reg16, fetch_word(cpu), false);
                        t_states = 10;
                    } else {               // DAD
                        uint16_t val = reg16_read(cpu, op.reg16, false);
                        uint16_t hl  = reg16_read(cpu, REG_HL, false);
                        uint32_t res = (uint32_t)hl + val;
                        reg16_write(cpu, REG_HL, (uint16_t)res, false);
                        cpu->flags.cy = res > 0xFFFF;
                        t_states = 10;
                    }
                    break;
                case G0_LD_ST_A:
                    switch (op.y) {
                        case 0: /* STAX B */ mem_write_byte(cpu, reg16_read(cpu, REG_BC, false), cpu->a); t_states = 7; break;
                        case 1: /* LDAX B */ cpu->a = mem_read_byte(cpu, reg16_read(cpu, REG_BC, false)); t_states = 7; break;
                        case 2: /* STAX D */ mem_write_byte(cpu, reg16_read(cpu, REG_DE, false), cpu->a); t_states = 7; break;
                        case 3: /* LDAX D */ cpu->a = mem_read_byte(cpu, reg16_read(cpu, REG_DE, false)); t_states = 7; break;
                        case 4: { /* SHLD   */ uint16_t addr = fetch_word(cpu); mem_write_word(cpu, addr, reg16_read(cpu, REG_HL, false)); t_states = 16; break; }
                        case 5: { /* LHLD   */ uint16_t addr = fetch_word(cpu); reg16_write(cpu, REG_HL, mem_read_word(cpu, addr), false); t_states = 16; break; }
                        case 6: { /* STA    */ uint16_t addr = fetch_word(cpu); mem_write_byte(cpu, addr, cpu->a); t_states = 13; break; }
                        case 7: { /* LDA    */ uint16_t addr = fetch_word(cpu); cpu->a = mem_read_byte(cpu, addr); t_states = 13; break; }
                    }
                    break;
                case G0_INC_DEC_16:
                    if ((op.y & 1) == 0) { // INX
                        reg16_write(cpu, op.reg16, reg16_read(cpu, op.reg16, false) + 1, false);
                    } else {               // DCX
                        reg16_write(cpu, op.reg16, reg16_read(cpu, op.reg16, false) - 1, false);
                    }
                    t_states = 6;
                    break;
                case G0_INC_8: {
                    uint8_t orig = reg8_read(cpu, op.dest);
                    uint8_t res = orig + 1;
                    reg8_write(cpu, op.dest, res);
                    cpu->flags.ac = (orig & 0x0F) == 0x0F;
                    flags_update_szp(cpu, res);
                    t_states = (op.dest.v == REG_M) ? 10 : 4;
                    break;
                }
                case G0_DEC_8: {
                    uint8_t orig = reg8_read(cpu, op.dest);
                    uint8_t res = orig - 1;
                    reg8_write(cpu, op.dest, res);
                    cpu->flags.ac = (orig & 0x0F) == 0x00;
                    flags_update_szp(cpu, res);
                    t_states = (op.dest.v == REG_M) ? 10 : 4;
                    break;
                }
                case G0_MVI:
                    reg8_write(cpu, op.dest, fetch_byte(cpu));
                    t_states = (op.dest.v == REG_M) ? 10 : 7;
                    break;
                case G0_ACC_CTRL:
                    execute_acc_op(cpu, op.acc_cy_op);
                    t_states = 4;
                    break;
            }
            break;

        // ---------------------------------------------------------------------
        // GROUP 1: MOV dest, src and HLT
        // ---------------------------------------------------------------------
        case GRP_MOV_HLT:
            if (opcode == OP_HLT) {
                cpu->halt = true;
                t_states = 5;
            } else {
                reg8_write(cpu, op.dest, reg8_read(cpu, op.src));
                t_states = (op.dest.v == REG_M || op.src.v == REG_M) ? 7 : 4;
            }
            break;

        // ---------------------------------------------------------------------
        // GROUP 2: ALU Operations (ADD, ADC, SUB, SBB, ANA, XRA, ORA, CMP)
        // ---------------------------------------------------------------------
        case GRP_ALU:
            execute_alu_op(cpu, op.alu_op, reg8_read(cpu, op.src));
            t_states = (op.src.v == REG_M) ? 7 : 4;
            break;

        // ---------------------------------------------------------------------
        // GROUP 3: Branches, Calls, Returns, Stack, Interrupts
        // ---------------------------------------------------------------------
        case GRP_BRANCH:
            switch (op.z) {
                case G3_RET_COND:
                    if (check_condition(cpu, op.cond)) {
                        SET_PC(stack_pop_ret_addr(cpu));
                        t_states = 12;
                    } else {
                        t_states = 6;
                    }
                    break;
                case G3_POP_RET_MISC:
                    if ((op.y & 1) == 0) { // POP rp
                        reg16_write(cpu, op.reg16, stack_pop(cpu), true);
                        t_states = 10;
                    } else {
                        switch (op.y) {
                            case 1: SET_PC(stack_pop_ret_addr(cpu)); t_states = 10; break; // RET
                            case 5: SET_PC(reg16_read(cpu, REG_HL, false)); t_states = 6; break; // PCHL
                            case 7: reg16_write(cpu, REG_SP_PSW, reg16_read(cpu, REG_HL, false), false); t_states = 6; break; // SPHL
                        }
                    }
                    break;
                case G3_JMP_COND:
                    {
                        uint16_t j_addr = fetch_word(cpu);
                        if (check_condition(cpu, op.cond)) {
                            SET_PC(j_addr);
                            t_states = 10;
                        } else {
                            t_states = 7;
                        }
                    }
                    break;
                case G3_JMP_MISC:
                    switch (op.y) {
                        case 0: SET_PC(fetch_word(cpu)); t_states = 10; break; // JMP
                        case 2: { // OUT
                            uint8_t port = fetch_byte(cpu);
                            io_write(cpu, port, cpu->a);
                            t_states = 10;
                            break;
                        }
                        case 3: { // IN
                            uint8_t port = fetch_byte(cpu);
                            cpu->a = io_read(cpu, port);
                            t_states = 10;
                            break;
                        }
                        case 4: { // XTHL
                            uint16_t temp_stack = mem_read_word(cpu, cpu->sp);
                            uint16_t hl_val = reg16_read(cpu, REG_HL, false);
                            mem_write_word(cpu, cpu->sp, hl_val);
                            reg16_write(cpu, REG_HL, temp_stack, false);
                            t_states = 16;
                            break;
                        }
                        case 5: { // XCHG
                            uint16_t de_val = reg16_read(cpu, REG_DE, false);
                            uint16_t hl_val = reg16_read(cpu, REG_HL, false);
                            reg16_write(cpu, REG_DE, hl_val, false);
                            reg16_write(cpu, REG_HL, de_val, false);
                            t_states = 4;
                            break;
                        }
                        case 6: // DI
                            cpu->interrupts_enabled = false;
                            t_states = 4;
                            break;
                        case 7: // EI
                            cpu->interrupts_enabled = true;
                            cpu->ei_delay_active = true;
                            t_states = 4;
                            break;
                    }
                    break;
                case G3_CALL_COND:
                    {
                        uint16_t c_addr = fetch_word(cpu);
                        if (check_condition(cpu, op.cond)) {
                            stack_push_ret_addr(cpu, cpu->pc);
                            SET_PC(c_addr);
                            t_states = 18;
                        } else {
                            t_states = 9;
                        }
                    }
                    break;
                case G3_PUSH_CALL:
                    if ((op.y & 1) == 0) { // PUSH rp
                        stack_push(cpu, reg16_read(cpu, op.reg16, true));
                        t_states = 12;
                    } else if (op.y == 1) { // CALL
                        uint16_t call_addr = fetch_word(cpu);
                        stack_push_ret_addr(cpu, cpu->pc);
                        SET_PC(call_addr);
                        t_states = 18;
                    }
                    break;
                case G3_ALU_IMM:
                    execute_alu_op(cpu, op.alu_op, fetch_byte(cpu));
                    t_states = 7;
                    break;
                case G3_RST:
                    stack_push_ret_addr(cpu, cpu->pc);
                    SET_PC(op.y * 8);
                    t_states = 12;
                    break;
            }
            break;
    }

    assert(t_states != 0);
    return t_states;
}

uint32_t cpu8085_run(Cpu8085 *cpu, uint32_t t_state_goal) {
    uint32_t t_state_sum = 0;

    while (t_state_sum < t_state_goal) {
        if (cpu->loop_cb) cpu->loop_cb(cpu);
        uint32_t t_states = cpu8085_step(cpu);
        t_state_sum += t_states;
        cpu->total_t_states += t_states;
    }

    return t_state_sum - t_state_goal;
}
