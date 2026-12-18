
#ifdef TARGET_WEB
#define memset __builtin_memset
#define memcpy __builtin_memcpy
#define die(...) ((void)0)
#elif TARGET_DESKTOP
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#define die(...) do { fprintf(stderr, __VA_ARGS__); exit(1); } while(0)
#endif

#ifdef TARGET_WEB
#define DECL_EXPORT __attribute__((visibility("default")))
#else
#define DECL_EXPORT
#endif

enum {RD = 1, WR = 2};

// NOTE(jkk):
// X(Name, Address, Direction, b7, b6, b5, b4, b3, b2, b1, b0)
#define PC8201_PORTS(X) \
    X(PortExtVidA,    0x70, RD|WR, x7,         x6,        x5,        x4,         x3,         x2,        x1,        x0       ) \
    X(PortExtVidB,    0x71, RD|WR, x7,         x6,        x5,        x4,         x3,         x2,        x1,        x0       ) \
    X(PortExtVidC,    0x72, RD|WR, x7,         x6,        x5,        x4,         x3,         x2,        x1,        x0       ) \
    X(PortExtVidCmd,  0x73, RD|WR, x7,         x6,        x5,        x4,         x3,         x2,        x1,        x0       ) \
    X(PortRom128KHi,  0x80, RD|WR, x7,         x6,        x5,        x4,         x3,         x2,        x1,        x0       ) \
    X(PortRom128KLo,  0x84, RD|WR, x7,         x6,        x5,        x4,         x3,         x2,        x1,        x0       ) \
    X(PortRom128KMid, 0x88, RD|WR, x7,         x6,        x5,        x4,         x3,         x2,        x1,        x0       ) \
    X(PortRom128KRead,0x8C, RD|WR, x7,         x6,        x5,        x4,         x3,         x2,        x1,        x0       ) \
    X(PortSystemCtl,  0x90,    WR, SerSelH,    SerSelL,   PrintStrb, ClkCmdStrb, CasMotCtl,  x2,        x1,        x0       ) \
    X(PortBankStat,   0xA0, RD   , x7,         x6,        x5,        x4,         StHADR2,    StHADR1,   StLADR2,   StLADR1  ) \
    X(PortBankSel,    0xA1,    WR, x7,         x6,        x5,        x4,         HADR2,      HADR1,     LADR2,     LADR1    ) \
    X(Port81C55Cmd,   0xB8,    WR, TmrCmd1,    TmrCmd0,   PortCCmd1, PortCCmd0,  PortBIntE,  PortAIntE, PortBMode, PortAMode) \
    X(Port81C55Stat,  0xB8, RD   , TmrIntr,    TmrRun,    PortCIntr, PortBIntr,  PortAIntr,  PortCIntE, PortBIntE, PortAIntE) \
    X(Port81C55A,     0xB9, RD|WR, A7,         A6,        A5,        A4,         A3,         A2,        A1,        A0       ) \
    X(Port81C55B,     0xBA, RD|WR, notRTS,     notDTR,    Bell,      AutPwrOff,  DcdRdSel,   MelodyCtl, LcdDrv9,   LcdDrv8  ) \
    X(Port81C55C,     0xBB, RD   , x7,         x6,        notDsr,    notCts,     BcrInput,   PrintBusy, Select,    ClkInput ) \
    X(PortTimerLow,   0xBC, RD|WR, TimerL7,    TimerL6,   TimerL5,   TimerL4,    TimerL3,    TimerL2,   TimerL1,   TimerL0  ) \
    X(PortTimerHigh,  0xBD, RD|WR, TimerMode1, TimerMode0,TimerH5,   TimerH4,    TimerH3,    TimerH2,   TimerH1,   TimerH0  ) \
    X(PortUartData,   0xC8, RD|WR, UartData7,  UartData6, UartData5, UartData4,  UartData3,  UartData2, UartData1, UartData0) \
    X(PortUartCmd,    0xD8,    WR, x7,         x6,        x5,        CalLenSelH, CalLenSelL, ParityInhb,OddEvenPar,StopBitSel)\
    X(PortUartStat,   0xD8, RD   , LowPower,   x6,        x5,        TxBufEmpty, ParityErr,  FrameErr,  OverrunErr,DcdRd    ) \
    X(PortKeyIn,      0xE8, RD   , KeyData7,   KeyData6,  KeyData5,  KeyData4,   KeyData3,   KeyData2,  KeyData1,  KeyData0 ) \
    X(PortLcdCmd,     0xFE, RD|WR, x7,         x6,        x5,        x4,         x3,         x2,        x1,        x0       ) \
    X(PortLcdData,    0xFF, RD|WR, LcdData7,   LcdData6,  LcdData5,  LcdData4,   LcdData3,   LcdData2,  LcdData1,  LcdData0 ) \
    /*end*/

typedef enum {
#define X(name, val, dir, ...) name = val,
    PC8201_PORTS(X)
#undef X
} Pc8201Port;

