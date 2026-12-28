// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The Commodore 128.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      In the runtime, these options can be given (help.txt has them too) :
//
//          -c128 -c64 -z80     Start in this mode (otherwise the menu's, or CP/M if its disk is in drive 8)
//          -z80 <file>         Or a program for the Z80 (from the PC, not the storage), without CP/M
//          -pal -ntsc          50Hz, or 60Hz
//          -128k -256k         How much RAM. 256K is usual
//          -cart <path>        A cartridge
//          -40 -80             The 40/80 key : which screen BASIC starts on
//          -turbo              The 8502 as fast as it will go
//          -z80speed <n>       0 as a real C128's, 1 all of 4MHz, 2 turbo
//          -fastdrive          C64 mode's drive 8 isn't a 1541, so is faster
//          -realdrive          C128 mode's drive 8 is a 1541, for programs with their own loader
//          -8580               The newer SID
//          -vic -vdc           Which picture to show
//          -8 -9 -10 -11 <what>  What is in that drive : a D64, D71 or D81, or a directory, on the storage
//          -speed <n>          Run at n times the speed, 1-16 ; 0 is flat out
//          -frames <n>         Run for n frames, then close
//          -screenshot <file>  Save the display (a PPM file on the PC) when it closes
//          -dump <file>        Save all the RAM, then the 8568's, when it closes
//          -debug              Start stopped, in the debugger (Scroll Lock)
//          -load <file>        A program (from the PC, not the storage) : loaded and run
//          -type <text>        Type this once BASIC is ready. \n is RETURN
//

#include "c128.h"
#include "c128_machine.h"
#include "vdc_module.h"
#include "vic_module.h"
#include "control_module.h"
#include "drives_module.h"
#include "input.h"
#include "sid_module.h"
#include "menu.h"
#include <string.h>
#include <stdlib.h>
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define FLAT_OUT_US     (14000)
#define READY_FRAMES    (180)                                                       // BASIC is, by then

static ROMFILE roms[C128_ROMS + 1] = {                                              // In C128ROM's order
    { "basiclo-318018-04.bin",0x4000 },{ "basichi-318019-04.bin",0x4000 },{ "kernal-318020-05.bin",0x4000 },
    { "chargen-390059-01.bin",0x2000 },{ "basic64-901226-01.bin",0x2000 },{ "kernal64-901227-03.bin",0x2000 },
    { "dos1541-325302-01+901229-05.bin",0x4000 },{ NULL }
};

static int speed = -1,show = -1;
static const char *disks[DRV_UNITS];
static uint32_t framesWanted = 0;
static const char *pictureFile = NULL,*dumpFile = NULL,*typeText = NULL,*loadFile = NULL;
static bool isZ80File = false;
static const char *cartridge = NULL;

