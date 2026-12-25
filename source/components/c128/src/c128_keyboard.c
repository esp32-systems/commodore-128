// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      c128_keyboard.c
//      Purpose :   The keyboard and joysticks.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The keys' table is partly from xemu, by LGB (Gabor Lenart), https://github.com/lgblgblgb/xemu, GPL v2 or later.
//
//      A position is $RC : row R, column C. Rows 0 to 7 are the C64's, which CIA 1's port A selects. 8 to
//      10 are the C128's own, by $D02F. With SHIFTED, SHIFT is pressed too.
//
//      PC key          C128 key            PC key          C128 key
//      Backspace       INST/DEL            Left Alt        Commodore
//      Home            CLR/HOME            Right Alt       ALT
//      Insert          Pound               Tab, Escape     TAB, ESC
//      Delete          Up arrow            End             RUN/STOP
//      [  ]            @  *                Page Up         HELP
//      '  =            :  =                Page Down       RESTORE
//      \               +                   F9, F10         NO SCROLL, LINE FEED
//      `               Left arrow          F11, Caps Lock  40/80 and CAPS, which stay down
//
//      The numeric keypad is the C128's. In C64 mode, which has none, it is a joystick in port 2.
//

#include <string.h>
#include "common_module.h"
#include "c128_machine.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"
#include "hid_module.h"

#define SHIFTED         (8)
#define RIGHT_SHIFT     (0x64)
#define ROWS            (11)
#define NOTHING         (0xFF)

static const uint8_t keyMap[][2] = {
    { KEY_BACKSPACE,0x00 },{ KEY_ENTER,0x01 },{ KEY_RIGHT,0x02 },{ KEY_LEFT,0x02|SHIFTED },
    { KEY_F7,0x03 },{ KEY_F8,0x03|SHIFTED },{ KEY_F1,0x04 },{ KEY_F2,0x04|SHIFTED },
    { KEY_F3,0x05 },{ KEY_F4,0x05|SHIFTED },{ KEY_F5,0x06 },{ KEY_F6,0x06|SHIFTED },
    { KEY_DOWN,0x07 },{ KEY_UP,0x07|SHIFTED },
    { KEY_3,0x10 },{ KEY_W,0x11 },{ KEY_A,0x12 },{ KEY_4,0x13 },{ KEY_Z,0x14 },{ KEY_S,0x15 },{ KEY_E,0x16 },{ KEY_LEFTSHIFT,0x17 },
    { KEY_5,0x20 },{ KEY_R,0x21 },{ KEY_D,0x22 },{ KEY_6,0x23 },{ KEY_C,0x24 },{ KEY_F,0x25 },{ KEY_T,0x26 },{ KEY_X,0x27 },
    { KEY_7,0x30 },{ KEY_Y,0x31 },{ KEY_G,0x32 },{ KEY_8,0x33 },{ KEY_B,0x34 },{ KEY_H,0x35 },{ KEY_U,0x36 },{ KEY_V,0x37 },
    { KEY_9,0x40 },{ KEY_I,0x41 },{ KEY_J,0x42 },{ KEY_0,0x43 },{ KEY_M,0x44 },{ KEY_K,0x45 },{ KEY_O,0x46 },{ KEY_N,0x47 },
    { KEY_BACKSLASH,0x50 },{ KEY_P,0x51 },{ KEY_L,0x52 },{ KEY_MINUS,0x53 },{ KEY_DOT,0x54 },{ KEY_APOSTROPHE,0x55 },
    { KEY_LEFTBRACE,0x56 },{ KEY_COMMA,0x57 },
    { KEY_INSERT,0x60 },{ KEY_RIGHTBRACE,0x61 },{ KEY_SEMICOLON,0x62 },{ KEY_HOME,0x63 },{ KEY_RIGHTSHIFT,0x64 },
    { KEY_EQUAL,0x65 },{ KEY_DELETE,0x66 },{ KEY_SLASH,0x67 },
    { KEY_1,0x70 },{ KEY_GRAVE,0x71 },{ KEY_LEFTCTRL,0x72 },{ KEY_RIGHTCTRL,0x72 },
    { KEY_2,0x73 },{ KEY_SPACE,0x74 },{ KEY_LEFTALT,0x75 },{ KEY_Q,0x76 },{ KEY_END,0x77 },
    { KEY_PAGEUP,0x80 },{ KEY_TAB,0x83 },{ KEY_ESC,0x90 },{ KEY_F10,0x93 },{ KEY_RIGHTALT,0xA0 },{ KEY_F9,0xA7 },
};