typedef enum {
#define X(name, val, dir, b0, b1, b2, b3, b4, b5, b6, b7) \
    name##0 = (val << 3) | 0, name##_##b0 = name##0, \
    name##1 = (val << 3) | 1, name##_##b1 = name##1, \
    name##2 = (val << 3) | 2, name##_##b2 = name##2, \
    name##3 = (val << 3) | 3, name##_##b3 = name##3, \
    name##4 = (val << 3) | 4, name##_##b4 = name##4, \
    name##5 = (val << 3) | 5, name##_##b5 = name##5, \
    name##6 = (val << 3) | 6, name##_##b6 = name##6, \
    name##7 = (val << 3) | 7, name##_##b7 = name##7,
    PC8201_PORTS(X)
#undef X
} Pc8201PortBits;

typedef struct {
    uint8_t bytes[50][4];
    uint8_t page; // 0..3
    uint8_t offset; // 0..49
    uint8_t start_page; // 0..3
    bool display_on;
    bool is_counter_mode_down;
    uint8_t output_register;

    uint64_t t_state_ready;
} Pc8201LcdDriver;

typedef struct {
    Pc8201LcdDriver drivers[10];
    uint16_t driver_select; // bit 0 selects driver 0, 1 selects driver 1, ... , 10 selects driver 10.
    bool on;
    // 32-bit RGBA buffer that JavaScript will read directly to draw to the HTML5 canvas
} Pc8201Lcd;

typedef struct {
    uint8_t matrix[9]; // Index 0-7 = PA0-PA7, Index 8 = PB0
    uint8_t strobe_a;  // State of Port 0xB9 (PA0-PA7)
    uint8_t strobe_b;  // State of Port 0xBA (PB0)
} Pc8201Keyboard;

typedef uint8_t BreakPointKind;
enum {
    BP_NONE = 0,
    BP_TEMP = 1,
    BP_PERM = 2,
};

typedef union {
    struct {
        uint16_t line_number;
        uint16_t file_index;
    } s;
    uint32_t v;
} DebuggerLoc;

typedef uint8_t SerialInterfaceSelection;
enum {
    SER_NOT_USED = 0,
    SER_SIO2 = 1,
    SER_SIO1 = 2,
    SER_RS232C = 3,
};

#define BANK_SIZE (32*1024)

typedef struct {
    uint8_t *base;
    bool writeable;
} MemPage;

typedef struct {
    uint8_t system_rom[BANK_SIZE];
    uint8_t option_rom[BANK_SIZE];
    uint8_t ram_banks[4][BANK_SIZE];
    MemPage pages[2];
    uint8_t low_address_select;
    uint8_t high_address_select;
} Memory;

static void memory_init(Memory *mem) {
    // Low page: System ROM (read-only)
    mem->pages[0].base = mem->system_rom;
    mem->pages[0].writeable = false;

    // High page: RAM Bank 0 / Bank 1 (writable)
    mem->pages[1].base = mem->ram_banks[0];
    mem->pages[1].writeable = true;
}

static void memory_bank_set(Memory *mem, uint8_t data) {
    uint8_t ladr = data & 0x03;
    uint8_t hadr = (data >> 2) & 0x03;

    mem->low_address_select = ladr;
    mem->high_address_select = hadr;

    switch (ladr) {
        case 0:  mem->pages[0] = (MemPage){mem->system_rom, false}; break;
        case 1:  mem->pages[0] = (MemPage){mem->option_rom, false}; break;
        case 2:  mem->pages[0] = (MemPage){mem->ram_banks[1], true}; break;
        case 3:  mem->pages[0] = (MemPage){mem->ram_banks[2], true}; break;
    }

    switch (hadr) {
        case 0:  mem->pages[1] = (MemPage){mem->ram_banks[0], true}; break;
        case 1:  break; // HADR = 1 ("NOT USED")
        case 2:  mem->pages[1] = (MemPage){mem->ram_banks[1], true}; break;
        case 3:  mem->pages[1] = (MemPage){mem->ram_banks[2], true}; break;
    }
}

enum { MAX_TIMER_COUNT = (1 << 14) - 1 };
typedef enum {
    TIMER_SINGLE_SQUARE = 0,   // ceil(count/2) ticks HIGH, then floor(count/2) ticks LOW, not repeated
    TIMER_REPEATED_SQUARE = 1, // ceil(count/2) ticks HIGH, then floor(count/2) ticks LOW, repeated
    TIMER_SINGLE_PULSE = 2,    // |L|L count - 1 ticks LOW, then 1 tick HIGH, not repeated
    TIMER_REPEATED_PULSE = 3, // count - 1 ticks LOW, then 1 tick HIGH, repeated
} Timer_Mode;

typedef struct {

        // NOTE(jkk): I learned from reading service manual and tech ref that
        // the timer input is the synchronized to the CPU clock and the timer
        // output is determined by the mode.

        // The timer output is connected to the buzzer but gated by some lines
        // that are controlled by other registers in the 80C55.

        uint64_t time_next_period; // total T states
        uint16_t target_count;
        uint16_t counter; // Only 14 bits
        Timer_Mode mode;
} Ic_80C55_Timer;

