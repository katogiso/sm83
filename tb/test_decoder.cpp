#include "Vsm83_decoder.h"
#include <cstdio>

// Export the DUT's numeric outputs. The CSV oracle lives in test_decoder.py.
int main() {
    Vsm83_decoder dut;
    for (int page = 0; page < 2; ++page) {
        dut.cb_page_i = page;
        for (int op = 0; op < 256; ++op) {
            dut.opcode_i = op;
            for (int f = 0; f < 16; ++f) {
                dut.z_i = f >> 3;
                dut.c_i = f & 1;
                dut.eval();
                std::printf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %u\n",
                            page, op, f, dut.insn_o, dut.first_o, dut.second_o,
                            dut.alu_o, dut.cb_o, dut.vector_o, dut.condition_o,
                            dut.taken_o, dut.flags_we_o, dut.can_retire_o,
                            dut.bytes_o, dut.cycles_o, dut.sequence_o);
            }
        }
    }
    dut.final();
}
