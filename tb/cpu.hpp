#pragma once
#include "Vcpu_top.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>

struct Cpu {
    Vcpu_top d;
    std::array<unsigned char,65536> mem{};
    std::string label;
    bool gaps = false;
    int ticks = 0;

    void check(bool ok, const char* message) {
        if (!ok) {
            std::fprintf(stderr, "FAIL %s %s T=%d M_op=%d PC=%04X SP=%04X AF=%04X BC=%04X DE=%04X HL=%04X IME=%d bus=%04X/%02X\n",
                label.c_str(), message, ticks, d.op, d.pc,d.sp,d.af,d.bc,d.de,d.hl,d.ime,d.addr_o,d.wdata_o);
            std::exit(1);
        }
    }
    void edge() {
        d.clk_i = 1; d.eval();
        d.clk_i = 0; d.eval();
    }
    void reset() {
        d.clk_i = 0; d.ce_t_i = 0; d.rst_i = 1;
        d.pending_i = d.wake_i = d.rdata_i = 0;
        d.eval();
        check(!(d.rd_o || d.wr_o || d.retire_o || d.irq_ack_o), "reset");
        edge();
        d.rst_i = 0; d.ce_t_i = 1; d.eval();
        ticks = 0;
    }
    auto state() const {
        return std::array<int,11>{d.pc,d.sp,d.af,d.bc,d.de,d.hl,d.ime,d.op,
                                  d.halted_o,d.stopped_o,d.locked_o};
    }
    bool tick() {
        if (gaps) {
            auto old = state();
            d.ce_t_i = 0; d.eval();
            check(!(d.rd_o || d.wr_o || d.retire_o || d.irq_ack_o || d.fetch_o), "CE event");
            edge();
            check(old == state(), "CE state");
            d.ce_t_i = 1;
        }
        d.eval();
        bool done = d.retire_o;
        bool read = d.rd_o;
        int addr = d.addr_o;
        if (d.wr_o) mem[addr] = d.wdata_o;
        edge();
        if (read) d.rdata_i = mem[addr];
        ++ticks;
        check(!(d.af & 15), "F low bits");
        return done;
    }
    void instruction() {
        for (int i = 0; i < 24; ++i) if (tick()) return;
        check(false, "missing retire");
    }
};