typedef enum Ic_Clock_Command {
    CLOCK_CMD_REGISTER_HOLD = 0,
    CLOCK_CMD_REGISTER_SHIFT = 1,
    CLOCK_CMD_TIME_SET_COUNTER_HOLD = 2,
    CLOCK_CMD_TIME_READ = 3,

    CLOCK_CMD_FREQ_64 = 4,
    CLOCK_CMD_FREQ_256 = 5,
    CLOCK_CMD_FREQ_2048 = 6,
    CLOCK_CMD_TEST_MODE = 7,
} Ic_Clock_Command;

typedef struct {
    uint64_t time_interval_ns;
    uint64_t time_next_pulse_ns;

    uint64_t shift_register; // 40 bits
} Ic_Clock;

#define FREQ_PERIOD_NS(FREQ) (1000000000/(FREQ))

void clock_command(Ic_Clock *clock, Ic_Clock_Command command, bool shift_on, uint64_t data_bit) {
    (void)shift_on;
    (void)data_bit;

    switch (command) {
    case CLOCK_CMD_REGISTER_HOLD:         /*printf*/(void)("TODO:CLOCK_CMD_REGISTER_HOLD\n"); break;
    case CLOCK_CMD_REGISTER_SHIFT:        /*printf*/(void)("TODO:CLOCK_CMD_REGISTER_SHIFT\n"); break;
    case CLOCK_CMD_TIME_SET_COUNTER_HOLD: /*printf*/(void)("TODO:CLOCK_CMD_TIME_SET_COUNTER_HOLD\n"); break;
    case CLOCK_CMD_TIME_READ:             /*printf*/(void)("TODO:CLOCK_CMD_TIME_READ\n"); break;
    case CLOCK_CMD_FREQ_64:               clock->time_interval_ns = FREQ_PERIOD_NS(64); break;
    case CLOCK_CMD_FREQ_256:              clock->time_interval_ns = FREQ_PERIOD_NS(256); break;
    case CLOCK_CMD_FREQ_2048:             clock->time_interval_ns = FREQ_PERIOD_NS(2048); break;
    case CLOCK_CMD_TEST_MODE: assert(!"CLOCK_CMD_TEST_MODE not emulated"); break;
    }
}


#define AUDIO_SAMPLE_BUFFER_SIZE      1024
#define AUDIO_SAMPLE_RATE             22050
#define AUIDO_SAMPLE_PERIOD_NS        FREQ_PERIOD_NS(AUDIO_SAMPLE_RATE)

typedef struct {
    uint64_t time_next_sample_ns;
    float sample_buffer[AUDIO_SAMPLE_BUFFER_SIZE];
    uint32_t sample_count;

    bool PB5;
    bool PB2;
} Audio;

typedef struct {

    uint64_t clock_period_ns;
    uint64_t time_ns;

    Cpu8085 cpu;
    Pc8201Lcd lcd;
    uint32_t canvas[SCREEN_WIDTH * SCREEN_HEIGHT];

    Memory mem;

    Pc8201Keyboard key;

    Ic_80C55_Timer timer;

    Ic_Clock clock;

    Audio audio;

    uint8_t ports_prev[256];

    bool cassette_motor_on;
    bool clock_command_strobe;
    bool printer_strobe;
    SerialInterfaceSelection serial_interface_selection;

    // Debugger support
    BreakPointKind breakpoints[65536];
    DebuggerLoc address_to_line[65536];
} Pc8201;

// Globally instantiate our g_pc state
static Pc8201 g_pc;

static inline uint8_t memory_read(Memory *mem, uint16_t address) {
    uint8_t idx = address >> 15;
    return mem->pages[idx].base[address & 0x7FFF];
}

static inline void memory_write(Memory *mem, uint16_t address, uint8_t data) {
    uint8_t idx = address >> 15;
    if (mem->pages[idx].writeable) {
        mem->pages[idx].base[address & 0x7FFF] = data;
    }
    else {
        printf("!!!! [%#04x] = %#02x (PC = %#04x)\n", address, data, g_pc.cpu.pc);
    }
}

void update_canvas_buffer(Pc8201* pc) {
    Pc8201Lcd lcd = pc->lcd;
    uint32_t *canvas = pc->canvas;

    for (int i = 0; i < 10; ++i)
    {

        uint32_t driver_y = (i / 5) * 32;
        uint32_t driver_x = (i % 5) * 50;

        Pc8201LcdDriver *driv = &lcd.drivers[i];
        for (int row = 0; row < 4; ++row)
        for (int col = 0; col < 50; ++col)
        {
            if (i % 5 == 4 && col >= 40) continue; // Clip the right-most driver

            uint8_t pix8 = driv->bytes[col][row];

            for (int pix_index = 0; pix_index < 8; ++pix_index)
            {
                uint32_t color = pix8 & (1 << pix_index)
                    ? 0xFF000000
                    : 0xFFFFFFFF;

                uint32_t x = driver_x + col;
                uint32_t y = driver_y + row*8 + pix_index;
                uint32_t offset = x + y * SCREEN_WIDTH;
                canvas[offset] = color;
            }
        }
    }
}

