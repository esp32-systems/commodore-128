// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      drive1541.c
//      Purpose :   The 1541's 6502, two 6522s and mechanism, on core 1.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Time here is in the drive's cycles, of exactly 1MHz. The computer gives a time that it has got to
//      (hostTime), and the drive never runs past it : so whatever the drive looks at, the computer has
//      already done. When the computer looks at the bus, it waits until the drive is there too. What each
//      puts on the bus goes to the other with its time. So it is the same every time, on two cores or one.
//
//      The disk is a ring of bits. One passes the head every 3.25 to 4 cycles, by the density the drive has
//      chosen. 10 or more 1s are a sync, which starts the bytes afresh. A byte sets the 6502's overflow flag.
//
//      VIA 1 ($1800) is the bus. Port B : 0 data in, 1 data out, 2 clock in, 3 clock out, 4 ATN acknowledge,
//      5 and 6 which unit, 7 ATN in. ATN is CA1 too. The hardware pulls data low while ATN and its
//      acknowledge are different.
//      VIA 2 ($1C00) is the disk. Port A is the data. Port B : 0 and 1 the head's motor, 2 the disk's, 3 the
//      light, 4 is 0 if it is write protected, 5 and 6 the density, 7 is 0 in a sync. CA1 is a byte, CA2 lets
//      that set overflow, and CB2 is low to write.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "via_module.h"
#include "drive1541_module.h"
#include "disk1541.h"
#include "cpu6502.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#endif

#define EVENTS          (256)                                                       // Waiting, each way. A power of 2
#define SLEEP_AFTER     (2000000)                                                   // Cycles with nothing to do
#define CHANGE_TIME     (400000)                                                    // A disk being changed covers the light

#define DRIVE_CLOCK     (1)
#define DRIVE_DATA      (2)
#define DRIVE_ACK       (4)

typedef struct { uint32_t time;uint8_t lines; } EVENT;
typedef struct { EVENT event[EVENTS];uint32_t in,out; } QUEUE;

#define GET(v)          __atomic_load_n(&(v),__ATOMIC_ACQUIRE)
#define SET(v,n)        __atomic_store_n(&(v),n,__ATOMIC_RELEASE)

static bool exists = false;
static uint8_t *ram,*rom;                                                           // 2K and 16K
static M65STATE cpuDrive;
static VIA via1,via2;
static uint64_t now = 0;                                                            // The drive's time
static uint32_t runEnd;                                                             // and when this run of the 6502 ends (its low half)

static uint32_t hostTime = 0,driveTime = 0;                                         // The low halves, which the other core sees
static QUEUE toDrive,toHost;
static uint8_t hostLines = 0;                                                       // The computer's, as the drive has got to
static uint8_t myLines = 0;                                                         // The drive's, now
static uint8_t seenLines = 0,sentLines = 0;                                         // The drive's as the computer has got to, and its own
static uint64_t lastUsed = 0;
static volatile bool asleep = false,busy = false;

static uint8_t *track;                                                              // The one under the head
static int trackBits,bitAt,halfTrack,stepper;
static bool trackWritten,motor,writing,sync;
static uint64_t nextBit;                                                            // In quarters of a cycle
static uint32_t shift;                                                              // The last bits
static int bitCount,cell;                                                           // Of this byte, and how long a bit is
static uint8_t writeByte;
static uint64_t changeUntil;
static volatile int wantTrack = 0;                                                  // The disk was changed : read it again

static void _Put(QUEUE *q,uint32_t time,uint8_t lines) {
    while (q->in - GET(q->out) >= EVENTS) { }
    q->event[q->in % EVENTS] = (EVENT){ time,lines };
    SET(q->in,q->in + 1);
}

// *******************************************************************************************
//
//                                          The disk
//
// *******************************************************************************************

static void _LeaveTrack(void) {
    if (trackWritten) DSKWriteTrack(halfTrack,track,trackBits / 8);
    trackWritten = false;
}

