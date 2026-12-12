#include "Vsm83_alu.h"
#include "reference.hpp"
#include <cstdio>
#include <cstdlib>

using reference::Op;
using reference::Result;

constexpr const char* names[] = {
    "ADD", "ADC", "SUB", "SBC", "AND", "XOR", "OR", "CP",
    "INC", "DEC", "CPL", "SCF", "CCF", "DAA", "RLCA", "RRCA", "RLA", "RRA", "CB"
};

void check(Vsm83_alu& dut, Op op, int a, int b, int f, int code, Result expected) {
    dut.op_i = op;
    dut.lhs_i = a;
    dut.rhs_i = b;
    dut.flags_i = f >> 4;
    dut.cb_i = code >> 3;
    dut.eval();
    if (dut.result_o != expected.value || dut.f_o != expected.f ||
        dut.write_data_o != expected.write) {
        std::fprintf(stderr,
            "FAIL %s CB=%02X lhs=%02X rhs=%02X F=%02X C=%d\n"
            "expected result=%02X F=%02X write=%d, got result=%02X F=%02X write=%d\n",
            names[op], code, a, b, f, (f >> 4) & 1,
            expected.value, expected.f, expected.write,
            dut.result_o, dut.f_o, dut.write_data_o);
        std::exit(EXIT_FAILURE);
    }
}

int main() {
    Vsm83_alu dut;
    // Section 06, data path only. Literal expectations also guard the reference.
    check(dut, Op::ADC,  0xff, 0,    0x10, 0,    {0, 0xb0, true});
    check(dut, Op::SBC,  0,    0xff, 0x10, 0,    {0, 0xf0, true});
    check(dut, Op::DAA,  0x9a, 0,    0,    0,    {0, 0x90, true});
    check(dut, Op::DAA,  0x0f, 0,    0x60, 0,    {9, 0x40, true});
    check(dut, Op::RLCA, 0,    0,    0,    0,    {0, 0, true});
    check(dut, Op::CB,   0,    0,    0,    0x07, {0, 0x80, true});
    check(dut, Op::CB,   0xfe, 0,    0x10, 0x46, {0xfe, 0xb0, false});
    check(dut, Op::CB,   0x81, 0,    0,    0x06, {3, 0x10, true});
    std::puts("PASS directed 8");

    int total = 0;
    for (int i = 0; i <= Op::CB; ++i) {
        const Op op = static_cast<Op>(i);
        const int rhs_count = op <= Op::CP ? 256 : 1;
        const int codes = op == Op::CB ? 256 : 1;
        int count = 0;
        for (int code = 0; code < codes; ++code)
            for (int a = 0; a < 256; ++a)
                for (int b = 0; b < rhs_count; ++b)
                    for (int f = 0; f < 256; f += 16) {
                        check(dut, op, a, b, f, code, reference::evaluate(op, a, b, f, code));
                        ++count;
                    }
        std::printf("PASS %-4s %d\n", names[i], count);
        total += count;
    }
    dut.final();
    std::printf("PASS exhaustive %d\n", total);
}