static const char* string_from_port(uint8_t port, uint8_t dir) {
#define X(NAME, VAL, DIR, ...) if ((port == (VAL)) && (dir & (DIR))) return #NAME;
        PC8201_PORTS(X)
#undef X
    return "UnknownPort";
}

static const char *string_from_port_bit(uint8_t port, uint8_t bit, uint8_t dir) {
#define X(NAME, VAL, DIR, B0, B1, B2, B3, B4, B5, B6, B7) \
    if ((port == (VAL)) && (dir & (DIR)) && (bit == 0)) return #B0; \
    if ((port == (VAL)) && (dir & (DIR)) && (bit == 1)) return #B1; \
    if ((port == (VAL)) && (dir & (DIR)) && (bit == 2)) return #B2; \
    if ((port == (VAL)) && (dir & (DIR)) && (bit == 3)) return #B3; \
    if ((port == (VAL)) && (dir & (DIR)) && (bit == 4)) return #B4; \
    if ((port == (VAL)) && (dir & (DIR)) && (bit == 5)) return #B5; \
    if ((port == (VAL)) && (dir & (DIR)) && (bit == 6)) return #B6; \
    if ((port == (VAL)) && (dir & (DIR)) && (bit == 7)) return #B7; \
    /*end*/
    PC8201_PORTS(X)
#undef X
    return "UnknownPortBit";
}

static void mem_cb(Cpu8085 *cpu, uint16_t addr, bool is_write, uint8_t *in_out_data)
{
    Pc8201 *pc = (Pc8201 *)cpu->user_data;

    if (is_write) {
        memory_write(&pc->mem, addr, *in_out_data);
        assert(memory_read(&pc->mem, addr) == *in_out_data);
    }
    else {
        *in_out_data = memory_read(&pc->mem, addr);
    }
}

static void loop_cb(Cpu8085 *cpu) {
    Pc8201 *pc = (Pc8201 *)cpu->user_data;

    // Update time
    pc->time_ns = pc->cpu.total_t_states * pc->clock_period_ns;

    // Calculate time from total_t_states
    for (; pc->audio.time_next_sample_ns < pc->time_ns && pc->audio.sample_count < AUDIO_SAMPLE_BUFFER_SIZE
         ; pc->audio.time_next_sample_ns += AUIDO_SAMPLE_PERIOD_NS)
    {
        static float phase = 0.0f;

        float sample_value = pc->audio.PB5 ? 1.0f : 0.0f;

        if (pc->audio.PB5 && !pc->audio.PB2) {
            if (pc->timer.target_count > 0) {
                float frequency = 1e9 / (pc->timer.target_count * pc->clock_period_ns);
                float phase_step = frequency / (float)AUDIO_SAMPLE_RATE;

                // Generate square wave from timer frequency
                phase = fmodf(phase + phase_step, 1.0f);
                sample_value = (phase > 0.5f ? 1.0f : 0.0f);
            }
        }

        pc->audio.sample_buffer[pc->audio.sample_count++] = sample_value * 0.2f;
    }

    while (pc->cpu.total_t_states >= pc->timer.time_next_period) {
        uint64_t t = pc->cpu.total_t_states - pc->timer.time_next_period;
        pc->timer.counter = t % pc->timer.target_count;
        pc->timer.time_next_period += pc->timer.target_count;
    }

    // Calendar clock pulses
    while (pc->time_ns >= pc->clock.time_next_pulse_ns) {
        pc->clock.time_next_pulse_ns += pc->clock.time_interval_ns;

        // Trigger RST 7.5 interrupt edge latch
        cpu->rst75_latch = true;
    }
}

#ifndef TARGET_WEB
#include <stdio.h>
#include <inttypes.h>
#else
#define fprintf(...) ((void)0)
#endif

