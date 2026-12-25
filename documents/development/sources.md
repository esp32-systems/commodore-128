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
| `components/vic2e` | From xemu, by way of `c65-emulator`. **GPL v2 or later**, so the whole program is |
| `components/display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `components/common/src/font.c` | The debugger's and menu's font, from the Neo6502 firmware, MIT |
| `components/storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

## Before it is made public

- There is no licence file. It has to be GPL v2 or later, because of `vic2e`. Apache 2.0 goes with version 3 of the GPL, but not with version 2.
- **The CP/M disks**, `disks/cpm*`, are in the repository because the owner asked. It hasn't been checked that they can be published.
