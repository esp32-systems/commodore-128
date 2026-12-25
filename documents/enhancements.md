# What it has that a stock C128 doesn't

Compared with a flat C128 as it was sold : 128K, an 8563 with 16K, one SID and no drive. What it lacks, or does differently without meaning to, is in `limits.md`. How to use these is in `usage.md`.

## Memory

| | Stock | Here |
| --- | --- | --- |
| RAM | 128K, in banks 0 and 1. Banks 2 and 3 are those again | **256K**, in four real banks. The 8722's spare bank bit is used, and `$D50B` says 4 banks. "Memory" in the menu makes it 128K, as a stock one |
| The 80 column chip | 8563 with 16K | **8568 with 64K**, as in the C128D's metal case |

## Speed

| | Stock | Here |
| --- | --- | --- |
| 8502 | 1 or 2MHz | **Turbo** too : 15.8MHz was measured on the board, in BASIC. Only the CPU is faster, not the chips |
| Z80 | About 2MHz, as it only gets half the bus | **All of its 4MHz**, or **turbo** : 32.5MHz was measured on the board |
| Turning turbo on | | The menu, Ctrl-F12, or a program : `POKE 55282,1` (`$D7F2`). `$D7F0` and `$D7F1` read as "TU" when it is there |

Both CPUs start as a real C128's.

## Starting

- **It can start in C128 mode, C64 mode or CP/M**, chosen in the menu. "Automatic" is CP/M if its disk is in drive 8, and C128 mode if not.
- **50Hz or 60Hz** is chosen in the menu, and used from the next restart. A real one is made as one or the other.

## Disks

- **Four drives**, units 8 to 11, are always there.
- **A disk is a file on the SD card** : a D64, D71, D81 or G64. **A directory can be a disk too**, with its files as they are.
- **In C128 mode and CP/M they are quicker than real drives**, as the KERNAL's own routines are answered at once.
- **Drive 8 can be a real 1541, or a fast one**, chosen for C64 mode and C128 mode separately. C64 mode starts with the real one, and C128 mode with the fast one. The real one is as slow as it was, and is what games' own loaders need.

## Cartridges

- **A cartridge is a file** (`.crt`, `.bin` or `.rom`), put in and taken out from the menu.

## Picture and sound

- **Both pictures go to one display**, and the Win key changes between 40 and 80 columns. A real C128 needs two monitors, or one with a switch.
- **The display can be 50Hz**, in step with a PAL C128, if the monitor shows that. Scrolling is then smooth, and a picture is never seen half drawn.
- **Either SID**, the 6581 or the 8580, is chosen in the menu.

## Keyboard, joysticks and mouse

- **USB** keyboards, gamepads and mice are used. The mouse is a 1351 to a program.
- **The menu** says which port the first joystick and the mouse are in, without unplugging them.
- **The keypad is a joystick in C64 mode**, where a real one's does nothing.

## For writing programs

- **A debugger** (Scroll Lock), for both CPUs.
- **Control from a PC**, by `source/scripts/control.py` : copying files, changing disks, typing, moving a joystick, looking at memory and chips, saving the picture, and putting a program in memory to run.

## Will it upset old programs?

Most of it can't be noticed unless it is used. These can :

- **256K** : a program that counts on banks 2 and 3 being 0 and 1 again. Choose 128K in the menu, and restart.
- **The 8568** : a program that looks at the chip's version, or counts on its RAM being 16K.
- **Turbo** : a program that times itself by counting instructions. Turn it off.
- **Quick drives in C128 mode** : a program with its own fast loader doesn't work, as there is no CPU in the drive. Choose "A 1541" for C128 mode's drive 8 in the menu.
