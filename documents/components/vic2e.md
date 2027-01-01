# shared/parts/vic-iie : the VIC-IIe

- `vic.c` has the registers, and works on core 0. At cycle 17 it gets what a line shows, and at the end its sprites. That goes in a `VICLINE`, with registers changed in the line, each with where.
- `vic_draw.c` turns a `VICLINE` into 384 pixels, on core 1. A line the same as last frame's isn't drawn again.

Collisions need the line drawn, so are only looked for in the frames after a program reads `$D01E` or `$D01F`, and on core 0.

A bad line can begin late, when `$D011` is written in the middle of one. That is what FLI and VSP use : the first characters are rubbish, and the row isn't begun again.

`$D02F` is the C128's three more keyboard rows, and `$D030` its 2MHz bit.
