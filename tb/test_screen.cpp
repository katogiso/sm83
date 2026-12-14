// Generate independent SM83 test programs, then check the SDL captures.
#include <SDL.h>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
using namespace std;
struct Program {
    array<uint8_t,32768> rom{};
    size_t pos = 0x150;
    Program() {
        rom[0x100] = 0xc3;
        rom[0x101] = 0x50;
        rom[0x102] = 1;
        store(0xff40,0);
    }
    void emit(initializer_list<int> bytes) {
        for (int b : bytes) rom.at(pos++) = b;
    }
    void store(int addr,int data) {
        emit({0x3e,data,0xea,addr & 255,addr >> 8});
    }
    void save(const string& name,int control) {
        store(0xff40,control);
        emit({0x18,0xfe});
        ofstream f("build/"+name+".gb",ios::binary);
        f.exceptions(ios::failbit | ios::badbit);
        f.write(reinterpret_cast<const char*>(rom.data()),rom.size());
        f.close();
    }
};

void generate() {
    for (int control : {0x91,0x89}) {
        Program p;
        p.store(0xff47,0xe4);
        p.store(0xff42,254);
        p.store(0xff43,253);
        p.store(control & 8 ? 0x9c00 : 0x9800,1);
        const int base = control & 16 ? 0x8000 : 0x9000;
        for (int i=0; i<8; ++i) {
            p.store(base+16+2*i,255);
            p.store(base+17+2*i,255);
            p.store(base+2*i,0x55);
            p.store(base+2*i+1,i & 2 ? 255 : 0);
        }
        p.save(control & 16 ? "unsigned" : "background",control);
    }

    Program objects;
    objects.store(0xff47,0xe4);
    objects.store(0xff48,0xe4);
    objects.store(0xff49,0x1b);
    objects.store(0xff4a,32);
    objects.store(0xff4b,47);
    for (int row=0; row<8; ++row) {
        for (int tile=0; tile<5; ++tile) {
            int addr=0x8000+16*tile+2*row;
            objects.store(addr,tile==4 ? (row==0 ? 128 : 0) : (tile & 1 ? 255 : 0));
            objects.store(addr+1,tile & 2 ? 255 : 0);
        }
    }
    objects.store(0x9c00,3);
    int oam = 0xfe00;
    auto sprite = [&](int y,int x,int tile,int flags) {
        for (int b : {y+16,x+8,tile,flags}) objects.store(oam++,b);
    };
    sprite(0,24,1,0); sprite(0,20,2,0); // smaller X wins
    sprite(0,40,2,0); sprite(0,40,1,0); // equal X, first wins
    sprite(0,56,4,0x70); sprite(0,56,1,0); // flips, OBP1 and transparency
    sprite(32,44,2,0x80);
    sprite(56,0,1,0);
    for (int i=0; i<10; ++i) sprite(80,-8,1,0);
    sprite(80,32,1,0); // hidden sprites count against the line limit
    objects.save("objects",0xf3);

    Program tall;
    tall.store(0xff48,0xe4);
    for (int row=0; row<8; ++row) {
        tall.store(0x8020+2*row,255);
        tall.store(0x8031+2*row,255);
    }
    int addr=0xfe00;
    for (int b : {16,8,3,0x40}) tall.store(addr++,b);
    tall.save("tall",0x96);

    Program dma;
    dma.store(0xff48,0xe4);
    for (int row=0; row<8; ++row) dma.store(0x8010+row*2,255);
    addr=0xc000;
    for (int b : {32,24,1,0}) dma.store(addr++,b);
    addr=0xff80;
    for (int b : {0x3e,0xc0,0xe0,0x46,0x3e,40,0x3d,0x20,0xfd,0xc9}) dma.store(addr++,b);
    dma.emit({0xcd,0x80,0xff});
    dma.save("dma",0x92);
}

template<class Expected>
void check(string name, Expected expected) {
    using Surface = unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)>;
    Surface bmp(SDL_LoadBMP(("build/"+name+".bmp").c_str()),SDL_FreeSurface);
    if (!bmp) throw runtime_error(name+" "+SDL_GetError());
    if (bmp->w != 160 || bmp->h != 144 || bmp->format->BitsPerPixel != 32)
        throw runtime_error(name+" invalid capture format");
    Surface image(SDL_ConvertSurfaceFormat(bmp.get(),SDL_PIXELFORMAT_ARGB8888,0),SDL_FreeSurface);
    if (!image) throw runtime_error(SDL_GetError());
    constexpr uint32_t palette[] = {0xffe0f8d0,0xff88c070,0xff346856,0xff081820};
    for (int y=0; y<144; ++y) {
        auto line = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(image->pixels)+y*image->pitch);
        for (int x=0; x<160; ++x) {
            const auto want=palette[expected(x,y)];
            if (line[x]!=want) {
                cerr << name << " x=" << x << " y=" << y << hex << " expected=" << want
                     << " got=" << line[x] << '\n';
                throw runtime_error("pixel mismatch");
            }
        }
    }
}

void verify() {
    for (auto name : {"unsigned","background"}) check(name,[](int x,int y) {
        x=(x+253)%256;
        y=(y+254)%256;
        return x<8 && y<8 ? 3 : (x&1)|(y&2);
    });
    cout << "PASS background 2 x 23040 pixels\n";
    check("objects",[](int x,int y) {
        if (y<8) {
            if ((20<=x && x<28) || (40<=x && x<48) || (x==63 && y==7)) return 2;
            if ((28<=x && x<32) || (56<=x && x<64)) return 1;
        }
        if (32<=y && y<40) {
            if (40<=x && x<48) return 3;
            if (48<=x && x<52) return 2;
        }
        return 56<=y && y<64 && x<8 ? 1 : 0;
    });
    check("tall",[](int x,int y) { return x>=8 || y>=16 ? 0 : y<8 ? 2 : 1; });
    cout << "PASS window, object priority, palettes, flips, line limit and 8x16\n";
    check("dma",[](int x,int y) { return 16<=x && x<24 && 16<=y && y<24; });
    cout << "PASS CPU to HRAM to DMA to sprite\n";
}
} // namespace

int main(int argc, char** argv) try {
    if (argc==2 && std::string(argv[1])=="generate") generate();
    else if (argc==2 && std::string(argv[1])=="verify") verify();
    else throw std::runtime_error("expected generate or verify");
} catch (const std::exception& e) {
    std::cerr << "FAIL " << e.what() << '\n';
    return 1;
}
