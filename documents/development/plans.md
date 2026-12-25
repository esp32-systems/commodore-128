# Plan : Commodore 128 emulator, SDL3 and ESP32-P4-PC

**Status : written 24th December 2026.** The owner said to keep going without stopping to ask. Issues are put off, in "Put off till later", at the end.

An emulator of the Commodore 128. It is a twin design, built around the structure of `commander-x16` : one set of library code, which runs in two places.

- **On the board** : the Olimex ESP32-P4-PC, with HDMI, a USB keyboard and gamepads, and the SD card.
- **On the PC** : the same code in an SDL3 window, the SD card being a directory. Only the hardware layer differs.

## What the owner asked for

- **The 8502 is on core 0, and as much as possible of everything else on core 1**, so that the CPU has a fast turbo mode.
- **The CPU is an 8502**, and the Z80 is there too.
- **It can start straight in C128, C64 or Z80 mode**, from the command line or the menu.
- **Only C64 mode has a real 1541, with its own CPU**, unless C128 mode is told to have one (the owner, 25th December 2026, for GEOS 128). Otherwise it isn't emulated at all until C64 mode is started. C128 mode has drives like `c65-emulator`'s : the KERNAL's serial routines are caught, and D64, D71, D81 and directories just work.
- The VIC-II starts from `c65-emulator`'s, with its compatibility fixes, **and is expanded to the C128's VIC-IIe**.
- **The 80 column chip is the 8568**, not the 8563.
- **The Win key switches the display between the VIC and the 8568.** CP/M starts with the 8568, C128 and C64 modes with the VIC.
- **The Z80 has a 4MHz option, as well as turbo.**
- **At least one more SID will be added later.**
- **256K of RAM**, by the 8722 MMU's spare bank bit.
- The ROMs are in `/aux/builds/svn-mirror/vice/data`.
- The games in `c65-emulator/disks` are for trying.

## Ground rules

- **Code is only copied from `/aux/claude`**, from a commit where there is one, keeping its notices. Nothing in the other projects is changed.
- **VICE and MAME are read for facts, and run to compare with. None of their code is copied.**
- **The VIC-II comes from `c65-emulator`'s VIC-III, which was adapted from xemu** (LGB, GPL v2 or later). So this project is GPL v2 or later, and xemu is credited in those files.
- **The ROMs are data, and not free to publish.** They are copied by the build into `build/roms`, and never committed. Nor are the games.
- **Style** : `commander-x16`'s layout and commenting. The boxed header, `/** @brief */`, comments after code in column 85, one component for each chip.

## Decisions

Made here, and easy to change unless it says otherwise :

| | |
| --- | --- |
| Video standard | PAL : 985,248Hz, 63 cycles a line, 312 lines, 50.12 frames a second. The games are PAL |
| Accuracy | The CPUs a whole instruction at a time. The VIC a line at a time, with a list of what changed in it, and the cycle. Not cycle exact |
| The 6502s | One core, made from `cpu65c02` : NMOS, with the undocumented instructions. It is compiled twice, as the 8502 and the 1541's 6502, each with its own state |
| Memory map | 64 pages of 1K for reading, and for writing, as every size the MMU has is a multiple of 1K. Page 0, page 1 and `$FF00`-`$FF04` are looked at separately |
| VIC-II | Core 0 copies what the VIC would fetch in each line (at most 160 bytes or so), and core 1 draws from that. So a program can change memory at once afterwards, and the picture is still right |
| Collisions | Worked out on core 0, but only for a line with sprites that could touch, and only once a program has read the registers, or turned on their interrupts |
| One display, two pictures | The VIC's (40 columns) or the 8568's (80). The Win key switches, at any time. It starts as the 8568 for CP/M, and the VIC for C128 and C64 modes. The 40/80 key is only the C128's own key, and doesn't change the display |
| Turbo | Only the CPU is faster. The raster, CIAs, SID and VDC keep real time. It is as many cycles as there is time for, adjusted each frame, as `c65-emulator` does |
| Turbo in C64 mode | Allowed, but it is 1MHz while the 1541's motor is on, or its bus is being used |

## What is being emulated

