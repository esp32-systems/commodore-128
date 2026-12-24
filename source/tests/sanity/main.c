// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The sanity check : how fast are the 8502 and Z80 in the C128's memory ?
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <string.h>
#include "c128.h"
#include "c128_memory.h"
#include "z80_module.h"

extern const uint8_t loops[],dormann[];
extern const uint32_t loops_size,dormann_size;

static uint8_t _ReadChip(uint16_t a,int left) { return ((a >> 8) == 0xD5) ? MEMReadMMU(a & 0xFF) : 0xFF; }
static void _WriteChip(uint16_t a,uint8_t d,int left) { if ((a >> 8) == 0xD5) MEMWriteMMU(a & 0xFF,d); }
static const C128CHIPS chips = { _ReadChip,_WriteChip,NULL };

static const struct { const char *name;uint16_t start; } programs[] = {
    { "ordinary",0x2000 },{ "changing banks",0x2400 },{ "16K of ROM",0x2800 },{ "page 0 moved",0x2C00 } };

/**
 * @brief      Everything as it was, for the next program.
 */
static void _Start(bool isZ80) {
    MEMReset();
    for (int b = 0;b < C128_BANKS;b++) for (int i = 0;i < 0x10000;i++) c128Memory.ram[b][i] = (i * 7 + (i >> 8) + b) & 0x7F;
    memcpy(c128Memory.ram[0] + 0x2000,loops,loops_size);
    memcpy(c128Memory.ram[1] + 0x2000,loops,loops_size);
    static const uint8_t block[] = { 0xA5,0x30,0x65,0x31,0x85,0x32,0xBD,0x00,0x60,0xE8,0x9D,0x00,0x61,0xD0,0x00,0x4A }; // (BNE to the next)
    for (int i = 0;i < 0x4000;i += 16) memcpy(c128Memory.basicLow + i,block,16);
    memcpy(c128Memory.basicLow + 0x3FF0,"\x4C\x00\x40",3);
    if (!isZ80) MEMWriteMMU(5,1);
    MEMWriteMMU(0,0x3F);
    memset(&cpu8502,0,sizeof(cpu8502));cpu8502.s = 0xFF;cpu8502.p = M65_P_I;
}

static uint32_t _Sum(void) {
    uint32_t sum = 0;
    for (int b = 0;b < C128_BANKS;b++) for (int i = 2;i < 0x10000;i++) sum = sum * 31 + c128Memory.ram[b][i];
    return sum;
}

/**
 * @brief      Dormann's test : it stays at $3469 if everything passed.
 */
static void _Dormann(void) {
    _Start(false);
    memcpy(c128Memory.ram[0],dormann,0xFF00);memcpy(c128Memory.ram[0] + 0xFF05,dormann + 0xFF05,0xFB);
    cpu8502.pc = 0x400;
    uint64_t start = COMClockMicroseconds();
    int last = -1;
    while (last != cpu8502.pc) { last = cpu8502.pc;CPUExecute8502(1000000);if (cpu8502.pc == last) break; }
    const uint32_t us = COMClockMicroseconds() - start;
    LOG("SANITY Dormann : %s at $%04X, %u.%uMHz",cpu8502.pc == 0x3469 ? "passed" : "FAILED",cpu8502.pc,
                (unsigned)(cpu8502.totalCycles / us),(unsigned)(cpu8502.totalCycles * 10 / us % 10));
}

/**
 * @brief      Run a program for some millions of cycles, stopped every so many.
 */
static void _Time(int n,int stop) {
    const int total = 12 * 1000 * 1000;
    _Start(false);
    cpu8502.pc = programs[n].start;
    uint64_t start = COMClockMicroseconds();
    int left = total;
    while (left > 0) left -= CPUExecute8502(stop + ((left < 0) ? left : 0));
    const uint32_t us = COMClockMicroseconds() - start;
    LOG("SANITY 8502 %-16s stopped each %5d : %3u.%uMHz, 2MHz is %2u%% of core 0  (%08X)",programs[n].name,stop,
                (unsigned)((uint64_t)total / us),(unsigned)((uint64_t)total * 10 / us % 10),(unsigned)((uint64_t)us * 2 * 100 / total),
                (unsigned)(stop > 1000 ? 0 : _Sum()));
}

static void _TimeZ80(int stop) {
    static const uint8_t code[] = {                                                 // Copying, adding, calling
        0x21,0x00,0x40, 0x11,0x00,0x50, 0x01,0x40,0x00, 0xED,0xB0,                  //      LDIR 64 bytes
        0x21,0x00,0x40, 0x06,0x40,                                                  //      LD HL,$4000 : LD B,64
        0x7E,0x83,0x5F,0x77,0x23,0xCD,0x40,0x20, 0x10,0xF6,                         // l1:  LD A,(HL) ADD E LD E,A LD (HL),A INC HL CALL DJNZ
        0xC3,0x00,0x20 };
    static const uint8_t add[] = { 0xE5,0x19,0xE1,0xFE,0x20,0xD8,0x0C,0xC9 };       // PUSH HL ADD HL,DE POP HL CP 32 RET C INC C RET
    const int total = 24 * 1000 * 1000;
    _Start(true);
    memcpy(c128Memory.ram[0] + 0x2000,code,sizeof(code));memcpy(c128Memory.ram[0] + 0x2040,add,sizeof(add));
    Z80Reset();z80.pc = 0x2000;z80.sp.w = 0x3000;
    uint64_t start = COMClockMicroseconds();
    int left = total;
    while (left > 0) left -= Z80Execute(stop);
    const uint32_t us = COMClockMicroseconds() - start;
    LOG("SANITY Z80 stopped each %5d : %u.%uMHz, 4MHz is %u%% of core 0",stop,(unsigned)((uint64_t)total / us),
                (unsigned)((uint64_t)total * 10 / us % 10),(unsigned)((uint64_t)us * 4 * 100 / total));
}

int MAINPROGRAM(void) {
    DSPInitialise();
    if (!MEMInitialise(&chips)) { LOG("SANITY not enough memory");return 1; }
    while (COMAppRunning()) {
        _Dormann();
        for (int n = 0;n < 4;n++) { _Time(n,100000);_Time(n,126); }
        _TimeZ80(100000);_TimeZ80(128);
        LOG("SANITY end");
        for (int i = 0;i < 100 && COMAppRunning();i++) COMUpdate();
        #ifdef RUNTIME
        return 0;
        #endif
    }
    return 0;
}
