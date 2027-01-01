# ROMs

The C128 needs seven. None is in the repository, or built in.

## Where they go

**`/systems/roms/commodore-128/` on the SD card**, each as a file of its own, with the name it has below. Download them, make the two directories, and put them there. There is nothing to build or join.

- If any is missing, or is the wrong size, the display lists it. It starts by itself when they are all there.
- Or fetch them on the PC (below), and send them to a board that is running, even one that is waiting for them : `python3 source/scripts/control.py roms`.
- **On the PC** the "SD card" is the `-storage` directory, so it is `systems/roms/commodore-128/` in that. If they aren't there, `build/roms/commodore-128/`, beside the program, is looked in. That is where `getroms.py` puts them.

## What is needed

| File | Bytes | What it is | SHA-256 |
| --- | --- | --- | --- |
| `basiclo-318018-04.bin` | 16384 | BASIC 7.0, low | `ccb0d516219f12857fef3ae7409fff072e47b9480d7eafb5eea7e0b188c958f5` |
| `basichi-318019-04.bin` | 16384 | BASIC 7.0, high, and the monitor | `121b7c7f15f9b72e83f293f8fb3c4686730ee02359cea71d18a72c6f489cd2d7` |
| `kernal-318020-05.bin` | 16384 | The KERNAL, the editor, and the Z80's start | `64ed21ad31da2840aa90eab70c6ed4731f63268a1b3c5cf85273e28d6cfa6d4d` |
| `chargen-390059-01.bin` | 8192 | Characters | `f08d8f525b44f5cbb3f5776739fcdff737886e1813f1eb7a20aedb128db1d4a8` |
| `basic64-901226-01.bin` | 8192 | BASIC V2, for C64 mode | `89878cea0a268734696de11c4bae593eaaa506465d2029d619c0e0cbccdfa62d` |
| `kernal64-901227-03.bin` | 8192 | The C64's KERNAL | `83c60d47047d7beab8e5b7bf6f67f80daa088b7a6a27de0d7e016f6484042721` |
| `dos1541-325302-01+901229-05.bin` | 16384 | The 1541's DOS | `d1d45afb46fd4e2b48d93ca367b889d75654a3b7acf73044e51f6d880c09369e` |

The names are VICE's. Other names have to be changed to these.

## Getting them

Unlike the X16 and the Aquarius+, there is no project of the C128's own that gives them away.

- **Your own C128 and 1541** : read from the chips.
- **C64 Forever**, sold by Cloanto, https://www.c64forever.com/. It says it emulates the C128, "with legal CBM system ROMs". It hasn't been tried here : its files may have other names or be other versions, so compare the sums. It wasn't checked that the 1541's is there.
- **VICE**, https://vice-emu.sourceforge.io/, has them in its `data` directory (`C128` and `DRIVES`), which is where this project's came from. It is a well known emulator, not a pirate site, but nothing was found saying that Commodore's owners allow it.

To copy them from VICE's `data` directory to `build/roms/commodore-128`, checking each one's SHA-256 :

```
python3 source/scripts/getroms.py /path/to/vice/data
```

## The CP/M disks

**Only needed for CP/M.** They aren't in the repository. They are at https://www.zimmers.net/anonftp/pub/cbm/demodisks/c128/, a long established archive of Commodore's files. Nothing was found there saying that their owners allow it.

| Download | What it is | SHA-256, once unpacked |
| --- | --- | --- |
| [`cpm.system.622-3282252.d64`](https://www.zimmers.net/anonftp/pub/cbm/demodisks/c128/cpm.system.622-3282252.d64.gz) | **The one to start with** : CP/M 3, of 28th May 1987, the newest | `89a12f44fe1dc899153f835aec6e5759601f8c9b90c0ba0dff286558b3f7fe45` |
| [`cpm.system.6228151676.d64`](https://www.zimmers.net/anonftp/pub/cbm/demodisks/c128/cpm.system.6228151676.d64.gz) | CP/M 3, of 1st August 1985 | `69159226bf1996d8fc8c8921f094cd03955c7a8b9ecf800069d1c369dc6e5a1d` |
| [`cpm.utilities.d64`](https://www.zimmers.net/anonftp/pub/cbm/demodisks/c128/cpm.utilities.d64.gz) | Utilities | `ef12514c1adaf882fc05234536ba09958355f575ad8c3abf63a5e75942f70792` |
| [`cpm.utilities2.d64`](https://www.zimmers.net/anonftp/pub/cbm/demodisks/c128/cpm.utilities2.d64.gz) | Utilities | `645f21e35fd3cac8573f50ec7870c41550b2679352895e2e2118e9d1c11562ac` |
| [`cpm.utilities3.d64`](https://www.zimmers.net/anonftp/pub/cbm/demodisks/c128/cpm.utilities3.d64.gz) | Utilities | `529299eb58ad89af749d347498fcb66c4239e5a88d9c2d8c614b27edd3266065` |
| [`cpm.622-5002336.d81`](https://www.zimmers.net/anonftp/pub/cbm/demodisks/c128/cpm.622-5002336.d81.gz) | The 3.5" disk, of 28th May 1987 | `5d803c0222f15cac76a6cfd7a2f15c2db13a99a5489cf1a0ebfb26a024b58819` |

They are compressed. Unpack each with `gzip -d <file>`, or 7-Zip on Windows, and put it in `/software/commodore-128` on the SD card (on the PC, `c128` in the `-storage` directory). One called `cpm.d64` there, or either system disk with its own name, goes in drive 8 by itself.

[`README.cpm.disks.txt`](https://www.zimmers.net/anonftp/pub/cbm/demodisks/c128/README.cpm.disks.txt) says how they differ.

## May they be published?

No. They are Commodore's and Microsoft's.

## Checking

```
sha256sum <file>
```
