// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      c128_memory.c
//      Purpose :   The C128's memory : RAM, ROMs, the 8722 MMU, and the two CPUs in it.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A map has a pointer for each 1K, for reading, writing and code, each to where address 0 would be,
//      so the whole address is added to it. 0 is what has to be looked at closely. BASIC changes the
//      MMU's configuration all the time, so the last few maps are kept : going back to one is one pointer.
//      Anything else that changes (common RAM, moved pages, the port, the mode) empties them.
//
//      Code is always through a pointer, never looked at closely : so code in a moved page 0 or 1 isn't
//      found, nor in the chips. But in C64 mode it is in the VIC's registers, as DesTestMax runs a program there.
//
//      $0000 and $0001 are the 8502's port. What they read is kept in every bank's RAM, so reading isn't
//      special.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "c128_memory.h"
#include "z80_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

typedef struct {
    int configuration;                                                              // CR, or -1
    uintptr_t read[64],write[64],code[64];
} MAP;

#define MAPS            (8)

C128MEMORY c128Memory;
//
//      Instructions in the chips' registers, as Impossible Mission has, or in a cartridge that must know of each
//      read. This is 8K, all $02 (JAM). When the 8502 gets one from here, _FetchChip reads what is there instead.
//
static uint8_t *chipCode;
#define CHIPCODE(a)             ((uintptr_t)chipCode + ((a) & 0x1FFF) - (a))
M65STATE cpu8502;

static MAP *maps,*map;                                                              // map is the one in use
static MAP *mapZ80;
static int nextMap;
static const C128CHIPS *chips;
static bool pagesMoved;
static bool notStarted;                                                             // The 8502 hasn't run since a reset
static uint8_t *nowhere;                                                            // 1K, for what is written there
static uint8_t *unmapped;                                                           // Where there is nothing

#define MMU             (c128Memory.mmu)
#define P0L             (MMU[7])
#define P0H             (MMU[8])
#define P1L             (MMU[9])
#define P1H             (MMU[10])

static void *_Allocate(size_t size,bool internal) {
    #ifdef RUNTIME
    void *p = malloc(size);
    #else
    void *p = heap_caps_malloc(size,MALLOC_CAP_8BIT | (internal ? MALLOC_CAP_INTERNAL : MALLOC_CAP_SPIRAM));
    #endif
    #ifndef RUNTIME
    if (p == NULL) LOG("There isn't %d of %s memory : %d is free, %d together",(int)size,internal ? "internal" : "external",
                       (int)heap_caps_get_free_size(MALLOC_CAP_8BIT | (internal ? MALLOC_CAP_INTERNAL : MALLOC_CAP_SPIRAM)),
                       (int)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT | (internal ? MALLOC_CAP_INTERNAL : MALLOC_CAP_SPIRAM)));
    #endif
    if (p != NULL) memset(p,0,size);
    return p;
}

bool MEMInitialise(const C128CHIPS *c) {
    C128MEMORY *m = &c128Memory;
    chips = c;
    maps = _Allocate(sizeof(MAP) * MAPS,true);mapZ80 = _Allocate(sizeof(MAP),true);
    bool ok = maps != NULL && mapZ80 != NULL;
    for (int i = 0;i < C128_BANKS;i++) ok &= (m->ram[i] = _Allocate(0x10000,i < 2)) != NULL;
    ok &= (m->basicLow = _Allocate(0x4000,false)) != NULL;
    ok &= (m->basicHigh = _Allocate(0x4000,false)) != NULL;
    ok &= (m->kernal = _Allocate(0x4000,false)) != NULL;
    ok &= (m->characters = _Allocate(0x2000,true)) != NULL;
    ok &= (m->basic64 = _Allocate(0x2000,false)) != NULL;
    ok &= (m->kernal64 = _Allocate(0x2000,false)) != NULL;
    ok &= (m->colour = _Allocate(0x800,true)) != NULL;
    ok &= (unmapped = _Allocate(0x6400,false)) != NULL;
    if (!ok) return false;
    memset(unmapped,0xFF,0x4800);
    nowhere = unmapped + 0x4000;chipCode = unmapped + 0x4400;memset(chipCode,0x02,0x2000);
    MEMReset();
    return true;
}

