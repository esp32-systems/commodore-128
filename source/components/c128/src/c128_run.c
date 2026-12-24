// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      c128_run.c
//      Purpose :   Running the C128 in real time, or faster.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "common_module.h"
#include "sound_module.h"
#include "c128_machine.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define SEEN_US         (16000)                                                     // Faster than real : drawn this often,
#define TURBO_PERCENT   (95)                                                        // Of a frame, for turbo. The rest is USB and so on
#define LATE_US         (40000)                                                     // and when late, this often

static int speed = 1;
static bool paused = false,drawNext = false;
static uint32_t framesLeft = 0;                                                     // Paused, but run these first
static uint64_t startTime = 0,framesSince = 0;                                      // The next is due at the start + these
static C128STATISTICS statistics;

static void _StartAgain(void) { startTime = COMClockMicroseconds();framesSince = 0; }

void C128SetSpeed(int times) {
    speed = (times < 0) ? 0 : (times > C128_MAX_SPEED) ? C128_MAX_SPEED : times;
    _StartAgain();
}
int C128GetSpeed(void) { return speed; }

void C128Pause(bool on) { paused = on;framesLeft = 0;_StartAgain(); }
bool C128IsPaused(void) { return paused; }
void C128RunFrames(uint32_t frames) { C128Pause(true);framesLeft = frames; }
uint32_t C128FramesLeft(void) { return framesLeft; }
void C128DrawNextFrame(void) { drawNext = true;VIDRedraw(); }
C128STATISTICS *KEEPINRAM(C128GetStatistics)(void) { return &statistics; }

/**
 * @brief      Run a frame if it is time for one. Call it all the time.
 */
bool C128Update(void) {
    static uint64_t lastDrawn = 0;
    if (paused && framesLeft == 0) return false;
    const uint64_t now = COMClockMicroseconds();
    bool draw = true;
    if (speed != 0) {
        const uint64_t frameTime = C128_FRAME * 1000000ULL / C128_CLOCK;
        uint64_t due = startTime + framesSince * C128_FRAME * 1000000ULL / C128_CLOCK / speed;
        if (now < due) return false;
        if (now - due > frameTime * 10) { _StartAgain();due = now; }                // Far too late : start again from here.
        draw = now - due < frameTime || now - lastDrawn >= LATE_US;
    }
    if (speed != 1) draw = now - lastDrawn >= SEEN_US;
    if (VIDShowing() == SHOW_VIC && !VIDReady()) draw = false;                      // The machine never waits for the picture.
    if (drawNext) { drawNext = false;draw = true; }
    #ifdef CPU_DEBUGGER
    static bool wasShowing = false;                                                 // Don't draw over its screen.
    const bool isShowing = DBGIsShowing();
    if (isShowing) draw = false; else if (wasShowing) VIDRedraw();
    wasShowing = isShowing;
    #endif
    if (draw) { lastDrawn = now;statistics.drawn++; }
    C128RunFrame(draw);
    framesSince++;statistics.frames++;
    const int taken = COMClockMicroseconds() - now;
    statistics.busy += taken;
    if (speed != 0) C128AdjustTurbo(taken,C128_FRAME * 1000000ULL / C128_CLOCK / speed * TURBO_PERCENT / 100);
    if (framesLeft != 0) framesLeft--;
    return true;
}
