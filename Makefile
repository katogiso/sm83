.PHONY: check
check:
	python3 check.py
	verilator --version
	g++ --version

VERILATOR ?= verilator
RTL := rtl/sm83_pkg.sv rtl/sm83_daa.sv rtl/sm83_alu.sv
VFLAGS := -Wall --top-module sm83_alu

.PHONY: lint test
lint:
	$(VERILATOR) $(VFLAGS) --lint-only $(RTL)

test: obj_dir/Vsm83_alu
	./$<

obj_dir/Vsm83_alu: $(RTL) tb/test.cpp tb/reference.hpp Makefile
	$(VERILATOR) $(VFLAGS) --cc --exe --build $(RTL) tb/test.cpp