// *******************************************************************************************
//
//                                      The port
//
// *******************************************************************************************

uint8_t MEMPort(void) { return c128Memory.portData | ~c128Memory.portDirection; }

/**
 * @brief      Put what $0000 and $0001 read in every bank, while the 8502 runs. The Z80 has no port, so it sees the
 *             RAM there : CP/M has its way into the BIOS in it.
 */
static void _ShowPort(void) {
    static uint8_t under[C128_BANKS][2];
    static bool shown = false;
    if (shown != !c128Memory.isZ80) {
        shown = !shown;
        for (int i = 0;i < C128_BANKS;i++) { if (shown) memcpy(under[i],c128Memory.ram[i],2); else memcpy(c128Memory.ram[i],under[i],2); }
    }
    if (!shown) return;
    const uint8_t in = c128Memory.caps ? 0x17 : 0x57;                               // Bit 6 is Caps Lock (C64 mode too), 4 no cassette
    const uint8_t d = c128Memory.portDirection;
    const uint8_t v = (c128Memory.portData & d) | ((in | (c128Memory.portOut & 0x88)) & ~d); // (Bits 3 and 7 keep what was put out.)
    for (int i = 0;i < C128_BANKS;i++) { c128Memory.ram[i][0] = d;c128Memory.ram[i][1] = v; }
}

static void _WritePort(uint16_t a,uint8_t d) {
    const uint8_t before = MEMPort();
    if (a == 0) c128Memory.portDirection = d; else c128Memory.portData = d;
    c128Memory.portOut = (c128Memory.portOut & ~c128Memory.portDirection) | (c128Memory.portData & c128Memory.portDirection);
    if (MEMPort() != before) MEMChanged(); else _ShowPort();
}

// *******************************************************************************************
//
//                                      Making a map
//
// *******************************************************************************************

/**
 * @brief      The RAM bank that an address is in, with common RAM.
 */
static int _Bank(uint16_t a,uint8_t configuration) {
    static const uint16_t sizes[4] = { 0x400,0x1000,0x2000,0x4000 };
    const int size = sizes[MMU[6] & 3];
    if ((MMU[6] & 4) && a < size) return 0;
    if ((MMU[6] & 8) && a >= 0x10000 - size) return 0;
    return (configuration >> 6) & (c128Memory.banks - 1);
}

static void _Make64(MAP *m) {
    const uint8_t port = MEMPort();
    const uintptr_t ram = (uintptr_t)c128Memory.ram[0];
    for (int n = 0;n < 64;n++) {
        const uint16_t a = n << 10;
        uintptr_t read = ram,write = ram;
        if (a >= 0xA000 && a < 0xC000 && (port & 3) == 3) read = (uintptr_t)c128Memory.basic64 - 0xA000;
        if (a >= 0xE000 && (port & 2)) read = (uintptr_t)c128Memory.kernal64 - 0xE000;
        const C128CARTRIDGE *c = &c128Cartridge;
        const bool ultimax = c->game && !c->exrom;
        if (ultimax) {                                                              // Most of the RAM isn't there.
            if (a >= 0x1000) { read = (uintptr_t)unmapped - (a & 0xC000);write = (uintptr_t)nowhere - a; }
            if (a >= 0x8000 && a < 0xA000) { read = (uintptr_t)c->low - 0x8000;if (c->ram != NULL) write = read; }
            if (a >= 0xE000) read = (uintptr_t)c->high - 0xE000;
        } else if (c->exrom) {
            if (a >= 0x8000 && a < 0xA000 && (port & 3) == 3) { read = (uintptr_t)c->low - 0x8000;if (c->ram != NULL) write = read; }
            if (a >= 0xA000 && a < 0xC000 && c->game) read = (port & 2) ? (uintptr_t)c->high - 0xA000 : ram;
        }
        uintptr_t code = read;
        if (c->slow && a >= 0x8000 && a < 0xA000 && c->exrom && (port & 3) == 3) { read = 0;code = CHIPCODE(a); }
        if (a >= 0xD000 && a < 0xE000 && ((port & 3) || ultimax)) {
            if ((port & 4) || ultimax) { read = write = 0;code = CHIPCODE(a); }     // The chips
            else read = code = (uintptr_t)c128Memory.characters - 0xD000;
        }
        m->read[n] = read;m->write[n] = write;m->code[n] = code;
    }
}