static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        const char *option = COMArgument(i),*value = COMArgument(i + 1);
        if (strcmp(option,"-c128") == 0) SETSetStart(START_C128);
        if (strcmp(option,"-c64") == 0) SETSetStart(START_C64);
        if (strcmp(option,"-z80") == 0) SETSetStart(START_Z80);
        if (strcmp(option,"-pal") == 0) C128SetHertz(50);
        if (strcmp(option,"-ntsc") == 0) C128SetHertz(60);
        if (strcmp(option,"-128k") == 0) MEMSetSize(128);
        if (strcmp(option,"-256k") == 0) MEMSetSize(256);
        #ifdef CPU_DEBUGGER
        if (strcmp(option,"-debug") == 0) DBGStartStopped();
        #endif
        if (strcmp(option,"-slowdrive") == 0) C128Set1541Loading(C128_LOAD_REAL);
        if (strcmp(option,"-fastdrive") == 0) C128SetReal1541(true,false);
        if (strcmp(option,"-realdrive") == 0) C128SetReal1541(false,true);
        if (strcmp(option,"-8580") == 0) SETSet8580(1);
        if (strcmp(option,"-turbo") == 0) C128SetTurbo(true);
        if (strcmp(option,"-40") == 0) c128Memory.key4080 = false;
        if (strcmp(option,"-80") == 0) { c128Memory.key4080 = true;show = SHOW_VDC; }
        if (strcmp(option,"-vic") == 0) show = SHOW_VIC;
        if (strcmp(option,"-vdc") == 0) show = SHOW_VDC;
        if (value == NULL) continue;
        if (option[0] == '-' && atoi(option + 1) >= 8 && atoi(option + 1) < 8 + DRV_UNITS) disks[atoi(option + 1) - 8] = value;
        if (strcmp(option,"-cart") == 0) cartridge = value;
        if (strcmp(option,"-z80speed") == 0) C128SetZ80Speed(atoi(value));
        if (strcmp(option,"-speed") == 0) speed = atoi(value);
        if (strcmp(option,"-frames") == 0) framesWanted = atoi(value);
        if (strcmp(option,"-screenshot") == 0) pictureFile = value;
        if (strcmp(option,"-dump") == 0) dumpFile = value;
        if (strcmp(option,"-type") == 0) typeText = value;
        if (strcmp(option,"-load") == 0) { loadFile = value;if (SETGetStart() == START_AUTO) SETSetStart(START_C128); } // (It is for BASIC.)
        if (strcmp(option,"-z80") == 0 && value[0] != '-') {                        // A program : it starts as a C128.
            loadFile = value;isZ80File = true;SETSetStart(START_C128);
        }
    }
}

