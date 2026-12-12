#include "cpu.hpp"
#include <fstream>
#include <vector>
#include <iterator>

// Minimal DMG peripherals for CPU acceptance ROMs. One step per enabled T.
struct Machine : Cpu {
    std::vector<unsigned char> rom;
    int bank = 1, div = 0xabcc, reload = 0, dot = 0;
    std::string serial;
    bool moon;
    int serial_ticks = 0;
    int read(int a) {
        if (a < 0x4000) return rom[a];
        if (a < 0x8000) return rom[(bank*0x4000 + a-0x4000) % rom.size()];
        if (a >= 0xe000 && a < 0xfe00) a -= 0x2000;
        switch (a) {
            case 0xff00: return 0xff;
            case 0xff4d: return 0xff; // KEY1 unavailable on DMG
            case 0xff04: return div >> 8;
            case 0xff07: return mem[a] | 0xf8;
            case 0xff0f: return mem[a] | 0xe0;
            case 0xff44: return dot / 456;
            case 0xff41: return 0x80 | (mem[a]&0x78) | (dot/456 == mem[0xff45] ? 4 : 0) |
                (dot >= 144*456 ? 1 : dot%456 < 80 ? 2 : dot%456 < 252 ? 3 : 0);
            default: return mem[a];
        }
    }
    bool timer() const {
        static const int bits[] = {9,3,5,7};
        int tac = mem[0xff07];
        return (tac & 4) && (div & (1 << bits[tac & 3]));
    }
    void write(int a, int v) {
        if (a < 0x8000) {
            if (a >= 0x2000 && a < 0x4000) {
                bank = v & 31;
                if (!bank) bank = 1;
            }
            return;
        }
        if (a >= 0xe000 && a < 0xfe00) a -= 0x2000;
        if (a == 0xff04) div = 0;
        if (a == 0xff05) reload = 0;
        if (a == 0xff02 && (v & 0x81) == 0x81) {
            serial_ticks = 4096;
            serial += char(mem[0xff01]);
            if (!moon) { std::putchar(mem[0xff01]); std::fflush(stdout); }
        }
        mem[a] = v;
    }
    bool run(const char* file) {
        label = file;
        std::ifstream input(file,std::ios::binary);
        rom.assign(std::istreambuf_iterator<char>(input), {});
        check(rom.size() >= 32768,"invalid ROM");
        moon = label.find("mts-") != std::string::npos;
        d.checksum_zero_i = rom[0x14d] == 0;
        mem[0xff40] = 0x91;
        mem[0xff0f] = 1;
        reset();
        int limit = moon ? 12000000 : 400000000;
        for (ticks=0; ticks<limit; ++ticks) {
            d.pending_i = mem[0xffff] & mem[0xff0f] & 31;
            d.clk_i = 0; d.eval();
            if (d.locked_o || d.stopped_o) break;
            int ack = d.irq_ack_o;
            int a = d.addr_o;
            bool rd = d.rd_o, wr = d.wr_o;
            int value = rd ? read(a) : d.wdata_o;
            if (moon && d.fetch_o && value == 0x40) {
                if (d.bc == 0x0305 && d.de == 0x080d && d.hl == 0x1522) return true;
                if (d.bc == 0x4242 && d.de == d.bc && d.hl == d.bc) break;
            }
            d.clk_i = 1; d.eval();
            bool prev = timer();
            if (wr) write(a,value);
            mem[0xff0f] &= ~ack;
            div = (div+1) & 65535;
            // T2 accepts the address. Sample the updated DIV for the T3 response.
            if (rd) d.rdata_i = a == 0xff04 ? read(a) : value;
            if (reload && !--reload) {
                mem[0xff05] = mem[0xff06];
                mem[0xff0f] |= 4;
            }
            if (prev && !timer() && ++mem[0xff05] == 0) reload = 4;
            if (serial_ticks && !--serial_ticks) {
                mem[0xff02] &= 0x7f;
                mem[0xff01] = 255;
                mem[0xff0f] |= 8;
            }
            if (mem[0xff40] & 128) {
                if (++dot == 144*456) mem[0xff0f] |= 1;
                if (dot == 154*456) dot = 0;
            } else dot = 0;
            if (!moon && wr && a == 0xff02) {
                if (serial.find("Passed") != std::string::npos) return true;
                if (serial.find("Failed") != std::string::npos) break;
            }
        }
        return false;
    }
};

int main(int argc,char** argv) {
    int failures = 0;
    for (int i=1;i<argc;++i) {
        Machine m;
        bool pass = m.run(argv[i]);
        std::printf("\n%s %s T=%d PC=%04X BC=%04X DE=%04X HL=%04X\n",
            pass ? "PASS" : "FAIL",argv[i],m.ticks,m.d.pc,m.d.bc,m.d.de,m.d.hl);
        std::fflush(stdout);
        failures += !pass;
    }
    return argc < 2 || failures != 0;
}