static bool io_cb(Cpu8085 *cpu, uint8_t port, bool is_write, uint8_t *in_out_data)
{
    Pc8201 *pc = (Pc8201 *)cpu->user_data;
    Pc8201Lcd *lcd = &pc->lcd;
    uint8_t data = is_write ? *in_out_data : 0;

    uint8_t handled = 0;
    enum {
        B0 = 0x01,
        B1 = 0x02,
        B2 = 0x04,
        B3 = 0x08,
        B4 = 0x10,
        B5 = 0x20,
        B6 = 0x40,
        B7 = 0x80,
    };

    switch (port) {

    case PortSystemCtl: {

        // TODO(jkk):
        // Reading/writing data with CMT is done via SID Pin ,SOD Pin of
        // CPU(80C85). And Motor is controlled by SCP (System Control
        // Port,^X90). The on-bit, Logical High, is represented by 2400Hz
        // wave (called MARK) and the off-bit, Logical Low, is 1200Hz
        // wave (called SPACE). So the Baud Rate of the CMT can be up to 1200
        // bps, bit per second. ( System ROM, ROM #0 Uses 600 bps to maintain
        // the compatibility with PC-8001A.)

        // 11.1.1
        //  Writing Operation.
        // While SOD is high, MARK is put out to MIC and TxC.
        // Otherwise, SPACE is put out. Refer the next illustration.

        // 11.1.2
        //  Reading Operation.
        // Input wave from EAR Pin' is performed to Square wave and
        // sent to SID Pin of 80C8S as shown olow. The input wave is
        // inverted on the way to SID Pin from EAR Pin.
        //  In reading
        // operation, the electric high/low. level has no meaning. The
        // pulse frequency indicate whether high or low of the data. The
        // frequency, 2400Hz means logical high ,and the frequency,
        // 1200Hz means low.

        if (is_write) {

            pc->cassette_motor_on          = !!(data & (1 << 3));
            pc->clock_command_strobe       = !!(data & (1 << 4));
            pc->printer_strobe             = !!(data & (1 << 5));
            pc->serial_interface_selection = (data >> 6) & 0x3;
            handled =  B7 | B6 | B5 | B4 | B3 | !B2 | !B1 | !B0;
        }
        else {

        }
    } break;

    case PortBankStat: { // 0xA0
        if (is_write) {

        }
        else /* read */ {

            *in_out_data = (
                pc->mem.low_address_select |
                (pc->mem.high_address_select << 2) |
                (pc->serial_interface_selection << 6));

            handled = B7 | B6 | !B5 | !B6 | B3 | B2 | B1 | B0;
        }
    } break;

    case PortBankSel: { // 0xA1
        if (is_write) {
            memory_bank_set(&pc->mem, data);
            handled =  B7 | B6 | B5 | B4 | B3 | B2 | B1 | B0;
        }
    } break;

    case Port81C55A: {
        if (is_write) {
            pc->key.strobe_a = data;

            lcd->driver_select &= 0xff00;
            lcd->driver_select |= data;

            Ic_Clock_Command cmd = data & 3;
            bool shift_clock_on = !!((data >> 3) & 1);
            uint64_t data_bit = (data >> 4) & 1;
            clock_command(&pc->clock, cmd, shift_clock_on, data_bit);

            handled = !B7 | !B6 | !B5 | B4 | B3 | B2 | B1 | B0;
        }
    } break;

    case Port81C55B: {
        if (is_write) {
            pc->key.strobe_b = data; // Track keyboard strobe (PB0)

            // LCD driver select lines (PB1 ~ PB0)[cite: 1]
            lcd->driver_select &= 0x00ff;
            lcd->driver_select |= (data & 0x3) << 8;

            // // Bit 2: MELODY CONTROL OUTPUT (MC) - 0 = On, 1 = Off[cite: 1]
            // pc->audio.silence_tone = (data & (1 << 2)) != 0;

            bool new_pb2 = (data & (1 << 2)) != 0;
            bool new_pb5 = (data & (1 << 5)) != 0;


            pc->audio.PB2 = new_pb2;
            pc->audio.PB5 = new_pb5;

            // // Bit 5: BUZZER OUTPUT (BELL) - 0 = Ring, 1 = Not Ring[cite: 1]
            // pc->audio.buzzer_on = (data & (1 << 5)) != 0;

            handled = !B7 | !B6 | B5 | !B4 | !B3 | B2 | B1 | B0;


            // pc->audio.melody_control_output = (data & (1 << 2)) == 0; // active low

            // // Bit 3: DCD/RD SELECT OF RS-232C - 0 = Ring Detect, 1 = Data Carrier Detect[cite: 1]
            // // pc->dcd_rd_select = (data & (1 << 3)) != 0;

            // // Bit 4: AUTO POWER OFF OUTPUT (APO) - 0 = Output Off, 1 = Output On[cite: 1]
            // // pc->auto_power_off = (data & (1 << 4)) != 0;

            // pc->audio.buzzer_on = (data & (1 << 5)) == 0;

            // Bits 6 & 7: RS-232C DTR and RTS (Active Low)[cite: 1]
            // bool dtr_active = (data & (1 << 6)) == 0;
            // bool rts_active = (data & (1 << 7)) == 0;

            // // Apply serial signal changes
            // uint8_t ser_flags = 0;
            // if (dtr_active) ser_flags |= SER_SIGNAL_DTR;
            // if (rts_active) ser_flags |= SER_SIGNAL_RTS;
            // ser_set_signals(ser_flags);

            // Handle Auto Power Off change if needed
            // if (!pc->auto_power_off) {
            //     // power_down();
            // }
        }
        else /* read */ {
            *in_out_data = (lcd->driver_select >> 8) & 0x3;

            handled =  !B7 | !B6 | !B5 | !B4 | !B3 | !B2 | B1 | B0;
        }

    } break;

    case Port81C55C: {
        if (is_write) {
            // TODO
        }
        else /* read */ {
            // Clear Bit 2 (Printer Busy = 0, meaning ready)
            // Adjust other bits as needed for CTS/DSR/etc.
            *in_out_data = 0xF8;
            handled =  B7 | B6 | B5 | B4 | B3 | !B2 | !B1 | !B0;
        }
    } break;

    case Port81C55Cmd: {
        if (is_write) {

        }
        else /* read */ {
            // *in_out_data = pc->ports_prev[Port81C55Cmd];
        }
    } break;

    case PortTimerLow: {
        if (is_write) {
            pc->timer.target_count = (pc->timer.target_count & 0xff00) | data;
            handled =  B7 | B6 | B5 | B4 | B3 | B2 | B1 | B0;
        }
        else /* read */ {
            *in_out_data = pc->timer.target_count & 0xff;
            handled =  B7 | B6 | B5 | B4 | B3 | B2 | B1 | B0;
        }
    } break;

    case PortTimerHigh: {
        if (is_write) {
            pc->timer.target_count = (pc->timer.target_count & 0xff) | (((uint16_t)(data & 0x3f)) << 8);
            pc->timer.mode = (data >> 6) & 3;

            printf("TIMER: frequency: % .2f\n", 1e9f / (pc->timer.target_count * pc->clock_period_ns));
            handled = B7 | B6 | B5 | B4 | B3 | B2 | B1 | B0;
        }
        else /* read */ {
            *in_out_data = (
                ((pc->timer.target_count >> 8) & 0x3f) |
                ((pc->timer.mode & 3) << 6)
            );
            handled =  B7 | B6 | B5 | B4 | B3 | B2 | B1 | B0;
        }
    } break;

    //case PortLcdStat alias
    case PortLcdCmd : {
        uint8_t cmd = data;

        uint16_t select = lcd->driver_select;
        select &= -select; // Only allow 1 selected

        for (int i = 0; i < 10; ++i) {
            if (!(select & (1 << i))) continue;

            Pc8201LcdDriver *driv = &lcd->drivers[i];

            if (is_write) {
                if ((cmd & 0xfe) == 0x38) {
                    // Command: DISPLAY ON/OFF
                    driv->display_on = (cmd & 1) != 0;
                }
                else if ((cmd & 0x3f) == 0x3f) {
                    // Command: Start page offset
                    driv->start_page = (cmd >> 6) & 0x03;
                }
                else if ((cmd & 0xfe) == 0x32) {
                    // Command: Set up/down offset counter mode
                    driv->is_counter_mode_down = (cmd & 1) == 0; // 1 = Up Counter, 0 = Down Counter
                }
                else {
                    // Command: Set page and offset
                    driv->page = (cmd >> 6) & 0x3;
                    driv->offset = cmd & 0x3F;
                }

                driv->t_state_ready = pc->cpu.total_t_states + 8;
            }
            else /* read */ {
                bool busy = driv->t_state_ready > pc->cpu.total_t_states;

                *in_out_data = (
                    (busy ? (1 << 4) : 0) |
                    (driv->display_on ? (1 << 5) : 0) |
                    (driv->is_counter_mode_down ? 0 : (1 << 6)) |
                    (busy ? (1 << 7) : 0));
            }

            break;
        }

        handled = B7 | B6 | B5 | B4 | B3 | B2 | B1 | B0;
    } break;

    case PortLcdData: {
        for (int i = 0; i < 10; ++i) {
            if (!(lcd->driver_select & (1u << i)))
                continue;

            Pc8201LcdDriver *driv = &lcd->drivers[i];
            bool valid_address = driv->offset < 50 && driv->page < 4;

            if (is_write) {
                if (valid_address) {
                    driv->bytes[driv->offset][(driv->page + driv->start_page) & 3] = data;
                    driv->t_state_ready = pc->cpu.total_t_states + 8;
                }
            } else {
                *in_out_data = driv->output_register;

                if (valid_address) {
                    driv->output_register = driv->bytes[driv->offset][(driv->page + driv->start_page) & 3];
                }
            }

            /* Advance after both reads and writes, including the dummy read. */
            if (driv->is_counter_mode_down)
                driv->offset = (driv->offset == 0 || driv->offset >= 50)
                    ? 49 : driv->offset - 1;
            else
                driv->offset = (driv->offset >= 49)
                    ? 0 : driv->offset + 1;
        }

        handled = B7 | B6 | B5 | B4 | B3 | B2 | B1 | B0;
    } break;

    // Handle Keyboard Data Read (Port 0xE8)
    case PortKeyIn: {
        if (is_write) {
            // TODO
        }
        else /* read */ {
            uint8_t result = 0xFF; // Default to all keys released

            // Check Port A strobes (PA0 - PA7)
            for (int i = 0; i < 8; i++) {
                if (!(pc->key.strobe_a & (1 << i))) {
                    // Strobe is ACTIVE (0), merge in depressed keys (0) for this row
                    result &= pc->key.matrix[i];
                }
            }

            // Check Port B strobe (PB0 is bit 0)
            if (!(pc->key.strobe_b & 0x01)) {
                // Strobe is ACTIVE (0), merge in depressed keys for PB0 row
                result &= pc->key.matrix[8];
            }

            *in_out_data = result;

            handled = B7 | B6 | B5 | B4 | B3 | B2 | B1 | B0;
        }
    } break;

    default: // TODO
    }

#define BINPAT "%c%c%c%c%c%c%c%c"
#define BYTE_TO_BIN(byte)  \
    ((byte) & 0x80 ? '1' : '0'), \
    ((byte) & 0x40 ? '1' : '0'), \
    ((byte) & 0x20 ? '1' : '0'), \
    ((byte) & 0x10 ? '1' : '0'), \
    ((byte) & 0x08 ? '1' : '0'), \
    ((byte) & 0x04 ? '1' : '0'), \
    ((byte) & 0x02 ? '1' : '0'), \
    ((byte) & 0x01 ? '1' : '0')

    if (false && handled != 0xFF) {

        uint8_t dir = is_write?2:1;
        const char *portstr = string_from_port(port, dir);
        uint64_t t = pc->cpu.total_t_states;
        if (!is_write) data = *in_out_data;
        fprintf(stderr, "@: %04X T: %"PRIu64" - IO %s port %02X (%15.20s), value = %02x ("BINPAT");\n", pc->cpu.pc, t, is_write ? "WRITE" : "READ ", port, portstr, data, BYTE_TO_BIN(data));

        for (int i = 0; i < 8; ++i)
        {
            if (handled & (1 << i)) continue;
            fprintf(stderr, "  %s\n", string_from_port_bit(port, (uint8_t)i, dir));
        }
    }

    return handled;
}

