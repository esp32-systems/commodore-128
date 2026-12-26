# Limits, and what was measured

What it doesn't do, what differs, and how fast it is. All as of 24th December 2026.

## What isn't planned

- Cassette, user port, expansion RAM, internal function ROMs, light pens. Cartridges : no freeze buttons, and an EasyFlash can't be written.
- A 1571 or 1581 with its own CPU, so MFM disks can't be read.

## Where it will differ from a real C128, on purpose

- **256K of RAM, not 128K.** A program that counts on banks 2 and 3 being 0 and 1 again would go wrong. The menu can make it 128K.
- **Nearly cycle exact, not quite.** The differences found are listed below. Some demos won't look right.
- **In C128 and Z80 modes nothing runs in the drive**, unless the menu's "C128 mode's drive 8" is "A 1541". Units 8 to 11 are like an SD2IEC. Programs with their own fast loader, or protection that runs in the drive, need that. CP/M never has it.
- **The 1541 is in C64 mode, and in C128 mode if asked for**, as unit 8, with a D64 or G64. Otherwise it isn't emulated at all. With it, drives 9 to 11 aren't there. D71s, D81s and directories work there too, but without a CPU, by the KERNAL.
- **Turbo makes only the CPU faster.** A program that times itself by counting instructions goes wrong with it, as on any fast C64.
- **50 frames a second on a 60Hz display** : on the board one frame in five is shown twice, so scrolling judders. "Display" in the menu makes it 50Hz, if the monitor can.
- **One picture at a time**, 40 or 80 columns, where a real one has two monitors.

## Measured before, in the other projects

What this can be expected to be like. **None of it is from this emulator.**

| On the board | |
| --- | --- |
| `commander-x16`'s 65C02, flat out in its finished machine | 11.3 to 20.9MHz |
| `c65-emulator`'s 4510, in turbo | 9.3MHz in a demo, 19.7MHz in BASIC |
| `spectrum-next`'s Z80, flat out | 7 to 9 times 3.5MHz |
| Drawing a 640 x 480 picture of text, on core 1 | 13.0ms |

## Phase 1 : is it fast enough?

**Yes.** Measured on the board on 24th December 2026, by `source/tests/sanity`. The display was on, nothing was drawn, and there were no chips. "Stopped" is every 126 cycles, a line at 2MHz.

| | Flat out | Stopped at each line | Of core 0, stopped |
| --- | --- | --- | --- |
| Dormann's test (passes) | 21.1MHz | | |
| 8502 : ordinary code | 23.3MHz | 22.0MHz | 9% at 2MHz |
| 8502 : 16K of ROM with no loops | 20.7MHz | 19.7MHz | 10% |
| 8502 : changing the MMU's configuration every 10 cycles or so | 15.1MHz | 14.3MHz | 13% |
| 8502 : page 0 moved | 9.4MHz | 9.1MHz | 21% |
| Z80 : ordinary code | 65.0MHz | 53.6MHz | 7% at 4MHz |

- **So turbo can be about 9 to 20MHz for the 8502**, less what the chips take. The Z80's can be more than 40MHz.
- The board's results are the same as the PC's : sums of all 256K, after the same cycles.
- The 8502 is 36K, in internal RAM. The Z80 is 95K, too big for that, so it runs from flash.
- Code in a moved page 0 or 1 isn't found where it was moved to. Only data is.

## The whole machine, on the board

Measured by `control.py cores` on 24th December 2026, with every frame at the right speed (50.1 a second).

| | The CPU | Core 0 | Core 1 |
| --- | --- | --- | --- |
| BASIC waiting, 40 columns | 1MHz | 15% | 4% |
| CP/M, 80 columns | 2MHz (a real Z80's share) | 16% | 15% |
| 8502 in turbo, BASIC, 80 columns | **15.8MHz** | 91% | 32% (sound is 19%) |
| C64 mode, a fast loader in the 1541 | 1MHz | 68% | 75% : the 1541 is 51% |
| Z80 in turbo, CP/M starting | **32.5MHz** | 87% | |

- Turbo leaves 5% of each frame for USB, the control link and so on.
- In turbo the VIC doesn't stop the CPU at bad lines or for sprites. Programs that count cycles don't work in it.

## The VIC and CIAs, compared with VICE

`source/tests/timing/timing.py` reads chips at every cycle after something starts, here and in VICE's `x64sc` with an 8565. 36 of its
37 tests are exactly the same. In the other, `$D012` is 1 cycle out as the last line starts. `pictures.py` compares the picture : 22 of 26 are the same, pixel for pixel.

- The CIAs are the later ones (8521), as a C128D with an 8568 has. Tests written for the 6526 fail.
- The light pen's X is the newer VIC's, 1 less than a 6569's. A test written for the 6569 fails. At 60Hz it hasn't been compared.
- Code can't run inside a CIA's registers, as two of Lorenz's tests do.
- A timer stopped at the moment it goes past 0 can be 1 out.
- The scroll register (`$D016`) changed in the middle of a character is wrong for that character.
- A picture moved across by a late bad line (VSP) has the wrong first line, and up to 3 wrong characters in the first row.
- At 2MHz, or with the Z80, the CPU is stopped at the end of an instruction, not in the middle.
- At 2MHz the VIC's picture is drawn as usual. A real one shows rubbish.

## The drives

- C128 mode catches the KERNAL's serial routines, unless it is given a 1541. A program with its own fast loader needs that. In C64 mode there
  is a real 1541 for a D64 or G64 in drive 8, and they do.
- When the KERNAL's routines are caught, its ROM reads differently in 8 places, so a program that adds it up says that it is bad. The
  C64 Diagnostic does, unless there is a D64 or G64 in drive 8.
- C128 mode : no relative files. The 1571's burst commands work, but not for MFM disks. `M-R` only answers enough to look like a 1571. `B-A` and `B-F` do
  nothing.
- A real 1541 is as slow as it was : about 400 bytes a second. LOAD isn't, in C64 mode, from a D64 : Bubble Bobble takes 1.7 seconds on the board, where it took over 72. Games' own loaders are still slow. "Quick, flat out" is only 1.6 times as fast on the board while the 1541 works, as that is a whole computer too (4.6 times when it doesn't). The menu can turn the 1541 off.
- The 1541 is only unit 8. Its disk is saved a second after it was last written to.

## The SID

- Mixed waveforms are worked out, not measured from a chip, so they are only something like.
- Voice 3, read by a program, doesn't have its sync or ring modulation from voice 2.
- The filter is a usual 6581's. They were all different.
- Sound is about 36ms behind the picture.

## The 8568

`source/tests/timing/pictures80.py` compares its picture with VICE's `x128` : 29 of 30 are the same, pixel for pixel. The
other has 4 pixels at the right edge of a scrolled bitmap that VICE fills and this leaves as background.

- The picture is drawn once a frame, so changes in the middle of one aren't seen.
- It is always in the middle of the display, wherever the timing registers would put it.
- It is always ready. A real one makes the program wait.
