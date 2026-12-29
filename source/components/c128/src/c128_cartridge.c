// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      c128_cartridge.c
//      Purpose :   Cartridges : a C64's (.crt files, or 8K and 16K of ROM) and a C128's external ROM.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A C64 cartridge pulls EXROM and GAME low : EXROM alone is 8K at $8000, both are 16K at $8000 and
//      $A000, and GAME alone is an Ultimax's, whose ROMs are at $8000 and $E000, with most RAM gone. The
//      C128's Z80 looks at those lines as it starts, and goes to C64 mode if either is low. A C128's own
//      cartridge pulls neither : the KERNAL looks for "CBM" at $8007 and $C007.
//
//      The file is kept in memory, and banks are pointers into it. c128_memory.c makes its maps from
//      c128Cartridge, so changing bank is changing that, and MEMChanged().
//
//      Not here : the freezers' buttons, and writing to an EasyFlash's flash.
//

#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "common_module.h"
#include "storage_module.h"
#include "c128_machine.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

enum { CRT_NORMAL = 0,CRT_ACTION_REPLAY = 1,CRT_FINAL_3 = 3,CRT_SIMONS = 4,CRT_OCEAN = 5,CRT_FUN_PLAY = 7,CRT_SUPER_GAMES = 8,
       CRT_WESTERMANN = 11,CRT_REX = 12,CRT_FINAL_1 = 13,CRT_SYSTEM_3 = 15,CRT_DINAMIC = 17,CRT_ZAXXON = 18,CRT_MAGIC_DESK = 19,
       CRT_COMAL = 21,CRT_EASY_FLASH = 32 };

#define BANKS       (128)
#define SIZE_8K     (0x2000)
#define MAX_SIZE    (0x110000)                                                      // An EasyFlash's, and more

C128CARTRIDGE c128Cartridge;

static const uint8_t *lows[BANKS],*highs[BANKS];                                    // Each bank's 8Ks, or NULL
static uint8_t *copies[4];                                                          // Of those smaller than 8K
static int copyCount,bankCount;
static uint8_t *file,*blank,*ram;
static int type;
static bool startExrom,startGame;                                                   // Low
static bool locked;
static char where[FS_MAXFILENAMESIZE + 1];

static uint8_t *_Allocate(int size) {
    #ifdef RUNTIME
    return malloc(size);
    #else
    return heap_caps_malloc(size,MALLOC_CAP_SPIRAM);
    #endif
}

const char *CARWhere(void) { return where; }

void CARRemove(void) {
    for (int i = 0;i < copyCount;i++) free(copies[i]);
    free(file);file = NULL;
    copyCount = bankCount = 0;where[0] = '\0';
    memset(lows,0,sizeof(lows));memset(highs,0,sizeof(highs));
    memset(&c128Cartridge,0,sizeof(c128Cartridge));
}

// *******************************************************************************************
//
//                                      Reading a file
//
// *******************************************************************************************

/**
 * @brief      An 8K, which may have less in it : then it is there more than once.
 */
static const uint8_t *_Get8K(const uint8_t *data,int size) {
    if (size >= SIZE_8K) return data;
    if (size <= 0 || copyCount == (int)(sizeof(copies) / sizeof(copies[0]))) return NULL;
    uint8_t *p = _Allocate(SIZE_8K);
    if (p == NULL) return NULL;
    for (int i = 0;i < SIZE_8K;i++) p[i] = data[i % size];
    copies[copyCount++] = p;
    return p;
}

static uint32_t _Big(const uint8_t *p,int bytes) { uint32_t n = 0;while (bytes-- > 0) n = n << 8 | *p++;return n; }

static int _FunPlayBank(int d) { return ((d >> 3) & 7) | ((d & 1) << 3); }

static bool _ReadCRT(int size) {
    const bool is128 = memcmp(file,"C128 CARTRIDGE",14) == 0;
    type = _Big(file + 0x16,2);
    startExrom = file[0x18] == 0;startGame = file[0x19] == 0;
    int at = _Big(file + 0x10,4);
    if (at < 0x40) at = 0x40;
    while (at + 16 <= size && memcmp(file + at,"CHIP",4) == 0) {
        const uint8_t *p = file + at;
        const int packet = _Big(p + 4,4),load = _Big(p + 12,2);
        int bank = _Big(p + 10,2);
        if (type == CRT_FUN_PLAY) bank = _FunPlayBank(bank);                        // (Its file has what is written for each.)
        int length = _Big(p + 14,2);
        if (at + 16 + length > size) length = size - at - 16;
        if (is128) {
            if (length >= 0x4000) c128Cartridge.external[load >= 0xC000] = p + 16;
            if (length >= 0x8000) c128Cartridge.external[1] = p + 16 + 0x4000;
        } else if (bank < BANKS) {
            if (bank >= bankCount) bankCount = bank + 1;
            if (load < 0xA000) lows[bank] = _Get8K(p + 16,length); else highs[bank] = _Get8K(p + 16,length);
            if (load < 0xA000 && length > SIZE_8K) highs[bank] = _Get8K(p + 16 + SIZE_8K,length - SIZE_8K);
        }
        if (packet < 16) break;
        at += packet;
    }
    if (is128) { type = CRT_NORMAL;startExrom = startGame = false;return c128Cartridge.external[0] != NULL || c128Cartridge.external[1] != NULL; }
    switch (type) {
        case CRT_NORMAL: case CRT_ZAXXON: case CRT_DINAMIC: case CRT_SYSTEM_3: case CRT_MAGIC_DESK: case CRT_FUN_PLAY:
            break;
        case CRT_OCEAN:                                                             // (Some files say they are 8K.)
            startExrom = true;startGame = bankCount <= 32;break;
        case CRT_ACTION_REPLAY: case CRT_REX:                                       // How they start, whatever the file has
            startExrom = true;startGame = false;break;
        case CRT_FINAL_1: case CRT_FINAL_3: case CRT_WESTERMANN: case CRT_COMAL: case CRT_SUPER_GAMES: case CRT_SIMONS:
            startExrom = startGame = true;break;
        case CRT_EASY_FLASH:
            startExrom = false;startGame = true;break;
        default:
            LOG("Cartridges of type %d aren't here",type);
            return false;
    }
    if (type == CRT_FUN_PLAY || type == CRT_SYSTEM_3 || type == CRT_DINAMIC || type == CRT_MAGIC_DESK) { startExrom = true;startGame = false; }
    return bankCount != 0;
}

