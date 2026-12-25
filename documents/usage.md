# Using it

A Commodore 128 with 256K, on the Olimex ESP32-P4-PC board or on a PC. It can start in C128 mode, C64 mode, or CP/M.

## Building it

In `source/c128` :

| | |
| --- | --- |
| `make emulator` | The PC version, `build/c128` |
| `make upload` | Build it for the board, and send it (about a minute) |
| `make windows` | The Windows version, on Linux, `build/windows/c128.exe` |

**Or without building it** : each release has all three, ready made. For the board, see "Putting it on the board".

**It needs the C128's ROMs**, which aren't included : they go in `/roms/c128/` on the SD card, or `build/roms/c128/` for the PC. `roms.md` says what they are, and where to get them.

## The PC version

`build/c128 -storage <directory> [options]`. The directory is its disk : everything given to `-8` and the menu is inside it.

| Option | |
| --- | --- |
| `-c128` `-c64` `-z80` | Start in this mode |
| `-z80 <file>` | Run a Z80 program, put at `$0100`, without CP/M. It has CP/M's calls 0, 2 and 9 only |
| `-40` `-80` | The 40/80 key : which screen BASIC starts on |
| `-128k` `-256k` | How much RAM. 256K is usual |
| `-pal` `-ntsc` | 50Hz or 60Hz |
| `-cart <file>` | A cartridge : a `.crt`, `.bin` or `.rom` |
| `-turbo` | The 8502 as fast as it will go |
| `-z80speed <n>` | 0 as a real C128's, 1 all of 4MHz, 2 turbo |
| `-fastdrive` | C64 mode's drive 8 isn't a 1541, so is faster |
| `-8580` | The newer SID |
| `-vic` `-vdc` | Which picture to show |
| `-8` to `-11 <what>` | What is in that drive : a D64, D71, D81 or G64, or a directory |
| `-load <file>` | A program on the PC : loaded and run |
| `-type <text>` | Type this once BASIC is ready. `\n` is RETURN |
| `-speed <n>` | 1 to 16 times, or 0 for flat out |
| `-frames <n>` `-screenshot <file>` `-dump <file>` | Run this many frames, then save the picture or the memory, and close |
| `-debug` | Start stopped, in the debugger |

## Putting it on the board

`c128-board.bin` is everything the board needs, in one file. `esptool`, by the makers of its chip, sends it. No browser is used, and nothing has to be built.

1. **Get esptool**, version 5 or later, from https://github.com/espressif/esptool/releases : the `windows-amd64`, `linux-amd64` or `macos` file. Unpack it, and put `c128-board.bin` in the same directory as the program. (If you have Python, `pip install esptool` or `pipx install esptool` does instead. Ubuntu's own package is too old.)
2. **Connect the board's USB-C port** to the PC.
3. **In a terminal, in that directory** :

| | |
| --- | --- |
| Windows | `.\esptool.exe write-flash 0 c128-board.bin` |
| Linux, macOS | `./esptool write-flash 0 c128-board.bin` |
| Installed by pip | `esptool write-flash 0 c128-board.bin` |

It finds the board by itself, takes about ten seconds, and the board then restarts. The SD card isn't touched, so a new version is put on in the same way, and keeps the ROMs, disks and settings.

- **The first time**, the SD card needs the ROMs, in `/roms/c128/` : `roms.md`. The display says which are missing.
- **If it can't find the board**, or finds something else, say which port it is : `--port COM3`, or `--port /dev/ttyACM0`, before `write-flash`.
- **On Linux, "Permission denied"** : `sudo usermod -aG dialout $USER`, then log out and in.
- Another program that is using the port, such as `control.py` or a serial terminal, has to be closed.

## The board

Put disks on the SD card, in `/c128`. For CP/M, one called `cpm.d64` there goes in drive 8 by itself, if nothing else is in it.

## Keys that aren't the C128's

| | |
| --- | --- |
| Print Screen | The menu |
| Win | The other picture : the VIC's 40 columns, or the 8568's 80 |
| Ctrl-F12 | Turbo, on or off |
| Ctrl-Escape | Restart, in the mode the menu says |
| Scroll Lock | The debugger |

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
- **The mouse** is a 1351, in port 1. Holding its button there upsets typing, as on a real one.

## Turbo, from a program

`$D7F0` and `$D7F1` read as "TU" (84 and 85). Bit 0 of `$D7F2` is turbo : `POKE 55282,1` turns it on, and `POKE 55282,0` off. In C64 mode, turbo waits while the 1541 is in use.

## CP/M

It needs a system disk in drive 8. The newest is `cpm.system.622-3282252.d64`. Drives 8 to 11 are A to D. `FORMAT`, `PIP` and `COPYSYS` work on D64s. A D71's drive is a 1571, so both its sides are used, by burst commands. Copying and starting from one work.

## Controlling it from the PC

`source/scripts/control.py -h` lists what it can do : copy files, change disks, press keys, take pictures, read memory and measure. `-r` is for the PC version, started with `-control`.
