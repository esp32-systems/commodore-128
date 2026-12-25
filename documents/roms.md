# ROMs

Seven, which are joined and built in by `source/scripts/getroms.py`. None is in the repository.

| File, in VICE's `data` directory | Bytes | What it is | SHA-256 |
| --- | --- | --- | --- |
| `C128/basiclo-318018-04.bin` | 16384 | BASIC 7.0, low | `ccb0d516219f12857fef3ae7409fff072e47b9480d7eafb5eea7e0b188c958f5` |
| `C128/basichi-318019-04.bin` | 16384 | BASIC 7.0, high, and the monitor | `121b7c7f15f9b72e83f293f8fb3c4686730ee02359cea71d18a72c6f489cd2d7` |
| `C128/kernal-318020-05.bin` | 16384 | The KERNAL, the editor, and the Z80's start | `64ed21ad31da2840aa90eab70c6ed4731f63268a1b3c5cf85273e28d6cfa6d4d` |
| `C128/chargen-390059-01.bin` | 8192 | Characters | `f08d8f525b44f5cbb3f5776739fcdff737886e1813f1eb7a20aedb128db1d4a8` |
| `C128/basic64-901226-01.bin` | 8192 | BASIC V2, for C64 mode | `89878cea0a268734696de11c4bae593eaaa506465d2029d619c0e0cbccdfa62d` |
| `C128/kernal64-901227-03.bin` | 8192 | The C64's KERNAL | `83c60d47047d7beab8e5b7bf6f67f80daa088b7a6a27de0d7e016f6484042721` |
| `DRIVES/dos1541-325302-01+901229-05.bin` | 16384 | The 1541's DOS | `d1d45afb46fd4e2b48d93ca367b889d75654a3b7acf73044e51f6d880c09369e` |

All of them joined, in that order, `build/roms/c128.rom` : 90112 bytes, `7531ada658332e4cdf6ba6f481ea0a998e9bd1afdc855033b0c8fd507f12f027`.

## Getting them

Unlike the X16 and the Aquarius+, there is no project of the C128's own that gives them away.

- **Your own C128 and 1541** : read from the chips.
- **C64 Forever**, sold by Cloanto, https://www.c64forever.com/. It says it emulates the C128, "with legal CBM system ROMs". It hasn't been tried here : its files may have other names or be other versions, so compare the sums. It wasn't checked that the 1541's is there.
- **VICE**, https://vice-emu.sourceforge.io/, has them in its `data` directory, which is where this project's came from. It is a well known emulator, not a pirate site, but nothing was found saying that Commodore's owners allow it.

Then put them in the two directories with the names above, and :

```
make -C source/c128 emulator ROMSOURCE=/path/to/data
```

`getroms.py` checks each one, by its size and SHA-1, and stops if any is wrong.

## May they be published?

No. They are Commodore's and Microsoft's.

## Checking

```
sha256sum <file>
```