static void _FindTrack(void) {
    const int before = trackBits;
    trackBits = DSKReadTrack(halfTrack,track) * 8;
    if (trackBits == 0) { memset(track,0,64);trackBits = 64 * 8; }                  // Nothing there
    bitAt = (before > 0) ? (int)((int64_t)bitAt * trackBits / before) % trackBits : 0;
}

/**
 * @brief      Turn the disk, up to now.
 */
static void _Turn(uint64_t to) {
    if (!motor) return;
    const uint64_t end = to * 4;
    while (nextBit <= end) {
        nextBit += cell;
        uint8_t *p = &track[bitAt >> 3];
        const int bit = 7 - (bitAt & 7);
        if (++bitAt >= trackBits) bitAt = 0;
        if (writing) {
            *p = (*p & ~(1 << bit)) | (((writeByte >> 7) & 1) << bit);
            writeByte <<= 1;trackWritten = true;
            if (++bitCount < 8) continue;
            writeByte = VIAGetPortOutputs(&via2,VIA_PORT_A,to);
        } else {
            shift = (shift << 1) | ((*p >> bit) & 1);
            sync = (shift & 0x3FF) == 0x3FF;
            if (sync) { bitCount = 0;continue; }
            if (++bitCount < 8) continue;
            VIASetPortInputs(&via2,VIA_PORT_A,shift,to);
        }
        bitCount = 0;                                                               // A byte
        VIASetControlLine(&via2,VIA_CA1,false,to);VIASetControlLine(&via2,VIA_CA1,true,to);
        if (VIAGetControlLine(&via2,VIA_CA2,to)) M65SetOverflow(&cpuDrive);
    }
}

/**
 * @brief      The disk's 6522 has been written to : what its outputs do.
 */
static void _DiskOutputs(uint64_t at) {
    const uint8_t b = VIAGetPortOutputs(&via2,VIA_PORT_B,at);
    const bool wasOn = motor;
    motor = (b & 4) != 0;
    cell = 16 - ((b >> 5) & 3);
    if (motor && !wasOn) nextBit = at * 4 + cell;
    if (!motor && wasOn) _LeaveTrack();
    const bool wasWriting = writing;
    writing = !VIAGetControlLine(&via2,VIA_CB2,at);
    if (writing && !wasWriting) { bitCount = 0;sync = false;writeByte = VIAGetPortOutputs(&via2,VIA_PORT_A,at); }
    const int step = ((b & 3) - stepper) & 3;
    stepper = b & 3;
    if (step == 1 || step == 3) {
        const int to = halfTrack + ((step == 1) ? 1 : -1);
        if (to >= 0 && to < DSK_HALF_TRACKS) { _LeaveTrack();halfTrack = to;_FindTrack(); }
    }
}

// *******************************************************************************************
//
//                                      The 6502's memory
//
// *******************************************************************************************

/**
 * @brief      The drive's side of the bus has changed.
 */
static void _BusOutputs(uint64_t at) {
    const uint8_t b = VIAGetPortOutputs(&via1,VIA_PORT_B,at) | ~via1.ddrB;
    const uint8_t lines = ((b & 8) ? DRIVE_CLOCK : 0) | ((b & 2) ? DRIVE_DATA : 0) | ((b & 16) ? DRIVE_ACK : 0);
    if (lines != myLines) { myLines = lines;_Put(&toHost,at,lines); }
}

/**
 * @brief      What it sees of the bus.
 */
static uint8_t _BusInputs(void) {
    const bool atn = (hostLines & D41_ATN) != 0;
    const bool data = (hostLines & D41_DATA) || (myLines & DRIVE_DATA) || atn != ((myLines & DRIVE_ACK) != 0);
    const bool clock = (hostLines & D41_CLOCK) || (myLines & DRIVE_CLOCK);
    return (data ? 1 : 0) | (clock ? 4 : 0) | (atn ? 0x80 : 0) | 0x1A;              // (Unit 8 : 5 and 6 are 0.)
}