static void _Make128(MAP *m,uint8_t cr) {
    for (int n = 0;n < 64;n++) {
        const uint16_t a = n << 10;
        const uintptr_t ram = (uintptr_t)c128Memory.ram[_Bank(a,cr)];
        uintptr_t read = ram,write = ram,code;
        int which = 3;                                                              // 0 ROM, 1 and 2 function ROMs, 3 RAM
        uintptr_t rom = 0;
        if (a >= 0x4000 && a < 0x8000) { which = (cr & 2) ? 3 : 0;rom = (uintptr_t)c128Memory.basicLow - 0x4000; }
        else if (a >= 0x8000 && a < 0xC000) { which = (cr >> 2) & 3;rom = (uintptr_t)c128Memory.basicHigh - 0x8000; }
        else if (a >= 0xC000) {
            which = (cr >> 4) & 3;
            rom = (a >= 0xD000 && a < 0xE000) ? (uintptr_t)c128Memory.characters + 0x1000 - 0xD000 : (uintptr_t)c128Memory.kernal - 0xC000;
        }
        if (which == 0) read = rom;
        else if (which == 2 && c128Cartridge.external[a >= 0xC000] != NULL) read = (uintptr_t)c128Cartridge.external[a >= 0xC000] - (a & 0xC000);
        else if (which != 3) read = (uintptr_t)unmapped - (a & 0xC000);
        code = read;
        if (a >= 0xD000 && a < 0xE000 && !(cr & 1)) { read = write = 0;code = CHIPCODE(a); }
        if (n == 63) read = write = 0;                                              // $FF00-$FF04
        if (n == 0 && (pagesMoved || _Bank(a,cr) != 0)) read = write = 0;           // Pages 0 and 1 aren't in this bank.
        if (pagesMoved && (n == P0L >> 2 || n == P1L >> 2)) read = write = 0;
        m->read[n] = read;m->write[n] = write;m->code[n] = code;
    }
}

/**
 * @brief      The Z80's : as the 8502's, but its ROM is at 0 in bank 0, and its chips are by IN and OUT.
 */
static void _MakeZ80(MAP *m,uint8_t cr) {
    _Make128(m,cr | 1);
    if ((cr & 0xC0) == 0) for (int n = 0;n < 4;n++) m->read[n] = m->code[n] = (uintptr_t)c128Memory.kernal + 0x1000;
    if (!(cr & 1)) m->read[4] = m->write[4] = m->code[4] = (uintptr_t)c128Memory.colour + ((MEMPort() & 1) ? 0 : 0x400) - 0x1000;
}

/**
 * @brief      Use the map for the configuration, making it if it isn't one of those kept.
 */
static void KEEPINRAM(_Select)(void) {
    const int cr = c128Memory.is64 ? 0 : MMU[0];
    if (c128Memory.isZ80) { _MakeZ80(mapZ80,cr);return; }
    for (int i = 0;i < MAPS;i++) if (maps[i].configuration == cr) { map = &maps[i];return; }
    map = &maps[nextMap];nextMap = (nextMap + 1) % MAPS;
    map->configuration = cr;
    if (c128Memory.is64) _Make64(map); else _Make128(map,cr);
}

