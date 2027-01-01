# shared/parts/sid : the sound

Writes are put in a queue with their times, on core 0. The sound task on core 1 plays them about 36ms later.

There can be 4 chips. Each has an address, is a 6581 or 8580, and has a volume on each side. **To add one**, call `SIDSetChip(1,&chip)`. `$D500` (in C64 mode), `$D700`, `$DE00` and `$DF00` are already looked at for one.

Voice 3 is also kept on core 0, so a program that reads it gets the answer at once.
