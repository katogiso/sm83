.PHONY: check
check: build/opcodes
	build/opcodes check
	verilator --version
	g++ --version

VERILATOR ?= verilator
RTL := rtl/sm83_pkg.sv rtl/sm83_daa.sv rtl/sm83_alu.sv
VFLAGS := -Wall
# Compile generated C++ units separately. Fail if Verilator tries its Python helpers.
VBUILD := --cc --exe --build -MAKEFLAGS "VM_PARALLEL_BUILDS=1 PYTHON3=/bin/false"
REG_RTL := rtl/sm83_pkg.sv rtl/sm83_regfile.sv
DEC_RTL := rtl/sm83_pkg.sv rtl/sm83_decoder.sv

.PHONY: lint test
lint:
	$(VERILATOR) $(VFLAGS) --lint-only --top-module sm83_alu $(RTL)
	$(VERILATOR) $(VFLAGS) --lint-only --top-module sm83_regfile $(REG_RTL)
	$(VERILATOR) $(VFLAGS) --lint-only --top-module sm83_decoder $(DEC_RTL)

test: test-table test-regfile test-alu test-decoder

test-alu: obj_dir/Vsm83_alu
	./$<

obj_dir/Vsm83_alu: $(RTL) tb/test.cpp tb/reference.hpp Makefile
	+$(VERILATOR) $(VFLAGS) --top-module sm83_alu $(VBUILD) $(RTL) tb/test.cpp

.PHONY: test-alu test-regfile
test-regfile: obj_dir/reg0/Vsm83_regfile obj_dir/reg1/Vsm83_regfile
	./obj_dir/reg0/Vsm83_regfile
	./obj_dir/reg1/Vsm83_regfile

obj_dir/reg%/Vsm83_regfile: $(REG_RTL) tb/test_regfile.cpp tb/regfile_ref.hpp Makefile
	mkdir -p $(@D)
	+$(VERILATOR) $(VFLAGS) --top-module sm83_regfile --Mdir $(@D) \
		"-GSKIP_BOOT=1'b$*" -CFLAGS "-DTEST_SKIP_BOOT=$*" \
		$(VBUILD) $(REG_RTL) $(abspath tb/test_regfile.cpp)

.PHONY: test-decoder
test-decoder: obj_dir/decoder/Vsm83_decoder build/opcodes
	./$< > build/decoder.txt
	build/opcodes decoder < build/decoder.txt

obj_dir/decoder/Vsm83_decoder: $(DEC_RTL) tb/test_decoder.cpp Makefile
	mkdir -p $(@D)
	+$(VERILATOR) $(VFLAGS) --top-module sm83_decoder --Mdir $(@D) \
		$(VBUILD) $(DEC_RTL) $(abspath tb/test_decoder.cpp)

BUS_RTL := rtl/sm83_pkg.sv rtl/sm83_bus.sv
.PHONY: lint-bus test-bus
lint: lint-bus
test: test-bus
lint-bus:
	$(VERILATOR) $(VFLAGS) --lint-only --top-module sm83_bus $(BUS_RTL)
test-bus: obj_dir/bus/Vsm83_bus
	./$<
obj_dir/bus/Vsm83_bus: $(BUS_RTL) tb/test_bus.cpp Makefile
	mkdir -p $(@D)
	+$(VERILATOR) $(VFLAGS) --top-module sm83_bus --Mdir $(@D) \
		$(VBUILD) $(BUS_RTL) $(abspath tb/test_bus.cpp)

SEQUENCER_RTL := rtl/sm83_pkg.sv rtl/sm83_sequencer.sv
.PHONY: lint-sequencer test-sequencer
lint: lint-sequencer
test: test-sequencer
lint-sequencer:
	$(VERILATOR) $(VFLAGS) --lint-only --top-module sm83_sequencer $(SEQUENCER_RTL)
test-sequencer: obj_dir/sequencer/Vsm83_sequencer
	./$<
