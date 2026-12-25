# Sources

Where the facts in the emulator came from, and what was copied from where. **No code was copied from any source in the first table** : they were read to find out what the machine does, or run to compare with.

| Source | What was taken from it |
| --- | --- |
| VICE 3.11's source (`/aux/builds/svn-mirror/vice`) | The C128's memory map, MMU, VDC and timing. `hardware.md` says which facts were checked in it |
| VICE's `x64sc` and `x128` | Run, to compare with, by `tests/timing` |

What the ROMs are, and where they are from, is in `../roms.md`. They are not free to publish, and aren't in the repository.

## Code from elsewhere

`plans.md`, "What is reused", has each part that came from another of the owner's projects, with its commit. These have parts that others wrote :

| | |
| --- | --- |
| `components/c128/src/c128_keyboard.c`, `components/cpu6502` (`m65_execute.h`, `m65_state.c`) | Partly from xemu, by LGB, by way of `c65-emulator`. **GPL v2 or later**, so the whole program is GPL |
| `components/vic2e` | What it does started from xemu's, the same way, but almost none of the code is left |
| `components/display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `components/common/src/font.c` | The debugger's and menu's font, from the Neo6502 firmware, MIT |
| `components/storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

## The licence

**GPL version 3** (`LICENSE`), with the parts by others in `NOTICE`. The owner would have liked MIT, but it can't be while there is code from xemu (25th December 2026). Version 3, as Apache 2.0 doesn't go with version 2.

The code was compared with each file in `c65-emulator` that says it is from xemu, by its words, and by its shape with the names taken out. The CIA, SID, VIC-II, 8568 and Z80 have none that matters. The two parts in the table do : about a quarter of the keyboard's, and nearly half of the 6502's table of cycles.

## Before it is made public

- **The CP/M disks**, `disks/cpm*`, are in the repository because the owner asked. It hasn't been checked that they can be published.
