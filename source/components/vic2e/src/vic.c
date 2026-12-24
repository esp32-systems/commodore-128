// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vic.c
//      Purpose :   The VIC-IIe : registers, raster, interrupts, and fetching each line.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      What it does is from c65-emulator's vic3.c (adapted from xemu's, by LGB, GPL v2 or later), whose
//      fixes for games are kept : the raster's flag stays until $D019 is written, $D01A acts at once, and
//      a sprite shows all its rows whatever is then done to its Y or enable bit. The fetching, and the
//      vertical border, are done as the chip's own counters do.
//

#include <string.h>
#include "common_module.h"
#include "vic_module.h"

#define FIRST_X(cycle)  (((cycle) - 15) * 8 + 32)                                   // Where a change is first seen

VIC vic;

static VICLINE spare[2];                                                            // This line's and the next's sprites
static int which;
static int base,counter,row;                                                        // VCBASE, VC and RC
static bool display,denSeen,border,badLine;
static struct { bool on,half;uint8_t row; } sprites[8];

#define DEN             (vic.reg[0x11] & 0x10)

static void KEEPINRAM(_Check)(void) {
    const bool on = (vic.flags & vic.reg[0x1A] & 15) != 0;
    if (on != vic.interrupt) { vic.interrupt = on;VICSetInterrupt(on); }
}

void VICReset(void) {
    memset(vic.reg,0,sizeof(vic.reg));
    vic.compare = 0;vic.flags = 0;vic.interrupt = false;
    vic.spriteSprite = vic.spriteBackground = 0;vic.wantCollisions = 0;
    base = counter = row = 0;display = denSeen = badLine = false;border = true;
    memset(sprites,0,sizeof(sprites));memset(spare,0,sizeof(spare));
    vic.now = &spare[0];which = 0;
    VICSetInterrupt(false);
}

uint8_t KEEPINRAM(VICRead)(int reg) {
    reg &= 0x3F;
    switch (reg) {
        case 0x11:  return (vic.reg[0x11] & 0x7F) | ((vic.raster & 0x100) >> 1);
        case 0x12:  return vic.raster;
        case 0x13: case 0x14:
                    return 0;                                                       // (No light pen)
        case 0x16:  return vic.reg[0x16] | 0xC0;
        case 0x18:  return vic.reg[0x18] | 1;
        case 0x19:  return vic.flags | 0x70 | (vic.interrupt ? 0x80 : 0);
        case 0x1A:  return vic.reg[0x1A] | 0xF0;
        case 0x1E:  { const uint8_t d = vic.spriteSprite;vic.spriteSprite = 0;vic.wantCollisions = 100;return d; }
        case 0x1F:  { const uint8_t d = vic.spriteBackground;vic.spriteBackground = 0;vic.wantCollisions = 100;return d; }
        case 0x2F:  return vic.reg[0x2F] | 0xF8;
        case 0x30:  return vic.reg[0x30] | 0xFC;
    }
    if (reg > 0x30) return 0xFF;
    return (reg >= 0x20) ? vic.reg[reg] | 0xF0 : vic.reg[reg];
}

static void _Compare(int now) {
    if (now == vic.compare) return;
    vic.compare = now;
    if (now == vic.raster) vic.flags |= 1;                                          // It is that line already.
}

void KEEPINRAM(VICWrite)(int reg,uint8_t d,int cycle) {
    reg &= 0x3F;
    if (reg == 0x19) { vic.flags &= ~d & 15;_Check();return; }
    if (reg > 0x30 || reg == 0x1E || reg == 0x1F) return;
    vic.reg[reg] = d;
    switch (reg) {
        case 0x11:  _Compare((vic.compare & 0xFF) | ((d & 0x80) << 1));_Check();
                    if (vic.raster == 0x30 && DEN) denSeen = true;
                    break;
        case 0x12:  _Compare((vic.compare & 0x100) | d);_Check();break;
        case 0x1A:  if (d & 6) vic.wantCollisions = 1000000;
                    _Check();break;
    }
    VICLINE *l = vic.now;
    if ((reg == 0x11 || reg == 0x16 || (reg >= 0x20 && reg <= 0x2E)) && l->changes < VIC_CHANGES) {
        l->change[l->changes].x = FIRST_X(cycle);
        l->change[l->changes].reg = reg;l->change[l->changes++].value = d;
    }
}

/**
 * @brief      A line starts : its number, and the raster's interrupt.
 */
void KEEPINRAM(VICStartLine)(int line) {
    vic.raster = line;
    if (line == 0) { base = 0;if (vic.wantCollisions > 0) vic.wantCollisions--; }
    if (line == 0x30) denSeen = false;
    if (line == 0x30 && DEN) denSeen = true;
    if (line == vic.compare) { vic.flags |= 1;_Check(); }
    VICLINE *l = &spare[which];                                                     // (Its sprites are there already.)
    vic.now = l;
    l->line = line;l->changes = 0;
    memcpy(l->reg,vic.reg,sizeof(l->reg));
    const bool rows25 = (vic.reg[0x11] & 8) != 0;
    if (line == (rows25 ? 51 : 55) && DEN) border = false;
    if (line == (rows25 ? 251 : 247)) border = true;
}

