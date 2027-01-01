# Using it

A Commodore 128 with 256K, on the Olimex ESP32-P4-PC board or on a PC. It can start in C128 mode, C64 mode, or CP/M.

## Building it

In `source/c128` :

| | |
| --- | --- |
| `make emulator` | The PC version, `build/c128` |
| `make upload` | Build it for the board, and send it (about a minute) |
| `make windows` | The Windows version, on Linux, `build/windows/c128.exe` |

**Or without building it** : each release has all three, ready made. `install.md` explains how to install them.

**It needs the C128's ROMs**, which aren't included : they go in `/systems/roms/commodore-128/` on the SD card, or `build/roms/commodore-128/` for the PC. `roms.md` says what they are, and where to get them.

## The PC version

`build/c128 -storage <directory> [options]`. The directory is its disk : everything given to `-8` and the menu is inside it.

| Option | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | Start one that is on the storage |
| `-c128` `-c64` `-z80` | Start in this mode |
| `-z80 <file>` | Run a Z80 program, put at `$0100`, without CP/M. It has CP/M's calls 0, 2 and 9 only |
| `-40` `-80` | The 40/80 key : which screen BASIC starts on |
| `-128k` `-256k` | How much RAM. 256K is usual |
| `-pal` `-ntsc` | 50Hz or 60Hz |
| `-cart <file>` | A cartridge : a `.crt`, `.bin` or `.rom` |
| `-turbo` | The 8502 as fast as it will go |
| `-z80speed <n>` | 0 as a real C128's, 1 all of 4MHz, 2 turbo |
| `-slowdrive` | The 1541 loads as slowly as a real one |
| `-fastdrive` | C64 mode's drive 8 isn't a 1541, so is faster |
| `-realdrive` | C128 mode's drive 8 is a 1541, for programs with their own loader, such as GEOS 128 |
| `-8580` | The newer SID |
| `-vic` `-vdc` | Which picture to show |
| `-8` to `-11 <what>` | What is in that drive : a D64, D71, D81 or G64, or a directory |
| `-load <file>` | A program on the PC : loaded and run |
| `-type <text>` | Type this once BASIC is ready. `\n` is RETURN |
| `-speed <n>` | 1 to 16 times, or 0 for flat out |
| `-frames <n>` `-screenshot <file>` `-dump <file>` | Run this many frames, then save the picture or the memory, and close |
| `-debug` | Start stopped, in the debugger |

## The board

Put disks on the SD card, in `/software/commodore-128`. For CP/M, one called `cpm.d64` there goes in drive 8 by itself, if nothing else is in it.

## Keys that aren't the C128's

| | |
| --- | --- |
| Ctrl-F11 | The menu |
| Win | The other picture : the VIC's 40 columns, or the 8568's 80 |
| Ctrl-F12 | Turbo, on or off |
| Ctrl-Escape | Restart, in the mode the menu says |
| Scroll Lock | The debugger |

## The debugger

| | |
| --- | --- |
| Scroll Lock | Stop, and run again |
| F5, Escape | Run |
| F7, F8 | One instruction, or over a call |
| F9 | A breakpoint at the top line, or none |
| F2 | Back to where it is |
| F1 | Restart |
| F3, then F4 and F6 | The memory is a page of the RAM, and the one before or after |
| 0-9, A-F | The code's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab, held | The picture |

## The C128's keys

| PC | C128 | PC | C128 |
| --- | --- | --- | --- |
| Backspace | INST/DEL | Left Alt | Commodore |
| Home | CLR/HOME | Right Alt | ALT |
| Insert | Pound | Tab, Escape | TAB, ESC |
| Delete | Up arrow | End | RUN/STOP |
| `[` `]` | `@` `*` | Page Up | HELP |
| `'` `=` | `:` `=` | Page Down | RESTORE |
| `\` | `+` | F9, F10 | NO SCROLL, LINE FEED |
| `` ` `` | Left arrow | F11, Caps Lock | 40/80 and CAPS, which stay down |

The numeric keypad is the C128's own. In C64 mode, which has none, it is a joystick in port 2 : 8, 2, 4 and 6 move, and 0 or 5 fires.

## The menu

It changes the mode to start in, the 40/80 key, 50Hz or 60Hz, 128K or 256K, the disk in each drive, the cartridge, the picture, turbo, the Z80's speed, the first joystick's port, the mouse's port, the SID and the volume. They are kept when it closes, in `c128.cfg`. Arrow keys move and change, and RETURN chooses.

- **Display** (the board) is 50Hz or 60Hz. A PAL C128 scrolls smoothly only at 50Hz, but not every monitor shows it. RETURN twice restarts the board with the other. If it is 50Hz, press RETURN when you see it. If you don't, it goes back to 60Hz after 15 seconds.
- **Cartridge** puts one in, or takes it out, and restarts.
- **Drives** can hold an image or a directory.
- **C64 mode's drive 8** is a real 1541, as slow as one, for a D64 or G64. "Fast, not a 1541" loads quicker, but games with their own loaders won't work.
- **C128 mode's drive 8** is fast, and not a 1541. A program that puts its own code in the drive, such as GEOS 128, needs "A 1541", which is as slow as one. CP/M doesn't use it.
- **The 1541 loads** : "Quick LOAD" is as it starts. The 1541 opens the file, and the rest comes straight from the D64. Games' own loaders are still as slow as they were : "Quick, flat out" makes everything as fast as it can be while the drive is in use, music too. "As a real one" changes nothing. Quick LOAD is only in C64 mode.
- **The mouse** is a 1351, in port 1. Holding its button there upsets typing, as on a real one.

## Turbo, from a program

`$D7F0` and `$D7F1` read as "TU" (84 and 85). Bit 0 of `$D7F2` is turbo : `POKE 55282,1` turns it on, and `POKE 55282,0` off. In C64 mode, turbo waits while the 1541 is in use.

## CP/M

It needs a system disk in drive 8. The newest is `cpm.system.622-3282252.d64` : `roms.md` has where to download it, and the others. Drives 8 to 11 are A to D. `FORMAT`, `PIP` and `COPYSYS` work on D64s. A D71's drive is a 1571, so both its sides are used, by burst commands. Copying and starting from one work.

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts programs, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py shot   save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