static bool _SavePicture(void) {
    FILE *f = fopen(pictureFile,"wb");
    if (f == NULL) { LOG("Can't write %s",pictureFile);return false; }
    VIDRedraw();C128RunFrame(true);
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

static bool _SaveMemory(void) {
    FILE *f = fopen(dumpFile,"wb");
    if (f == NULL) { LOG("Can't write %s",dumpFile);return false; }
    for (int b = 0;b < C128_BANKS;b++) fwrite(c128Memory.ram[b],1,0x10000,f);
    fwrite(vdc.ram,1,VDC_RAM_SIZE,f);
    return fclose(f) == 0;
}

#ifdef CPU_DEBUGGER
static uint8_t _ReadPage(int page,uint16_t a) { return (page < C128_BANKS) ? c128Memory.ram[page][a] : vdc.ram[a]; }

/**
 * @brief      The machine's own part of the debugger's screen. Cycles are 1MHz ones, since the frame began.
 */
static void _Information(int item,const char **name,char *value) {
    static const char *names[] = { "CPU","LIN","CYC","D11","D16","RCR","MHZ","P0","P1" };
    *name = names[item];
    switch (item) {
        case 0:     strcpy(value,c128Memory.isZ80 ? "Z80" : c128Memory.is64 ? "C64" : "8502");break;
        case 1:     sprintf(value,"%d",vic.raster);break;
        case 2:     sprintf(value,"%d",C128FrameCycle());break;
        case 3:     sprintf(value,"%02X",vic.reg[0x11]);break;
        case 4:     sprintf(value,"%02X",vic.reg[0x16]);break;
        case 5:     sprintf(value,"%02X",c128Memory.mmu[6]);break;
        case 6:     sprintf(value,"%d",(vic.reg[0x30] & 1) ? 2 : 1);break;
        case 7:     sprintf(value,"%d:%02X",c128Memory.mmu[8] & 3,c128Memory.mmu[7]);break;
        case 8:     sprintf(value,"%d:%02X",c128Memory.mmu[10] & 3,c128Memory.mmu[9]);break;
    }
}
static void _DebuggerReset(void) { INPStart(SETGetStart()); }
#endif

static void _Type(void) {
    char *text = strdup(typeText),*to = text;
    for (const char *p = typeText;*p != '\0';p++) if (p[0] == '\\' && p[1] == 'n') { *to++ = '\n';p++; } else *to++ = *p;
    *to = '\0';
    KEYType(text);
    free(text);typeText = NULL;
}

/**
 * @brief      Load a program where it says, in bank 0, and run it if it is a BASIC one.
 */
static void _Load(void) {
    FILE *f = fopen(loadFile,"rb");
    static uint8_t data[0x10002];
    const int size = (f == NULL) ? 0 : (int)fread(data,1,sizeof(data),f);
    if (f != NULL) fclose(f);
    loadFile = NULL;
    if (size < 3) { LOG("It can't be loaded");return; }
    if (isZ80File) { C128StartZ80(data,size);return; }
    const int address = data[0] | (data[1] << 8),end = address + size - 2;
    for (int i = 0;i < size - 2;i++) c128Memory.ram[0][(address + i) & 0xFFFF] = data[i + 2];
    const int pointer = c128Memory.is64 ? 0x2D : 0x1210;                            // Where the program ends
    c128Memory.ram[0][pointer] = end;c128Memory.ram[0][pointer + 1] = end >> 8;
    if (address == (c128Memory.is64 ? 0x0801 : 0x1C01)) KEYType("run\n");
}

int MAINPROGRAM(void) {
    STGInitialise();SETReadDisplay();                                               // (It says what the display is.)
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    NETInitialise();
    if (!C128Initialise()) { LOG("Not enough memory");return 1; }
    CTLSetWaiting(true);
    if (!ROMLoad("commodore-128",roms,CTLUpdate)) return 1;
    C128SetROMs(roms);
    for (int i = 0;i < C128_ROMS;i++) if (i != ROM_1541) ROMFree(&roms[i]);
    CTLSetWaiting(false);
    if (SIDInitialise(SNDGetSampleFrequency())) SNDSetSource(SIDFill);
    INPInitialise();
    DRVReset();
    SETSetVolume(SETGetVolume());
    SETLoad();
    #ifdef CPU_DEBUGGER
    DBGSetMachine(MEMPeek,_Information,_DebuggerReset);
    DBGSetPages(_ReadPage,C128_BANKS + 1,0);
    DBGSetIdle(CTLUpdate);                                                          // Commands work in it too.
    #endif
    _Options();
    if (cartridge != NULL && !CARInsert(cartridge)) LOG("%s can't be used as a cartridge",cartridge);
    for (int i = 0;i < DRV_UNITS;i++) if (disks[i] != NULL) DRVInsert(i,disks[i]);
    INPStart(SETGetStart());
    if (show >= 0) VIDShow(show);
    if (speed >= 0) C128SetSpeed(speed);
    #ifndef RUNTIME
    LOG("Internal memory : %d free, %d of it for DMA",(int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
        (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA));
    #endif
    LOG("Commodore 128 started");
    C128STATISTICS *s = C128GetStatistics(),last = *s;
    while (COMAppRunning()) {
        const uint64_t from = COMClockMicroseconds();
        bool enough = false;
        CTLUpdate();
        if (MENUpdate()) { COMUpdate();continue; }
        INPUpdate();
        while (C128Update()) {
            enough = framesWanted != 0 && s->frames >= framesWanted;
            if (loadFile != NULL && s->frames >= READY_FRAMES) _Load();
            if (typeText != NULL && s->frames >= READY_FRAMES) _Type();
            if (s->frames % 500 == 0 && framesWanted == 0) {
                LOG("%d%% busy, %d of 500 drawn, %dus out of step",(int)((s->busy - last.busy) / (500 * 200)),(int)(s->drawn - last.drawn),s->outOfStep);
                last = *s;
            }
            if (enough || C128GetSpeed() != 0 || COMClockMicroseconds() - from >= FLAT_OUT_US) break;
        }
        if (enough) break;
        COMUpdate();
    }
    if (pictureFile != NULL && !_SavePicture()) return 1;
    if (dumpFile != NULL && !_SaveMemory()) return 1;
    return 0;
}
