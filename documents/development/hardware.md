# The hardware

What the Commodore 128 has, as this emulator needs it. Bits are written 7 to 0. **Checked** means read in VICE 3.11's source (`/aux/builds/svn-mirror/vice/src/c128`) on 24th December 2026, as a fact and not copied. The rest is from general knowledge of the machine, and is to be checked against VICE as each part is written.

## Timing (PAL)

| | |
| --- | --- |
| VIC and 8502 at 1MHz | 985,248Hz (checked) |
| A line | 63 cycles (checked), 126 at 2MHz |
| A frame | 312 lines, 19,656 cycles : 50.12 a second |
| Z80 | 4MHz, but it only gets the bus for half of each cycle, so about 2MHz |
| 1541 | 1,000,000Hz, 300 turns a minute, so 200,000 cycles a turn |
| CIA time of day | 50Hz |
| VDC | 16MHz dot clock, and its own frame, not joined to the VIC's |

## The CPUs

- **8502** : an NMOS 6502, with every undocumented instruction, and an I/O port at `$0000` and `$0001`. It runs at 1 or 2MHz (`$D030` bit 0). At 2MHz the VIC can't fetch, so the 40 column picture is rubbish, and programs turn it off.
- **Z80** : it has the machine at reset, runs the short program at the start of its ROM, and hands over by the MMU's mode register. Only one CPU runs at once.
- **The 1541's** : a plain 6502 at 1MHz. The same instructions, no port.

| `$0001` | |
| --- | --- |
| 0 | LORAM. C128 mode : which colour RAM the CPU sees |
| 1 | HIRAM. C128 mode : which colour RAM the VIC sees |
| 2 | CHAREN. C128 mode : 0 puts the character ROM where the VIC looks |
| 3-5 | Cassette |
| 6 | Caps Lock (ASCII/DIN), read |

## Memory

**256K, in four banks of 64K.** A real C128 has 128K in two, and ignores the upper bank bit of the 8722. Here it is used, so banks 2 and 3 are real, where a real one sees 0 and 1 again. The ROMs only use 0 and 1. Colour RAM is two banks of 1K, of 4 bits.

### ROM

| File, in `vice/data/C128` | Size | Where | SHA-1 starts |
| --- | --- | --- | --- |
| `basiclo-318018-04.bin` | 16K | `$4000` | `d53a7884` |
| `basichi-318019-04.bin` | 16K | `$8000`, with the monitor at `$B000` | `c4fb4a71` |
| `kernal-318020-05.bin` | 16K | `$C000` editor, `$D000` the Z80's, `$E000` KERNAL | `ceb6e1a1` |
| `chargen-390059-01.bin` | 8K | `$D000` : the C64's 4K, then the C128's | `29ed066d` |
| `basic64-901226-01.bin` | 8K | `$A000`, C64 mode | `79015323` |
| `kernal64-901227-03.bin` | 8K | `$E000`, C64 mode | `1d503e56` |
| `DRIVES/dos1541-325302-01+901229-05.bin` | 16K | `$C000`, in the 1541 | `ab16f569` |

The C128's are those VICE uses for the international machine (checked).

### The MMU

At `$D500`-`$D50B` when I/O is there, and `$FF00`-`$FF04` always, in C128 mode.

| | | |
| --- | --- | --- |
| `$D500` | CR | 7-6 RAM bank, 5-4 `$C000`-`$FFFF`, 3-2 `$8000`-`$BFFF`, 1 `$4000`-`$7FFF` (0 ROM, 1 RAM), 0 `$D000` (0 I/O, 1 as bits 5-4). The two bit fields : 0 ROM, 1 internal function ROM, 2 external, 3 RAM |
| `$D501`-`$D504` | PCRA-PCRD | Four configurations, kept |
| `$D505` | MCR | 7 the 40/80 key, 6 C64 mode, 5 EXROM, 4 GAME, 3 fast serial direction, 0 the CPU : 1 is the 8502, 0 the Z80. Bits 5 and 4 are set on a write (checked) |
| `$D506` | RCR | 7-6 the VIC's RAM bank, 3 common RAM at the top, 2 at the bottom, 1-0 its size : 1K, 4K, 8K, 16K |
| `$D507`, `$D508` | P0L, P0H | Where page 0 is : P0H bits 1-0 are the bank. **The high byte is kept until the low one is written** (checked) |
| `$D509`, `$D50A` | P1L, P1H | The same, for page 1 |
| `$D50B` | VR | 7-4 banks of 64K (4 here, 2 in a real one), 3-0 version (0) |
| `$FF00` | | CR again |
| `$FF01`-`$FF04` | | Read, PCRA-PCRD. Written, whatever the value, that one is put in CR (checked) |

- Moving a page also swaps it : the page that page 0 went to is seen at page 0's old place.
- Setting MCR bit 6 starts C64 mode, and only a reset ends it. The MMU is then gone, and pages 0 and 1 are where a C64 has them (checked).