static __attribute__((noinline)) uint8_t _ReadChip(uint16_t a,int left) {
    const uint64_t at = now + (uint32_t)(runEnd - (uint32_t)now) - left - 1;
    if ((a & 0x1C00) == 0x1800) {
        VIASetPortInputs(&via1,VIA_PORT_B,_BusInputs(),at);
        const uint8_t d = VIARead(&via1,a,at);
        M65SetIRQ(&cpuDrive,VIAInterrupt(&via1,at) || VIAInterrupt(&via2,at));
        return d;
    }
    if ((a & 0x1C00) == 0x1C00) {
        _Turn(at);
        VIASetPortInputs(&via2,VIA_PORT_B,(sync ? 0 : 0x80) | ((at < changeUntil) ? 0 : 0x10) | 0x6F,at);
        const uint8_t d = VIARead(&via2,a,at);
        M65SetIRQ(&cpuDrive,VIAInterrupt(&via1,at) || VIAInterrupt(&via2,at));
        return d;
    }
    return a >> 8;                                                                  // Nothing there
}

static __attribute__((noinline)) void _WriteChip(uint16_t a,uint8_t d,int left) {
    const uint64_t at = now + (uint32_t)(runEnd - (uint32_t)now) - left - 1;
    if ((a & 0x1C00) == 0x1800) {
        VIASetPortInputs(&via1,VIA_PORT_B,_BusInputs(),at);
        VIAWrite(&via1,a,d,at);
        _BusOutputs(at);
    } else if ((a & 0x1C00) == 0x1C00) {
        _Turn(at);
        VIAWrite(&via2,a,d,at);
        _DiskOutputs(at);
    } else return;
    M65SetIRQ(&cpuDrive,VIAInterrupt(&via1,at) || VIAInterrupt(&via2,at));
    M65Stop(&cpuDrive);                                                             // (When something next happens may have changed.)
}

static inline __attribute__((always_inline)) uint8_t _Read(uint16_t a,int left) {
    if (a >= 0x8000) return rom[a & 0x3FFF];
    return ((a & 0x1800) == 0) ? ram[a & 0x7FF] : _ReadChip(a,left);
}
static inline __attribute__((always_inline)) void _Write(uint16_t a,uint8_t d,int left) {
    if (a >= 0x8000) return;
    if ((a & 0x1800) == 0) ram[a & 0x7FF] = d; else _WriteChip(a,d,left);
}

#undef KEEPINRAM                                                                    // At 1MHz it needn't be.
#define KEEPINRAM(f)            f
#define M65_CPU                 cpuDrive
#define M65_NAME(n)             CPU##n##1541
#define M65_READ(a,left)        _Read(a,left)
#define M65_WRITE(a,d,left)     _Write(a,d,left)
#define M65_FETCH(a)            _Read(a,0)
#include "m65_execute.h"

// *******************************************************************************************
//
//                                          Running
//
// *******************************************************************************************

/**
 * @brief      Run the drive up to a time (its low half).
 */
