// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      settings.c
//      Purpose :   The settings, and keeping them in a file on the storage.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The file is c128.cfg : a line for each, its name and value. A line that isn't known, or a value that
//      can't be, is ignored. It is written when the menu closes, if something was changed. The command
//      line's options are used after it is read. (From the Spectrum Next emulator's next_settings.c.)
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu.h"
#include "input.h"
#include "c128_machine.h"
#include "drives_module.h"
#include "sound_module.h"
#include "display_module.h"
#include "sid_module.h"
#include "storage_module.h"

#ifdef RUNTIME
#define FILE_NAME       "/c128.cfg"
#else
#define FILE_NAME       "/commodore-128/c128.cfg"                                            // The rest of the card is for other things.
#endif
#define FILE_SIZE       (1024)                                                      // The most that is read
#define USUAL_VOLUME    (70)

static int volume = USUAL_VOLUME;

int SETGetVolume(void) { return volume; }
void SETSetVolume(int percent) { volume = percent;SNDSetVolume(percent); }

int SETGet8580(void) { SIDCHIP chip;SIDGetChip(0,&chip);return chip.is8580; }
void SETSet8580(int n) { SIDCHIP chip;SIDGetChip(0,&chip);chip.is8580 = n != 0;SIDSetChip(0,&chip); }

static int start = START_AUTO;
int SETGetStart(void) { return start; }
void SETSetStart(int n) { start = n; }

static int _GetTurbo(void) { return C128GetTurbo(); }
static void _SetTurbo(int n) { C128SetTurbo(n != 0); }
static int _GetReal(void) { return C128GetReal1541(true); }
static void _SetReal(int n) { C128SetReal1541(true,n != 0); }
static int _GetReal128(void) { return C128GetReal1541(false); }
static void _SetReal128(int n) { C128SetReal1541(false,n != 0); }
static int _GetColumns(void) { return c128Memory.key4080 ? 80 : 40; }
static void _SetColumns(int n) { c128Memory.key4080 = n == 80; }

//
//      The board's display, 50Hz or 60Hz. It is needed before the rest, and a monitor may not show 50Hz. So that is
//      tried : the file says 60 again as soon as it has started, until someone who can see it says to keep it.
//
static int display = 60;
static bool trying = false,tryNext = false;

int SETGetDisplay(void) { return display; }
void SETSetDisplay(int hertz) { display = hertz; }
bool SETIsTrying(void) { return trying; }
void SETKeepDisplay(void) { trying = false;display = DSPGetRefresh(); }
bool SETTryDisplay(void) {                                                          // From the next start
    display = 110 - DSPGetRefresh();tryNext = display == 50;
    const bool ok = SETSave();
    tryNext = false;
    return ok;
}

static const struct {
    const char *name;
    int low,high;                                                                   // What it can be
    int (*get)(void);
    void (*set)(int value);
} settings[] = {
    { "startin",0,3,SETGetStart,SETSetStart },                                      // C128, C64, Z80, or by itself
    { "hertz",50,60,C128GetHertz,C128SetHertz },
    { "memory",128,256,MEMGetSize,MEMSetSize },
    { "display",50,60,SETGetDisplay,SETSetDisplay },
    { "columns",40,80,_GetColumns,_SetColumns },                                    // The 40/80 key
    { "turbo",0,1,_GetTurbo,_SetTurbo },
    { "z80speed",0,2,C128GetZ80Speed,C128SetZ80Speed },
    { "loading1541",0,2,C128Get1541Loading,C128Set1541Loading },                    // As a real one, quick LOAD, and flat out too
    { "real1541",0,1,_GetReal,_SetReal },                                           // In C64 mode
    { "real1541c128",0,1,_GetReal128,_SetReal128 },                                 // In C128 mode
    { "sid8580",0,1,SETGet8580,SETSet8580 },
    { "volume",0,100,SETGetVolume,SETSetVolume },
    { "firstport",0,2,INPGetFirstPort,INPSetFirstPort },                            // The first joystick's port, less 1, or 2 for both
    { "mouseport",0,2,INPGetMousePort,INPSetMousePort }
};

#define SETTINGS        ((int)(sizeof(settings) / sizeof(settings[0])))

/**
 * @brief      Read only what the display is to be, before it is started.
 */
void SETReadDisplay(void) {
    char data[FILE_SIZE+1];
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_READ) : -1;
    if (h < 0) return;
    const int32_t size = FSRead(h,data,FILE_SIZE);
    FSClose(h);
    data[size < 0 ? 0 : size] = '\0';
    DSPSetRefresh((strstr(data,"display 50") != NULL) ? 50 : 60);
    trying = strstr(data,"trydisplay 1") != NULL && DSPGetRefresh() == 50;
}

/**
 * @brief      Read the settings, if there are any. The storage must have been started.
 */
void SETLoad(void) {
    char data[FILE_SIZE+1];
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_READ) : -1;
    if (h < 0) return;
    int32_t size = FSRead(h,data,FILE_SIZE);
    FSClose(h);
    data[size < 0 ? 0 : size] = '\0';
    for (char *line = strtok(data,"\r\n");line != NULL;line = strtok(NULL,"\r\n")) {
        char *value = strchr(line,' ');
        if (value == NULL) continue;
        *value++ = '\0';
        const int number = atoi(value);
        if (strncmp(line,"drive",5) == 0 && atoi(line + 5) >= 8 && !DRVInsert(atoi(line + 5) - 8,value)) LOG("There is no %s",value);
        if (strcmp(line,"cartridge") == 0 && !CARInsert(value)) LOG("There is no %s",value);
        for (int i = 0;i < SETTINGS;i++)
            if (strcmp(line,settings[i].name) == 0 && number >= settings[i].low && number <= settings[i].high) settings[i].set(number);
    }
    if (trying) { display = 60;SETSave(); }
}

/**
 * @brief      Write the settings.
 *
 * @return     false if they can't be.
 */
bool SETSave(void) {
    char data[FILE_SIZE];
    int size = 0;
    for (int i = 0;i < SETTINGS;i++) size += snprintf(data + size,sizeof(data) - size,"%s %d\n",settings[i].name,settings[i].get());
    for (int i = 0;i < DRV_UNITS;i++) size += snprintf(data + size,sizeof(data) - size,"drive%d %s\n",i + 8,DRVWhere(i));
    if (CARWhere()[0] != '\0') size += snprintf(data + size,sizeof(data) - size,"cartridge %s\n",CARWhere());
    if (tryNext) size += snprintf(data + size,sizeof(data) - size,"trydisplay 1\n");
    if (size >= (int)sizeof(data)) return false;
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_WRITE | FSMODE_CREATE) : -1;
    if (h < 0) return false;
    bool ok = FSWrite(h,data,size) == size;
    return FSClose(h) >= 0 && ok;
}
