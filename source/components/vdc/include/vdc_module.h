// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vdc_module.h
//      Purpose :   The VDC (8568) : 80 columns.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#define VDC_RAM_SIZE    (0x10000)

typedef struct {
    uint8_t reg[38];
    uint8_t selected;
    uint8_t *ram;
    bool vertical;                                                                  // In its vertical blank
    uint32_t frames;
} VDC;

extern VDC vdc;

bool VDCInitialise(void);                                                           // false if there isn't the memory
void VDCReset(void);
uint8_t VDCRead(int reg);                                                           // 0 status, 1 the register
void VDCWrite(int reg,uint8_t d);

#define VDC_MASK(r)     (((r)[28] & 0x10) ? 0xFFFF : 0x3FFF)                          // It can be told that it has 16K.

typedef struct { uint8_t reg[38];uint32_t frames; } VDCVIEW;                        // What a picture is drawn from, and the RAM
extern const uint32_t vdcColours[16];
int VDCLines(const VDCVIEW *v);
bool VDCIsPlain(const VDCVIEW *v);                                                  // Characters are 8 wide, and not scrolled across
void VDCDrawLine(const VDCVIEW *v,int line,uint8_t *bits,uint8_t *colours);         // If so, 80 of each. If not, 320 bytes :
void VDCDrawPixels(const VDCVIEW *v,int line,uint8_t *pairs);                       // two pixels in each, left in the high half