### Input and output, `$D000`-`$DFFF`

| | |
| --- | --- |
| `$D000` | VIC-IIe. `$D02F` is three more keyboard lines, `$D030` bit 0 is 2MHz |
| `$D400` | SID |
| `$D500` | MMU. C64 mode : the SID again |
| `$D600`, `$D601` | VDC : its register number and status, and the register |
| `$D800` | Colour RAM |
| `$DC00`, `$DD00` | CIA 1 and 2 |
| `$DE00`, `$DF00` | Expansion |

### The Z80's memory

As the 8502's, but : in bank 0, `$0000`-`$0FFF` reads its ROM (the KERNAL file's `$D000`-`$DFFF`), and a write there goes to the RAM (checked). `$1000`-`$13FF` is the colour RAM, when I/O is on. The chips are reached by `IN` and `OUT`, at the same addresses as the 8502's.

## The VIC-IIe

- 47 registers of the VIC-II's, then `$D02F` and `$D030`.
- A bad line is one from `$30` to `$F7` whose low three bits are YSCROLL, with the display on. The VIC then takes 40 cycles or so from the CPU. Each sprite on a line takes 2, and a few to start.
- The raster's flag stays until `$D019` is written, and writing `$D01A` acts at once. (`c65-emulator` : Rainbow Islands needs both.)
- A sprite starts on the line of its Y, then shows all its rows, whatever is then done to its Y or enable bit. Multiplexers need it.
- The VIC sees 16K, chosen by CIA 2, in the RAM bank that RCR chooses. In banks 0 and 2 the character ROM is at `$1000`.

## The VDC (8568)

The C128D's later chip, not the 8563. It has 64K, one more register (37), and a different version number in its status : that number is still to be checked. Its RAM isn't in the CPU's memory. `$D600` is written with a register's number, and read as status : 7 ready, 6 light pen, 5 vertical blank, 2-0 version. `$D601` is that register.

| Registers | |
| --- | --- |
| 0-9 | Timing, as a 6845 : 1 columns shown, 6 rows shown, 9 lines in a character |
| 10, 11, 14, 15 | The cursor's lines and mode, and where it is |
| 12, 13 | The screen's address |
| 18, 19 | The address to read or write, which steps after each |
| 20, 21 | The attributes' address |
| 24 | 7 copy (not fill), 6 reverse the screen, 5 blink rate, 4-0 vertical scroll |
| 25 | 7 bitmap, 6 attributes on, 5 semigraphics, 4 double width, 3-0 horizontal scroll |
| 26 | Foreground and background colours |
| 27 | Added to the address after each row |
| 28 | 7-5 the characters' address, 4 the RAM is 64K |
| 29 | The underline's line |
| 30 | How many bytes to copy or fill. Writing it starts it |
| 31 | The byte at 18, 19 |
| 32, 33 | Where a copy is from |
| 37 | The 8568's only : the polarity of its sync signals |

An attribute : 7 the other character set, 6 reverse, 5 underline, 4 blink, 3-0 colour (red, green, blue, bright).

## The 1541

| | |
| --- | --- |
| `$0000`-`$07FF` | RAM |
| `$1800` | 6522, the serial bus. Port B : 7 ATN in, 6-5 the unit, 4 ATN acknowledge, 3 CLOCK out, 2 CLOCK in, 1 DATA out, 0 DATA in. CA1 is ATN |
| `$1C00` | 6522, the disk. Port B : 7 sync (0 is yes), 6-5 speed, 4 not write protected, 3 the light, 2 the motor, 1-0 the head's stepper. Port A : the byte. CA1 a byte is ready, which also sets the CPU's V flag. CA2 allows that. CB2 reading or writing |
| `$C000`-`$FFFF` | ROM |

| Tracks | Sectors | Cycles a byte |
| --- | --- | --- |
| 1-17 | 21 | 26 |
| 18-24 | 19 | 28 |
| 25-30 | 18 | 30 |
| 31-35 | 17 | 32 |

The bus's lines are low if any device pulls them. DATA is also pulled by the 1541's own logic when ATN and its acknowledge disagree.

## The board

Olimex ESP32-P4-PC : two RISC-V cores at 360MHz, 768K of internal RAM (about 570K free), 32MB of slower PSRAM, 1280 x 720 at 60Hz. `/aux/claude/c65-emulator/documents/hardware.md` has it in full.

- What runs often is in internal RAM (`KEEPINRAM`). The instruction cache is small, so smaller code has been faster.
- Large arrays go on the heap, not in static memory, or it fails while starting.
- The picture : the VIC's 384 x 240 is scaled by 3 to 1152 x 720, so it has 20 lines of border above and below. The VDC's 640 x 200 is 2 across and 3 down, 1280 x 600.
