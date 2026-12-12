#include "Vsm83_bus.h"
#include <cstdio>
#include <cstdlib>

int main() {
    Vsm83_bus d;
    auto tick = [&] {
        d.clk_i = 1; d.eval();
        d.clk_i = 0; d.eval();
    };
    d.rst_i = 1;
    tick();
    d.rst_i = 0;
    int latched = 0;
    for (int op = 1; op <= 24; ++op) {
        const bool read = op <= 5 || (op >= 7 && op <= 17 && op % 2) || op >= 23;
        const bool write = !read && op != 6;
        d.op_i = op;
        d.address_i = 0x1234;
        d.data_i = 0x56;
        for (int gaps = 0; gaps < 16; ++gaps)
            for (int t = 1; t <= 4; ++t)
                for (int stall = (gaps >> (t-1)) & 1; stall >= 0; --stall) {
                    d.ce_t_i = !stall;
                    d.rdata_i = stall ? 0xaa : (op + gaps + t);
                    d.eval();
                    if (d.rd_o != (!stall && read && t == 2) ||
                        d.fetch_o != (!stall && op <= 2 && t == 2) ||
                        d.wr_o != (!stall && write && t == 3) ||
                        d.addr_o != (op == 6 ? 0 : 0x1234) ||
                        d.wdata_o != (write ? 0x56 : 0) ||
                        d.t4_o != (!stall && t == 4) || d.read_o != latched) {
                        std::fprintf(stderr, "bus op=%d gaps=%x T%d stall=%d read=%02x expected=%02x\n",
                                     op, gaps, t, stall, d.read_o, latched);
                        return EXIT_FAILURE;
                    }
                    if (!stall && t == 3 && read) latched = d.rdata_i;
                    tick();
                }
    }
    std::puts("PASS bus 24 commands x 16 CE patterns");
}
