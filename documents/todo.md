# To do

Outstanding work only. **When something is done, take it out of here**, and tick its box in `development/plans.md` if it has one. Results of tests go in `validation.md`. As of 25th December 2026.

## On the PC

### Faults

- **Skate or Die, the "eoa-side1" copy**, stops in its loader. Its drive code sends track 3 sector 5 every time. It may be a bad copy, as another plays.
- **Thai Boxing, `thaiboxing12.d64`**, stops : its loader waits for `$97` to be `$FF`. Another copy plays.
- **Risen from Oblivion, side 1** (C128 demo) stays black, in the KERNAL's serial code. It probably needs a real drive, which C128 mode doesn't have.

### Differences from VICE

- `timing.py`, 1 of 37 : `$D012` is a cycle out as the last line starts.
- `pictures.py`, 4 of 26. Two of them are VSP.
- `pictures80.py`, 1 of 30 : 4 pixels at the right edge of a scrolled bitmap.

### Cartridges

- C128 external function ROMs : written, but none has been tried.
- Banked C64 cartridges : list which types have been tried, and try the others (EasyFlash and so on).
- VICE's test cartridges.
- Final Cartridge 3 : its menus.

### Not tested yet

- The rest of VICE's test programs.
- DesTestFull and DesTestKernal : their later screens aren't understood.
- Crest and Oxyron's demos.
- Risen from Oblivion, side 2 : its pictures haven't been checked.
- CP/M : ADM-3A, PerfectWriter and PerfectCalc.
- SpeedScript 128 : saving, printing and long documents.
- The light pen at 60Hz hasn't been compared with anything.

## On the board

**Only when the owner says that it can be used.**

- The ROMs, which are now read from `/roms/c128/` on the SD card : starting with them, the list when one is missing, and `control.py roms`. Then the speed again, as the 1541's ROM is now in PSRAM.
- Upload the latest version. The latest VIC, SID, CIA and light pen changes have only been compiled for it.
- See if the steadier 50Hz display helps.
- C128 games and demos, in 40 and 80 columns.
- CP/M : starting, formatting two sides, copying, and changing disks.
- C64 games, with Mayhem in Monsterland and the other fast loaders at full speed.
- The test programs.
- Cartridges.
- 60Hz, the menu, and the debugger.

## For the owner

- Listen to a tune on both the PC and the board.
- Does the monitor show 50Hz, and is Mayhem in Monsterland smooth then ?
- "User tested" in `validation.md` : no row is ticked yet.
- **Before the repository is made public** : a licence file, and whether the CP/M disks can be published. See `development/sources.md`.

## Waiting for something

- GEOS 128 : its disks aren't here.
- The Dead Test (781220) and C128 Diagnostic (785260) cartridges, and Sam's Journey : not here.
- A second SID : when the owner asks. The code is ready for it.

What isn't planned at all (the REU, MFM disks and so on) is in `limits.md`.
