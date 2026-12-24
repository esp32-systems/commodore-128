#!/bin/bash
# Assemble console.asm with asl, and make ../components/c128/src/z80_console.c
cd "$(dirname "$0")"; t=$(mktemp -d); A=/opt/asl-bld306/bin
$A/asl -q -o $t/c.p console.asm && $A/p2bin -q -r '$f000-$' $t/c.p $t/c.bin >/dev/null || exit 1
python3 - $t/c.bin <<'P'
import sys
d=open(sys.argv[1],"rb").read()
s='''// Made from z80run/console.asm by make.sh : don't change it.

#include <stdint.h>
#include "c128_machine.h"

const uint8_t z80Console[] = {
'''
for i in range(0,len(d),16): s+="    "+",".join("0x%02X"%b for b in d[i:i+16])+",\n"
s+="};\nconst int z80ConsoleSize = sizeof(z80Console);\n"
open("../components/c128/src/z80_console.c","w").write(s);print(len(d),"bytes")
P
rm -r $t
