// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      c128_video.c
//      Purpose :   Showing the VIC's picture or the 8568's, on core 1.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Core 0 queues a copy of each line's VICLINE as it ends, and core 1 draws it. The PC draws it at once.
//      A line the same as it was in the last frame isn't drawn.
//
//      The VIC's 384 x 240 is shown 3 x 3, so 1152 x 720 in the middle of 1280 x 720. The 8568's 640 x 200
//      is 2 x 3, so 1280 x 600. It is drawn from its RAM once the frame is over : only its registers are
//      copied. More lines than 240 are shown 2 high, or 1.
//

#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include "common_module.h"
#include "display_module.h"
#include "c128_machine.h"
#include "vic_module.h"
#include "vdc_module.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#endif

#define SEEN_VDC        (320)
#define LEFT            ((DSP_WIDTH - VIC_WIDTH * 3) / 2 * DSP_BYTES_PER_PIXEL)

static C128SHOW showing = SHOW_VIC;
static bool drawing = false;
static volatile bool redraw = true;                                                 // The next frame, all of it
static VICLINE *seen;                                                               // The last frame's
static uint8_t *seenVDC;                                                            // and the 8568's : up to SEEN_VDC bytes a line
static bool *sideOpen;                                                              // The side border is off after a line

static void *_Allocate(int size,bool internal) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | (internal ? MALLOC_CAP_INTERNAL : MALLOC_CAP_SPIRAM));
    #endif
}

static inline int _Size(const VICLINE *l) { return offsetof(VICLINE,change) + l->changes * sizeof(l->change[0]); }

/**
 * @brief      Draw a line, if it isn't what is there already.
 */
static void KEEPINRAM(_Do)(const VICLINE *l) {
    static bool all = false,sideChanged = false;
    static uint32_t pixels[VIC_WIDTH];
    const int y = l->line - VIC_TOP;
    if (y == 0) { all = redraw;redraw = false;sideChanged = false; }
    const int size = _Size(l);
    if (!all && !sideChanged && memcmp(&seen[y],l,size) == 0) return;
    memcpy(&seen[y],l,size);
    bool open = (y > 0) ? sideOpen[y - 1] : false;
    VICDraw(l,pixels,&open);
    sideChanged = open != sideOpen[y];sideOpen[y] = open;
    uint8_t *buffer = DSPRowBuffer();
    uint32_t *to = (uint32_t *)(buffer + LEFT);
    const uint32_t *from = pixels;
    for (int i = 0;i < VIC_WIDTH / 4;i++,from += 4,to += 9) {                       // 4 pixels are 9 words.
        const uint32_t a = from[0],b = from[1],c = from[2],d = from[3];
        to[0] = a | (a << 24);to[1] = (a >> 8) | (a << 16);to[2] = (a >> 16) | (b << 8);
        to[3] = b | (b << 24);to[4] = (b >> 8) | (c << 16);to[5] = (c >> 16) | (c << 8);
        to[6] = c | (d << 24);to[7] = (d >> 8) | (d << 16);to[8] = (d >> 16) | (d << 8);
    }
    DSPRowOutput(buffer,LEFT,VIC_WIDTH * 3 * DSP_BYTES_PER_PIXEL,y * 3,3);
}

#define VDC_JOB         (-1)                                                        // The line, for the 8568's picture

/**
 * @brief      Draw the 8568's picture, but not the lines that are there already.
 */
