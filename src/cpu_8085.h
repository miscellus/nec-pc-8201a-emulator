#ifndef CPU_8085_H
#define CPU_8085_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Cpu8085 Cpu8085;
typedef void (* Cpu_8085_Memory_Cb)(Cpu8085 *cpu, uint16_t address, bool write, uint8_t *in_out_data);
typedef bool (* Cpu_8085_Io_Cb)(Cpu8085* cpu, uint8_t port, bool is_out, uint8_t *in_out_data);
typedef void (* Cpu_8085_Loop_Cb)(Cpu8085* cpu);
typedef void (* Cpu_8085_Serial_Data_Cb)(Cpu8085 *cpu, bool write, bool *in_out_bit);

typedef struct {
    // All flags are boolean (0 or 1)
    uint8_t cy;
    uint8_t p;
    uint8_t ac;
    uint8_t z;
    uint8_t s;
} Flags;

struct Cpu8085 {
    uint16_t pc;
    uint16_t sp;
    uint8_t a;
    uint8_t b, c;
    uint8_t d, e;
    uint8_t h, l;
    Flags flags;

    bool halt;
    bool interrupts_enabled;
    bool ei_delay_active;

    // --- New Hardware Interrupt Pins & Masks ---
    bool trap_asserted; // Highest priority (NMI)

    bool rst75_latch;   // Priority 2 (Edge-triggered, requires a latch)
    bool rst75_mask;

    bool rst65_asserted; // Priority 3 (Level-triggered)
    bool rst65_mask;

    bool rst55_asserted; // Priority 4 (Level-triggered)
    bool rst55_mask;

    // --- Existing INTR state (Priority 5) ---
    bool intr_asserted;
    uint8_t intr_vector_opcode;
    uint16_t intr_call_address;

    Cpu_8085_Memory_Cb mem_cb;
    Cpu_8085_Io_Cb io_cb;
    Cpu_8085_Loop_Cb loop_cb;
    Cpu_8085_Serial_Data_Cb serial_cb;
    void* user_data;

    uint64_t total_t_states;

    #define CALL_STACK_MAX_DEPTH 256
    uint16_t call_stack[CALL_STACK_MAX_DEPTH];
    uint32_t call_depth;
};

uint32_t cpu8085_run(Cpu8085 *cpu, uint32_t t_states_goal);


#ifdef __cplusplus
}
#endif

#endif // CPU_8085_H
