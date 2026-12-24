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

Not measured yet.