/**
 * @brief      ROM and nothing else : a C64's if it has its KERNAL's mark, an Ultimax's if it ends in vectors, and
 *             a C128's if not.
 */
static bool _ReadROM(int size) {
    static const uint8_t mark64[5] = { 0xC3,0xC2,0xCD,0x38,0x30 };                  // CBM80
    if (size == 0x4000 + 2 || size == SIZE_8K + 2) { memmove(file,file + 2,size - 2);size -= 2; } // (It says where it goes.)
    if (size < 0x1000 || size > 0x8000 || (size & 0xFFF) != 0) return false;
    type = CRT_NORMAL;startExrom = startGame = false;
    if (size <= 0x4000 && memcmp(file + 4,mark64,5) == 0) {
        startExrom = true;startGame = size > SIZE_8K;bankCount = 1;
        lows[0] = _Get8K(file,size);
        if (size > SIZE_8K) highs[0] = _Get8K(file + SIZE_8K,size - SIZE_8K);
        return true;
    }
    if (size <= 0x4000 && memcmp(file + 7,mark64,3) != 0 && file[size - 3] >= 0xE0) { // It has the 6510's reset vector : an Ultimax's
        startGame = true;bankCount = 1;
        highs[0] = _Get8K(file + ((size > SIZE_8K) ? SIZE_8K : 0),(size > SIZE_8K) ? size - SIZE_8K : size);
        if (size > SIZE_8K) lows[0] = file;
        return true;
    }
    if (size < 0x4000) for (int i = size;i < 0x4000;i++) file[i] = file[i - size];
    c128Cartridge.external[0] = file;c128Cartridge.external[1] = (size > 0x4000) ? file + 0x4000 : file;
    return true;
}

/**
 * @brief      Put a cartridge in, instead of any there. The machine has to be restarted after it.
 *
 * @return     false if it can't be used : then there is none.
 */
bool CARInsert(const char *path) {
    CARRemove();
    if (path == NULL || path[0] == '\0') return true;
    if (blank == NULL && (blank = _Allocate(0x4000)) != NULL) memset(blank,0xFF,0x4000);
    if (ram == NULL) ram = _Allocate(SIZE_8K);
    if (blank == NULL || ram == NULL || strlen(path) > FS_MAXFILENAMESIZE) return false;
    int32_t h = FSOpenMode((char *)path,FSMODE_READ);
    if (h < 0) return false;
    int size = 0,room = 0;
    int32_t got = 1;
    while (got > 0 && size < MAX_SIZE) {
        if (room - size < 0x8000) {                                                 // (There is no way to ask its size.)
            room += (room == 0) ? 0x10000 : room;
            uint8_t *bigger = _Allocate(room);
            if (bigger != NULL && file != NULL) memcpy(bigger,file,size);
            free(file);file = bigger;
            if (file == NULL) break;
        }
        got = FSRead(h,file + size,0x4000);
        if (got > 0) size += got;
    }
    FSClose(h);
    if (file == NULL || size < 0x1000 || !(memcmp(file + 4,"CARTRIDGE",9) == 0 || memcmp(file + 5,"CARTRIDGE",9) == 0 ? _ReadCRT(size) : _ReadROM(size))) {
        CARRemove();
        return false;
    }
    strcpy(where,path);
    CARReset();
    return true;
}

// *******************************************************************************************
//
//                                      While it runs
//
// *******************************************************************************************

static void KEEPINRAM(_Set)(int bank,bool exrom,bool game) {
    C128CARTRIDGE *c = &c128Cartridge;
    if (bankCount != 0) bank %= bankCount;
    const uint8_t *low = lows[bank],*high = highs[bank];
    if (type == CRT_OCEAN || type == CRT_ACTION_REPLAY) { if (low == NULL) low = high;if (high == NULL) high = low; }
    c->bank = bank;
    c->low = (low != NULL) ? low : blank;c->high = (high != NULL) ? high : blank;
    c->exrom = exrom;c->game = game;
    c->ram = NULL;
}

