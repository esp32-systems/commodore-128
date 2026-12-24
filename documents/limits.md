# Limits, and what was measured

**There is no C128 yet** (24th December 2026). So the limits here are those the plan chooses. As parts are written, this changes to what is really so.

## What isn't planned

- NTSC.
- Cassette, user port, cartridges, expansion RAM, function ROMs, light pens.
- A 1571 or 1581 with its own CPU, so their burst and MFM commands are only what the KERNAL drives do.

## Where it will differ from a real C128, on purpose

- **256K of RAM, not 128K.** A program that counts on banks 2 and 3 being 0 and 1 again would go wrong.
- **Not cycle exact.** The CPU runs whole instructions. Demos that depend on every cycle won't all look right.
- **In C128 and Z80 modes nothing runs in the drive.** Units 8 to 11 are like an SD2IEC. Programs with their own fast loader, or protection that runs in the drive, don't work there.
- **The 1541 is only in C64 mode**, as unit 8, with a D64 or G64. Before that it isn't emulated at all. D71s, D81s and directories work there too, but without a CPU, by the KERNAL.
- **Turbo makes only the CPU faster.** A program that times itself by counting instructions goes wrong with it, as on any fast C64.
- **50 frames a second on a 60Hz display** : on the board one frame in five is shown twice.
- **One picture at a time**, 40 or 80 columns, where a real one has two monitors.

## Measured before, in the other projects

What this can be expected to be like. **None of it is from this emulator.**

| On the board | |
| --- | --- |
| `commander-x16`'s 65C02, flat out in its finished machine | 11.3 to 20.9MHz |
| `c65-emulator`'s 4510, in turbo | 9.3MHz in a demo, 19.7MHz in BASIC |
| `spec-next`'s Z80, flat out | 7 to 9 times 3.5MHz |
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
| 8502 in turbo, BASIC, 80 columns | **17.7MHz** | 87% | 11% |
| Z80 in turbo, CP/M starting | **32.5MHz** | 87% | |

- Turbo leaves 12% of each frame for USB, the control link and so on.
- In turbo the VIC doesn't stop the CPU at bad lines or for sprites. Programs that count cycles don't work in it.
