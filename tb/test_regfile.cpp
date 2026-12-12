#include "Vsm83_regfile.h"
#include "regfile_ref.hpp"
#include <cstdio>
#include <cstdlib>

using namespace regref;
constexpr bool skip = TEST_SKIP_BOOT;

class Bench {
    Vsm83_regfile dut;
    State ref;
    int edges = 0;

    void verify(const Input& in, const char* phase, int sel) {
        const auto expected = ref.words();
        const std::array<int, 6> actual = {
            dut.af_o, dut.bc_o, dut.de_o, dut.hl_o, dut.sp_o, dut.pc_o
        };
        const int read = sel == 6 ? 0 : ref.r[sel];
        if (actual == expected && dut.read_data_o == read) return;
        std::fprintf(stderr,
            "FAIL SKIP_BOOT=%d edge=%d %s reset=%d ce=%d checksum=%d "
            "write=%d byte=%d pair=%d data=%04X F=%d/%X SP=%d/%04X PC=%d/%04X\n"
            "read[%d] expected=%02X actual=%02X\n",
            skip, edges, phase, in.reset, in.ce, in.checksum, in.write, in.byte,
            in.pair, in.data, in.flags_we, in.flags, in.sp_we, in.sp,
            in.pc_we, in.pc, sel, read, dut.read_data_o);
        for (const auto& row : {expected, actual})
            std::fprintf(stderr, "AF=%04X BC=%04X DE=%04X HL=%04X SP=%04X PC=%04X\n",
                         row[0], row[1], row[2], row[3], row[4], row[5]);
        std::exit(EXIT_FAILURE);
    }

public:
    void tick(const Input& in) {
        dut.clk_i = 0;
        dut.rst_i = in.reset;
        dut.hl_step_i = dut.hl_dec_i = 0;
        dut.ce_t_i = in.ce;
        dut.checksum_zero_i = in.checksum;
        dut.write_i = in.write;
        dut.byte_sel_i = in.byte;
        dut.pair_sel_i = in.pair;
        dut.data_i = in.data;
        dut.flags_we_i = in.flags_we;
        dut.flags_i = in.flags;
        dut.sp_we_i = in.sp_we;
        dut.pc_we_i = in.pc_we;
        dut.sp_i = in.sp;
        dut.pc_i = in.pc;
        dut.read_sel_i = in.byte;
        dut.eval();
        if (edges) verify(in, "before", in.byte);
        dut.clk_i = 1;
        dut.eval();
        ref.step(in, skip);
        ++edges;
        for (int sel = 0; sel < 8; ++sel) {
            dut.read_sel_i = sel;
            dut.eval();
            verify(in, "after", sel);
        }
    }

    void finish() {
        dut.final();
        std::printf("PASS regfile SKIP_BOOT=%d edges=%d\n", skip, edges);
    }
};

int main() {
    Bench bench;
    Input in;
    in.write = Pair;
    in.pair = 3;
    in.data = 0xffff;
    in.flags_we = in.sp_we = in.pc_we = true;
    in.flags = 5;
    in.sp = 0x1234;
    in.pc = 0x5678;
    for (int mode = 0; mode < 4; ++mode) {
        in.checksum = mode & 1;
        in.ce = mode & 2;
        in.reset = true;
        bench.tick(in);
        in.reset = false;
        in.ce = true;
        bench.tick(in);
    }

    // Sweep all byte slots, including ignored [HL], alone and with ALU flags.
    for (int slot = 0; slot < 8; ++slot) {
        in = {};
        in.write = Byte;
        in.byte = slot;
        for (int value = 0; value < 256; ++value) {
            in.data = 0xa500 | value;
            in.flags_we = false;
            bench.tick(in);
            in.flags_we = true;
            in.data ^= 255;
            for (int f = 0; f < 16; ++f) {
                in.flags = f;
                bench.tick(in);
            }
        }
    }
    for (int dest = 0; dest < 6; ++dest) {
        in = {};
        in.write = dest < 4 ? Pair : None;
        in.pair = dest % 4;
        in.sp_we = dest == 4;
        in.pc_we = dest == 5;
        for (int value = 0; value < 65536; ++value) {
            in.data = in.sp = in.pc = value;
            bench.tick(in);
        }
    }

    // Exercise independent enables, stalled edges and resumption.
    for (int mode = 0; mode < 3; ++mode)
        for (int mask = 0; mask < 8; ++mask)
            for (int i = 0; i < 256; ++i) {
                in.write = static_cast<Write>(mode);
                in.byte = i % 8;
                in.pair = (i / 8) % 4;
                in.flags_we = mask & 1;
                in.pc_we = mask & 2;
                in.sp_we = mask & 4;
                in.flags = i % 16;
                in.data = (i * 4099) & 65535;
                in.pc = in.data ^ 0x5555;
                in.sp = in.data ^ 0xaaaa;
                in.ce = false;
                bench.tick(in);
                in.ce = true;
                bench.tick(in);
            }
    // Re-reset from dirty state, including BC, DE and HL.
    for (int pair = 0; pair < 4; ++pair) {
        in.write = Pair;
        in.pair = pair;
        in.data = 0xbeef;
        bench.tick(in);
    }
    in.reset = true;
    in.ce = false;
    bench.tick(in);
    bench.finish();
}
