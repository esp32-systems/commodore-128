// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      screen.c
//      Purpose :   8502 and Z80 debugger screen, as a grid of characters.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A grid of GRID_WIDTH x GRID_HEIGHT characters (5 x 7 font in 6 x 8 cells), which
//      platform.c shows. Columns are from 0, after a blank column on the left :
//
//          Rows 0-15, columns 0-21     Disassembly from the code address
//          Rows 0-7, columns 24-32     Registers
//          Rows 0-7, columns 35-37     Flags N V - B D I Z C or S Z Y H X P N C
//          Rows 9-11, columns 34-39    Interrupt, halted, the breakpoint
//          Rows 8-15, columns 24-      The machine's lines, then cycles
//          Row 16                      The page the memory is, if it isn't what the CPU sees
//          Rows 17-24                  Memory from the data address
//

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "common_module.h"
#include "c128_memory.h"
#include "z80_module.h"
#include "cpu_debugger.h"
#include "debugger_local.h"

#define CODE_LINES      (16)
#define MEMORY_LINES    (8)
#define MEMORY_WIDTH    (38)
#define LEFT_MARGIN     (1)

DBGCELL dbgGrid[GRID_HEIGHT][GRID_WIDTH];
uint8_t dbgRowShift[GRID_HEIGHT];
static DBGCELL work[GRID_HEIGHT][GRID_WIDTH];
static uint8_t workShift[GRID_HEIGHT];
const uint16_t dbgColours[5] = { 0x004,0x0F0,0x0FF,0xFF0,0xF00 };

static __attribute__((noinline)) void _Text(int col,int row,const char *text,int colour,int background) {
    for (col += LEFT_MARGIN;*text != '\0' && col < GRID_WIDTH - LEFT_MARGIN;text++,col++) {
        int c = (uint8_t)*text;
        if (c < 0x20 || c > 0x7F) c = '?';
        work[row][col].character = c;
        work[row][col].colours = (colour << 4) | background;
    }
}

static void _Hex(int col,int row,uint32_t value,int digits,int colour,int background) {
    char buffer[12];
    snprintf(buffer,sizeof(buffer),"%0*X",digits,(unsigned)value);
    _Text(col,row,buffer,colour,background);
}

/**
 * @brief      Make an instruction lower case, but not its hexadecimal numbers.
 */
static void _LowerCase(char *s) {
    bool isNumber = false;
    for (;*s != '\0';s++) {
        if (*s == '$') isNumber = true;
        else if (!isxdigit((uint8_t)*s)) isNumber = false;
        if (!isNumber) *s = tolower((uint8_t)*s);
    }
}

/**
 * @brief      Fill the grid with the debugger screen.
 */