obj_dir/sequencer/Vsm83_sequencer: $(SEQUENCER_RTL) tb/test_sequencer.cpp Makefile
	mkdir -p $(@D)
	+$(VERILATOR) $(VFLAGS) --top-module sm83_sequencer --Mdir $(@D) \
		$(VBUILD) $(SEQUENCER_RTL) $(abspath tb/test_sequencer.cpp)

IRQ_RTL := rtl/sm83_pkg.sv rtl/sm83_irq.sv
.PHONY: lint-irq test-irq
lint: lint-irq
test: test-irq
lint-irq:
	$(VERILATOR) $(VFLAGS) --lint-only --top-module sm83_irq $(IRQ_RTL)
test-irq: obj_dir/irq/Vsm83_irq
	./$<
obj_dir/irq/Vsm83_irq: $(IRQ_RTL) tb/test_irq.cpp Makefile
	mkdir -p $(@D)
	+$(VERILATOR) $(VFLAGS) --top-module sm83_irq --Mdir $(@D) \
		$(VBUILD) $(IRQ_RTL) $(abspath tb/test_irq.cpp)

CPU_RTL := rtl/sm83_pkg.sv $(filter-out rtl/sm83_pkg.sv,$(wildcard rtl/sm83*.sv))
.PHONY: lint-cpu test-cpu
lint: lint-cpu
test: test-cpu
lint-cpu:
	$(VERILATOR) $(VFLAGS) --lint-only --top-module sm83 $(CPU_RTL)
test-cpu: obj_dir/cpu/Vcpu_top build/opcodes
	build/opcodes vectors > build/cpu-vectors.txt
	./$< < build/cpu-vectors.txt
obj_dir/cpu/Vcpu_top: $(CPU_RTL) tb/cpu_top.sv tb/test_cpu.cpp tb/cpu.hpp tb/reference.hpp Makefile
	mkdir -p $(@D)
	+$(VERILATOR) $(VFLAGS) --assert --top-module cpu_top --Mdir $(@D) \
		$(VBUILD) $(CPU_RTL) tb/cpu_top.sv $(abspath tb/test_cpu.cpp)

ROM_DIR := build/roms
MTS := $(ROM_DIR)/mts-20240926-1737-443f6e1/acceptance
MOONEYE := ei_sequence ei_timing rapid_di_ei di_timing-GS halt_ime0_ei \
	halt_ime0_nointr_timing halt_ime1_timing halt_ime1_timing2-GS intr_timing reti_intr_timing
.PHONY: test-rom fetch-roms
fetch-roms:
	sh tb/rom_files.sh fetch cpu $(MOONEYE)
test-rom: obj_dir/rom/Vcpu_top
	sh tb/rom_files.sh verify cpu $(MOONEYE)
	$< $(ROM_DIR)/cpu_instrs.gb $(ROM_DIR)/instr_timing.gb $(addprefix $(MTS)/,$(addsuffix .gb,$(MOONEYE)))

obj_dir/rom/Vcpu_top: $(CPU_RTL) tb/cpu_top.sv tb/rom.cpp tb/cpu.hpp Makefile
	mkdir -p $(@D)
	+$(VERILATOR) $(VFLAGS) --assert --top-module cpu_top --Mdir $(@D) \
		$(VBUILD) $(CPU_RTL) tb/cpu_top.sv $(abspath tb/rom.cpp)

# Prefer the system SDK. A locally extracted Ubuntu SDK also works.
ifneq ($(wildcard build/sdl/usr/include/SDL2/SDL.h),)
SDL_FLAGS := -I$(CURDIR)/build/sdl/usr/include/SDL2 -I$(CURDIR)/build/sdl/usr/include/$(shell $(CXX) -dumpmachine)
SDL_LIBS := -l:libSDL2-2.0.so.0
else
SDL_FLAGS = $(shell sdl2-config --cflags)
SDL_LIBS = $(shell sdl2-config --libs)
endif

.PHONY: test-display
test: test-display
test-display: build/test_display
	SDL_VIDEODRIVER=dummy $<
build/test_display: tb/test_display.cpp sim/display.hpp sim/debugger.hpp sim/startup.hpp Makefile
	mkdir -p build
	$(CXX) -std=c++17 -Wall -Wextra -Isim $(SDL_FLAGS) $< $(SDL_LIBS) -o $@

