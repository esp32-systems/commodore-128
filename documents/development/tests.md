# The tests

All need the PC version built first (`make emulator` in `source/c128`), and run on the PC. None needs the board.

| | Against | How long | |
| --- | --- | --- | --- |
| `make -C source/components/c128/test test` | Itself | Seconds | The memory map : 1.2 million reads and writes |
| `source/tests/restart.py` | What is on after it | Seconds | Reset leaves nothing of the last game in RAM |
| `make -C source/shared/parts/sid/test test` | Worked out | Seconds | Frequencies, envelopes, the ADSR bug |
| `make -C source/shared/parts/6502/test test` | Tests for each opcode | Seconds | The 6502 |
| `source/tests/z80/zexdoc.py` | A real Z80's results | 6 minutes | ZEXDOC's 67 tests, eight at once. Needs `disks/z80/zexdoc.com` |
| `source/tests/timing/timing.py` | VICE's `x64sc` | 5 seconds | Chips, read at every cycle after something starts |
| `source/tests/cartridges/cartridges.py` | VICE's `x64sc` and `x128` | 15 seconds | Each type of banked cartridge, and a function ROM, made by it. Give it the ROMs' directory |
| `source/tests/timing/pictures.py` | VICE's `x64sc` | 6 seconds | The VIC's picture, each pixel |
| `source/tests/timing/pictures80.py` | VICE's `x128` | 10 seconds | The 8568's picture, each pixel |

`timing.py` and `pictures.py` take `-ntsc`, for 60Hz, and `EMULATOR` in the environment can be another program with a C64 mode, such as `commodore-65`'s. The last three take part of a test's name, to run only those. `pictures` can keep what it drew, with `-k <directory>`. What is still different is in `../limits.md`.

`source/tests/sanity` measures the CPUs alone on the board.