| Part | What it is |
| --- | --- |
| CPUs | 8502 at 1 and 2MHz, and turbo. Z80 as in a real one (4MHz, with the bus half the time, so about 2MHz), at a full 4MHz, and turbo |
| Memory | 256K, in four banks, the 8722 MMU (banks, common RAM, moved pages 0 and 1), and 72K of ROM |
| Video | VIC-IIe (8566), and VDC (8568) with 64K of its own |
| Sound | One SID, 6581 or 8580. **At least one more will be added later**, so the code takes any number |
| Other | Two CIAs (6526), keyboard with its extra 24 keys, two joysticks, a 1351 mouse |
| Drives, C128 and Z80 modes | Units 8 to 11, by the KERNAL's routines |
| Drives, C64 mode | Unit 8 is a real 1541 : 6502, two 6522s, its ROM, and the disk as GCR. Units 9 to 11 as above |

**Not included** : NTSC, cassette, user port, cartridges and expansion RAM (they may come later), a 1571 or 1581 with a CPU, the function ROM sockets, VDC light pen.

## What is reused

| Part | From | Changes |
| --- | --- | --- |
| Build system, SDL3 runtime, layout, `common`, `display`, `usb`, `hid`, `keyboard`, `sound`, `storage`, `network`, `control`, menu, settings, debugger's screen | `commander-x16` | Names, and the machine's commands and menus. It has no commits : the copy is of 24th December 2026 |
| 6502 | `commander-x16` : `cpu65c02` | NMOS cycles, decimal mode and undocumented instructions, and a state for each. Facts from `c65-emulator`'s `cpu6510_execute.h`, which has them all but was written to be small, not quick |
| Z80 | `spectrum-next` : `z80`, at `b77d58e` | None to the core. It is the quickest of the four, and passes ZEXALL |
| VIC-II | `c65-emulator` : `vic3`, at `c247baf` | The C65's own modes go, and drawing moves to core 1 |
| CIA, SID | `c65-emulator` | CIA : the alarm, and timers by the cycle. SID : writes with their times, so digis work |
| 6522 | `commander-x16` : `via` | None planned |
| Drives by the KERNAL | `c65-emulator` : `c65_drive.c`, `c65_image.c`, `c65_diskmenu.c` | The C128's and C64's KERNAL addresses, and `U1`, `U2`, `B-P` and `#` buffers, which starting a disk and CP/M need |

New : the MMU, the VDC (8568), the 1541's disk mechanism, and the machine.

## Layout

```
Makefile                      top level : build, clean, emulators
source/c128/                  the application : main.c, menu, settings, help.txt, Makefile
source/components/
    common display usb hid keyboard sound storage roms network control from commander-x16
    cpu6502/ z80/             the CPUs, and the debugger
    vic2e/ vdc/ sid/ cia/ via/ the chips
    drive1541/                the real 1541, for C64 mode
    c128/                     memory and MMU, I/O, frame loop, KERNAL drives, keys
source/runtime/               the PC's hardware layer ; runtime/storage is its SD card
source/environment/           the build system, board and PC
source/scripts/               control.py, boardlog.py, bin2c.py, getroms.py
source/tests/                 test applications ; tests/sanity is phase 1's
documents/                    these, and components/
```

A new component goes in both `source/components/CMakeLists.txt` and `source/runtime/CMakeLists.txt`.

## How it is shared between the cores

| Core 0 | Core 1 |
| --- | --- |
| The 8502 or the Z80 (never both) | Drawing the VIC or the VDC, and scaling, by the P4's scaler |
| MMU, CIAs, the raster and interrupts : only comparing times | The SID, from a list of writes with their times |
| Copying what the VIC fetches in each line | USB, keyboard, SD card, network |
| The VDC's registers, and its block copies | **In C64 mode, the 1541** |

A PAL line is about 23,000 cycles of a 360MHz core. At 2MHz the 8502 has to run 126 cycles in that. Whatever is left is turbo.

### Keeping the 1541 in step, across two cores

The 8502 and the 1541's 6502 only meet at the serial bus's three lines, and fast loaders depend on the cycle. So :

- Each has a clock, and every change of the lines is put in a list, with its time.
- **The 1541 never runs past the 8502's clock.** So whenever it reads the lines, it knows all that was done before.
- When the 8502 reads the lines (`$DD00`), it waits for the 1541 to reach the same time.
- With the motor off, and nothing on the bus, the 1541 sleeps, and is moved on without being run.

The result is the same whichever core it is on, and the same on the PC. If waiting for the other core turns out to be too slow, the same code is called on core 0 instead. In C64 mode there is plenty of room there : both are only 1MHz.

## Starting in each mode

| | Command line | Menu | What happens |
| --- | --- | --- | --- |
| C128 | `-c128` (as it is without one) | Start in : C128 | As a real one. The Z80 starts first, and hands over to the 8502 |
| C64 | `-c64` | Start in : C64 | As holding the C= key. No question is asked. The 1541 is made now |
| Z80 | `-z80` | Start in : Z80 | CP/M, from the system disk in unit 8, 80 columns |
| Z80 | `-z80 <file>` | | A program for the Z80, put at `$0100` and run, without CP/M or a disk |

