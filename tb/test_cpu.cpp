#include <algorithm>
#include "cpu.hpp"
#include "reference.hpp"
#include <iostream>
#include <map>
#include <vector>

using namespace std;
constexpr int base = 0x10d, imm = 0x89fe, initial_sp = 0xfffe;
struct Vector {
    string page, name, args;
    int code, f, taken, bytes;
    vector<int> path;
    bool load() {
        int n;
        if (!(cin >> page >> code >> f >> taken >> bytes >> n)) return false;
        path.resize(n);
        for (int& op : path) cin >> op;
        cin >> name;
        getline(cin,args);
        if (!args.empty()) args.erase(0,1);
        return true;
    }
};

void test(Cpu& c, const Vector& v) {
    c.label = v.page+" "+v.name+" "+v.args+" F="+to_string(v.f)+" gaps="+to_string(c.gaps);
    c.mem.fill(0x81);
    c.mem[0xffff] = 0x9a;
    c.mem[0xfffe] = v.f;
    // POP AF, then initialize BC, DE, HL and SP.
    int pos = 0x100;
    for (int b : {0xf1,1,0x23,0xc1,0x11,0x34,0xd2,0x21,0x45,0xc3,0x31,0xfe,0xff})
        c.mem[pos++] = b;
    c.reset();
    for (int i = 0; i < 5; ++i) c.instruction();
    const bool cb = v.page == "CB";
    if (cb) c.mem[pos++] = 0xcb;
    c.mem[pos++] = v.code;
    c.mem[pos++] = imm & 255;
    c.mem[pos] = imm >> 8;
    c.mem[initial_sp] = 0xef;
    c.mem[initial_sp+1] = 0xbe;

    map<string,int> r{{"A",0x9a},{"F",v.f},{"B",0xc1},{"C",0x23},{"D",0xd2},
                      {"E",0x34},{"H",0xc3},{"L",0x45},{"SP",initial_sp},{"n8",254},{"n16",imm}};
    auto word = [&](string s) {
        return s == "SP" ? r[s] : 256*r.at(s.substr(0,1))+r.at(s.substr(1));
    };
    auto setword = [&](string s,int value) {
        if (s == "SP") r[s] = value & 65535;
        else {
            r[s.substr(0,1)] = (value >> 8) & 255;
            r[s.substr(1)] = value & (s == "AF" ? 240 : 255);
        }
    };
    int pc = base + v.bytes, bus_value = 0, push = pc;
    const string& n = v.name;
    auto comma = v.args.find(',');
    string a = v.args.substr(0,comma), b = comma == string::npos ? "" : v.args.substr(comma+1);
    bool illegal = n.find("ILLEGAL") == 0;
    if (n == "LD" || n == "LDH") {
        if (b == "SP+e8") {
            setword(a,initial_sp-2);
            r["F"] = 0x30;
        } else if (a == "[a16]" && b == "SP") bus_value = initial_sp;
        else if (a[0] == '[') bus_value = r.at(b);
        else if (b[0] == '[') r[a] = b == "[a8]" ? 0xef : 0x81;
        else if (a.size() == 2) setword(a,b == "n16" ? imm : word(b));
        else r[a] = r.at(b);
        if (a == "[HL+]" || b == "[HL+]") setword("HL",0xc346);
        if (a == "[HL-]" || b == "[HL-]") setword("HL",0xc344);
    } else if (n == "ADD" && a == "HL") {
        int x = word(a), y = word(b);
        setword(a,x+y);
        r["F"] = (v.f & 128) | (((x ^ y ^ (x+y)) & 4096) ? 32 : 0) | (x+y > 65535 ? 16 : 0);
    } else if (n == "ADD" && a == "SP") {
        r["SP"] -= 2;
        r["F"] = 0x30;
    } else if ((n == "INC" || n == "DEC") && a.size() == 2)
        setword(a,word(a)+(n == "INC" ? 1 : -1));
    else if (n == "PUSH") { push = word(a); r["SP"] -= 2; }
    else if (n == "POP") { setword(a,0xbeef); r["SP"] = 0; }
    else if (n == "JP" || n == "JR" || n == "CALL" || n == "RST") {
        if (v.taken) {
            if (n == "CALL" || n == "RST") r["SP"] -= 2;
            if (n == "JR") pc -= 2;
            else if (n == "RST") pc = v.code & 56;
            else pc = a == "HL" ? word("HL") : imm;
        }
    } else if (n == "RET" || n == "RETI") {
        if (v.taken) { pc = 0xbeef; r["SP"] = 0; }
    } else if (cb || (!illegal && n != "DI" && n != "EI" && n != "HALT" && n != "STOP" && n != "NOP")) {
        static const vector<string> names = {"ADD","ADC","SUB","SBC","AND","XOR","OR","CP",
            "INC","DEC","CPL","SCF","CCF","DAA","RLCA","RRCA","RLA","RRA"};
        auto op = cb ? reference::CB : reference::Op(find(names.begin(),names.end(),n)-names.begin());
        string target = cb && !b.empty() ? b : a.empty() ? "A" : a;
        auto val = [&](string s) { return s == "[HL]" ? 0x81 : s.empty() ? 0 : r.at(s); };
        auto out = reference::evaluate(op,val(target),val(b),v.f,v.code);
        r["F"] = out.f;
        if (target == "[HL]") bus_value = out.value;
        else r[target] = out.value;
    }

    int fetch = base;
    const int end_tick = c.ticks + 4*int(v.path.size());
    for (int op : v.path) {
        int addr = 0, data = bus_value;
        switch (op) {
            case 1: case 2: case 3: case 4: case 5: addr = fetch++; break;
            case 7: case 8: addr = 0xc123; break;
            case 9: case 10: addr = 0xd234; break;
            case 11: case 12: addr = 0xc345; break;
            case 13: case 14: addr = imm; break;
            case 15: case 16: addr = 0xfffe; break;
            case 17: case 18: addr = 0xff23; break;
            case 19: addr = imm; data = initial_sp & 255; break;
            case 20: addr = imm+1; data = initial_sp >> 8; break;
            case 21: addr = initial_sp-1; data = push >> 8; break;
            case 22: addr = initial_sp-2; data = push & 255; break;
            case 23: addr = initial_sp; break;
            case 24: addr = initial_sp+1; break;
        }
        bool write = (op >= 8 && op <= 18 && !(op%2)) || (op >= 19 && op <= 22);
        for (int t = 1; t <= 4; ++t) {
            c.d.eval();
            c.check(c.d.op == op && c.d.addr_o == addr, "operation/address");
            c.check(c.d.rd_o == (!write && op != 6 && t == 2) &&
                    c.d.wr_o == (write && t == 3) && c.d.fetch_o == (op <= 2 && t == 2), "strobe");
            c.check(c.d.wdata_o == (write ? data : 0), "write data");
            if (c.d.rd_o) {
                int expected = 0x81;
                if (op == 1) expected = cb ? 0xcb : v.code;
                if (op == 2) expected = v.code;
                if (op == 3 || op == 4) expected = imm & 255;
                if (op == 5) expected = imm >> 8;
                if (op == 15 || op == 23) expected = 0xef;
                if (op == 24) expected = 0xbe;
                c.check(c.mem[addr] == expected,"read data");
            }
            bool last = t == 4 && c.ticks+1 == end_tick;
            c.check(c.tick() == (last && !illegal), "retire");
        }
    }
    auto& d = c.d;
    c.check(d.pc == pc && d.sp == r["SP"] && d.af == word("AF") &&
            d.bc == word("BC") && d.de == word("DE") && d.hl == word("HL") &&
            d.ime == (n=="RETI") && d.locked_o == illegal &&
            d.halted_o == (n=="HALT") && d.stopped_o == (n=="STOP"), "final state");
    if (illegal) for (int i=0; i<8; ++i)
        c.check(!c.tick() && d.locked_o && !d.rd_o && !d.wr_o,"LOCK");
}
void directed(Cpu& c) {
    auto& d = c.d;
    // Load the specified preconditions with real instructions, then JP 0100.
    auto setup = [&](string label, initializer_list<int> program, int af=0, int hl=0,
                     int sp=0xfffe, int bc=0) {
        c.label = label;
        c.mem.fill(0);
        c.reset();
        int pos = 0x100;
        for (int b : {0xf1,1,bc&255,bc>>8,0x11,0,0,0x21,hl&255,hl>>8,
                      0x31,sp&255,sp>>8,0xc3,0,1}) c.mem[pos++] = b;
        c.mem[0xfffe] = af & 255;
        c.mem[0xffff] = af >> 8;
        for (int i=0;i<6;++i) c.instruction();
        c.check(d.pc == 0x100 && d.af == af && d.sp == sp && d.bc == bc &&
                d.hl == hl && !d.de, "setup");
        copy(program.begin(),program.end(),c.mem.begin()+0x100);
        c.ticks = 0;
    };
    auto run = [&](int m) {
        int start = c.ticks;
        c.instruction();
        c.check(c.ticks-start == 4*m,"duration");
    };
    setup("ADC",{0xce,0},0xff10); run(2); c.check(d.af==0xb0,"AF");
    setup("SBC",{0xde,0xff},0x10); run(2); c.check(d.af==0xf0,"AF");
    setup("DAA add",{0x27},0x9a00); run(1); c.check(d.af==0x90,"AF");
    setup("DAA sub",{0x27},0x0f60); run(1); c.check(d.af==0x0940,"AF");
    setup("ADD HL",{9},0x80,0xfff,0xfffe,1); run(2);
    c.check(d.hl==0x1000 && d.af==0xa0,"HL/F");
    setup("ADD SP",{0xe8,0xff},0,0,1); run(4); c.check(!d.sp && d.af==0x30,"SP/F");
    setup("LD HL",{0xf8,0x80},0,0,0x100); run(3);
    c.check(d.hl==0x80 && d.sp==0x100 && !d.af,"HL/SP/F");
    setup("RLCA",{7}); run(1); c.check(!d.af,"AF");
    setup("RLC A",{0xcb,7}); run(2); c.check(d.af==0x80,"AF");
    setup("BIT",{0xcb,0x46},0x10,0xc000); c.mem[0xc000]=0xfe; run(3);
    c.check(d.af==0xb0 && c.mem[0xc000]==0xfe,"BIT");
    setup("RLC",{0xcb,6},0,0xc000); c.mem[0xc000]=0x81; run(4);
    c.check(d.af==0x10 && c.mem[0xc000]==3,"RLC");
    setup("wrap",{8,255,255},0,0,0x1234); run(5);
    c.check(c.mem[0xffff]==0x34 && c.mem[0]==0x12,"wrap");
    setup("POP AF",{0xf1}); c.mem[0xfffe]=255; c.mem[0xffff]=0x12; run(3);
    c.check(d.af==0x12f0 && !d.sp,"mask");
    setup("JR NZ",{0x20,0xfe}); run(3); c.check(d.pc==0x100,"taken");
    setup("JR NZ",{0x20,0xfe},0x80); run(2); c.check(d.pc==0x102,"not taken");
    setup("CALL NZ",{0xc4,0x34,0x12},0x80); run(3);
    c.check(d.pc==0x103 && d.sp==0xfffe,"not taken");
    setup("HALT bug",{0x76,0x3e,0x42}); d.pending_i=1; run(1); run(2);
    c.check(d.af==0x3e00 && d.pc==0x102,"repeated fetch");
    for (bool halt : {false,true}) {
        setup("EI interrupt",{0xfb,halt ? 0x76 : 0});
        d.pending_i=halt ? 4 : 5;
        run(1); run(1);
        for (int i=0;i<20;++i) {
            d.eval();
            c.check(d.irq_ack_o==(i==3 ? halt ? 4 : 1 : 0),"ack");
            c.check(!c.tick(),"interrupt retire");
        }
        c.check(d.pc==(halt ? 0x50 : 0x40) && d.sp==0xfffc && !d.ime &&
                c.mem[0xfffc]==(halt ? 1 : 2) && c.mem[0xfffd]==1,"interrupt stack");
    }
    setup("EI DI",{0xfb,0xf3}); d.pending_i=1; run(1); run(1);
    c.check(!d.ime && d.pc==0x102 && !d.irq_ack_o,"DI");
    setup("STOP",{0x10,0xff,0}); run(1);
    c.check(d.stopped_o && d.pc==0x102,"STOP");
    d.wake_i=1; c.tick(); run(1); c.check(d.pc==0x103,"wake");
}

int main() {
    Cpu c;
    Vector v;
    int count = 0;
    while (v.load()) {
        for (bool gaps : {false,true}) {
            c.gaps = gaps;
            test(c,v);
            ++count;
        }
    }
    c.check(count == 4088,"vector count");
    for (bool gaps : {false,true}) { c.gaps = gaps; directed(c); }
    printf("PASS cpu %d instruction cases\n",count);
}
