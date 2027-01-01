# Changes

What has changed, newest first.

## 1st January 2027 : version 1.6

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.5

- **On the SD card, everything but the ROMs is in `/software/commodore-128`**, which was `/commodore-128`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/commodore-128`.
- **Loud sounds no longer distort.** Three loud voices on a SID were more than 16 bits, so their tops were cut off. Everything is half as loud, so turn the volume up. Found in the Commodore 65 emulator, by comparing with MAME's SID and VICE's reSID.
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.4

- **Reset is turning it off and on**, so nothing of the last game is left in RAM. In C64 mode, one that had put its own start at `$8000` was started again. The test is `source/tests/restart.py`.

## 29th December 2026 : version 1.3

- **On the SD card, the ROMs go in `/systems/roms/commodore-128`**, which were in `/roms`. **Everything else is in `/commodore-128`**, which was `/c128`. Move yours, or it won't find them.
- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.
- **The menu's lists start in `/commodore-128`**, if it is there and nothing has been chosen yet, and not at the top of the card.
- **The lists of files show everything.** What can't be used here is grey, after the rest.

From the Commodore 64 emulator, which was compared with VICE more closely :

- **The CIAs' serial register takes as long as it should to send**, by timer A, with its interrupt in the right cycle. It was sent at once. In C128 mode with a real 1541, the C128 tutorial stopped at its title because of that.
- **The scroll register (`$D016`) can change in the middle of a line** without spoiling the character it is in. The side borders open where they should.
- **A picture moved across by a late bad line (VSP, FLI)** has the right first line, and the right rubbish at its left.
- **`$D012` is right in the cycle that line 0 starts.**
- **The picture no longer jumps by 8 lines when a program changes the VIC just as a bad line ends**, as Turrican 2 does for its title.
- **On the board, the CPU no longer waits for the 1541 on the other core** each time a program reads `$DD00`. It runs the drive itself, so fewer frames are late.
- **The light pen is right at 60Hz.**
- **Sprites that end just before a bad line no longer hold the CPU up on the next line as well.** Creatures noticed, and stopped at a blue screen after its title.
- **What is read where there is nothing** (`$DE00` to `$DFFF`, and the top half of colour RAM) is what the VIC has just fetched, not `$FF`. Rock'n Wrestle needs it.
- **Quick LOAD leaves a file that takes over the STOP vector to the KERNAL**, as F-14 Tomcat does to start itself.
- **An Action Replay stays as it was left** when a program turns its register off.
- **`STA` with an index reads the address before it writes to it**, which clears a CIA's flags. Pool Billard needs it.
- **An instruction can end in the VIC's registers**, as one at `$CFFF` does.

## 28th December 2026 : version 1.2

- **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift, on a board that has the launcher.
- The mouse's right button is the right one. It was the middle one.
- **`control.py` is the same in every one of these emulators.** What is only for this one is in `machine.py`, beside it. All the commands are in `documents/control.md`. Some have changed : `run` takes its frames in decimal. It can `try` a file from the PC, and `shot` takes PNG or PPM.
- **The debugger's keys are the same in every one of these emulators.** Up and Down move its memory, and Escape runs it. They are all in `documents/usage.md`.

## 26th December 2026 : version 1.1

- **Cartridges are as the real ones** in three things that a test of every type found : Ocean's 8K files are 16K, with the bank in both halves ; Super Games' register locks when it is on too ; Simons' BASIC starts with all 16K. A C128's function ROMs have been tried, and work.
- **Relative files.** `OPEN2,8,2,"NAME,L,"+CHR$(50)` makes one with records of 50 bytes, and the drive's `P` command goes to a record. They work in `.d64`, `.d71` and `.d81` images, as the real drives have them, and in directories, as `.rel` files (a byte with the records' length, then the records).
- **The board's green LED flashes while something loads.**
- **The VIA's timer 1 doesn't go off again after a one shot** if free running is turned on later, until the timer is written. The Oric's ROM showed it.
- **LOAD from the 1541 is quick** in C64 mode : the drive finds the file and opens it, and the rest is copied from the D64 in no time. "The 1541 loads" in the menu, and `-slowdrive`, make it a real one's speed.
- **Everything can run flat out while the 1541 is used** ("Quick, flat out"), for games with their own loaders.
- **The first joystick can have both ports** ("First joystick" in the menu). If there is a second gamepad, each has its own.
- **In a list of files, a letter goes to the first name that starts with it**, and again to the next.

## 25th December 2026

### C128 mode can have a real 1541

- "C128 mode's drive 8" in the menu, or `-realdrive`. It is off unless chosen, as it is slow. **GEOS 128 works with it**, in 40 and 80 columns, on the PC. It hasn't been tried on the board.
- The menu has a blank line fewer, to make room, and it won't build if it is too long.

### GitHub builds it

- A Linux version, a Windows one, and a file for the board, on each push, and a release for each tag. `github.md`.
- The Windows version draws the same picture as the Linux one.
- It has a licence, GPL version 3, and says which parts are from xemu.

### The ROMs, on the board

- Tried on the board : it lists what is missing, waits, and starts when they are sent. BASIC, C64 mode at full speed (24% of core 0), and CP/M all start.
- The C128 takes its memory before the ROMs are waited for (`C128Initialise()`, then `C128SetROMs()`). By afterwards the network and USB had broken up the internal memory, and there was nowhere for 64K. ROMs are loaded into PSRAM for the same reason.

### The leftovers

- `--help` lists the options (`help.txt`), and `sources.md` says where things came from.
- Private functions have an underscore, comments are in column 85, and the Z80's own debugger, which was never built, is gone : `cpu6502/debugger` is for both CPUs.

### ROMs are files on the SD card

- They aren't built in. Each is a file in `/roms/c128/`, read when it starts (`components/roms`). It lists any that are missing, and waits. `../roms.md`.
- `getroms.py` fetches them, and `control.py roms` sends them to the board.

## 24th December 2026

- **The light pen's latch works** : `$D013`, `$D014` and its interrupt. Its pin is port 1's fire button, so that sets it, as on a real one.
- **The SID's pulse comes a cycle late**, as the chip's does. A voice with no waveform keeps what it last put out for a while, then fades. Both are seen by a program that reads voice 3.
- `timing.py` compares with VICE's 8565, the newer VIC, which is closer to a C128's. It has 3 tests of the light pen.
- **Coma Light 13** runs, on both sides. For it :
  - A sprite's rows are counted as the chip counts them, so writing `$D017` can hold, repeat or disturb a row.
  - A line that is a bad one only until just before the fetch turns the display on, though nothing is fetched.
  - Cancelling a bad line no longer cancels the sprites' stop beside it.
  - A write that sprites have held up into the next line comes after the VIC has ended the line, not before.
  - The gap at the left when scrolled has the colours of the last character of the line before.
  - Changing the 1541's disk covers the light twice, for the old disk coming out and the new one going in.
- **The board's 50Hz display should be steadier.** Its lines are now a whole number of the DSI link's clocks, and it is 50.10Hz. The owner saw the display glitch now and then on the Flare One, and says that the same change made it better. It hasn't been tried here on the board.
- **The board's display can be 50Hz**, in step with the C128, so scrolling is smooth. In the menu. It goes back by itself if it can't be seen.
- **Edge of Disgrace's second side goes on.** Writing $D011 in time to stop the next line being a bad one works with sprites on too.
- **Comaland runs.** A CIA 2 pin that is an input pulls its serial bus line low, as some loaders use only $DD02.
- **The CIA's timers pass all of Lorenz's tests.** They can count CNT's pulses (there are none), put their outputs on port B, and stop, load and go past 0 in the right cycle.
- **Zaxxon's scenery is right.** Its cartridge changes bank by where it is read, and instructions now count.
- **Cartridges.** Fun Play plays, and Final Cartridge 1 and 3 start. Writes to the SID's mirrors at $D500 no longer change a cartridge's bank, and Fun Play's banks are in the right order.
- **Solitaire 128 plays.** In C128 mode, a file name can be padded with shifted spaces, as the directory's are.
- A D64 or D71's directory is always read from track 18, sector 1, as a 1541 does, whatever the disk's header says. One copy of Thai Boxing 128 seemed empty.
- **Impossible Mission plays.** The 8502 can run instructions kept in the chips' registers ($D000-$DFFF), read from the chip as it runs them. It ran what was in the RAM underneath. This needs a new upload to the board, not done yet.
- **Elite loads.** The 1541 and the C64 saw each other's changes to the serial bus a cycle too soon, so its fast loader got wrong bytes.
- **Mayhem in Monsterland scrolls evenly.** The VIC's interrupt was 3 cycles early against its line number.
- **Interrupts after `SEI`, `CLI` and `PLP`**, and an NMI which takes over an IRQ, are as a real 6502's.
- **The SD card can be read in C64 mode on the board.** The video queue had taken the memory its driver needs.
- **80 columns lost the edges of the first and last letters** on the board, if the frame buffer was not lined up in memory. It always is now.
- **C64 mode stopped the board** when it started with a 1541 : a race between the cores. Put right. So is "Not enough memory" at the start.
- **128K or 256K**, in the menu or by `-128k`.
- **The CIAs' interrupts are the later chip's (8521).** The CPU sees one a cycle before an instruction's last, a taken branch sooner, and one taken back too late still happens.
- **Cartridges** : `.crt`, `.bin` and `.rom`, from the menu, `-cart` or `control.py cart`.
- **Code can run in the VIC's registers**, which DesTestMax does.
- **50Hz or 60Hz** (PAL or NTSC), and the start mode chosen by itself.
- **The 1571's burst commands** : CP/M formats, copies to and starts from a two sided D71.
- **The board runs its program from PSRAM.** From flash, the 1541 was too slow in some builds.
- **The debugger** has two colours and lines up. Its cycles are those in this frame.
- `control.py joy` moves a joystick. `validation.md` and `enhancements.md` are new, and the documents for development are in `development/`.
- **Documents** : `usage.md`, `tests.md`, and a page for each component.
- **A 1351 mouse**, in port 1 unless the menu says otherwise.
- **A CIA's interrupt stays until it is read.** Bubble Mania ended in BASIC without that.
- **CP/M** formats disks and copies files. The RAM under the 8502's port was being overwritten, which stopped `FORMAT`.
- **`-z80 <file>`** runs a program without CP/M. ZEXDOC is all right.
- **The 8568** has bitmaps, scrolling, and other widths of character.
- **The 1541 takes a third less time.** Fast loaders had run at 0.6 of the right speed on the board.
- **The VIC, compared with VICE** : FLI, FLD, open borders, and colours changed in a line.
- C64 mode with a real 1541, the SID, turbo, the menu and settings, and all three starting modes.
- **Phase 1 is done.** The 8502 and Z80 run in the C128's memory, with 256K, on the PC and the board.
- The project was started : `plans.md`, `hardware.md`, `limits.md`, `aistatus.md`, and this. The framework is copied from `commander-x16`.
