# abyss's host test (abyss_test.cc): the checks on the host (C kernels), then the same script's digest and the render's
# cycles in bfin-elf-run (the Blackfin build with spectral_bfin.S and halfband_bfin.S, as the OP-1 runs it).
#   wsl -e bash -lc 'cd /mnt/i/GitHub/coldsoldr/co-op/firmware && make -C tests/host/abyss'        host, ~1 min
#   wsl -e bash -lc 'cd /mnt/i/GitHub/coldsoldr/co-op/firmware && make -C tests/host/abyss sim'    + the simulator:
#       the digest must equal the host's (the assembly gives the C's bits), cycles a block at every grain, in every
#       scenario and through the transitions (silence / idle / quiet -> sound, freeze, grain changes), ~10 min
#   wsl -e bash -lc 'cd /mnt/i/GitHub/coldsoldr/co-op/firmware && make -C tests/host/abyss prof'   the hop's work by
#       stage in the simulator (abyss.cc built with -DABYSS_PROF)
HOST_CXX ?= g++
HOST_CC ?= gcc
COOP := ../../../plugins/abyss
SPEC := ../../../plugins/shared/spectral
BUILD ?= ../../../build/host/abyss
BFIN ?= $(HOME)/op1-toolchain/bfin/bin
SCRATCH := $(shell python3 -c "import json; print(json.load(open('$(COOP)/plugin.json'))['scratch'])")
DEFS := -DABYSS_TEST -DCOOP_FX_SCRATCH_BYTES=$(SCRATCH)
INC := -I$(COOP) -I../../../sdk -I$(SPEC)
CXXFLAGS := $(DEFS) -O2 -std=c++17 -Wall -Wno-unused-function $(INC)
CFLAGS := $(DEFS) -O2 -std=c99 -Wall $(INC)
SIMXX := $(DEFS) -O2 -std=c++17 -mcpu=bf524 -msim -fno-exceptions -fno-rtti -fno-tree-loop-distribute-patterns -Wall \
         -Wno-unused-function $(INC)