void MEMChanged(void) {
    pagesMoved = !c128Memory.is64 && (P0L != 0 || P1L != 1 || (P0H & 3) != 0 || (P1H & 3) != 0);
    for (int i = 0;i < MAPS;i++) maps[i].configuration = -1;
    _ShowPort();
    _Select();
    if (chips->changed != NULL) chips->changed();
}

// *******************************************************************************************
//
//                                      The MMU
//
// *******************************************************************************************

static int memorySize = 256;

void MEMSetSize(int size) { memorySize = (size == 128) ? 128 : 256; }
int MEMGetSize(void) { return memorySize; }

void MEMReset(void) {
    c128Memory.banks = memorySize / 64;                                             // With 2, banks 2 and 3 are 0 and 1 again.
    memset(MMU,0,sizeof(MMU));
    P1L = 1;MMU[11] = c128Memory.banks << 4;
    c128Memory.p0High = c128Memory.p1High = 0;
    c128Memory.portDirection = 0;c128Memory.portData = 0;
    c128Memory.is64 = c128Memory.isZ80 = false;MEMChanged();                        // (So the 8502 has a map too)
    notStarted = true;
    c128Memory.isZ80 = true;MEMChanged();                                           // The Z80 starts.
}

void MEMSet64(void) {
    MMU[0] = 0x3E;P0L = P0H = P1H = 0;P1L = 1;
    c128Memory.is64 = true;c128Memory.isZ80 = false;
    MEMChanged();
}

uint8_t MEMReadMMU(int reg) {
    if (reg > 11) return 0xFF;
    if (reg == 5) return (MMU[5] & 0x49) | (c128Cartridge.game ? 0 : 0x10) | (c128Cartridge.exrom ? 0 : 0x20) | (c128Memory.key4080 ? 0 : 0x80) | 0x06;
    if (reg == 8 || reg == 10) return MMU[reg] | 0xF0;
    return MMU[reg];
}

void KEEPINRAM(MEMWriteMMU)(int reg,uint8_t d) {
    switch (reg) {
        case 0:
            if (MMU[0] != d) { MMU[0] = d;_Select(); }
            break;
        case 1: case 2: case 3: case 4:
            MMU[reg] = d;break;
        case 5:
            MMU[5] = (d & 0x7F) | 0x30;
            if (d & 0x40) MEMSet64();
            else if (c128Memory.isZ80 == ((d & 1) != 0)) { c128Memory.isZ80 = !c128Memory.isZ80;MEMChanged(); }
            if (notStarted && !c128Memory.isZ80) { notStarted = false;CPUReset8502(); } // Its vector is read now, from this map :
            break;                                                                  // a cartridge's, or the C64's KERNAL's.
        case 6:
            MMU[6] = d;MEMChanged();break;
        case 8:
            c128Memory.p0High = d;break;
        case 10:
            c128Memory.p1High = d;break;
        case 7:
            P0L = d;P0H = c128Memory.p0High;MEMChanged();break;
        case 9:
            P1L = d;P1H = c128Memory.p1High;MEMChanged();break;
    }
}

// *******************************************************************************************
//
//                                  What isn't through a pointer
//
// *******************************************************************************************

/**
 * @brief      Where pages 0 and 1 really are, and the pages they changed places with. NULL if it isn't one.
 *
 *             They are always where the MMU's pointers say, whatever bank is in use. Common RAM comes first.
 */