The menu's choice is kept in the settings, and "restart now" does it at once. `GO64` and starting a CP/M disk by hand work as on a real one. Z80 mode needs a CP/M system disk : `../roms.md` has where to get them. Without one in unit 8 it says so.

## Phases

Each phase ends with it working on the PC and built for the board, and a commit to the local repository. **Each box is ticked the moment that part is done, before the next is started.**

### 1. The sanity check : is it fast enough?

`source/tests/sanity`, on the board, with the display on.

- [x] The framework, 6522 and Z80 copied into `c128`.
- [x] The copy renamed, and `testdisplay` built for the PC.
- [x] `testdisplay` built for the board, and running on it. (62 to 64 updates a second.)
- [x] The 8502 core : all 256 opcodes against SingleStepTests' 6502. (186,544 tests, none wrong.)
- [x] A local git repository, without the ROMs or disks.
- [x] Dormann's test, on the PC and the board. (Passed on both. 21.1MHz on the board.)
- [x] The 8502 flat out in the C128's memory map : ordinary code, ROM code, changing banks, moved page 0. (23.3, 20.7, 15.1 and 9.4MHz.)
- [x] The Z80 flat out in the same map. (65MHz.)
- [x] Stopped at every line, as the real loop will. (22.0, 19.7, 14.3, 9.1MHz, and the Z80 53.6MHz.)
- [x] The figures in `../limits.md`, and what turbo can be. (**Green** : 2MHz takes 9 to 21% of core 0.)

| Result | Then |
| --- | --- |
| **Green** : 2MHz takes under 25% of core 0, so turbo is 8MHz or more | Go on |
| **Amber** : under 50% | Go on, and make it faster now |
| **Red** : more | Tell the owner, but carry on with the PC |

### 2. The machine : memory, MMU and interrupts

- [x] The rest of the framework renamed, and an empty machine that starts on both.
- [x] The ROMs copied by the build, and checked by their checksums.
- [x] 256K : the spare bank bit used in the configurations, the VIC's bank, and the moved pages 0 and 1.
- [x] The MMU : configurations, `$FF00`-`$FF04`, common RAM, moved pages, and its mode register. (1.2 million tests of the map, none wrong.)
- [x] C64 mode's memory map, by the 8502's port.
- [x] The CIAs, with timers to the cycle, time of day and alarm, IRQ and NMI.
- [x] The Z80's memory map, and the two CPUs handing over.
- [x] The frame loop, 1 and 2MHz, and the raster.
- [x] `control.py`.
- [x] The debugger, for both CPUs.
- [x] **Done when** the ROMs run from reset to waiting for a key. (Both modes, on both. Core 0 is 13% busy.)

### 3. The VIC-II : the C128 starts

The first real milestone.

- [x] Text, multicolour, extended colour and both bitmaps, scrolling, 38 columns and 24 rows.
- [x] **Expanded to the VIC-IIe** : `$D02F` (the extra keyboard lines), `$D030` (2MHz, and its test bit), its own colour RAM bank and character ROM switch, the RAM bank from the MMU, and what it shows at 2MHz.
- [x] Bad lines, and the cycles they take from the CPU.
- [x] Sprites : all their registers, multiplexing, priority, collisions, and in the borders.
- [x] Changes in the middle of a line, open borders, and FLI.
- [x] Core 0 copies each line's data, and core 1 draws it.
- [x] The keyboard, with the C128's extra keys.
- [x] **Done when** BASIC 7.0 starts, a typed program runs, and `GRAPHIC` and sprites work, on both.

### 4. The VDC : 80 columns