MMU_RTL := rtl/dmg_video.sv rtl/dmg_mmu.sv
.PHONY: lint-mmu test-mmu
lint: lint-mmu
test: test-mmu
lint-mmu:
	$(VERILATOR) $(VFLAGS) --lint-only --top-module dmg_mmu $(MMU_RTL)
test-mmu: obj_dir/mmu/Vdmg_mmu
	./$<
obj_dir/mmu/Vdmg_mmu: $(MMU_RTL) tb/test_mmu.cpp Makefile
	mkdir -p $(@D)
	+$(VERILATOR) $(VFLAGS) --assert --top-module dmg_mmu --Mdir $(@D) \
		$(VBUILD) $(MMU_RTL) $(abspath tb/test_mmu.cpp)

.PHONY: test-cart
test: test-cart
test-cart: build/test_cart
	$<
build/test_cart: tb/test_cart.cpp sim/cartridge.hpp Makefile
	mkdir -p build
	$(CXX) -std=c++17 -Wall -Wextra -Isim $< -o $@

DMG_RTL := $(CPU_RTL) $(MMU_RTL) rtl/dmg.sv
.PHONY: sim lint-dmg
lint: lint-dmg
lint-dmg:
	$(VERILATOR) $(VFLAGS) --lint-only --top-module dmg $(DMG_RTL)
	$(VERILATOR) $(VFLAGS) --lint-only --top-module sim_top $(DMG_RTL) sim/sim_top.sv
sim: build/dmg_sim
build/dmg_sim: $(DMG_RTL) sim/sim_top.sv sim/debugger.hpp sim/startup.hpp sim/main.cpp sim/cartridge.hpp sim/display.hpp Makefile
	mkdir -p build obj_dir/sim
	+$(VERILATOR) $(VFLAGS) --assert --top-module sim_top --Mdir obj_dir/sim \
		-CFLAGS "-std=c++17 $(SDL_FLAGS)" -LDFLAGS "$(SDL_LIBS)" \
		$(VBUILD) $(DMG_RTL) sim/sim_top.sv $(abspath sim/main.cpp) -o $(abspath $@)

.PHONY: test-screen
test: test-screen

.PHONY: fetch-game test-game
fetch-game:
	sh tb/rom_files.sh fetch game
HOST_CXXFLAGS := -std=c++17 -Wall -Wextra -O2
build/opcodes: tb/opcodes.cpp Makefile
	mkdir -p build
	$(CXX) $(HOST_CXXFLAGS) $< -o $@

.PHONY: test-table
test-table: build/opcodes
	sh tb/test_table.sh

test-screen: sim build/test_screen
	build/test_screen generate
	set -e; for name in unsigned background objects tall dma; do \
		build/dmg_sim build/$$name.gb --headless --frames 3 --bmp build/$$name.bmp; \
	done
	build/test_screen verify
build/test_screen: tb/test_screen.cpp Makefile
	mkdir -p build
	$(CXX) $(HOST_CXXFLAGS) $(SDL_FLAGS) $< $(SDL_LIBS) -o $@

test-game: sim build/test_game $(if $(GAMBATTE),build/gambatte)
	sh tb/rom_files.sh verify game
	build/test_game generate
	build/dmg_sim $(ROM_DIR)/2048.gb --headless --frames 210 \
		--input build/game.keys --video build/game.raw --bmp build/game.bmp
	build/test_game SM83 build/game.raw
ifneq ($(strip $(GAMBATTE)),)
	build/gambatte "$(GAMBATTE)"
	build/test_game Gambatte build/gambatte.raw
endif

build/test_game: tb/test_game.cpp Makefile
	mkdir -p build
	$(CXX) $(HOST_CXXFLAGS) $< -o $@
build/gambatte: tb/gambatte.cpp Makefile
	mkdir -p build
	$(CXX) $(HOST_CXXFLAGS) $< -ldl -o $@

.PHONY: test-debug
test: test-debug
test-debug: sim test-display
	sh tb/test_debug.sh
