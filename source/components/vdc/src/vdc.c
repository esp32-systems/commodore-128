// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vdc.c
//      Purpose :   The VDC (8568) : registers, its RAM, and block copies.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "vdc_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define VERSION         (2)                                                         // In the status, bits 0-2

VDC vdc;

#define R               (vdc.reg)
#define WORD(n)         ((R[n] << 8) | R[(n) + 1])
#define MASK            VDC_MASK(R)

static const uint8_t unused[38] = {                                                 // Bits that read as 1
    0,0,0,0,0,0xE0,0,0,0xFC,0xE0,0x80,0xE0,0,0,0,0,0,0,0,0,0,0,0,0xE0,0,0,0,0,0x0F,0xE0,0,0,0,0,0,0,0xF0,0x3F };

bool VDCInitialise(void) {
    #ifdef RUNTIME
    vdc.ram = calloc(1,VDC_RAM_SIZE);
    #else
    vdc.ram = heap_caps_calloc(1,VDC_RAM_SIZE,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (vdc.ram == NULL) vdc.ram = heap_caps_calloc(1,VDC_RAM_SIZE,MALLOC_CAP_SPIRAM);
    #endif
    return vdc.ram != NULL;
}

void VDCReset(void) { memset(R,0,sizeof(R));vdc.selected = 0; }

static void _Step(int n) { const int a = WORD(n) + 1;R[n] = a >> 8;R[n + 1] = a; }

uint8_t VDCRead(int reg) {
    if ((reg & 1) == 0) return 0x80 | (vdc.vertical ? 0x20 : 0) | VERSION;
    const int n = vdc.selected;
    if (n > 37) return 0xFF;
    if (n == 31) { const uint8_t d = vdc.ram[WORD(18) & MASK];_Step(18);return d; }
    return R[n] | unused[n];
}

/**
 * @brief      Copy or fill, register 30's number of bytes (0 is 256), to where 18 and 19 say.
 */
static void _Block(void) {
    const int count = R[30] ? R[30] : 256;
    int to = WORD(18);
    if (R[24] & 0x80) {
        int from = WORD(32);
        for (int i = 0;i < count;i++) vdc.ram[(to + i) & MASK] = R[31] = vdc.ram[(from + i) & MASK];
        from += count;R[32] = from >> 8;R[33] = from;
    } else for (int i = 0;i < count;i++) vdc.ram[(to + i) & MASK] = R[31];
    to += count;R[18] = to >> 8;R[19] = to;
}

void VDCWrite(int reg,uint8_t d) {
    if ((reg & 1) == 0) { vdc.selected = d & 0x3F;return; }
    const int n = vdc.selected;
    if (n > 37 || n == 16 || n == 17) return;
    R[n] = d;
    if (n == 31) { vdc.ram[WORD(18) & MASK] = d;_Step(18); }
    if (n == 30) _Block();
}