- [x] The 8568's registers, with its own extra one (37), its 64K, and block copy and fill.
- [x] Text with attributes, both character sets, the cursor, and blinking.
- [x] Bitmaps, scrolling, characters of other widths, and double width. (`tests/timing/pictures80.py` : 29 of 30 pictures the same as VICE's.)
- [x] The Win key switches the display between the VIC and the 8568. The 8568 first for CP/M, the VIC for C128 and C64.
- [x] The 40/80 key, as the C128 reads it.
- [x] **Done when** BASIC works in 80 columns, on both.

### 5. The drives in C128 mode

- [x] The KERNAL's eight serial routines caught, in both KERNALs.
- [x] D64, D71, D81 and directories, on units 8 to 11. (With `HEADER`, `COPY` and `RENAME`. VICE's `c1541` finds nothing wrong with the disks.)
- [x] `U1`, `U2`, `B-P`, `#` buffers, and `M-R` enough for what asks which drive it is.
- [x] Starting a disk that starts by itself (its boot sector).
- [x] **Done when** `DIRECTORY`, `DLOAD`, `DSAVE`, `SCRATCH` and `BOOT` work, on both.

### 6. Starting modes, and the menu

- [x] `-c128`, `-c64` and `-z80` on the command line, and `-z80 <file>`. (The file : phase 9.)
- [x] The menu : start in, restart, disks in each unit, turbo, speed, which picture, volume, joysticks.
- [x] Settings kept in a file, `c128.cfg`.
- [x] **Done when** all three start from both places.

### 7. C64 mode, and the 1541

- [x] C64 mode starts, from `GO64` and directly.
- [x] The 1541 made as C64 mode starts, and gone when it ends.
- [x] Its 6502, two 6522s, 2K of RAM and ROM.
- [x] The disk : D64 to GCR and back, G64, the head, motor, sync, speed zones and write protect.
- [x] The serial bus, and the two clocks kept in step.
- [x] It runs on core 1, and sleeps when it isn't used.
- [x] Changing disks, for games on more than one.
- [x] **Done when** `LOAD"$",8` and `LOAD"*",8,1` work with nothing caught, and Mayhem in Monsterland, whose fast loader stops `c65-emulator`, starts.

### 8. Sound

- [x] The SID on core 1, from writes with their times.
- [x] Written for any number of SIDs, each with its address and its place in the stereo. One is turned on, for now.
- [x] Volume digis, reading voice 3, the ADSR bug, combined waveforms, and 6581 or 8580.
- [x] Frequencies are right to 0.1% (`components/sid/test`), and are played on the board.
- [ ] **Done when** the owner has listened to a tune on both.

### 9. The Z80, and CP/M

- [x] `-z80 <file>` runs a program, with ZEXDOC as one.
- [x] CP/M starts from a D64 and a D71.
- [x] CP/M in 80 columns, with the keyboard, reading and writing.

### 10. Turbo

- [x] The CPU given all the time there is, with everything else at its own speed.
- [x] On and off from the menu, a key, the command line, and by a program.
- [x] 1MHz by itself while the 1541 is being used.
- [x] The Z80's three speeds : as a real C128's, a full 4MHz, and turbo. In the menu, and on the command line.
- [x] A profile on the board, and what is slow made faster.
- [x] **Done when** the figures are in `../limits.md`.

### 11. Real programs

- [x] Every disk in `c65-emulator/disks` : Armalyte, Bubble Bobble, Last Ninja 2, Mayhem in Monsterland, Rainbow Islands, Turrican.
- [x] The same pictures compared with VICE's `x64sc` and `x128`. (Test pictures : `tests/timing/pictures.py` and `pictures80.py`.)
- [x] Joysticks and the mouse. (A 1351, in port 1 unless the menu says otherwise. The keypad is a joystick in port 2 in C64 mode.)

### 12. Documents

- [x] A page for each component, and how to use it.

### 13. Asked for on 24th December 2026

- [x] The 1571's burst commands, so that CP/M sees one.
- [x] CP/M formats a D71 with two sides.
- [x] Changing disks in CP/M.
- [x] Copying to and from two sides, and starting from one. BASIC's LOAD by burst.
- [x] The start mode is chosen by itself : CP/M if its disk is in drive 8, otherwise C128. An option or the menu still decides.
- [x] 50Hz or 60Hz (PAL or NTSC) in the menu, and on the command line.
- [x] The debugger : names and values in two colours everywhere, as the registers are, and its columns in line.
- [x] The debugger : cycles are those in this frame.
- [x] The menu : "Speed", and its prompt centred.
- [x] The board runs its program from PSRAM, as flash was too slow for the 1541 in some builds.
- [x] 128K or 256K, in the menu and on the command line. 256K is usual.
- [x] `enhancements.md` : what a stock C128 doesn't have.
- [ ] All tried on the board.

### 14. Real programs again (the owner's two lists)

On the PC first : does a game's screen, or a demo, come up ? Then the same on the board, does it run ? The owner looks for errors by hand after that. They are done in the order of the lists, simplest first. The results are in `../validation.md`. Commercial programs are only tried if the owner has them.

PC :

- [ ] C128 : the games and demos from the TOSEC set, the C128 diagnostics, CP/M 3, and a 1571's burst commands.
- [ ] C64 : the games in `disks/`, and those the owner gives.
- [ ] Free test programs : VICE's own (CPU, CIA, VIC, SID, VDC), with Lorenz's CPU suite.

Board, the same ones. **A program must work on the PC before it is tried on the board** (the owner) :

- [x] The board starts with its program in PSRAM. (The video queue was too big for the memory left. It now fits what there is.)
- [x] The test files are on its card, in `/c128/tests`. `vice.md` there says what the short names are.
- [ ] C128 games and demos, 40 and 80 columns.
- [ ] CP/M : starting, formatting two sides, copying, changing disks.
- [ ] C64 games, with Mayhem in Monsterland and the other fast loaders at full speed.
- [ ] The test programs.
- [ ] 60Hz, the menu, and the debugger.

Not here, so not tried until they are : the Dead Test (781220) and C128 Diagnostic (785260) cartridges, and Sam's Journey. The REU isn't emulated, so nor is GEOS's use of one. MFM disks (the 1571's WD1770) aren't either.

### 15. Cartridges (asked for on 24th December 2026)

- [x] A cartridge is put in from the menu, the command line (`-cart`) or `control.py`, and taken out. The machine restarts, as they are only changed with it off.
- [x] C64 : `.crt` files, 8K, 16K and Ultimax (so the Dead Test and Diagnostic cartridges).
- [ ] C64 : banked ones : Ocean, Magic Desk, EasyFlash and others which are common.
- [ ] C128 : external function ROMs, `.bin` or `.crt`, at $8000 and $C000, started by the KERNAL.
- [x] A cartridge in a C128 starts C64 mode by itself, if it pulls EXROM or GAME low.
- [ ] Tried : the C64 diagnostic, VICE's test cartridges, and games.
- [ ] The board.

### 16. Found by testing, to be put right

In the order they will be done.

- [x] The board stopped when C64 mode started with a 1541 : its task could go to sleep before it was wanted. Now it starts every time (6 of 6), at 50 frames a second.
- [x] CIA interrupts : those of the later CIA (8521). 14 of 24 tests pass, 5 are for the older one, 4 give no verdict.
- [x] CIA interrupts : Lorenz's IRQ and NMI, and VICE's IRQ and NMI together.
- [x] Lorenz disk 3, the CIA's timers : all OK, with the disk for the newer CIA.
- [x] Lorenz disk 4 completes.
- [x] Lorenz disk 2 : CPUPORT, two unused bits which keep their value.
- [x] Scrolling judders on the board (the owner, Mayhem) : its display can be 50Hz, in step with the C128. "Display" in the menu.
- [x] Mayhem still juddered, on the PC too : the VIC's interrupt came 3 cycles early against its line number, so the picture jumped 8 pixels on some frames.
- [ ] **The owner** : does the monitor show 50Hz, and is Mayhem smooth then ? (It goes back to 60Hz by itself if not.)
- [x] The C64 Diagnostic says BAD for the KERNAL ROM and interrupt. (Interrupt : VICE says so too, without the test's plugs. KERNAL : only when drive 8 isn't a 1541, as its serial routines are then caught. It is OK with a D64 there.)
- [x] Elite : the 1541 and the C64 saw each other's changes a cycle too soon, so its loader got wrong bytes. All its bytes are right now.
- [x] Games that stop : Skate or Die (a second copy), Test Drive, Katakis and Turrican all play.
- [x] Games the test didn't start properly : The Last Ninja, Turrican II, California Games, Uridium, Wizball, Impossible Mission, Mayhem, Armalyte, Creatures 1 and 2 all play.
- [x] Cartridges that didn't start : Myth, Final Cartridge 1 and 3, Fun Play.
- [ ] Two copies that stop, where another copy plays : Skate or Die's "eoa-side1" (its drive code sends the same sector, track 3 sector 5, every time ; that sector differs from the good copy's, and VICE has not been got past its intro to compare), and Thai Boxing's thaiboxing12.d64 (its loader waits for $97 to be $FF).
- [x] The light pen's latch, SID waveform 40, and voice 3 read back. (All as VICE's 8565 and 6581.)
- [x] C128 : The Fighter, Thai Boxing.

## Put off till later

Things that would have been a question. Each says what was done meanwhile.

- **The CP/M disks** are from https://www.zimmers.net/anonftp/pub/cbm/demodisks/c128/ (the owner's link), and `../roms.md` has the links. They were in the repository until 25th December 2026, when they were taken out of it and its history, before it was made public (the owner).