static void _RunTo(uint32_t until) {
    while ((int32_t)(until - (uint32_t)now) > 0) {
        while (GET(toDrive.in) != toDrive.out && (int32_t)(toDrive.event[toDrive.out % EVENTS].time - (uint32_t)now) <= 0) {
            const uint8_t before = hostLines;                                       // The computer has done something.
            hostLines = toDrive.event[toDrive.out % EVENTS].lines;
            SET(toDrive.out,toDrive.out + 1);
            lastUsed = now;
            if ((before ^ hostLines) & D41_ATN) {
                VIASetControlLine(&via1,VIA_CA1,(hostLines & D41_ATN) != 0,now);
                M65SetIRQ(&cpuDrive,VIAInterrupt(&via1,now) || VIAInterrupt(&via2,now));
            }
        }
        if (wantTrack) { wantTrack = 0;trackWritten = false;changeUntil = now + CHANGE_TIME;_FindTrack();lastUsed = now; }
        if (motor) lastUsed = now;
        busy = now - lastUsed < SLEEP_AFTER / 2;
        if (now - lastUsed >= SLEEP_AFTER) {                                        // Nothing to do : miss all this out.
            uint32_t to = until;
            if (GET(toDrive.in) != toDrive.out) to = toDrive.event[toDrive.out % EVENTS].time;
            if ((int32_t)(to - until) > 0) to = until;
            now += to - (uint32_t)now;
            asleep = GET(toDrive.in) == toDrive.out;
            continue;
        }
        asleep = false;
        int count = (int32_t)(until - (uint32_t)now);
        if (GET(toDrive.in) != toDrive.out) {
            const int next = (int32_t)(toDrive.event[toDrive.out % EVENTS].time - (uint32_t)now);
            if (next < count) count = next;
        }
        const uint32_t i1 = VIACyclesToInterrupt(&via1,now),i2 = VIACyclesToInterrupt(&via2,now);
        if (i1 != 0 && i1 < (uint32_t)count) count = i1;
        if (i2 != 0 && i2 < (uint32_t)count) count = i2;
        if (motor) {
            const int byte = (int)((nextBit + (7 - bitCount) * cell + 3) / 4 - now);
            if (byte < count) count = (byte < 1) ? 1 : byte;
        }
        runEnd = (uint32_t)now + count;
        now += CPUExecute1541(count);
        _Turn(now);
        M65SetIRQ(&cpuDrive,VIAInterrupt(&via1,now) || VIAInterrupt(&via2,now));
    }
    SET(driveTime,(uint32_t)now);
}

#ifdef RUNTIME

static void _Go(void) { _RunTo(hostTime); }
static void _WaitFor(uint32_t time) { }
static bool _TaskStart(void) { return true; }
static void _TaskStop(void) { }

#else

#define DRIVE_CORE      (1)
#define DRIVE_PRIORITY  (2)                                                         // Below the picture's
#define SPIN_US         (150)                                                       // Before it sleeps : more than a line

static TaskHandle_t task = NULL;
static bool wanted = false,waiting = false,stopped = true;

static void _Task(void *arg) {
    while (true) {
        uint64_t since = COMClockMicroseconds();
        while (GET(wanted)) {
            if ((int32_t)(GET(hostTime) - (uint32_t)now) > 0) { _RunTo(GET(hostTime));since = COMClockMicroseconds(); }
            else if (asleep || COMClockMicroseconds() - since > SPIN_US) break;
        }
        if (!GET(wanted)) SET(stopped,true);
        SET(waiting,true);
        if (!GET(wanted) || (int32_t)(GET(hostTime) - (uint32_t)now) <= 0) ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        SET(waiting,false);
    }
}

static void KEEPINRAM(_Go)(void) { if (__atomic_exchange_n(&waiting,false,__ATOMIC_ACQ_REL)) xTaskNotifyGive(task); }
static void KEEPINRAM(_WaitFor)(uint32_t time) { while ((int32_t)(GET(driveTime) - time) < 0) { } }
static bool _TaskStart(void) {
    if (task == NULL) xTaskCreatePinnedToCore(_Task,"1541",4096,NULL,DRIVE_PRIORITY,&task,DRIVE_CORE);
    stopped = false;SET(wanted,true);
    return task != NULL;
}
static void _TaskStop(void) {
    SET(wanted,false);
    while (!GET(stopped)) { xTaskNotifyGive(task);vTaskDelay(1); }
}

#endif

// *******************************************************************************************
//
//                                  What the computer calls
//
// *******************************************************************************************

/**
 * @brief      The computer's time as the drive's : 985,248 of its cycles are 1,000,000.
 */
static inline __attribute__((always_inline)) uint64_t _Time(int64_t t) { return t + ((t * 62801) >> 22); }

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    #endif
}