void DBGDrawScreen(void) {
    for (int row = 0;row < GRID_HEIGHT;row++) {
        workShift[row] = 0;
        for (int col = 0;col < GRID_WIDTH;col++) {
            work[row][col].character = ' ';
            work[row][col].colours = DBG_BACKGROUND;
        }
    }
    char buffer[48];
    uint16_t a = dbg.codeAddress;                                                   // Disassembly
    const bool isZ80 = c128Memory.isZ80;
    for (int row = 0;row < CODE_LINES;row++) {
        bool isPC = (a == DBGGetPC());
        _Hex(0,row,a,4,isPC ? DBG_HIGHLIGHT : DBG_ADDRESS,(a == dbg.breakpoint) ? DBG_BREAKPOINT : DBG_BACKGROUND);
        int size = isZ80 ? Z80Disassemble(a,buffer,dbgPeek) : M65Disassemble(a,dbgPeek,buffer);
        _LowerCase(buffer);
        buffer[17] = '\0';
        _Text(5,row,buffer,isPC ? DBG_HIGHLIGHT : DBG_DATA,DBG_BACKGROUND);
        a += size;
    }

    struct { const char *name;int value,digits; } regs8502[] = {                    // Registers
        { "A",cpu8502.a,2 },{ "X",cpu8502.x,2 },{ "Y",cpu8502.y,2 },{ "SP",0x100 + cpu8502.s,4 },{ "PC",cpu8502.pc,4 },
        { "MMU",c128Memory.mmu[0],2 },{ "PRT",MEMPort(),2 },{ "IRQ",dbgPeek(0xFFFE) + dbgPeek(0xFFFF) * 256,4 }
    },regsZ80[] = {
        { "AF",z80.af.w,4 },{ "BC",z80.bc.w,4 },{ "DE",z80.de.w,4 },{ "HL",z80.hl.w,4 },
        { "IX",z80.ix.w,4 },{ "IY",z80.iy.w,4 },{ "SP",z80.sp.w,4 },{ "PC",z80.pc,4 }
    },*regs = isZ80 ? regsZ80 : regs8502;
    for (int i = 0;i < 8;i++) {
        _Text(23,i,regs[i].name,DBG_ADDRESS,DBG_BACKGROUND);
        _Hex(27,i,regs[i].value,regs[i].digits,DBG_DATA,DBG_BACKGROUND);
    }

    const char *flags = isZ80 ? "SZYHXPNC" : "NV-BDIZC";                            // Flags, 0 or 1
    const uint8_t p = isZ80 ? z80.af.b.l : cpu8502.p;
    for (int i = 0;i < 8;i++) {
        const char name[2] = { flags[i],'\0' };
        _Text(34,i,name,DBG_ADDRESS,DBG_BACKGROUND);
        _Text(36,i,(p & (0x80 >> i)) ? "1" : "0",DBG_DATA,DBG_BACKGROUND);
    }
    if (isZ80 ? z80.irq : ((cpu8502.lines & M65_LINE_IRQ) || cpu8502.held)) _Text(33,9,"IRQ",DBG_HIGHLIGHT,DBG_BACKGROUND);
    if (isZ80 ? z80.halted : cpu8502.jammed) _Text(33,10,isZ80 ? "HLT" : "JAM",DBG_HIGHLIGHT,DBG_BACKGROUND);
    _Text(33,11,"BP",DBG_ADDRESS,DBG_BACKGROUND);
    if (dbg.breakpoint >= 0) _Hex(36,11,dbg.breakpoint,4,DBG_DATA,DBG_BACKGROUND);
    else _Text(36,11,"----",DBG_DATA,DBG_BACKGROUND);

    if (dbgInfo != NULL) {                                                          // The machine's own lines
        for (int i = 0;i < 7;i++) {
            buffer[0] = '\0';
            dbgInfo(i,buffer);
            buffer[(i >= 1 && i <= 3) ? 9 : 17] = '\0';                             // (Not over the breakpoint)
            _Text(23,8 + i,buffer,DBG_DATA,DBG_BACKGROUND);
        }
    }
    _Text(23,15,"CY",DBG_ADDRESS,DBG_BACKGROUND);
    _Hex(27,15,(uint32_t)(isZ80 ? z80.totalCycles : cpu8502.totalCycles),8,DBG_DATA,DBG_BACKGROUND);

    if (dbg.page >= 0) {                                                            // Which page the memory is
        if (dbg.page < 4) snprintf(buffer,sizeof(buffer),"RAM bank %d",dbg.page);
        else snprintf(buffer,sizeof(buffer),"The 8568's RAM");
        _Text(0,CODE_LINES,buffer,DBG_HIGHLIGHT,DBG_BACKGROUND);
    }
    a = dbg.dataAddress;                                                            // Memory, centred.
    for (int row = CODE_LINES+1;row < CODE_LINES+1+MEMORY_LINES;row++) {
        workShift[row] = (GRID_WIDTH - 2 * LEFT_MARGIN - MEMORY_WIDTH) * CELL_WIDTH / 2;
        _Hex(0,row,a,4,DBG_ADDRESS,DBG_BACKGROUND);
        for (int col = 0;col < 8;col++) {
            uint8_t c = DBGReadData(a);
            _Hex(5+col*3,row,c,2,DBG_DATA,DBG_BACKGROUND);
            char ch[2] = { (char)((c >= 0x20 && c < 0x7F) ? c : '.'),'\0' };
            _Text(30+col,row,ch,DBG_DATA,DBG_BACKGROUND);
            a++;
        }
    }

    for (int row = 0;row < GRID_HEIGHT;row++) {                                     // Copy the changes to the screen.
        dbgRowShift[row] = workShift[row];
        for (int col = 0;col < GRID_WIDTH;col++) {
            if (work[row][col].character != dbgGrid[row][col].character ||
                        work[row][col].colours != dbgGrid[row][col].colours) dbgGrid[row][col] = work[row][col];
        }
    }
}