void serial_cb(Cpu8085 *cpu, bool write, bool *in_out_bit)
{
    (void)cpu;
    (void)write;
    (void)in_out_bit;
}

#ifdef TARGET_DESKTOP
#include <stdlib.h>
#endif

DECL_EXPORT void reset_emulator(uint64_t clock_frequency) {
    memset(&g_pc, 0, sizeof(g_pc));

    for (int i = 0; i < 9; i++) {
        g_pc.key.matrix[i] = 0xFF;
    }
    g_pc.key.strobe_a = 0xFF;
    g_pc.key.strobe_b = 0xFF;

    g_pc.cpu.io_cb = io_cb;
    g_pc.cpu.mem_cb = mem_cb;
    g_pc.cpu.loop_cb = loop_cb;
    g_pc.cpu.user_data = (void *)&g_pc;

    memory_init(&g_pc.mem);

    g_pc.timer.target_count = 16384;
    g_pc.clock.time_interval_ns = FREQ_PERIOD_NS(256); // 256 herz is the default for PC-8201

    g_pc.clock_period_ns = FREQ_PERIOD_NS(clock_frequency);
}

DECL_EXPORT void load_co_file(uint8_t *co_file, int32_t co_file_len, bool insert_jump_at_address_zero) {
    if (co_file_len < 6) {
        die("A valid CO file must be at least as big as the 6 byte header.\n");
    }

    uint16_t program_base_addr  = co_file[0] | ((uint16_t)co_file[1] << 8);
    uint16_t program_length     = co_file[2] | ((uint16_t)co_file[3] << 8);
    uint16_t program_entry_addr = co_file[4] | ((uint16_t)co_file[5] << 8);
    uint8_t *program            = co_file + 6;

    if (co_file_len != 6 + program_length) {
        die("CO file length does not match file header.\n");
    }

    for (uint16_t i = 0; i < program_length; ++i) {
        memory_write(&g_pc.mem, program_base_addr + i, program[i]);
    }

    if (insert_jump_at_address_zero) {
        g_pc.mem.system_rom[0] = 0xCD; // CALL
        g_pc.mem.system_rom[1] = program_entry_addr & 0xff;
        g_pc.mem.system_rom[2] = (program_entry_addr >> 8) & 0xff;
        g_pc.mem.system_rom[3] = 0xC3; // JMP
        g_pc.mem.system_rom[4] = 0x0;
        g_pc.mem.system_rom[5] = 0x0;
        g_pc.cpu.sp = 0x9DE4; // Taken directly from the debugger in VirtualT.
    }
}

