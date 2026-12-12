#include "Vdmg_mmu.h"
#include <cstdio>
#include <cstdlib>

struct Bus {
    Vdmg_mmu d;
    int time = 0;
    void tick() {
        d.clk_i = 1; d.eval();
        d.clk_i = 0; d.eval();
        ++time;
    }
    Bus() {
        d.clk_i = 0; d.rst_i = 1; d.eval(); tick();
        d.rst_i = 0; d.ce_t_i = 1;
    }
    void write(int addr, int value) {
        d.addr_i = addr; d.wdata_i = value; d.wr_i = 1;
        tick(); d.wr_i = 0;
    }
    int read(int addr) {
        d.addr_i = addr; d.rd_i = 1;
        tick(); d.rd_i = 0;
        return d.rdata_o;
    }
    void check(bool ok,int line) {
        if (!ok) {
            std::fprintf(stderr,"FAIL line=%d t=%d addr=%04x data=%02x pending=%02x\n",
                         line,time,d.addr_i,d.rdata_o,d.pending_o);
            std::exit(1);
        }
    }
};
#define CHECK(x) b.check((x),__LINE__)
int main() {
    Bus b;
    auto& d = b.d;
    b.write(0xff40,0);
    for (int a : {0x8000,0x9fff,0xc000,0xdfff,0xfe00,0xfe9f,0xff80,0xfffe}) {
        b.write(a,0x56);
        d.ce_t_i = 0; b.write(a,0x9a); d.ce_t_i = 1;
        CHECK(b.read(a)==0x56);
    }
    b.write(0xe000,0xab); CHECK(b.read(0xc000)==0xab);
    b.write(0xddff,0xcd); CHECK(b.read(0xfdff)==0xcd);
    CHECK(b.read(0xfea0)==255);
    d.cart_data_i=0xa5;
    CHECK(b.read(0x4000)==0xa5 && b.read(0xa000)==0xa5);
    b.write(0xffff,31); b.write(0xff0f,0);
    b.write(0xff00,0x20);
    d.keys_i=0x12; d.eval(); CHECK(d.wake_o);
    CHECK(b.read(0xff00)==0xed && d.pending_o==16);
    d.ack_i=16; b.tick(); d.ack_i=0;
    CHECK(!d.pending_o);
    b.write(0xff00,0x10); CHECK(b.read(0xff00)==0xde);
    d.keys_i=0; b.tick();
    b.write(0xff0f,0); b.write(0xff06,0x37); b.write(0xff05,255);
    b.write(0xff04,0); b.write(0xff07,5);
    for(int i=0;i<15;++i) b.tick();
    CHECK(b.read(0xff05)==0 && !d.pending_o);
    b.tick(); b.tick(); d.ack_i=4; b.tick(); d.ack_i=0;
    CHECK(d.pending_o==4 && b.read(0xff05)==0x37);
    b.write(0xff07,0); b.write(0xff02,0x81);
    for(int i=0;i<4096;++i) b.tick();
    CHECK(d.pending_o==12 && b.read(0xff01)==255);
    d.stopped_i=1; b.tick(); d.keys_i=0x10; d.eval();
    CHECK(d.wake_o);
    d.stopped_i=0; b.tick(); CHECK(b.read(0xff04)==0);
    std::puts("PASS MMU, joypad, timer, serial, interrupt flags");
}
