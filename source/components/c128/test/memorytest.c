// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      memorytest.c
//      Purpose :   Is the memory map right? Every configuration, against what the C128's books say.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      For each address the test works out for itself what should be there, a simple way, and compares it with
//      reading and writing through the real map.
//

#include <stdio.h>
#include <string.h>
#include "c128_memory.h"
#include "z80_module.h"

C128CARTRIDGE c128Cartridge;                                                        // (None here)
uint8_t CARReadLow(uint16_t a) { return 0xFF; }

static int tests = 0,wrong = 0;
static int chipRead,chipWritten;

static uint8_t _Read(uint16_t a,int left) { chipRead = a;return 0xC1; }
static void _Write(uint16_t a,uint8_t d,int left) { chipWritten = a; }
static const C128CHIPS chips = { _Read,_Write,NULL };

uint8_t MEMTestRead(uint16_t a);                                                    // (In c128_memory.c, for this)
void MEMTestWrite(uint16_t a,uint8_t d);

static void _Check(bool ok,const char *what,int a,int b,int c) {
    tests++;
    if (!ok && ++wrong < 20) printf("Wrong : %s  %X %X %X\n",what,a,b,c);
}

/**
 * @brief      Where a RAM address really is.
 */
static int _Common(int a) {
    static const int sizes[4] = { 1024,4096,8192,16384 };
    const uint8_t r = c128Memory.mmu[6];
    return ((r & 4) && a < sizes[r & 3]) || ((r & 8) && a >= 65536 - sizes[r & 3]);
}
static uint8_t *_RAM(uint16_t a) {
    const uint8_t *m = c128Memory.mmu;
    const int bank = _Common(a) ? 0 : m[0] >> 6,page = a >> 8;
    for (int p = 0;p < 2;p++) {
        const int to = m[7 + p * 2],toBank = _Common(to * 256) ? 0 : m[8 + p * 2] & 3;
        if (a >= 2 && page == p) return c128Memory.ram[toBank] + to * 256 + (a & 255);
        if (page > 1 && page == to && bank == toBank) return c128Memory.ram[toBank] + p * 256 + (a & 255);
    }
    return c128Memory.ram[bank] + a;
}

static void _Configuration(void) {
    const uint8_t cr = c128Memory.mmu[0];
    static const uint16_t places[] = { 0x02,0xFF,0x100,0x1FF,0x3FF,0x400,0xFFF,0x1000,0x1FFF,0x2000,0x3FFF,0x4000,0x7FFF,0x8000,
                                       0xBFFF,0xC000,0xCFFF,0xD000,0xD7FF,0xDFFF,0xE000,0xEFFF,0xF000,0xFBFF,0xFC00,0xFEFF,0xFF05,0xFFFF,
                                       0x1300,0x13FF,0x2080,0x2110,0x3055,0x9012,0xE034 };
    for (unsigned i = 0;i < sizeof(places) / 2;i++) {
        const uint16_t a = places[i];
        const bool io = a >= 0xD000 && a < 0xE000 && !(cr & 1);
        uint8_t *ram = _RAM(a);
        const uint8_t old = *ram;
        *ram = 0x5A;
        uint8_t expected = 0x5A;
        int which = 3;
        if (a >= 0x4000 && a < 0x8000) which = (cr & 2) ? 3 : 0;
        if (a >= 0x8000 && a < 0xC000) which = (cr >> 2) & 3;
        if (a >= 0xC000) which = (cr >> 4) & 3;
        if (which == 0) expected = (a < 0x8000) ? 0x11 : (a < 0xC000) ? 0x22 : (a >= 0xD000 && a < 0xE000) ? 0x44 : 0x33;
        if (which == 1 || which == 2) expected = 0xFF;
        if (io) expected = 0xC1;
        const uint8_t got = MEMTestRead(a);
        _Check(got == expected,"read : configuration, address, got",cr,a,got);
        chipWritten = 0;
        MEMTestWrite(a,0xA7);
        if (io) _Check(chipWritten == a && *ram == 0x5A,"write to a chip",cr,a,*ram);
        else _Check(*ram == 0xA7,"write goes to the RAM below",cr,a,*ram);
        *ram = old;
    }
    for (int r = 0;r < 5;r++) _Check(MEMTestRead(0xFF00 + r) == c128Memory.mmu[r],"$FF00-$FF04",cr,r,0);
}

int main(void) {
    if (!MEMInitialise(&chips)) return 1;
    memset(c128Memory.basicLow,0x11,0x4000);memset(c128Memory.basicHigh,0x22,0x4000);memset(c128Memory.kernal,0x33,0x4000);
    memset(c128Memory.characters,0x43,0x1000);memset(c128Memory.characters + 0x1000,0x44,0x1000);
    memset(c128Memory.basic64,0x55,0x2000);memset(c128Memory.kernal64,0x66,0x2000);
    MEMWriteMMU(5,0xB1);
    _Check(!c128Memory.isZ80,"the 8502 takes over",0,0,0);
    static const uint8_t pages[][4] = { { 0,0,1,0 },{ 0x20,0,0x21,0 },{ 0x13,1,0x90,1 },{ 0xE0,2,0x30,3 } };
    for (int common = 0;common < 16;common++) for (int p = 0;p < 4;p++) {
        MEMWriteMMU(6,common);
        MEMWriteMMU(8,pages[p][1]);MEMWriteMMU(7,pages[p][0]);MEMWriteMMU(10,pages[p][3]);MEMWriteMMU(9,pages[p][2]);
        for (int cr = 0;cr < 256;cr++) { MEMTestWrite(0xFF00,cr);_Configuration(); }
    }
    MEMWriteMMU(6,0);MEMWriteMMU(8,0);MEMWriteMMU(7,0);MEMWriteMMU(10,0);MEMWriteMMU(9,1);
    for (int r = 1;r < 5;r++) {                                                     // The preconfigurations
        MEMWriteMMU(r,r * 0x35);MEMTestWrite(0xFF00 + r,0);
        _Check(c128Memory.mmu[0] == r * 0x35,"a preconfiguration",r,c128Memory.mmu[0],0);
    }
    MEMTestWrite(0xFF00,0);
    MEMSet64();
    MEMTestWrite(0,0x2F);
    for (int port = 0;port < 8;port++) {                                            // C64 mode
        MEMTestWrite(1,port | 0x30);
        static const uint16_t places[] = { 0x02,0x100,0x8000,0x9FFF,0xA000,0xBFFF,0xC000,0xCFFF,0xD000,0xDFFF,0xE000,0xFF00,0xFFFF };
        for (unsigned i = 0;i < sizeof(places) / 2;i++) {
            const uint16_t a = places[i];
            uint8_t *ram = c128Memory.ram[0] + a,expected = 0x5A;
            *ram = 0x5A;
            bool io = false;
            if (a >= 0xA000 && a < 0xC000 && (port & 3) == 3) expected = 0x55;
            if (a >= 0xE000 && (port & 2)) expected = 0x66;
            if (a >= 0xD000 && a < 0xE000 && (port & 3)) { io = (port & 4) != 0;expected = io ? 0xC1 : 0x43; }
            _Check(MEMTestRead(a) == expected,"C64 read : port, address, got",port,a,MEMTestRead(a));
            chipWritten = 0;MEMTestWrite(a,0xA7);
            _Check(io ? chipWritten == a : *ram == 0xA7,"C64 write",port,a,*ram);
        }
    }
    printf("Memory : %d tests, %d wrong\n",tests,wrong);
    return wrong != 0;
}
