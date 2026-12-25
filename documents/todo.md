# To do

Outstanding work only. **When something is done, take it out of here**, and tick its box in `development/plans.md` if it has one. Results of tests go in `validation.md`. As of 25th December 2026.

## On the PC

### Faults

- **Skate or Die, the "eoa-side1" copy**, stops in its loader. Its drive code sends track 3 sector 5 every time. It may be a bad copy, as another plays.
- **Thai Boxing, `thaiboxing12.d64`**, stops : its loader waits for `$97` to be `$FF`. Another copy plays.
- **Risen from Oblivion, side 1** (C128 demo) stays black, in the KERNAL's serial code. It probably needs a real drive. C128 mode can have one now (`-realdrive`), but it hasn't been tried with it.

### Differences from VICE

- `timing.py`, 1 of 37 : `$D012` is a cycle out as the last line starts.
- `pictures.py`, 4 of 26. Two of them are VSP.
- `pictures80.py`, 1 of 30 : 4 pixels at the right edge of a scrolled bitmap.

### Cartridges

- C128 external function ROMs : written, but none has been tried.
- Banked C64 cartridges : list which types have been tried, and try the others (EasyFlash and so on).
- Final Cartridge 3 : its menus.

## On the board

**Only when the owner says that it can be used.**

- The latest VIC, SID, CIA and light pen changes, in programs. (The latest version is on it, 25th December 2026 : BASIC, C64 mode and CP/M start.)
- See if the steadier 50Hz display helps.
- CP/M : starting, formatting two sides, copying, and changing disks.
- C64 games, with Mayhem in Monsterland and the other fast loaders at full speed.
- Cartridges.
- 60Hz, the menu, and the debugger.

## For the owner

- Listen to a tune on both the PC and the board.
- Does the monitor show 50Hz, and is Mayhem in Monsterland smooth then ?
- "User tested" in `validation.md` : no row is ticked yet.
- **Before the repository is made public** : whether the CP/M disks can be published. See `development/sources.md`.

## Waiting for something

- A second SID : when the owner asks. The code is ready for it.

What isn't planned at all (the REU, MFM disks and so on) is in `limits.md`.