static void KEEPINRAM(_DoVDC)(const VDCVIEW *v) {
    static int lastLines = 0,lastBorder = -1;
    static uint8_t line[SEEN_VDC];
    static bool wasPlain = true;
    int lines = VDCLines(v);
    if (lines > DSP_HEIGHT) lines = DSP_HEIGHT;
    const int high = (lines <= DSP_HEIGHT / 3) ? 3 : (lines <= DSP_HEIGHT / 2) ? 2 : 1;
    const int top = (DSP_HEIGHT - lines * high) / 2,border = v->reg[26] & 15;
    const bool plain = VDCIsPlain(v),all = redraw || lines != lastLines || plain != wasPlain;
    const int size = plain ? 160 : 320;
    if (all || border != lastBorder) {
        for (int y = 0;y < DSP_HEIGHT;y++) {
            if (y == top) y += lines * high;
            if (y >= DSP_HEIGHT) break;
            uint32_t *to = (uint32_t *)DSPRowBuffer();
            const uint32_t c = vdcColours[border];
            for (int i = 0;i < DSP_WIDTH / 4;i++) { to[i * 3] = c | (c << 24);to[i * 3 + 1] = (c >> 8) | (c << 16);to[i * 3 + 2] = (c >> 16) | (c << 8); }
            DSPRowOutput((uint8_t *)to,0,DSP_STRIDE,y,1);
        }
    }
    wasPlain = plain;redraw = false;lastLines = lines;lastBorder = border;
    for (int y = 0;y < lines;y++) {
        if (plain) VDCDrawLine(v,y,line,line + 80); else VDCDrawPixels(v,y,line);
        if (!all && memcmp(seenVDC + y * SEEN_VDC,line,size) == 0) continue;
        memcpy(seenVDC + y * SEEN_VDC,line,size);
        uint8_t *buffer = DSPRowBuffer();
        uint32_t *to = (uint32_t *)buffer,pairs[4][3];
        int made = -1;
        if (!plain) for (int i = 0;i < 320;i++,to += 3) {
            const uint32_t a = vdcColours[line[i] >> 4],b = vdcColours[line[i] & 15];
            to[0] = a | (a << 24);to[1] = (a >> 8) | (b << 16);to[2] = (b >> 16) | (b << 8);
        }
        else for (int i = 0;i < 80;i++) {
            const int c = line[80 + i];
            if (c != made) {                                                        // Two pixels, as 4 : 3 words
                made = c;
                for (int n = 0;n < 4;n++) {
                    const uint32_t a = vdcColours[(n & 2) ? c & 15 : c >> 4],b = vdcColours[(n & 1) ? c & 15 : c >> 4];
                    pairs[n][0] = a | (a << 24);pairs[n][1] = (a >> 8) | (b << 16);pairs[n][2] = (b >> 16) | (b << 8);
                }
            }
            for (int s = 6;s >= 0;s -= 2,to += 3) {
                const uint32_t *p = pairs[(line[i] >> s) & 3];
                to[0] = p[0];to[1] = p[1];to[2] = p[2];
            }
        }
        DSPRowOutput(buffer,0,DSP_STRIDE,top + y * high,high);
    }
}

static void KEEPINRAM(_DoJob)(const VICLINE *l) {
    if (l->line != VDC_JOB) { _Do(l);return; }
    VDCVIEW v;
    memcpy(v.reg,l->reg,sizeof(v.reg));memcpy(&v.frames,l->matrix,4);
    _DoVDC(&v);
}

// *******************************************************************************************
//
//                                          The queue
//
// *******************************************************************************************

#ifdef RUNTIME

static bool _QueueInitialise(void) { return true; }
static void _Queue(const VICLINE *l) { _DoJob(l); }
bool VIDReady(void) { return true; }
void VIDFlush(void) { }

#else

#define JOBS_MOST       (128)                                                       // Powers of 2
#define JOBS_LEAST      (32)
#define LEAVE_FREE      (24 * 1024)                                                 // Of what DMA can use, for the SD card, the 1541 and so on
#define WAKE_AT         (8)                                                         // Waking the task costs more than queueing.
#define VIDEO_CORE      (1)
#define VIDEO_PRIORITY  (3)                                                         // Below the sound's and USB's

static VICLINE *jobs;
static int jobCount = JOBS_MOST;
static uint32_t added = 0,taken = 0;                                                // Ever
static bool sleeping = false;
static TaskHandle_t task = NULL;

#define GET(v)      __atomic_load_n(&(v),__ATOMIC_SEQ_CST)
#define SET(v,n)    __atomic_store_n(&(v),n,__ATOMIC_SEQ_CST)

static void KEEPINRAM(_Task)(void *arg) {
    while (true) {
        while (taken != GET(added)) { _DoJob(&jobs[taken % jobCount]);SET(taken,taken + 1); }
        SET(sleeping,true);                                                         // None : sleep, unless one came just now
        if (taken == GET(added)) ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        SET(sleeping,false);
    }
}

