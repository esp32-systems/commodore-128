include ../environment/system.make
APPNAME = c128
CPU_DEBUGGER = 1
ROMSOURCE ?= /aux/builds/svn-mirror/vice/data
ROMFILE = $(ROOTDIR)../build/roms/c128.rom
RUNDEPS = $(CURDIR)/rom.c
include $(BUILDENVDIR)board.make

$(ROMFILE): $(ROOTDIR)scripts/getroms.py
	$(PYTHON) $(ROOTDIR)scripts/getroms.py $(ROMSOURCE) $@

$(CURDIR)/rom.c: $(ROMFILE)
	$(PYTHON) $(ROOTDIR)scripts/bin2c.py $< $@ c128_rom

prepare: $(CURDIR)/rom.c