//
//      The keypad : its key, and what it is of a joystick (up, down, left, right, fire).
//
static const uint8_t keypad[][3] = {
    { KEY_KP8,0x81,0x01 },{ KEY_KP5,0x82,0x10 },{ KEY_KP2,0x84,0x02 },{ KEY_KP4,0x85,0x04 },{ KEY_KP7,0x86,0x05 },
    { KEY_KP1,0x87,0x06 },{ KEY_KPPLUS,0x91,0 },{ KEY_KPMINUS,0x92,0 },{ KEY_KPENTER,0x94,0 },{ KEY_KP6,0x95,0x08 },
    { KEY_KP9,0x96,0x09 },{ KEY_KP3,0x97,0x0A },{ KEY_KP0,0xA1,0x10 },{ KEY_KPDOT,0xA2,0 },
};

static uint8_t matrix[ROWS];                                                        // Bit clear : pressed
static bool restore = false;
static uint8_t pads[2] = { 0xFF,0xFF },joystick[2] = { 0xFF,0xFF };                 // Ports 1 and 2

// *******************************************************************************************
//
//                                          Typing
//
// *******************************************************************************************

static const char typeChars[] = "abcdefghijklmnopqrstuvwxyz0123456789 \n\":;,.=+-*/()!$<>?#%&'@[]^";
static const uint8_t typeKeys[] = {
    0x12,0x34,0x24,0x22,0x16,0x25,0x32,0x35,0x41,0x42,0x45,0x52,0x44,               // a-m
    0x47,0x46,0x51,0x76,0x21,0x15,0x26,0x36,0x37,0x11,0x27,0x31,0x14,               // n-z
    0x43,0x70,0x73,0x10,0x13,0x20,0x23,0x30,0x33,0x40,                              // 0-9
    0x74,0x01,0x73|SHIFTED,0x55,0x62,0x57,0x54,0x65,0x50,0x53,0x61,0x67,            // space ... /
    0x33|SHIFTED,0x40|SHIFTED,0x70|SHIFTED,0x13|SHIFTED,0x57|SHIFTED,0x54|SHIFTED,0x67|SHIFTED,
    0x10|SHIFTED,0x20|SHIFTED,0x23|SHIFTED,0x30|SHIFTED,0x56,0x55|SHIFTED,0x62|SHIFTED,0x66
};
static const uint8_t typeSpecial[][2] = {                                           // The C64's control codes
    { 0x03,0x77 },{ 0x13,0x63 },{ 0x93,0x63|SHIFTED },{ 0x14,0x00 },{ 0x11,0x07 },{ 0x91,0x07|SHIFTED },
    { 0x1D,0x02 },{ 0x9D,0x02|SHIFTED },{ 0x85,0x04 },{ 0x86,0x05 },{ 0x87,0x06 },{ 0x88,0x03 },
    { 0x1B,0x90 },{ 0x09,0x83 },
};

#define TYPE_FRAMES     (3)                                                         // A key is down, then up for 2

static char typing[512];
#define TYPE_WAIT       (10)                                                        // Frames the cursor must have been there
static int typeAt = -1,typeFrame = 0,typeWait = 0;                                  // -1 : not typing

/**
 * @brief      Type some text : a key every 5 frames.
 */
void KEYType(const char *text) {
    strncpy(typing,text,sizeof(typing) - 1);
    typeAt = 0;typeFrame = typeWait = 0;
}
bool KEYIsTyping(void) { return typeAt >= 0; }

static void _Press(int at) {
    matrix[at >> 4] &= ~(1 << (at & 7));
    if (at & SHIFTED) matrix[RIGHT_SHIFT >> 4] &= ~(1 << (RIGHT_SHIFT & 7));
}

