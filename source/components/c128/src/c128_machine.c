// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      c128_machine.c
//      Purpose :   The C128's chips, and a frame of it.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      clock is in cycles of the 1MHz clock. The CPU does rate cycles in each of those : 1 or 2, or more
//      in turbo. It runs up to the next time something else could happen, and a chip it then uses is told
//      the time to the cycle.
//

#include <string.h>
#include "common_module.h"
#include "c128_machine.h"
#include "cia_module.h"
#include "vic_module.h"
#include "vdc_module.h"
#include "z80_module.h"
#include "drives_module.h"
#include "drive1541_module.h"
#include "sid_module.h"
#include "sound_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define FETCH_AT        (14)                                                        // Cycles in a line
#define FETCHED_AT      (54)
#define SPRITES_AT      (55)

#define TURBO_LEAST     (4)                                                         // CPU cycles in each of the 1MHz clock
#define TURBO_MOST      (64)

static int64_t clock = 0,lineStart = 0;
static int rate = 1,over = 0;                                                       // over : CPU cycles done past clock
static int turboRate = TURBO_LEAST;                                                  // What there is time for
static bool turbo = false;
static int z80Speed = Z80_REAL;
static int budget = 0;                                                              // Of this run of the 8502
static bool running = false,was64 = false;
static int irqs = 0;

#define IRQ_VIC         (1)
#define IRQ_CIA         (2)

int64_t C128Clock(void) { return clock; }

/**
 * @return     The cycles the CPU that is running does, in each of the 1MHz clock.
 */
static inline __attribute__((always_inline)) int _Rate(void) {
    if (c128Memory.isZ80) return (z80Speed == Z80_TURBO) ? turboRate : (z80Speed == Z80_4MHZ) ? 4 : 2;
    return (turbo && !D41IsBusy()) ? turboRate : (vic.reg[0x30] & 1) ? 2 : 1;
}

/**
 * @brief      Turbo : only the CPU is faster, and it has all the time there is. Everything else is as it was.
 */
void C128SetTurbo(bool on) { turbo = on; }
bool C128GetTurbo(void) { return turbo; }
void C128SetZ80Speed(int n) { z80Speed = (n < Z80_REAL || n > Z80_TURBO) ? Z80_REAL : n; }
int C128GetZ80Speed(void) { return z80Speed; }
bool KEEPINRAM(C128IsTurbo)(void) { return c128Memory.isZ80 ? z80Speed == Z80_TURBO : turbo && !D41IsBusy(); }

/**
 * @brief      After a frame : change turbo's speed for what is left of the time.
 *
 * @param[in]  taken  Microseconds the frame took, and
 * @param[in]  most   what it can take
 */
void C128AdjustTurbo(int taken,int most) {
    if (!C128IsTurbo() || taken <= 0) return;
    int better = turboRate * most / taken;
    if (better > turboRate + 1) better = turboRate + 1;                             // Slowly up, but straight down.
    turboRate = (better < TURBO_LEAST) ? TURBO_LEAST : (better > TURBO_MOST) ? TURBO_MOST : better;
}

/**
 * @brief      Have the CPU stop after this instruction, as what it was going to run up to has changed.
 */
static void KEEPINRAM(_Stop)(void) {
    if (!running) return;
    M65Stop(&cpu8502);z80.stop = true;
}

/**
 * @return     The time, when an instruction uses a chip.
 */
static inline __attribute__((always_inline)) int64_t _Now(int left) {
    if (!running) return clock;
    const int done = over + (c128Memory.isZ80 ? z80.elapsed : budget - left - 1);
    return clock + ((rate == 1) ? done : done / rate);
}

// *******************************************************************************************
//
//                                  What the chips are joined to
//
// *******************************************************************************************

static void KEEPINRAM(_IRQ)(int which,bool on) {
    irqs = on ? irqs | which : irqs & ~which;
    M65SetIRQ(&cpu8502,irqs != 0);Z80SetIRQ(irqs != 0);
}
void KEEPINRAM(VICSetInterrupt)(bool on) { _IRQ(IRQ_VIC,on); }
static void KEEPINRAM(_Interrupt1)(bool on) { _IRQ(IRQ_CIA,on); }
static void _Interrupt2(bool on) { if (on) M65NMI(&cpu8502); }
void C128PressNMI(void) { M65NMI(&cpu8502); }

/**
 * @brief      What the VIC sees, and the CPU's speed, after anything they depend on has changed.
 */
static void _Changed(void) {
    const int bank = ~CIAOutA(&cia2) & 3;
    const uint8_t port = MEMPort();
    vic.memory = c128Memory.ram[c128Memory.is64 ? 0 : c128Memory.mmu[6] >> 6] + bank * 0x4000;
    if (c128Memory.is64) {
        vic.characters = (bank & 1) ? NULL : c128Memory.characters;
        vic.colour = c128Memory.colour;
    } else {
        vic.characters = (port & 4) ? NULL : c128Memory.characters + 0x1000;
        vic.colour = c128Memory.colour + ((port & 2) ? 0 : 0x400);
    }
    const int now = _Rate();
    if (now != rate && !running) { rate = now;over = 0; }
    _Stop();
}

