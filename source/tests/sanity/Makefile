include ../../environment/system.make
APPNAME = sanity
DORMANN_VERSION = 7954e2dbb49c469ea286070bf46cdd71aeb29e4b
DORMANN = $(ROOTDIR)../build/dormann-$(DORMANN_VERSION)
MADE = $(CURDIR)/loops.c $(CURDIR)/dormann.c
RUNDEPS = $(MADE)
include $(BUILDENVDIR)board.make

$(CURDIR)/loops.c: loops.asm
	mkdir -p build
	64tass -q -b loops.asm -o build/loops.bin
	$(PYTHON) $(ROOTDIR)scripts/bin2c.py build/loops.bin $@ loops

$(DORMANN):
	git clone -q https://github.com/Klaus2m5/6502_65C02_functional_tests $@
	git -C $@ checkout -q $(DORMANN_VERSION)

$(CURDIR)/dormann.c: | $(DORMANN)
	$(PYTHON) $(ROOTDIR)scripts/bin2c.py $(DORMANN)/bin_files/6502_functional_test.bin $@ dormann

prepare: $(MADE)
