#include "Vsm83_irq.h"
#include <cstdio>
#include <cstdlib>

int main() {
    Vsm83_irq d;
    d.clk_i = 0; d.eval();
    d.ce_t_i = d.t4_i = 1;
    d.pc_i = 0x101;
    d.completed_pc_i = 0x102;
    auto tick = [&] {
        d.clk_i = 1; d.eval();
        d.clk_i = 0; d.eval();
    };
    auto check = [&](bool ok, int line) {
        if (!ok) {
            std::fprintf(stderr, "irq line=%d pending=%02x insn=%d ack=%02x ime=%d\n",
                         line,d.pending_i,d.insn_i,d.ack_o,d.ime_o);
            std::exit(EXIT_FAILURE);
        }
    };
#define CHECK(x) check((x), __LINE__)
    auto reset = [&] {
        d.rst_i = 1; tick(); d.rst_i = 0;
    };
    auto retire = [&](int insn) {
        d.retire_i = 1; d.insn_i = insn; tick(); d.retire_i = 0;
    };
    for (int p = 1; p < 32; ++p) {
        reset();
        d.pending_i = p;
        retire(6); // EI
        CHECK(!d.active_o && !d.ime_o);
        retire(2); // NOP
        d.pending_i = 31;
        for (int i = 1; i <= 5; ++i) {
            d.ce_t_i = 0; d.eval();
            CHECK(!d.ack_o && !d.jump_o);
            tick();
            d.ce_t_i = 1; d.eval();
            CHECK(d.active_o && !d.ime_o && d.return_o == 0x102);
            CHECK(d.ack_o == (i == 1 ? p & -p : 0));
            CHECK(d.vector_o == 0x40 + 8*__builtin_ctz(p));
            CHECK(d.op_o == (i == 3 ? 21 : i == 4 ? 22 : 6));
            CHECK(d.jump_o == (i == 5));
            tick();
        }
        CHECK(!d.active_o);
    }
    reset(); retire(6); retire(4);
    CHECK(d.active_o && d.return_o == 0x101 && !d.bug_o);
    reset(); retire(6); retire(5); retire(2);
    CHECK(!d.ime_o && !d.active_o);
    retire(4);
    CHECK(d.bug_o && !d.halted_o);
    tick(); CHECK(!d.bug_o);
    d.pending_i = 0;
    retire(4); CHECK(d.halted_o);
    d.pending_i = 1;
    tick(); CHECK(!d.halted_o && !d.active_o);
    retire(6); retire(3);
    CHECK(d.stopped_o && d.ime_o);
    d.t4_i = 0; d.wake_i = 1;
    tick(); CHECK(d.active_o && !d.stopped_o);
    reset(); d.lock_i = 1; tick(); d.lock_i = 0;
    tick(); CHECK(d.locked_o);
    reset(); CHECK(!d.locked_o);
    std::puts("PASS irq 31 masks, EI, HALT, STOP, LOCK");
}