/**
 * @brief      As it is when the machine is turned on. c128_memory.c makes its maps after this.
 */
void CARReset(void) {
    c128Cartridge.present = where[0] != '\0';
    if (!c128Cartridge.present) return;
    locked = false;
    _Set(0,startExrom,startGame);
    c128Cartridge.slow = type == CRT_ZAXXON;
}

static void KEEPINRAM(_Change)(int bank,bool exrom,bool game) {
    if (locked) exrom = game = false;
    _Set(bank,exrom,game);
    MEMChanged();
}

/**
 * @brief      Read $DE00 to $DFFF.
 *
 * @return     -1 if it has nothing there.
 */
int KEEPINRAM(CARRead)(uint16_t a) {
    C128CARTRIDGE *c = &c128Cartridge;
    const bool io2 = a >= 0xDF00;
    if (!c->present || bankCount == 0) return -1;
    switch (type) {
        case CRT_ACTION_REPLAY:
            if (io2 && !locked) return ((c->ram != NULL) ? c->ram : c->low)[a & 0x1FFF];
            break;
        case CRT_FINAL_3:
            return c->low[a & 0x1FFF];
        case CRT_FINAL_1: {
            const int d = c->low[a & 0x1FFF];
            if (c->exrom != io2) _Change(0,io2,io2);
            return d;
        }
        case CRT_SIMONS:
            if (!io2) _Change(0,true,false);
            break;
        case CRT_WESTERMANN:
            if (io2) _Change(0,true,false);
            break;
        case CRT_REX:
            if (io2) _Change(0,a >= 0xDFC0,false);
            break;
        case CRT_SYSTEM_3: case CRT_DINAMIC:
            if (!io2) _Change(a & 0x3F,true,false);
            break;
        case CRT_EASY_FLASH:
            if (io2) return ram[a & 0xFF];
            break;
    }
    return -1;
}

/**
 * @brief      Write there.
 *
 * @return     true if it was for the cartridge.
 */
bool KEEPINRAM(CARWrite)(uint16_t a,uint8_t d) {
    C128CARTRIDGE *c = &c128Cartridge;
    const bool io2 = a >= 0xDF00;
    if (!c->present || bankCount == 0) return false;
    switch (type) {
        case CRT_OCEAN:
            if (!io2) _Change(d & 0x3F,startExrom,startGame);
            return !io2;
        case CRT_MAGIC_DESK:
            if (!io2) _Change(d & 0x7F,!(d & 0x80),false);
            return !io2;
        case CRT_SYSTEM_3:
            if (!io2) _Change(a & 0x3F,true,false);
            return !io2;
        case CRT_FUN_PLAY:
            if (!io2) _Change(_FunPlayBank(d),(d & 0xC6) != 0x86,false);
            return !io2;
        case CRT_SUPER_GAMES:
            if (!io2 || locked) return false;
            _Change(d & 3,!(d & 4),!(d & 4));
            if (d & 8) locked = true;                                               // Until a reset, on or off
            return true;
        case CRT_COMAL:
            if (!io2) _Change(d & 3,!(d & 0x40),!(d & 0x40));
            return !io2;
        case CRT_SIMONS:
            if (!io2) _Change(0,true,true);
            return !io2;
        case CRT_FINAL_1:
            _Change(0,io2,io2);
            return true;
        case CRT_FINAL_3:
            if (a != 0xDFFF || locked) return true;
            _Change(d & 3,!(d & 0x10),!(d & 0x20));
            if (!(d & 0x40)) C128PressNMI();
            if (d & 0x80) locked = true;                                            // (It only hides the register.)
            return true;
        case CRT_ACTION_REPLAY:
            if (io2) { if (c->ram != NULL) c->ram[a & 0x1FFF] = d;return true; }
            if (locked) return true;
            _Change((d >> 3) & 3,!(d & 2),(d & 1) != 0);
            if (d & 0x20) { c->ram = ram;c->low = ram;MEMChanged(); }
            if (d & 4) locked = true;                                               // It stays as this left it.
            return true;
        case CRT_EASY_FLASH:
            if (io2) { ram[a & 0xFF] = d;return true; }
            if ((a & 2) == 0) _Change(d & 0x3F,c->exrom,c->game);
            else _Change(c->bank,(d & 2) != 0,(d & 4) ? (d & 1) != 0 : true);
            return true;
    }
    return false;
}

/**
 * @brief      Read $8000 to $9FFF, for those whose bank depends on it (slow is set).
 */
uint8_t CARReadLow(uint16_t a) {
    const int bank = (a >> 12) & 1;                                                 // Zaxxon's
    if (bank != c128Cartridge.bank && highs[bank] != NULL) { c128Cartridge.bank = bank;c128Cartridge.high = highs[bank];MEMChanged(); }
    return (lows[0] != NULL) ? lows[0][a & 0x1FFF] : 0xFF;
}
