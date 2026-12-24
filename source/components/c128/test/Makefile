#
#       make test : the memory map
#
C = ../..
B = ../../../../build/memorytest
SOURCES = memorytest.c ../src/c128_memory.c $(C)/cpu6502/src/m65_state.c $(wildcard $(C)/z80/src/*.c)
test: $(B)
	$(B)
$(B): $(SOURCES)
	gcc -O1 -Wall -Wno-unused-function -DRUNTIME -DMEMORY_TEST -DBACKSLASH=0 -I../include -I$(C)/common/include -I$(C)/cpu6502/include -I$(C)/z80/include -o $@ $(SOURCES)
.PHONY: test
