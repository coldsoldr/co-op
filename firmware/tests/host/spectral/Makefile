# The shared spectral kernel's tests (plugins/shared/spectral).
#   wsl -e bash -lc 'cd /mnt/i/GitHub/coldsoldr/co-op/firmware && make -C tests/host/spectral'        host C: tables,
#       precision vs a double DFT, round trips, the job at every slice size, the helpers (~1 min)
#   wsl -e bash -lc 'cd /mnt/i/GitHub/coldsoldr/co-op/firmware && make -C tests/host/spectral sim'    + the Blackfin
#       build in bfin-elf-run: spectral_bfin.S against the C bit for bit, cycles, asm_lint
HOST_CC ?= gcc
SPEC := ../../../plugins/shared/spectral
BUILD ?= ../../../build/host/spectral
BFIN ?= $(HOME)/op1-toolchain/bfin/bin
CFLAGS := -O2 -std=c99 -Wall -Wextra -Wno-unused-parameter -I$(SPEC)
SIMFLAGS := -O2 -std=c99 -mcpu=bf524 -msim -Wall -fno-tree-loop-distribute-patterns -DSPEC_C_REFERENCE -I$(SPEC)
SRC := $(SPEC)/spectral.c $(SPEC)/spectral_tables.c
HDR := $(SPEC)/spectral.h

.PHONY: all host tables sim lint clean
all: tables host

tables:
	@mkdir -p $(BUILD)
	python3 -I $(SPEC)/gen_spectral_tables.py > $(BUILD)/spectral_tables.c
	cmp $(BUILD)/spectral_tables.c $(SPEC)/spectral_tables.c && echo "spectral: spectral_tables.c is what gen_spectral_tables.py writes"

host: $(BUILD)/spectral_test
	$(BUILD)/spectral_test

$(BUILD)/spectral_test: spectral_test.c $(SRC) $(HDR)
	@mkdir -p $(BUILD)
	$(HOST_CC) $(CFLAGS) spectral_test.c $(SRC) -lm -o $@

sim: lint $(BUILD)/spectral_sim.elf
	$(BFIN)/bfin-elf-run $(BUILD)/spectral_sim.elf

lint:
	python3 -I ../../../tools/asm_lint.py $(SPEC)/spectral_bfin.S

$(BUILD)/spectral_sim.elf: spectral_sim.c $(SRC) $(HDR) $(SPEC)/spectral_bfin.S
	@mkdir -p $(BUILD)
	$(BFIN)/bfin-elf-gcc $(SIMFLAGS) spectral_sim.c $(SRC) $(SPEC)/spectral_bfin.S -o $@

clean:
	rm -rf $(BUILD)
