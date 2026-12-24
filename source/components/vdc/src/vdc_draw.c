// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vdc_draw.c
//      Purpose :   The 8568's picture : what a line of it shows.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <string.h>
#include "common_module.h"
#include "vdc_module.h"

#define WORD(n)         ((v->reg[n] << 8) | v->reg[(n) + 1])

const uint32_t vdcColours[16] = {                                                   // Bits : intensity 0, blue, green, red 3
    0x000000,0x555555,0x0000AA,0x5555FF,0x00AA00,0x55FF55,0x00AAAA,0x55FFFF,
    0xAA0000,0xFF5555,0xAA00AA,0xFF55FF,0xAA5500,0xFFFF55,0xAAAAAA,0xFFFFFF };

/**
 * @return     The lines it shows.
 */
int VDCLines(const VDCVIEW *v) { return v->reg[6] * ((v->reg[9] & 31) + 1); }

/**
 * @return     A line of a character is in the cursor. Its end isn't, and it can go round from the bottom to the top.
 */
static inline bool _InCursor(int line,int from,int end) {
    return (from < end) ? line >= from && line < end : (from == end) ? line == from : line >= from || line < end;
}

/**
 * @brief      What a line shows.
 *
 * @param      bits     80 bytes, a bit for each pixel
 * @param      colours  80 bytes : that of 1s in the low half, of 0s in the high
 */
void KEEPINRAM(VDCDrawLine)(const VDCVIEW *v,int line,uint8_t *bits,uint8_t *colours) {
    const uint8_t *ram = vdc.ram,*r = v->reg;
    const int mask = VDC_MASK(r),height = (r[9] & 31) + 1,columns = (r[1] > 80) ? 80 : r[1];
    const bool bitmap = (r[25] & 0x80) != 0,attributes = (r[25] & 0x40) != 0;
    const uint8_t plain = (r[26] >> 4) | (r[26] << 4),flip = (r[24] & 0x40) ? 0xFF : 0;
    line += r[24] & 31;
    const int row = line / height,inRow = line % height;
    const int step = r[1] + r[27];
    const int show = WORD(12) + (bitmap ? line : row) * step,attribute = WORD(20) + row * step;
    const int shapes = ((height > 16) ? (r[28] & 0xC0) : (r[28] & 0xE0)) << 8,shift = (height > 16) ? 5 : 4;
    const bool blank = (v->frames & ((r[24] & 0x20) ? 16 : 8)) != 0;                // Blinking characters are off.
    for (int i = 0;i < columns;i++) {
        const uint8_t a = attributes ? ram[(attribute + i) & mask] : 0;
        uint8_t b = ram[(show + i) & mask];
        if (!bitmap) {
            b = (inRow <= (r[23] & 31)) ? ram[(shapes + ((b + ((a & 0x80) << 1)) << shift) + inRow) & mask] : 0;
            if ((a & 0x20) && inRow == (r[29] & 31)) b = 0xFF;
            if ((a & 0x10) && blank) b = 0;
            if (a & 0x40) b = ~b;
            colours[i] = attributes ? (a & 15) | (r[26] << 4) : plain;
        } else colours[i] = attributes ? a : plain;
        bits[i] = b ^ flip;
    }
    for (int i = columns;i < 80;i++) { bits[i] = 0;colours[i] = plain; }
    const int cursor = WORD(14) - (WORD(12) + row * step),mode = (r[10] >> 5) & 3;
    const bool on = mode == 0 || (mode == 2 && !(v->frames & 8)) || (mode == 3 && !(v->frames & 16));
    if (!bitmap && on && cursor >= 0 && cursor < columns && _InCursor(inRow,r[10] & 31,r[11] & 31)) bits[cursor] ^= 0xFF;
}

bool VDCIsPlain(const VDCVIEW *v) { return (v->reg[25] & 0x1F) == 7 && v->reg[22] == 0x78; }

/**
 * @brief      What a line shows, when characters aren't 8 wide, or are scrolled across.
 *
 *             Register 22 has a character's width, less 1, and how many pixels of it are shown, less 1. The rest are
 *             background, or with semigraphics the same as the last. Register 25 has the scroll, which is
 *             to the left, from the width less 1 for none ; and pixels twice as wide, when
 *             register 22's are not less 1.
 */
void KEEPINRAM(VDCDrawPixels)(const VDCVIEW *v,int line,uint8_t *pairs) {
    static uint8_t bits[80],colours[80],pixels[640];
    const uint8_t *r = v->reg;
    const int wide = (r[25] & 0x10) ? 2 : 1,width = (r[22] >> 4) + 2 - wide,shown = (r[22] & 15) + 2 - wide;
    if (width == 0) { memset(pairs,(r[26] & 15) * 17,320);return; }
    const bool fill = (r[25] & 0x20) != 0;
    const bool isText = (r[25] & 0xC0) == 0x40;
    const bool under = (line + (r[24] & 31)) % ((r[9] & 31) + 1) == (r[29] & 31);
    const int attribute = WORD(20) + (line + (r[24] & 31)) / ((r[9] & 31) + 1) * (r[1] + r[27]);
    VDCDrawLine(v,line,bits,colours);
    memset(pixels,r[26] & 15,sizeof(pixels));
    int x = ((r[25] & 15) - (width - 1)) * wide;
    for (int i = 0;i < 80 && i < r[1] && x < 640;i++) {
        const uint8_t a = isText ? vdc.ram[(attribute + i) & VDC_MASK(r)] : 0;      // The gap is underlined and reversed too.
        const bool reversed = ((r[24] & 0x40) != 0) != (((a & 0x40) != 0) != (under && (a & 0x20) != 0));
        for (int n = 0;n < width;n++) {
            const int at = (n < shown) ? n : fill ? shown - 1 : -1;
            const bool on = (at >= 0 && at < 8) ? (bits[i] & (0x80 >> at)) != 0 : reversed;
            const uint8_t c = on ? colours[i] & 15 : colours[i] >> 4;
            for (int w = 0;w < wide;w++,x++) if (x >= 0 && x < 640) pixels[x] = c;
        }
    }
    for (int i = 0;i < 320;i++) pairs[i] = (pixels[i * 2] << 4) | pixels[i * 2 + 1];
}