DECL_EXPORT void load_rom(uint8_t *rom_data, int32_t rom_size) {
    assert(rom_size == (1 << 15));
    memcpy(g_pc.mem.system_rom, rom_data, rom_size);
}

DECL_EXPORT void reset_emulator_with_co_file(uint8_t *co_file, int32_t co_file_len) {
    reset_emulator(CPU_CLOCK_FREQ);
    load_co_file(co_file, co_file_len, true);
}

#ifdef TARGET_WEB
// The WebAssembly linker automatically provides the __heap_base symbol.
// It marks the end of statically allocated memory (like global variables)
// and represents the safe starting point for our dynamic heap.

extern unsigned char __heap_base;
const size_t WASM_PAGE_SIZE = 1 << 16;

DECL_EXPORT void* allocate(size_t size) {
    static uintptr_t bump_ptr = (uintptr_t)&__heap_base;

    if (size == 0) return NULL;

    size_t aligned_size = (size + 7) & ~7;
    uintptr_t next_bump_ptr = bump_ptr + aligned_size;

    // __builtin_wasm_memory_size(0) returns the current memory size in pages.
    // We multiply by WASM_PAGE_SIZE to get the exact byte boundary.
    // The '0' refers to the memory index (Wasm currently uses index 0).
    size_t current_mem_bytes = __builtin_wasm_memory_size(0) * WASM_PAGE_SIZE;

    // Check if our allocation exceeds the current memory boundary
    if (next_bump_ptr > current_mem_bytes) {
        // Calculate how many extra bytes we need
        size_t needed_bytes = next_bump_ptr - current_mem_bytes;

        // Convert needed bytes to pages, rounding up to the nearest whole page
        size_t pages_to_grow = (needed_bytes + WASM_PAGE_SIZE - 1) / WASM_PAGE_SIZE;

        // __builtin_wasm_memory_grow(0, pages) asks the host for more memory.
        // It returns the previous memory size in pages on success, or -1 on failure.
        if (__builtin_wasm_memory_grow(0, pages_to_grow) == (size_t)-1) {
            // The host refused to give us more memory (Out of Memory)
            return NULL;
        }
    }

    // Memory is guaranteed to be large enough now. Proceed with allocation.
    void* allocated_memory = (void*)bump_ptr;
    bump_ptr = next_bump_ptr;

    return allocated_memory;
}
#else
DECL_EXPORT void* allocate(size_t size) {
    return malloc(size);
}
#endif // TARGET_WEB

