# Status, for an AI picking this up

Started 24th December 2026, so that another model (or person) can carry on. It stands alone : read this first, then `plans.md`, then the document for the part you are working on.

**TICK EACH BOX IN `plans.md` THE MOMENT THAT PART IS DONE, BEFORE STARTING THE NEXT.** The owner watches it, and has had to say so again. If a box is too big to be ticked soon, split it.

## What it is

An emulator of the Commodore 128 : an 8502, a Z80, 256K, the VIC-IIe, the 8568 VDC and a SID. It runs on the Olimex ESP32-P4-PC and, from the same code, on a PC with SDL3. That is what "twin" means here. It is C, with Python scripts. It is built around the structure of `/aux/claude/commander-x16`, by the same owner, Paul Robson.

## Where it is now

**It works, on the PC and the board** : C128 BASIC in 40 and 80 columns, C64 mode with a real 1541, and CP/M. All eight disks in `c65-emulator/disks` are for games that get into play on the PC. `../usage.md` is how to use it, `tests.md` what checks it, and `components/` how each part works.

## What to do next

- `plans.md` sections 14 (the owner's lists of tests), 15 (cartridges) and 16 (what the tests found), then the boxes still open in 13.
- `../validation.md` has each result. **Keep it and `plans.md` up to date as each is known**, as the owner works from them. It is only for programs from outside, not this one's own features.
- **The owner edits `validation.md` too, and deletes rows that aren't wanted. Don't put one back**, by any name. Look at `git diff` before changing or committing it. Results for those tests go in `plans.md`.
- A second SID, when the owner asks. The code is ready for it.

## Working rules

- **Keep going, and don't stop to ask** (the owner, 24th December 2026). Put issues in "Put off till later" in `plans.md`, with what was done meanwhile.
- **The 8502 has core 0**, with only what must be there. Everything that can be is on core 1. The owner wants a fast turbo.
- **The 1541 isn't emulated until C64 mode is started.** No CPU, memory or time is spent on it in C128 or Z80 mode.
- **At least one more SID will be added later** (the owner). So nothing may assume there is one : the SIDs are an array, each with its address and its side.
- Code is copied only from `/aux/claude`, and noted in `plans.md`, "What is reused". VICE and MAME are read for facts and run to compare with, never copied.
- **The Win key switches the display between the VIC and the 8568** (the owner). CP/M starts with the 8568, C128 and C64 modes with the VIC.
- **The Z80 has a full 4MHz option as well as turbo** (the owner).
- Don't change the other projects.
- Never commit, or put anywhere else, the ROMs or the games. The CP/M disks are committed, as the owner asked. **Commit to the local repository at the end of each stage** (the owner, 24th December 2026). Never push unless asked.
- **Every document is a `.md` file** (the owner, 24th December 2026).
- Documents are in short plain sentences. If something the user can see changes, change its document.
- Test what a change affects, not everything every time.

## Traps, already known from the other projects

- **The board isn't yours** (the owner, 24th December 2026). It is `/dev/ttyACM0`, and is shared with the other projects. Don't upload to it, or use it, unless the owner says so for that time. `make compile` builds for it without touching it.
- **The board's SD card has the owner's files.** This project's directory there is `/c128`. Touch nothing else.
- `control.py` uses a TCP port on the PC. Two emulators at once, and the second silently talks to the first.
- **Run VICE for longer than you think.** A 1541 loads 400 bytes a second, and a run that stops too soon leaves the last run's files to mislead you.
- `commander-x16` isn't a git repository, so there is no commit to copy from. Look at what is there.
- What the owner calls `c65-computer` is `/aux/claude/c65-emulator`.
- VICE is built : `/aux/builds/svn-mirror/vice/src/x128` and `x64sc`. MAME is `/usr/games/mame`.
- In `c65-emulator`, patched drive routines must leave the flags as the ROM's would, and must turn interrupts back on in C64 mode.
- Mayhem in Monsterland doesn't work in `c65-emulator` : its loader runs code in the drive. So it is a good test of the 1541.

## What is left

As of 24th December 2026, 23:45. All of it is committed. The PC version is built, and the board's compiles.

**Can be done on the PC :**

- **Two copies that stop**, where another copy plays : Skate or Die's "eoa-side1", and `thaiboxing12.d64`. What is known is in `plans.md`, section 16.
- **C128 external function ROMs** as cartridges : written, but the box is open as none has been tried.
- **Banked C64 cartridges** : many play. Which types have been tried, and which haven't (EasyFlash and so on), is to be listed.
- **Rows of `validation.md` that aren't ticked** : Risen from Oblivion (C128 demos : side 1 stays black, and side 2's pictures aren't checked), the rest of VICE's test programs, Crest and Oxyron's demos, and ADM-3A, PerfectWriter and PerfectCalc in CP/M.
- **Known differences from VICE** : 1 of 37 in `timing.py` (`$D012` as the last line starts), 4 of 26 in `pictures.py` (two of them VSP), 1 of 30 in `pictures80.py`.
- **The light pen at 60Hz** hasn't been compared with anything.

**Needs the board, so waits for the owner :**

- Everything since the last upload, which includes all of tonight's VIC, SID, CIA and light pen changes. It is only compiled.
- `plans.md`, sections 13 to 15 : C128 games, CP/M, C64 games with fast loaders, the test programs, 60Hz, the menu, the debugger, and cartridges.
- Whether the steadier 50Hz display helps.

**Only the owner can do :**

- Listen to a tune on both (phase 8).
- Say if the monitor shows 50Hz, and if Mayhem in Monsterland is smooth then.
- "User tested" in `validation.md` : no row is ticked yet.

**Not here, or not emulated :** GEOS 128's disks and the REU, and MFM disks.