static uint8_t *KEEPINRAM(_Moved)(uint16_t a,uint8_t cr) {
    const int page = a >> 8;
    if (page > 1 && !pagesMoved) return NULL;
    const int bank0 = _Bank(P0L << 8,P0H << 6),bank1 = _Bank(P1L << 8,P1H << 6);
    if (page == 0) return c128Memory.ram[bank0] + (P0L << 8) + (a & 0xFF);
    if (page == 1) return c128Memory.ram[bank1] + (P1L << 8) + (a & 0xFF);
    const int bank = _Bank(a,cr);
    if (page == P0L && bank == bank0) return c128Memory.ram[bank] + (a & 0xFF);
    if (page == P1L && bank == bank1) return c128Memory.ram[bank] + 0x100 + (a & 0xFF);
    return NULL;
}

/**
 * @brief      What a read of memory gives, when the map has nothing for it, and it isn't a chip.
 */
static uint8_t KEEPINRAM(_ReadMemory)(uint16_t a) {
    const uint8_t cr = MMU[0];
    int which = 3;
    if (a >= 0x4000 && a < 0x8000) { if (!(cr & 2)) return c128Memory.basicLow[a - 0x4000]; }
    else if (a >= 0x8000 && a < 0xC000) { which = (cr >> 2) & 3;if (which == 0) return c128Memory.basicHigh[a - 0x8000]; }
    else if (a >= 0xC000) {
        which = (cr >> 4) & 3;
        if (which == 0) return (a >= 0xD000 && a < 0xE000) ? c128Memory.characters[a - 0xC000] : c128Memory.kernal[a - 0xC000];
    }
    if (which == 2 && c128Cartridge.external[a >= 0xC000] != NULL) return c128Cartridge.external[a >= 0xC000][a & 0x3FFF];
    if (which != 3) return 0xFF;
    const uint8_t *p = (a > 1) ? _Moved(a,cr) : NULL;
    return (p != NULL) ? *p : c128Memory.ram[_Bank(a,cr)][a];
}

static __attribute__((noinline)) uint8_t KEEPINRAM(_ReadSlow)(uint16_t a,int left) {
    if (c128Memory.is64) return (a < 0xD000) ? CARReadLow(a) : chips->read(a,left);
    if (a >= 0xFF00 && a <= 0xFF04) return MMU[a & 7];
    if (a >= 0xD000 && a < 0xE000 && !(MMU[0] & 1)) return chips->read(a,left);
    return _ReadMemory(a);
}

static __attribute__((noinline)) void KEEPINRAM(_WriteSlow)(uint16_t a,uint8_t d,int left) {
    if (a < 2) { _WritePort(a,d);return; }
    if (c128Memory.is64) {
        if (a >= 0xD000) chips->write(a,d,left); else c128Memory.ram[0][a] = d;
        return;
    }
    if (a >= 0xFF00 && a <= 0xFF04) { MEMWriteMMU(0,(a == 0xFF00) ? d : MMU[a & 7]);return; }
    if (a >= 0xD000 && a < 0xE000 && !(MMU[0] & 1)) { chips->write(a,d,left);return; }
    uint8_t *p = _Moved(a,MMU[0]);
    if (p != NULL) *p = d; else c128Memory.ram[_Bank(a,MMU[0])][a] = d;
}

uint8_t MEMPeek(uint16_t a) {
    const uintptr_t p = (c128Memory.isZ80 ? mapZ80 : map)->read[a >> 10];
    if (p != 0) return *(uint8_t *)(p + a);
    if (c128Memory.is64) return c128Memory.ram[0][a];
    if (a >= 0xFF00 && a <= 0xFF04) return MMU[a & 7];
    return _ReadMemory(a);
}

void MEMPoke(uint16_t a,uint8_t d) {
    if (c128Memory.is64) { c128Memory.ram[0][a] = d;return; }
    uint8_t *p = (a > 1) ? _Moved(a,MMU[0]) : NULL;
    if (p != NULL) *p = d; else c128Memory.ram[_Bank(a,MMU[0])][a] = d;
}

// *******************************************************************************************
//
//                                          The 8502
//
// *******************************************************************************************

#define ALWAYS static inline __attribute__((always_inline))