static void KEEPINRAM(_Wake)(void) { if (GET(sleeping)) xTaskNotifyGive(task); }

static void KEEPINRAM(_Queue)(const VICLINE *l) {
    if (added - GET(taken) >= jobCount) { _Wake();while (added - GET(taken) >= jobCount) { } }
    memcpy(&jobs[added % jobCount],l,_Size(l));
    SET(added,added + 1);
    if (l->line == VDC_JOB || l->line == VIC_TOP + VIC_HEIGHT - 1 || l->line == C128_LINES - 1 || added - GET(taken) >= WAKE_AT) _Wake();
}

bool KEEPINRAM(VIDReady)(void) { return GET(taken) == GET(added); }

/**
 * @brief      Wait until everything queued is drawn, as the frame buffer is wanted.
 */
void VIDFlush(void) {
    if (xTaskGetCurrentTaskHandle() == task) return;                                // (It is the drawing that wants it.)
    _Wake();
    while (!VIDReady()) vTaskDelay(1);
}

static bool _QueueInitialise(void) {
    const int together = heap_caps_get_largest_free_block(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    const int spare = heap_caps_get_free_size(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL) - LEAVE_FREE;
    const int space = (together < spare) ? together : spare;
    while (jobCount > JOBS_LEAST && jobCount * (int)sizeof(VICLINE) > space) jobCount /= 2;
    jobs = _Allocate(jobCount * sizeof(VICLINE),true);
    const bool internal = jobs != NULL;
    if (!internal) { jobCount = JOBS_MOST;jobs = _Allocate(jobCount * sizeof(VICLINE),false); }
    LOG("The video queue is %d lines of %d bytes, in %s memory. %d is free for DMA",jobCount,(int)sizeof(VICLINE),internal ? "internal" : "external",
        (int)heap_caps_get_free_size(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    if (jobs == NULL) return false;
    xTaskCreatePinnedToCore(_Task,"video",4096,NULL,VIDEO_PRIORITY,&task,VIDEO_CORE);
    DSPSetWait(VIDFlush);
    return true;
}

#endif

// *******************************************************************************************
//
//                                      What the machine calls
//
// *******************************************************************************************

bool VIDInitialise(void) {
    seen = _Allocate(VIC_HEIGHT * sizeof(VICLINE),false);sideOpen = _Allocate(VIC_HEIGHT * sizeof(bool),true);
    seenVDC = _Allocate(DSP_HEIGHT * SEEN_VDC,false);
    return seenVDC != NULL && seen != NULL && sideOpen != NULL && _QueueInitialise();
}

void VIDRedraw(void) { redraw = true; }

/**
 * @brief      Show the VIC's picture, or the 8568's.
 */
void VIDShow(C128SHOW which) {
    if (which == showing) return;
    VIDFlush();
    showing = which;
    if (DSPGetFrameBuffer() != NULL) { DSPFillRect(0,0,DSP_WIDTH,DSP_HEIGHT,0);DSPFlush(0,DSP_HEIGHT); }
    redraw = true;
}
C128SHOW VIDShowing(void) { return showing; }

void VIDStartFrame(bool draw) { drawing = draw; }

void KEEPINRAM(VIDEndLine)(int line) {
    if (!drawing || showing != SHOW_VIC) return;
    if (line + C128_LINES < VIC_TOP + VIC_HEIGHT) { line += C128_LINES;vic.now->line = line; }  // At 60Hz, the bottom's last lines
    if (line >= VIC_TOP && line < VIC_TOP + VIC_HEIGHT) _Queue(vic.now);            // are numbered from 0.
}

void VIDEndFrame(void) {
    if (drawing && showing == SHOW_VDC && VIDReady()) {
        static VICLINE l;
        l.line = VDC_JOB;l.changes = 0;
        memcpy(l.reg,vdc.reg,sizeof(vdc.reg));memcpy(l.matrix,&vdc.frames,4);
        _Queue(&l);
    }
    drawing = false;
}
