# prism's host test (prism_test.cc): the effect measured from its output, the tables and controls checked, the idle path
# in lockstep with a build that never idles.
#   wsl -e bash -lc 'cd /mnt/i/GitHub/coldsoldr/co-op/firmware && make -C tests/host/prism'        host (~1-2 min)
#   wsl -e bash -lc 'cd /mnt/i/GitHub/coldsoldr/co-op/firmware && make -C tests/host/prism sim'    + the Blackfin build
#       in bfin-elf-run: the whole effect with its assembly (spectral_bfin.S, halfband_bfin.S) against the host's C, bit
#       for bit, and the render's cycles a block
HOST_CXX ?= g++
HOST_CC ?= gcc
COOP := ../../../plugins/prism
SPEC := ../../../plugins/shared/spectral
BUILD ?= ../../../build/host/prism
BFIN ?= $(HOME)/op1-toolchain/bfin/bin
SCRATCH := $(shell python3 -c "import json; print(json.load(open('$(COOP)/plugin.json'))['scratch'])")
INC := -I$(COOP) -I../../../sdk -I../../../core/include
CXXFLAGS := -DCOOP_FX_SCRATCH_BYTES=$(SCRATCH) -O2 -std=c++17 -Wall -Wno-unused-function $(INC)
CFLAGS := -O2 -std=c99 -Wall -I$(SPEC)
SRC := $(COOP)/prism.cc $(COOP)/prism_screen.cc $(COOP)/halfband.cc ../fx_scratch_host.cc ../tempo_host.cc
# (the core's screen calls: prism_test.cc's own recording stand-ins, not ../screen_host.cc)
CSRC := $(SPEC)/spectral.c $(SPEC)/spectral_tables.c
DEPS := $(wildcard $(COOP)/*.cc $(COOP)/*.h) $(SPEC)/spectral.h $(CSRC) ../../../sdk/coop_plugin.h ../../../sdk/coop_fx_screen.h \
        ../fx_scratch_host.cc ../tempo_host.cc
SIMFLAGS := -DCOOP_FX_SCRATCH_BYTES=$(SCRATCH) -O2 -mcpu=bf524 -msim -fno-tree-loop-distribute-patterns

DIGEST_BLOCKS ?= 6000
IDLE_BLOCKS ?= 24000

.PHONY: all tables controls run idle sim clean
all: tables controls run idle

tables:
	@mkdir -p $(BUILD)
	python3 -I $(COOP)/gen_prism_tables.py > $(BUILD)/prism_tables.h
	cmp $(BUILD)/prism_tables.h $(COOP)/prism_tables.h && echo "prism: prism_tables.h is what gen_prism_tables.py writes"
	python3 -I $(COOP)/gen_prism_svg.py $(BUILD)/prism.svg > /dev/null
	cmp $(BUILD)/prism.svg $(COOP)/prism.svg && echo "prism: prism.svg is what gen_prism_svg.py writes"

# plugin.json's controls as prism.cc reads them (words 5..7, the latch, the steps, the defaults)
controls:
	python3 -I check_controls.py $(COOP)/plugin.json

run: $(BUILD)/prism_test
	$(BUILD)/prism_test all

idle: $(BUILD)/prism_test $(BUILD)/prism_test_noidle
	$(BUILD)/prism_test idle $(BUILD)/idle.raw $(IDLE_BLOCKS)
	$(BUILD)/prism_test_noidle idle $(BUILD)/noidle.raw $(IDLE_BLOCKS)
	cmp $(BUILD)/idle.raw $(BUILD)/noidle.raw && echo "prism: the idle path == never idle, bit-identical ($(IDLE_BLOCKS) blocks)"

$(BUILD)/spectral_host.o: $(CSRC) $(SPEC)/spectral.h
	@mkdir -p $(BUILD)
	$(HOST_CC) $(CFLAGS) -c $(SPEC)/spectral.c -o $(BUILD)/spectral_host.o
	$(HOST_CC) $(CFLAGS) -c $(SPEC)/spectral_tables.c -o $(BUILD)/spectral_tables_host.o

$(BUILD)/prism_test: prism_test.cc $(DEPS) $(BUILD)/spectral_host.o
	$(HOST_CXX) $(CXXFLAGS) prism_test.cc $(SRC) $(BUILD)/spectral_host.o $(BUILD)/spectral_tables_host.o -o $@

$(BUILD)/prism_test_noidle: prism_test.cc $(DEPS) $(BUILD)/spectral_host.o
	$(HOST_CXX) $(CXXFLAGS) -DPRISM_NO_IDLE prism_test.cc $(SRC) $(BUILD)/spectral_host.o $(BUILD)/spectral_tables_host.o -o $@

# The simulator: prism as it ships (the kernels' assembly), its output against the host's C, then the cycles.
$(BUILD)/prism_sim.elf: prism_test.cc $(DEPS) $(SPEC)/spectral_bfin.S $(COOP)/../shared/halfband_bfin.S
	@mkdir -p $(BUILD)
	$(BFIN)/bfin-elf-gcc $(SIMFLAGS) -std=c99 -I$(SPEC) -c $(SPEC)/spectral.c -o $(BUILD)/spectral_sim.o
	$(BFIN)/bfin-elf-gcc $(SIMFLAGS) -std=c99 -I$(SPEC) -c $(SPEC)/spectral_tables.c -o $(BUILD)/spectral_tables_sim.o
	$(BFIN)/bfin-elf-g++ $(SIMFLAGS) -std=c++17 -fno-exceptions -fno-rtti $(INC) prism_test.cc $(SRC) \
	  $(BUILD)/spectral_sim.o $(BUILD)/spectral_tables_sim.o $(SPEC)/spectral_bfin.S $(COOP)/../shared/halfband_bfin.S -o $@

sim: $(BUILD)/prism_test $(BUILD)/prism_sim.elf
	python3 -I ../../../tools/asm_lint.py $(SPEC)/spectral_bfin.S $(COOP)/../shared/halfband_bfin.S
	$(BUILD)/prism_test digest $(BUILD)/digest_host.raw $(DIGEST_BLOCKS)
	$(BFIN)/bfin-elf-run $(BUILD)/prism_sim.elf digest $(BUILD)/digest_sim.raw $(DIGEST_BLOCKS)
	cmp $(BUILD)/digest_host.raw $(BUILD)/digest_sim.raw && echo "prism: the Blackfin build (assembly) == the host (C), bit-identical ($(DIGEST_BLOCKS) blocks)"
	$(BFIN)/bfin-elf-run $(BUILD)/prism_sim.elf cycles

clean:
	rm -rf $(BUILD)