ALWAYS uint8_t _Read(uint16_t a,int left) {
    const uintptr_t p = map->read[a >> 10];
    return __builtin_expect(p != 0,1) ? *(uint8_t *)(p + a) : _ReadSlow(a,left);
}
ALWAYS void _Write(uint16_t a,uint8_t d,int left) {
    const uintptr_t p = map->write[a >> 10];
    if (__builtin_expect(p != 0 && a >= 2,1)) *(uint8_t *)(p + a) = d; else _WriteSlow(a,d,left);
}
//
//      INC and so on write what they read, and then the result. Only the chips can tell.
//
static __attribute__((noinline)) void KEEPINRAM(_WriteTwice)(uint16_t a,uint8_t old,uint8_t d,int left) {
    if (a >= 0xD000 && a < 0xE000) _WriteSlow(a,old,left + 1);
    _WriteSlow(a,d,left);
}
void MEMStore(uint16_t a,uint8_t d) { _Write(a,d,0); }                              // As an instruction would
ALWAYS void _WriteBoth(uint16_t a,uint8_t old,uint8_t d,int left) {
    const uintptr_t p = map->write[a >> 10];
    if (__builtin_expect(p != 0 && a >= 2,1)) *(uint8_t *)(p + a) = d; else _WriteTwice(a,old,d,left);
}

//
//      STA with an index reads the address first, before any carry has gone into its top half. For the chips that is a read
//      as good as any : Pool Billard clears $DC0D's flags by it.
//
static __attribute__((noinline)) void KEEPINRAM(_WriteIndexedSlow)(uint16_t a,uint16_t from,uint8_t d,int left) {
    const uint16_t first = (from & 0xFF00) | (a & 0xFF);
    if (first >= 0xD000 && first < 0xE000 && map->read[first >> 10] == 0) chips->read(first,left + 1);
    _WriteSlow(a,d,left);
}
ALWAYS void _WriteIndexed(uint16_t a,uint16_t from,uint8_t d,int left) {
    const uintptr_t p = map->write[a >> 10];
    if (__builtin_expect(p != 0 && a >= 2,1)) *(uint8_t *)(p + a) = d; else _WriteIndexedSlow(a,from,d,left);
}

/**
 * @brief      One of the VIC's first MEM_CHIP_CODE registers has been written. An instruction at $CFFE or $CFFF ends in
 *             them, so they are kept where M65_FETCH looks : they read as they were written. (Lorenz's tests do this.)
 */
void KEEPINRAM(MEMSetChipCode)(int reg,uint8_t d) { chipCode[0x1000 + reg] = c128Cartridge.slow ? 0x02 : d; }

/**
 * @brief      Read an instruction from the chips. The rest of it is put where M65_FETCH looks, until the next.
 *
 * @return     It, or $02 if this isn't the chips.
 */
static __attribute__((noinline)) uint8_t _FetchChip(uint16_t a,int cycles) {
    static uint16_t last;
    if (map->code[a >> 10] != CHIPCODE((uintptr_t)a)) return 0x02;
    chipCode[(last + 1) & 0x1FFF] = chipCode[(last + 2) & 0x1FFF] = 0x02;last = a;
    const uint8_t op = _Read(a,cycles - 1);
    const uint8_t next = _Read(a + 1,cycles - 2);                                   // (Always read, if used or not)
    if ((op & 0x0F) != 0x08 && (op & 0x0F) != 0x0A && ((op & 0x9F) != 0 || op == 0x20)) chipCode[(a + 1) & 0x1FFF] = next;
    if (op == 0x20 || (op & 0x0C) == 0x0C || (op & 0x1D) == 0x19) chipCode[(a + 2) & 0x1FFF] = _Read(a + 2,cycles - (op == 0x20 ? 6 : 3));
    return op;
}

