# components/drives and drive1541 : the disks

## In C128 mode, and for anything that isn't a D64 or G64

`drives` catches the KERNAL's eight serial routines, in both KERNALs. Each begins with an instruction that stops the CPU, and `DRVTrap` does its work. Units 8 to 11 can be a D64, D71, D81 or a directory. `limits.md` has what isn't there.

## In C64 mode, and C128 mode if asked, drive 8

`drive1541` is a whole 1541 : 6502, two 6522s, 2K, its ROM, and a disk of real GCR. It is made when a mode that has one starts and gone when it ends. `DRVPatch` puts both KERNALs' own serial routines back while it is there. C128 mode has one only if the menu or `-realdrive` says so, and CP/M never does, as it uses the 1571's burst commands.

It runs on core 1, and may be up to 400 cycles ahead. When either side looks at the serial bus it waits until the other has got to the same time, and what each puts on it goes across with its time. So they see each other to the cycle. It sleeps when nothing has used it for 2 seconds.

`disk1541.c` changes a D64 to GCR and back. Where each byte and sync comes is found once a track, as doing it a bit at a time took too long. A written disk is saved a second later.