static uint8_t _KeysA(void) { return KEYReadA(CIAOutA(&cia1),CIAOutB(&cia1)); }
static uint8_t _KeysB(void) { return KEYReadB(CIAOutA(&cia1),CIAOutB(&cia1),vic.reg[0x2F]); }

/**
 * @brief      The serial bus : bits 6 and 7 are the clock and data lines, which bits 4 and 5 pull low.
 */
static int64_t accessTime = 0;                                                      // When the 8502 is using it

static uint8_t KEEPINRAM(_SerialA)(void) {
    const uint8_t out = CIAOutA(&cia2);
    if (D41Exists()) {
        const uint8_t low = D41GetBus(accessTime);
        return (out & 0x3F) | ((low & D41_CLOCK) ? 0 : 0x40) | ((low & D41_DATA) ? 0 : 0x80);
    }
    return (out & 0x3F) | ((out & 0x10) ? 0 : 0x40) | ((out & 0x20) ? 0 : 0x80);
}
static uint8_t _UserB(void) { return CIAOutB(&cia2); }
static void _Nothing(void) { }
static void KEEPINRAM(_PortChanged)(void) {
    const uint8_t out = CIAOutA(&cia2) & cia2.directionA;
    D41SetBus(((out & 8) ? D41_ATN : 0) | ((out & 0x10) ? D41_CLOCK : 0) | ((out & 0x20) ? D41_DATA : 0),accessTime);
    _Changed();
}

// *******************************************************************************************
//
//                                          The 1541
//
// *******************************************************************************************

static const uint8_t *rom1541;
static bool real1541 = true;

/**
 * @brief      C64 mode has a 1541, if there is a disk image in drive 8. Otherwise it is as in C128 mode.
 */
static void _Look1541(void) {
    const char *disk = DRVWhere(0);
    const bool wanted = c128Memory.is64 && real1541 && disk[0] != '\0' && disk[strlen(disk) - 1] != '/' && DRVIs1541Disk(0);
    if (wanted && !D41Exists()) { if (D41Insert(disk) && !D41Create(rom1541,clock)) LOG("There is no memory for a 1541"); }
    if (!wanted) D41Destroy();
    DRVPatch(!D41Exists());
}

void C128DiskChanged(void) {
    if (D41Exists() && DRVIs1541Disk(0)) { D41Insert(DRVWhere(0));return; }
    _Look1541();
}

void C128SetReal1541(bool on) { real1541 = on;_Look1541(); }
bool C128GetReal1541(void) { return real1541; }

// *******************************************************************************************
//
//                                      $D000 to $DFFF
//
// *******************************************************************************************

static uint8_t *_Colour(uint16_t a) {
    return c128Memory.colour + (a & 0x3FF) + ((c128Memory.is64 || (MEMPort() & 1)) ? 0 : 0x400);
}

static uint8_t KEEPINRAM(_ReadChip)(uint16_t a,int left) {
    switch ((a >> 8) & 15) {
        case 0: case 1: case 2: case 3:
            return VICRead(a);
        case 4:
            return SIDReadAt(a,_Now(left));
        case 5:     return c128Memory.is64 ? SIDReadAt(a,_Now(left)) : MEMReadMMU(a & 0xFF);
        case 6:     return VDCRead(a);
        case 8: case 9: case 10: case 11:
            return *_Colour(a) | 0xF0;
        case 12:    return CIARead(&cia1,a,_Now(left));
        case 13:    accessTime = _Now(left);return CIARead(&cia2,a,accessTime);
    }
    if (a >= TURBO_REGISTER && a < TURBO_REGISTER + 3) return (a == TURBO_REGISTER + 2) ? turbo : "TU"[a - TURBO_REGISTER];
    const int other = SIDReadAt(a,_Now(left));                                      // ($D700, $DE00 and $DF00)
    return (other < 0) ? 0xFF : other;
}

static void KEEPINRAM(_WriteChip)(uint16_t a,uint8_t d,int left) {
    switch ((a >> 8) & 15) {
        case 0: case 1: case 2: case 3:
            VICWrite(a,d,_Now(left) - lineStart);
            if ((a & 0x3F) == 0x30) _Stop();
            break;
        case 5:     if (!c128Memory.is64) { MEMWriteMMU(a & 0xFF,d);break; }
                    // Fall through
                    __attribute__((fallthrough));
        case 4: case 14: case 15:
                    SIDWriteAt(a,d,_Now(left));break;
        case 6:     VDCWrite(a,d);break;
        case 7:     if (a == TURBO_REGISTER + 2) { turbo = d & 1;_Stop(); } else SIDWriteAt(a,d,_Now(left));
                    break;
        case 8: case 9: case 10: case 11:
            *_Colour(a) = d & 15;break;
        case 12:    CIAWrite(&cia1,a,d,_Now(left));_Stop();break;
        case 13:    accessTime = _Now(left);CIAWrite(&cia2,a,d,accessTime);_Stop();break;
    }
}