#define M65_FETCH_CHIP(a,cycles)    _FetchChip(a,cycles)
#define M65_CPU                     cpu8502
#define M65_NAME(n)                 CPU##n##8502
#define M65_READ(a,left)            _Read(a,left)
#define M65_WRITE(a,d,left)         { cpu8502.pc = pc;_Write(a,d,left); }          // (The VIC can fetch the next opcode)
#define M65_WRITE_RMW(a,o,d,left)   { cpu8502.pc = pc;_WriteBoth(a,o,d,left); }
#define M65_WRITE_INDEXED(a,b,d,left) { cpu8502.pc = pc;_WriteIndexed(a,b,d,left); }
#define M65_FETCH(a)                (*(uint8_t *)(map->code[(a) >> 10] + (a)))
#include "m65_execute.h"

// *******************************************************************************************
//
//                                          The Z80
//
// *******************************************************************************************

static __attribute__((noinline)) uint8_t KEEPINRAM(_ReadZ80Slow)(uint16_t a) {
    if (a >= 0xFF00 && a <= 0xFF04) return MMU[a & 7];
    const uint8_t cr = MMU[0];
    MMU[0] |= 1;const uint8_t d = _ReadMemory(a);MMU[0] = cr;
    return d;
}
static __attribute__((noinline)) void KEEPINRAM(_WriteZ80Slow)(uint16_t a,uint8_t d) {
    if (a >= 0xFF00 && a <= 0xFF04) { MEMWriteMMU(0,(a == 0xFF00) ? d : MMU[a & 7]);z80.stop = true;return; }
    uint8_t *p = _Moved(a,MMU[0]);
    if (p != NULL) *p = d; else c128Memory.ram[_Bank(a,MMU[0])][a] = d;
}
ALWAYS uint8_t _ReadZ80(uint16_t a) {
    const uintptr_t p = mapZ80->read[a >> 10];
    return __builtin_expect(p != 0,1) ? *(uint8_t *)(p + a) : _ReadZ80Slow(a);
}
ALWAYS void _WriteZ80(uint16_t a,uint8_t d) {
    const uintptr_t p = mapZ80->write[a >> 10];
    if (__builtin_expect(p != 0,1)) *(uint8_t *)(p + a) = d; else _WriteZ80Slow(a,d);
}
//
//      The chips are at the same addresses, by IN and OUT. Where there isn't one is memory.
//
static uint8_t _InZ80(uint16_t p) {
    if (p >= 0xD000 && p < 0xE000) return chips->read(p,0);
    return _ReadZ80(p);
}
static void _OutZ80(uint16_t p,uint8_t d) {
    if (p >= 0xD000 && p < 0xE000) chips->write(p,d,0); else _WriteZ80(p,d);
}

#define Z80_READ(a)     _ReadZ80(a)
#define Z80_WRITE(a,d)  _WriteZ80(a,d)
#define Z80_FETCH(a)    _ReadZ80(a)
#define Z80_M1(a)       _ReadZ80(a)
#define Z80_NEXTREG(r,d) {}
#define Z80_IM()        {}
#define Z80_RETN()      {}
#define Z80_RETI()      {}
#define Z80_ACKNOWLEDGE() (0xFF)
#define Z80_IN(p)       _InZ80(p)
#define Z80_OUT(p,d)    _OutZ80(p,d)
//
//      It is too big for internal RAM, so it runs from flash. Code is read through the map's pointers.
//
#define Z80_PAGE_SHIFT  (10)
#define Z80_PAGES(p)    ((const uint8_t *)mapZ80->code[p])
#define Z80_TRAPS       (0)
#ifndef CPU_DEBUGGER                                                                // (Else Z80Execute() is the debugger's.)
#define Z80_NAME        Z80Execute
#endif
#include "z80_execute.h"

#ifdef MEMORY_TEST
uint8_t MEMTestRead(uint16_t a) { return _Read(a,0); }
void MEMTestWrite(uint16_t a,uint8_t d) { _Write(a,d,0); }
#endif