static void _Start(int64_t time) {
    now = _Time(time);
    hostTime = driveTime = now;lastUsed = now;changeUntil = 0;
    toDrive.in = toDrive.out = toHost.in = toHost.out = 0;
    hostLines = sentLines = 0;asleep = false;busy = true;
    memset(ram,0,0x800);
    VIAReset(&via1,now);VIAReset(&via2,now);
    VIASetControlLine(&via1,VIA_CA1,false,now);
    motor = writing = sync = trackWritten = false;
    cell = 16;bitCount = 0;shift = 0;stepper = 0;
    myLines = seenLines = DRIVE_CLOCK | DRIVE_DATA | DRIVE_ACK;
    CPUReset1541();
}

void D41Reset(int64_t time) {
    if (!exists) return;
    _TaskStop();_LeaveTrack();_Start(time);_TaskStart();
}

bool D41Create(const uint8_t *romData,int64_t time) {
    if (exists) return true;
    ram = _Allocate(0x800);rom = _Allocate(D41_ROM_SIZE);track = _Allocate(DSK_TRACK_SIZE);
    if (ram == NULL || rom == NULL || track == NULL) { free(ram);free(rom);free(track);return false; }
    memcpy(rom,romData,D41_ROM_SIZE);
    halfTrack = 34;trackBits = 0;bitAt = 0;                                         // The directory's
    _FindTrack();
    _Start(time);
    exists = true;
    LOG("1541 : made");
    return _TaskStart();
}

void D41Destroy(void) {
    if (!exists) return;
    _TaskStop();
    _LeaveTrack();DSKInsert(NULL);
    exists = busy = false;
    free(ram);free(rom);free(track);
    LOG("1541 : gone");
}

bool D41Exists(void) { return exists; }
bool D41IsBusy(void) { return exists && busy; }

bool D41Insert(const char *path) {
    if (exists) { _TaskStop();_LeaveTrack(); }
    const bool ok = DSKInsert(path);
    wantTrack = 1;
    if (exists) _TaskStart();
    return ok;
}

void KEEPINRAM(D41Advance)(int64_t time) {
    if (!exists) return;
    SET(hostTime,(uint32_t)_Time(time));
    _Go();
    while (GET(toHost.in) != toHost.out && (int32_t)(toHost.event[toHost.out % EVENTS].time - hostTime) <= 0) {
        seenLines = toHost.event[toHost.out % EVENTS].lines;
        SET(toHost.out,toHost.out + 1);
    }
}

void KEEPINRAM(D41SetBus)(uint8_t lines,int64_t time) {
    if (!exists || lines == sentLines) return;
    sentLines = lines;busy = true;
    _Put(&toDrive,(uint32_t)_Time(time),lines);
}

uint8_t KEEPINRAM(D41GetBus)(int64_t time) {
    if (exists) {
        const uint32_t t = _Time(time);
        SET(hostTime,t);
        _Go();
        _WaitFor(t);
        D41Advance(time);
    }
    const bool atn = (sentLines & D41_ATN) != 0;
    const bool data = (sentLines & D41_DATA) || (seenLines & DRIVE_DATA) || atn != ((seenLines & DRIVE_ACK) != 0);
    const bool clock = (sentLines & D41_CLOCK) || (seenLines & DRIVE_CLOCK);
    return (data ? D41_DATA : 0) | (clock ? D41_CLOCK : 0) | (atn ? D41_ATN : 0);
}

/**
 * @brief      Save the disk a while after it was last written to.
 */
void D41Update(void) {
    static int quiet = 0;
    if (!exists || !DSKIsChanged() || motor) { quiet = 0;return; }
    if (++quiet == 50) DSKSave();
}

uint32_t D41Position(void) { return halfTrack | (motor ? 0x100 : 0) | (asleep ? 0x200 : 0) | (exists ? 0x400 : 0) | (cpuDrive.pc << 16); }