static void _PressTyped(void) {
    if (typeAt < 0) return;
    uint8_t c = typing[typeAt];
    if (c == '\0') { typeAt = -1;return; }
    if (typeFrame == 0 && typeAt > 0 && typing[typeAt - 1] == '\n' && typeWait < TYPE_WAIT) {
        const bool ready = c128Memory.is64 && c128Memory.ram[0][0xCC] == 0 && c128Memory.ram[0][0xC6] == 0;
        typeWait = (ready || !c128Memory.is64) ? typeWait + 1 : 0;                  // A new line : BASIC must want it, if this is
        if (c128Memory.is64) return;                                                // C64 mode, where that is easily seen.
    }
    typeWait = 0;
    if (typeFrame < TYPE_FRAMES) {
        const bool upper = c >= 'A' && c <= 'Z';
        const char *p = strchr(typeChars,upper ? c + 32 : c);
        int at = (p != NULL) ? typeKeys[p - typeChars] | (upper ? SHIFTED : 0) : NOTHING;
        for (unsigned i = 0;i < sizeof(typeSpecial) / 2;i++) if (typeSpecial[i][0] == c) at = typeSpecial[i][1];
        if (at != NOTHING) _Press(at);
    }
    if (++typeFrame == TYPE_FRAMES + 2) { typeFrame = 0;typeAt++; }
}

// *******************************************************************************************
//
//                                      What is pressed
//
// *******************************************************************************************

static uint8_t held[2];                                                             // By the control link, set is pressed
void KEYSetJoystick(int port,uint8_t bits) { pads[port & 1] = bits & ~held[port & 1]; }
void KEYHoldJoystick(int port,uint8_t bits) { held[port & 1] = bits; }

/**
 * @brief      A 1351 mouse : port 0 or 1, or -1 for none. Its position is how far it has moved, up being more.
 */
static int mousePort = -1,mouseX,mouseY;
void KEYSetMouse(int port,int x,int y,bool left,bool right) {
    mousePort = port;mouseX = x;mouseY = y;
    if (port >= 0) pads[port] &= ~((left ? 0x10 : 0) | (right ? 0x01 : 0));
}

/**
 * @brief      Read the SID's paddle inputs.
 *
 * @param      axis    0 X, 1 Y
 * @param      select  Bits 6 and 7 of CIA 1's port A : 1 for port 1, 2 for port 2
 *
 * @return     From a mouse, bits 1-6 are its position. 0xFF if nothing is there.
 */
uint8_t KEYReadPaddle(int axis,int select) {
    if (mousePort < 0 || !(select & (1 << mousePort))) return 0xFF;
    return (((axis ? mouseY : mouseX) & 63) << 1) + 64;
}

void KEYUpdate(void) {
    static bool was4080 = false,wasCaps = false;
    memset(matrix,0xFF,sizeof(matrix));
    for (unsigned i = 0;i < sizeof(keyMap) / 2;i++) if (KBDIsUSBKeyDown(keyMap[i][0])) _Press(keyMap[i][1]);
    memcpy(joystick,pads,sizeof(joystick));
    for (unsigned i = 0;i < sizeof(keypad) / 3;i++) {
        if (!KBDIsUSBKeyDown(keypad[i][0])) continue;
        if (c128Memory.is64) joystick[1] &= ~keypad[i][2]; else _Press(keypad[i][1]);
    }
    _PressTyped();
    restore = KBDIsUSBKeyDown(KEY_PAGEDOWN);
    const bool is4080 = KBDIsUSBKeyDown(KEY_F11),isCaps = KBDIsUSBKeyDown(KEY_CAPSLOCK);
    if (is4080 && !was4080) c128Memory.key4080 = !c128Memory.key4080;
    if (isCaps && !wasCaps) { c128Memory.caps = !c128Memory.caps;MEMChanged(); }
    was4080 = is4080;wasCaps = isCaps;
}

bool KEYRestore(void) { return restore; }

/**
 * @brief      Port B : the columns of the rows that are selected.
 */
uint8_t KEYReadB(uint8_t a,uint8_t b,uint8_t extra) {
    uint8_t result = b & joystick[0];
    const uint8_t rows = a & joystick[1];                                           // (A joystick selects rows too.)
    for (int r = 0;r < 8;r++) if (!(rows & (1 << r))) result &= matrix[r];
    if (!c128Memory.is64) for (int r = 0;r < 3;r++) if (!(extra & (1 << r))) result &= matrix[8 + r];
    return result;
}

/**
 * @brief      Port A : the rows, for the columns that port B has low.
 */
uint8_t KEYReadA(uint8_t a,uint8_t b) {
    uint8_t result = a & joystick[1];
    const uint8_t columns = ~(b & joystick[0]);
    for (int r = 0;r < 8;r++) if (~matrix[r] & columns) result &= ~(1 << r);
    return result;
}