static inline __attribute__((always_inline)) uint8_t _Byte(int a) {
    if (vic.characters != NULL && (a & 0x3000) == 0x1000) return vic.characters[a & 0xFFF];
    return vic.memory[a];
}

/**
 * @brief      What the chip fetches in the line, with the registers as they are now.
 */
/**
 * @return     true if a line (this one, or the next) will be a bad one, as things are.
 */
bool KEEPINRAM(VICIsBad)(int line) {
    if (line < 0x30 || line > 0xF7 || (vic.reg[0x30] & 1) || (line & 7) != (vic.reg[0x11] & 7)) return false;
    return denSeen || (line == 0x30 && DEN);
}

/**
 * @return     Which sprites will be fetched at the end of this line, as things are.
 */
uint8_t KEEPINRAM(VICSpritesNext)(void) {
    uint8_t n = 0;
    for (int s = 0;s < 8;s++) {
        const uint8_t bit = 1 << s;
        const bool last = sprites[s].row == 20 && (!(vic.reg[0x17] & bit) || sprites[s].half);
        if ((sprites[s].on && !last) || ((vic.reg[0x15] & bit) && vic.reg[s * 2 + 1] == (vic.raster & 0xFF))) n |= bit;
    }
    return n;
}

bool KEEPINRAM(VICFetch)(void) {
    VICLINE *l = vic.now;
    const int line = vic.raster;
    badLine = denSeen && line >= 0x30 && line <= 0xF7 && (line & 7) == (vic.reg[0x11] & 7);
    if (vic.reg[0x30] & 1) badLine = false;                                         // (It can't, at 2MHz.)
    counter = base;
    if (badLine) {
        row = 0;display = true;
        const int matrix = (vic.reg[0x18] & 0xF0) << 6;
        static uint8_t codes[40],colours[40];
        for (int i = 0;i < 40;i++) {
            const int n = (counter + i) & 0x3FF;
            codes[i] = _Byte(matrix + n);colours[i] = vic.colour[n] & 15;
        }
        memcpy(spare[0].matrix,codes,40);memcpy(spare[1].matrix,codes,40);          // (They are kept for the row.)
        memcpy(spare[0].colour,colours,40);memcpy(spare[1].colour,colours,40);
    }
    l->display = display;
    l->border = border;
    if (line < VIC_TOP || line >= VIC_TOP + VIC_HEIGHT) { if (display) counter += 40;return badLine; }
    const int mask = (vic.reg[0x11] & 0x40) ? 0x39FF : 0x3FFF;                      // Extended colour
    if (!display) memset(l->graphics,_Byte(mask),40);
    else if (vic.reg[0x11] & 0x20) {
        const int bitmap = ((vic.reg[0x18] & 8) << 10) + row;
        for (int i = 0;i < 40;i++) l->graphics[i] = _Byte((bitmap + (((counter + i) & 0x3FF) << 3)) & mask);
    } else {
        const int shapes = ((vic.reg[0x18] & 0x0E) << 10) + row;
        const uint8_t only = (vic.reg[0x11] & 0x40) ? 0x3F : 0xFF;
        const uint8_t *from = (vic.characters != NULL && (shapes & 0x3000) == 0x1000) ? vic.characters + (shapes & 0xFFF) : vic.memory + shapes;
        for (int i = 0;i < 40;i++) l->graphics[i] = from[(l->matrix[i] & only) << 3];
    }
    if (display) counter += 40;
    return badLine;
}

/**
 * @brief      The line is over : the counters move on, and the next line's sprites are fetched.
 */
void KEEPINRAM(VICEndLine)(void) {
    if (vic.wantCollisions > 0 && vic.now->spritesOn != 0) {
        uint8_t s = 0,b = 0;
        VICCollide(vic.now,&s,&b);
        if (s != 0 && vic.spriteSprite == 0) vic.flags |= 4;                        // (Only the first one interrupts.)
        if (b != 0 && vic.spriteBackground == 0) vic.flags |= 2;
        vic.spriteSprite |= s;vic.spriteBackground |= b;
        _Check();
    }
    if (row == 7) { base = counter & 0x3FF;if (!badLine) display = false; }
    if (display) row = (row + 1) & 7;

    which ^= 1;
    VICLINE *next = &spare[which];
    next->spritesOn = 0;
    const int pointers = ((vic.reg[0x18] & 0xF0) << 6) + 0x3F8;
    for (int s = 0;s < 8;s++) {
        const uint8_t bit = 1 << s;
        if (sprites[s].on) {
            if ((vic.reg[0x17] & bit) && !sprites[s].half) sprites[s].half = true;
            else { sprites[s].half = false;if (++sprites[s].row == 21) sprites[s].on = false; }
        }
        if (!sprites[s].on && (vic.reg[0x15] & bit) && vic.reg[s * 2 + 1] == (vic.raster & 0xFF)) {
            sprites[s].on = true;sprites[s].half = false;sprites[s].row = 0;
        }
        if (!sprites[s].on) continue;
        const int from = _Byte(pointers + s) * 64 + sprites[s].row * 3;
        for (int i = 0;i < 3;i++) next->sprite[s][i] = _Byte(from + i);
        next->spritesOn |= bit;
    }
}