SIMC := $(DEFS) -O2 -std=c99 -mcpu=bf524 -msim -fno-tree-loop-distribute-patterns -Wall $(INC)
CXX_SRC := abyss_test.cc $(COOP)/abyss.cc $(COOP)/abyss_screen.cc $(COOP)/halfband.cc ../fx_scratch_host.cc ../screen_host.cc
C_SRC := $(COOP)/abyss_tables.c $(SPEC)/spectral.c $(SPEC)/spectral_tables.c
DEPS := $(CXX_SRC) $(C_SRC) $(wildcard $(COOP)/*.h $(SPEC)/*.h) $(COOP)/plugin.json

.PHONY: all sim prof lint clean
all: $(BUILD)/abyss_test $(BUILD)/abyss_screen_check
	$(BUILD)/abyss_test | tee $(BUILD)/host.txt
	$(BUILD)/abyss_screen_check

# 0.2: the screen against a recording stand-in for the core's calls (its own, not ../screen_host.cc): hidden groups
# hidden by the code at every draw, raster lines inside the drawing area
$(BUILD)/abyss_screen_check: abyss_screen_check.cc $(COOP)/abyss.cc $(COOP)/abyss_screen.cc $(COOP)/halfband.cc \
                             ../fx_scratch_host.cc $(C_SRC) $(wildcard $(COOP)/*.h) $(COOP)/plugin.json $(BUILD)/abyss_test
	$(HOST_CXX) $(CXXFLAGS) abyss_screen_check.cc $(COOP)/abyss.cc $(COOP)/abyss_screen.cc $(COOP)/halfband.cc \
	  ../fx_scratch_host.cc $(BUILD)/abyss_tables.o $(BUILD)/spectral.o $(BUILD)/spectral_tables.o -o $@

sim: all lint $(BUILD)/abyss_sim.elf
	$(BFIN)/bfin-elf-run $(BUILD)/abyss_sim.elf | tee $(BUILD)/sim.txt
	@h=$$(grep '^digest' $(BUILD)/host.txt); s=$$(grep '^digest' $(BUILD)/sim.txt); \
	  if [ "$$h" = "$$s" ]; then echo "abyss: the Blackfin build (assembly) == the host build (C), $$h"; \
	  else echo "abyss: DIGESTS DIFFER: host $$h, simulator $$s"; exit 1; fi

# the hop's work stage by stage in the simulator (abyss.cc built with -DABYSS_PROF: CYCLES around each stage)
prof: $(BUILD)/abyss_prof.elf
	$(BFIN)/bfin-elf-run $(BUILD)/abyss_prof.elf

$(BUILD)/abyss_prof.elf: $(DEPS) $(COOP)/abyss_bfin.S $(SPEC)/spectral_bfin.S ../../../plugins/shared/halfband_bfin.S
	@mkdir -p $(BUILD)
	$(BFIN)/bfin-elf-gcc $(SIMC) -c $(COOP)/abyss_tables.c -o $(BUILD)/abyss_tables.bo
	$(BFIN)/bfin-elf-gcc $(SIMC) -c $(SPEC)/spectral.c -o $(BUILD)/spectral.bo
	$(BFIN)/bfin-elf-gcc $(SIMC) -c $(SPEC)/spectral_tables.c -o $(BUILD)/spectral_tables.bo
	$(BFIN)/bfin-elf-g++ $(SIMXX) -DABYSS_PROF $(CXX_SRC) $(BUILD)/abyss_tables.bo $(BUILD)/spectral.bo \
	  $(BUILD)/spectral_tables.bo $(COOP)/abyss_bfin.S $(SPEC)/spectral_bfin.S ../../../plugins/shared/halfband_bfin.S -o $@

lint:
	python3 -I ../../../tools/asm_lint.py $(COOP)/abyss_bfin.S $(SPEC)/spectral_bfin.S ../../../plugins/shared/halfband_bfin.S

$(BUILD)/abyss_test: $(DEPS)
	@mkdir -p $(BUILD)
	$(HOST_CC) $(CFLAGS) -c $(COOP)/abyss_tables.c -o $(BUILD)/abyss_tables.o
	$(HOST_CC) $(CFLAGS) -c $(SPEC)/spectral.c -o $(BUILD)/spectral.o
	$(HOST_CC) $(CFLAGS) -c $(SPEC)/spectral_tables.c -o $(BUILD)/spectral_tables.o
	$(HOST_CXX) $(CXXFLAGS) $(CXX_SRC) $(BUILD)/abyss_tables.o $(BUILD)/spectral.o $(BUILD)/spectral_tables.o -o $@

$(BUILD)/abyss_sim.elf: $(DEPS) $(COOP)/abyss_bfin.S $(SPEC)/spectral_bfin.S ../../../plugins/shared/halfband_bfin.S
	@mkdir -p $(BUILD)
	$(BFIN)/bfin-elf-gcc $(SIMC) -c $(COOP)/abyss_tables.c -o $(BUILD)/abyss_tables.bo
	$(BFIN)/bfin-elf-gcc $(SIMC) -c $(SPEC)/spectral.c -o $(BUILD)/spectral.bo
	$(BFIN)/bfin-elf-gcc $(SIMC) -c $(SPEC)/spectral_tables.c -o $(BUILD)/spectral_tables.bo
	$(BFIN)/bfin-elf-g++ $(SIMXX) $(CXX_SRC) $(BUILD)/abyss_tables.bo $(BUILD)/spectral.bo $(BUILD)/spectral_tables.bo \
	  $(COOP)/abyss_bfin.S $(SPEC)/spectral_bfin.S ../../../plugins/shared/halfband_bfin.S -o $@

clean:
	rm -rf $(BUILD)