uint8_t C128ReadIO(uint16_t a) { return _ReadChip(a,0); }
void C128WriteIO(uint16_t a,uint8_t d) { _WriteChip(a,d,0); }

static const C128CHIPS chips = { _ReadChip,_WriteChip,_Changed };

// *******************************************************************************************
//
//                                          Running
//
// *******************************************************************************************

/**
 * @brief      Run the CPU up to a time. It can go a few cycles past it.
 */
static void KEEPINRAM(_RunTo)(int64_t to) {
    while (clock < to) {
        const int64_t next = CIANext();
        if (next <= clock) { CIARun(clock);continue; }
        budget = (int)(((next < to) ? next : to) - clock) * rate - over;
        running = true;
        #ifdef CPU_DEBUGGER
        const int used = DBGExecute(budget);
        #else
        const int used = c128Memory.isZ80 ? Z80Execute(budget) : CPUExecute8502(budget);
        #endif
        running = false;
        if (__builtin_expect(cpu8502.jammed,0)) DRVTrap();                           // (The KERNAL wants a drive.)
        C128GetStatistics()->cycles += used;
        const int total = over + used;
        if (rate == 1) { clock += total; } else { clock += total / rate;over = total % rate; }
        const int now = _Rate();
        if (now != rate) { rate = now;over = 0; }
        CIARun(clock);
    }
}

/**
 * @brief      Run a frame.
 *
 * @param[in]  draw  Show it
 */
void KEEPINRAM(C128RunFrame)(bool draw) {
    static bool wasRestore = false;
    KEYUpdate();
    if (KEYRestore() && !wasRestore) C128PressNMI();
    wasRestore = KEYRestore();
    VIDStartFrame(draw);
    for (int line = 0;line < C128_LINES;line++) {
        VICStartLine(line);
        vdc.vertical = line >= 251 || line < 51;
        _RunTo(lineStart + FETCH_AT);
        if (VICFetch() && !C128IsTurbo() && clock < lineStart + FETCHED_AT) { clock = lineStart + FETCHED_AT;over = 0; }
        _RunTo(lineStart + SPRITES_AT);
        const int stolen = VICEndLine();
        if (!C128IsTurbo()) clock += stolen;
        _RunTo(lineStart + C128_LINE);
        VIDEndLine(line);
        D41Advance(clock);
        lineStart += C128_LINE;
    }
    vdc.frames++;
    CIAFrame(&cia1);CIAFrame(&cia2);
    D41Update();
    SIDAdvance(clock);
    if (c128Memory.is64 != was64) { was64 = c128Memory.is64;_Look1541(); }          // (GO64)
    VIDEndFrame();
}

void C128Reset(C128START start) {
    if (start == START_Z80) c128Memory.key4080 = true;                              // CP/M is for 80 columns.
    irqs = 0;over = 0;
    SIDReset(clock);
    CIAReset(&cia1);CIAReset(&cia2);
    VICReset();VDCReset();
    MEMReset();
    if (start == START_C64) MEMSet64();
    D41Destroy();
    DRVReset();was64 = c128Memory.is64;accessTime = clock;_Look1541();
    Z80Reset();CPUReset8502();
    #ifdef CPU_DEBUGGER
    DBGAfterReset();
    #endif
    VIDShow((start != START_C64 && c128Memory.key4080) ? SHOW_VDC : SHOW_VIC);
}

/**
 * @brief      Make the machine.
 *
 * @param[in]  rom   All the ROMs, as getroms.py puts them together
 */
bool C128Initialise(const uint8_t *rom) {
    cia1.inA = _KeysA;cia1.inB = _KeysB;cia1.changed = _Nothing;cia1.setInterrupt = _Interrupt1;
    cia2.inA = _SerialA;cia2.inB = _UserB;cia2.changed = _PortChanged;cia2.setInterrupt = _Interrupt2;
    if (!MEMInitialise(&chips) || !VDCInitialise() || !VIDInitialise()) return false;
    memcpy(c128Memory.basicLow,rom,0x4000);memcpy(c128Memory.basicHigh,rom + 0x4000,0x4000);
    memcpy(c128Memory.kernal,rom + 0x8000,0x4000);memcpy(c128Memory.characters,rom + 0xC000,0x2000);
    rom1541 = rom + 0x12000;
    memcpy(c128Memory.basic64,rom + 0xE000,0x2000);memcpy(c128Memory.kernal64,rom + 0x10000,0x2000);
    for (int b = 0;b < C128_BANKS;b++) {                                            // As RAM is when it is turned on
        for (int a = 0;a < 0x10000;a++) c128Memory.ram[b][a] = (a & 64) ? 0xFF : 0;
    }
    return true;
}
