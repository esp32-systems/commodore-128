// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      c128_memory.h
//      Purpose :   The C128's memory : RAM, ROMs, the 8722 MMU, and the two CPUs in it.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "cpu6502.h"

#define C128_BANKS      (4)                                                         // Of 64K. A real one has 2

typedef struct {
    uint8_t *ram[C128_BANKS];
    uint8_t *basicLow,*basicHigh,*kernal;                                           // 16K each
    uint8_t *characters;                                                            // 8K : the C64's, then the C128's
    uint8_t *basic64,*kernal64;                                                     // 8K each
    uint8_t *colour;                                                                // 2 banks of 1K
    int banks;                                                                      // In use : 4, or a real one's 2
    uint8_t mmu[12];                                                                // As written, $D500-$D50B
    uint8_t p0High,p1High;                                                          // Kept until the low one is written
    uint8_t portOut,portData,portDirection;                                         // $0001, $0000
    bool is64;                                                                      // C64 mode
    bool isZ80;                                                                     // The Z80 is the one running
    bool key4080,caps;                                                              // Those keys, down
} C128MEMORY;

extern C128MEMORY c128Memory;

//
//      The cartridge, as the maps need it (c128_cartridge.c).
//
typedef struct {
    bool present;
    bool exrom,game;                                                                // Pulled low
    bool slow;                                                                      // $8000-$9FFF is by CARReadLow()
    int bank;
    const uint8_t *low,*high;                                                       // 8K each, for a C64
    uint8_t *ram;                                                                   // Instead of low, and it can be written
    const uint8_t *external[2];                                                     // 16K each, at $8000 and $C000 of a C128
} C128CARTRIDGE;
extern C128CARTRIDGE c128Cartridge;
uint8_t CARReadLow(uint16_t a);
extern M65STATE cpu8502;

//
//      The chips, which the machine gives. left is the cycles left after this instruction (m65_execute.h).
//
typedef struct {
    uint8_t (*read)(uint16_t a,int left);
    void (*write)(uint16_t a,uint8_t d,int left);
    void (*changed)(void);                                                          // The mode, the CPU, the VIC's bank or port
} C128CHIPS;

bool MEMInitialise(const C128CHIPS *chips);                                         // false if there isn't the memory
void MEMSetSize(int size);                                                          // 128 or 256 (K), from the next reset
int MEMGetSize(void);
void MEMReset(void);
uint8_t MEMReadMMU(int reg);
void MEMWriteMMU(int reg,uint8_t d);
void MEMSet64(void);                                                                // Into C64 mode
void MEMChanged(void);                                                              // Work out the map again
uint8_t MEMPort(void);                                                              // What $0001 puts out
uint8_t MEMPeek(uint16_t a);                                                        // As the CPU that is running sees it, but not the chips
void MEMPoke(uint16_t a,uint8_t d);
#define MEM_CHIP_CODE   (0x11)                                                      // $D000 to $D010, where the sprites are
void MEMSetChipCode(int reg,uint8_t d);                                             // One has been written
void MEMStore(uint16_t a,uint8_t d);                                                // As an 8502 instruction does

void CPUReset8502(void);
int CPUExecute8502(int cycles);