DECL_EXPORT uint32_t* get_canvas_buffer(void) {
    return g_pc.canvas;
}

DECL_EXPORT void set_breakpoint(uint32_t addr, int32_t is_temporary) {
    if (addr >= 65536) return;

    uint8_t *bp = &g_pc.breakpoints[(uint16_t)addr];

    if (*bp != BP_PERM) {
        *bp = is_temporary ? BP_TEMP : BP_PERM;
    }
}

DECL_EXPORT void clear_breakpoint(uint32_t addr) {
    if (addr >= 65536) return;

    g_pc.breakpoints[(uint16_t)addr] = BP_NONE;
}

DECL_EXPORT void clear_temporary_breakpoints(void) {
    for (uint32_t i = 0; i < sizeof(g_pc.breakpoints) / sizeof(g_pc.breakpoints[0]); ++i)
    {
        if (g_pc.breakpoints[i] == BP_TEMP) {
            g_pc.breakpoints[i] = BP_NONE;
        }
    }
}

DECL_EXPORT int32_t set_step_out_breakpoint(void) {
    if (g_pc.cpu.call_depth == 0) {
        return -1;
    }

    uint16_t ret_addr = g_pc.cpu.call_stack[g_pc.cpu.call_depth - 1];
    set_breakpoint(ret_addr, true);
    return ret_addr;
}

static bool breakpoint_hit(uint16_t addr) {

    BreakPointKind bp = g_pc.breakpoints[addr];

    if (bp == BP_NONE) {
        return false;
    }

    if (bp == BP_TEMP) {
        g_pc.breakpoints[addr] = BP_NONE;
        return true;
    }

    assert(bp == BP_PERM);
    return true;
}

DECL_EXPORT uint16_t step_into(void) {
    cpu8085_run(&g_pc.cpu, 1);
    update_canvas_buffer(&g_pc);
    return g_pc.cpu.pc;
}

DECL_EXPORT uint16_t step_over(void) {
    uint16_t start_depth = g_pc.cpu.call_depth;
    do cpu8085_run(&g_pc.cpu, 1); while (!breakpoint_hit(g_pc.cpu.pc) && (start_depth < g_pc.cpu.call_depth));

    update_canvas_buffer(&g_pc);
    return g_pc.cpu.pc;
}

DECL_EXPORT int32_t run(int32_t t_state_goal) {
    int32_t t_states_executed = 0;

    while (t_states_executed < t_state_goal) {
        t_states_executed += cpu8085_run(&g_pc.cpu, 1) + 1;
        // Stop execution immediately if we hit a breakpoint
        if (breakpoint_hit(g_pc.cpu.pc)) {
            update_canvas_buffer(&g_pc);
            return -1; // Special return value indicating execution paused
        }
    }

    update_canvas_buffer(&g_pc);
    return t_states_executed - t_state_goal;

    // // Run a batch of instructions for this browser frame
    // int32_t t_states_over_goal = cpu8085_run(&g_pc.cpu, t_state_goal);
    // // Update the visual buffer based on current state of 8085 RAM
    // update_canvas_buffer(&g_pc);
    // return t_states_over_goal;
}

DECL_EXPORT void set_key_state(uint32_t row, uint32_t col, bool is_pressed) {
    if (row > 8 || col > 7) return; // Guard against out-of-bounds

    if (is_pressed) {
        // 0 = Depressed
        g_pc.key.matrix[row] &= ~(1 << col);
    } else {
        // 1 = Not depressed
        g_pc.key.matrix[row] |= (1 << col);
    }
}

DECL_EXPORT Cpu8085 *get_cpu_state_ptr(void) {
    return &g_pc.cpu;
}

DECL_EXPORT DebuggerLoc *get_source_map_ptr(void) {
    return g_pc.address_to_line;
}
