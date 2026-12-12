#include "Vsm83_sequencer.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

int main() {
    Vsm83_sequencer d;
    auto tick = [&] {
        d.clk_i = 1; d.eval();
        d.clk_i = 0; d.eval();
    };
    d.rst_i = 1;
    d.clk_i = 0; d.eval();
    tick();
    d.rst_i = 0;
    auto run = [&](int opcode, std::initializer_list<int> path, bool illegal = false) {
        const bool cb = opcode > 255;
        unsigned packed = 0;
        int i = 0;
        for (int op : path) packed |= op << (5*i++);
        i = 0;
        for (int op : path) {
            const bool prefix = cb && i == 0;
            d.read_i = prefix ? 0xcb : op <= 2 ? opcode & 255 : 0xaa;
            d.sequence_i = prefix ? 1 : packed;
            d.cycles_i = prefix ? 1 : path.size();
            d.can_retire_i = !prefix && !illegal;
            for (int t = 0; t < 5; ++t) {
                d.t4_i = t == 4;
                d.eval();
                if (d.op_o != op || d.opcode_o != (prefix ? 0xcb : opcode & 255) ||
                    d.cb_page_o != (cb && i != 0) ||
                    d.retire_o != (t == 4 && !illegal && i+1 == int(path.size())) ||
                    d.lock_o != (t == 4 && illegal)) {
                    std::fprintf(stderr, "opcode=%03x step=%d tick=%d actual M=%d\n", opcode,i,t,d.op_o);
                    std::exit(EXIT_FAILURE);
                }
                tick();
            }
            ++i;
        }
    };
    run(0x00, {1});
    run(0xcd, {1,4,5,6,21,22});
    run(0xc4, {1,4,5});
    run(0xcb07, {1,2});
    run(0xcb46, {1,2,11});
    run(0xcbcb, {1,2});
    run(0xcb06, {1,2,11,12});
    run(0xd3, {1}, true);
    std::puts("PASS sequencer 8 paths");
}
