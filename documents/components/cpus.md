# components/cpu6502 and z80 : the CPUs

Both cores are included by whoever wants a CPU, after macros that say how to read, write and get code. So `c128_memory.c` makes the 8502 and the Z80, and `drive1541.c` makes the 1541's 6502, each with its own memory built in.

- `cpu6502` is NMOS, with the undocumented instructions. It can say which cycle each access was in, and run a single instruction.
- The 8502 is in internal RAM, on core 0. The Z80 is too big, so runs from flash.
- `z80` passes all of ZEXDOC. In C128 it has half of 4MHz, as a real one does, or all of it, or turbo.
- The debugger (Scroll Lock) shows whichever is running. `CPU_DEBUGGER` in the Makefile includes it.
