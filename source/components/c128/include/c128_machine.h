// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      c128_machine.h
//      Purpose :   The C128 : its chips, its clock, and running it.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "c128_memory.h"
#include "roms_module.h"

typedef struct {
    int clock,line,lines;                                                           // Cycles a second, and in a line. Lines
    int sprites;                                                                    // How much later sprites are fetched
} C128TIMING;
extern C128TIMING c128Timing;                                                       // PAL's (50Hz), or NTSC's (60Hz)

#define C128_CLOCK      (c128Timing.clock)
#define C128_LINE       (c128Timing.line)
#define C128_LINES      (c128Timing.lines)
#define C128_FRAME      (C128_LINE * C128_LINES)

#define C128_MAX_SPEED  (16)
#define TURBO_REGISTER  (0xD7F0)                                                    // "TU", then bit 0 is turbo, on or off
//      The ROMs, in the order that C128SetROMs() has them
typedef enum { ROM_BASICLOW,ROM_BASICHIGH,ROM_KERNAL,ROM_CHARACTERS,ROM_BASIC64,ROM_KERNAL64,ROM_1541,C128_ROMS } C128ROM;

typedef enum { START_C128,START_C64,START_Z80 } C128START;

typedef struct {
    uint64_t cycles,busy;                                                           // CPU cycles, and microseconds
    uint32_t frames,drawn;
    int outOfStep;                                                                  // With the display, microseconds. -1 : not kept
} C128STATISTICS;

//      c128_machine.c
void C128SetReal1541(bool is64,bool on);                                            // Have one, in C64 mode or C128 mode, for a disk image
bool C128GetReal1541(bool is64);
enum { C128_LOAD_REAL,C128_LOAD_QUICK,C128_LOAD_FLAT_OUT };                            // Its speed : a real one's, or LOAD is quick, or
void C128Set1541Loading(int how);                                                    // also everything is flat out while it is used
int C128Get1541Loading(void);
void C128DiskChanged(void);                                                         // What is in drive 8 is something else
bool C128Initialise(void);                                                          // Early, for its memory. false if there isn't enough
void C128SetROMs(const ROMFILE *roms);                                              // Then these, in C128ROM's order, before C128Reset()
void C128Reset(C128START start);
void C128SetHertz(int hertz);                                                       // 50 or 60, from the next reset
int C128GetHertz(void);
void C128RunFrame(bool draw);
int64_t C128Clock(void);                                                            // Cycles of the 1MHz clock, since the start
void C128PressNMI(void);
void C128StartZ80(const uint8_t *data,int size);                                    // Run a program at $0100, with a console
extern const uint8_t z80Console[];
extern const int z80ConsoleSize;
void C128SetTurbo(bool on);                                                         // The 8502's
bool C128GetTurbo(void);
enum { Z80_REAL,Z80_4MHZ,Z80_TURBO };                                               // It has half a real C128's time
void C128SetZ80Speed(int n);
int C128GetZ80Speed(void);
bool C128IsTurbo(void);                                                             // The CPU that is running is in turbo
void C128AdjustTurbo(int taken,int most);
uint8_t C128ReadIO(uint16_t a);                                                     // For the debugger and control.py
void C128WriteIO(uint16_t a,uint8_t d);

//      c128_run.c
bool C128Update(void);                                                              // Run a frame, if it is time. true if it did
void C128SetSpeed(int times);                                                       // Times real speed, 0 for flat out
int C128GetSpeed(void);
void C128Pause(bool on);
bool C128IsPaused(void);
void C128RunFrames(uint32_t frames);                                                // Run some, then pause
uint32_t C128FramesLeft(void);
void C128DrawNextFrame(void);
C128STATISTICS *C128GetStatistics(void);
int C128FrameCycle(void);                                                           // Cycles since the frame began

//      c128_cartridge.c
bool CARInsert(const char *path);                                                   // "" for none. Then restart the machine
void CARRemove(void);
const char *CARWhere(void);                                                         // "" if there is none
void CARReset(void);
int CARRead(uint16_t a);                                                            // $DE00-$DFFF, -1 for nothing
bool CARWrite(uint16_t a,uint8_t d);

//      c128_keyboard.c
void KEYUpdate(void);                                                               // Once a frame
uint8_t KEYReadA(uint8_t a,uint8_t b);                                              // CIA 1's ports, from what they put out
uint8_t KEYReadB(uint8_t a,uint8_t b,uint8_t extra);
bool KEYRestore(void);
void KEYType(const char *text);
bool KEYIsTyping(void);
void KEYSetJoystick(int port,uint8_t bits);                                         // 0 port 1, 1 port 2. Clear is pressed
void KEYHoldJoystick(int port,uint8_t bits);                                        // As well as those. Set is pressed
void KEYSetMouse(int port,int x,int y,bool left,bool right);                        // After those. -1 for none
uint8_t KEYReadPaddle(int axis,int select);

//      c128_video.c
typedef enum { SHOW_VIC,SHOW_VDC } C128SHOW;
bool VIDInitialise(void);
void VIDShow(C128SHOW which);
C128SHOW VIDShowing(void);
bool VIDReady(void);                                                                // All that was queued is drawn
void VIDFlush(void);                                                                // Wait for that
void VIDRedraw(void);                                                               // Draw lines that haven't changed too
void VIDStartFrame(bool draw);
void VIDEndLine(int line);
void VIDEndFrame(void);
