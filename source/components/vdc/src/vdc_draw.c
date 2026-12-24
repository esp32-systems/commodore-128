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
 * @brief      What a line shows.
 *
 * @param      bits     80 bytes, a bit for each pixel
 * @param      colours  80 bytes : that of 1s in the low half, of 0s in the high
 */
void KEEPINRAM(VDCDrawLine)(const VDCVIEW *v,int line,uint8_t *bits,uint8_t *colours) {
    const uint8_t *ram = vdc.ram,*r = v->reg;
    const int height = (r[9] & 31) + 1,columns = (r[1] > 80) ? 80 : r[1];
    const bool bitmap = (r[25] & 0x80) != 0,attributes = (r[25] & 0x40) != 0;
    const uint8_t plain = (r[26] >> 4) | (r[26] << 4),flip = (r[24] & 0x40) ? 0xFF : 0;
    line += r[24] & 31;
    const int row = line / height,inRow = line % height;
    const int step = r[1] + r[27];
    const int show = WORD(12) + (bitmap ? line : row) * step,attribute = WORD(20) + row * step;
    const int shapes = ((height > 16) ? (r[28] & 0xC0) : (r[28] & 0xE0)) << 8,shift = (height > 16) ? 5 : 4;
    const bool blank = (v->frames & ((r[24] & 0x20) ? 16 : 8)) != 0;                // Blinking characters are off.
    for (int i = 0;i < columns;i++) {
        const uint8_t a = attributes ? ram[(attribute + i) & 0xFFFF] : 0;
        uint8_t b = ram[(show + i) & 0xFFFF];
        if (!bitmap) {
            b = (inRow <= (r[23] & 31)) ? ram[(shapes + ((b + ((a & 0x80) << 1)) << shift) + inRow) & 0xFFFF] : 0;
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
    if (!bitmap && on && cursor >= 0 && cursor < columns && inRow >= (r[10] & 31) && inRow <= (r[11] & 31)) bits[cursor] ^= 0xFF;
}
