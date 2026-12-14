// Optional standalone libretro host. No emulator core is linked into dmg_sim.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <vector>

namespace {
using namespace std;
struct Game { const char* path; const void* data; size_t size; const char* meta; };
using Frame = array<uint32_t,160*144>;
vector<Frame> frames;
unsigned format=0, buttons=0;
bool invalid_video=false;

bool environment(unsigned cmd,void* data) {
    if (cmd==3) { // GET_CAN_DUPE
        *static_cast<bool*>(data)=true;
        return true;
    }
    if (cmd==10) { // SET_PIXEL_FORMAT
        memcpy(&format,data,sizeof(format));
        return format<=2;
    }
    return false;
}

void video(const void* data,unsigned w,unsigned h,size_t pitch) {
    if (!data) {
        if (frames.empty()) invalid_video=true;
        else frames.push_back(frames.back());
        return;
    }
    size_t bytes=format==1 ? 4 : 2;
    if (w!=160 || h!=144 || pitch<w*bytes) { invalid_video=true; return; }
    Frame& frame=frames.emplace_back();
    for (unsigned y=0; y<h; ++y) {
        auto row = static_cast<const uint8_t*>(data)+y*pitch;
        for (unsigned x=0; x<w; ++x) {
            uint16_t small;
            if (bytes==4) memcpy(&frame[y*w+x],row+x*4,4);
            else {
                memcpy(&small,row+x*2,2);
                frame[y*w+x]=small;
            }
        }
    }
}
int16_t state(unsigned port,unsigned device,unsigned,unsigned button) {
    constexpr unsigned mask[]={32,0,64,128,4,8,2,1,16};
    return port==0 && device==1 && button<size(mask) && (buttons & mask[button]);
}
void poll() {}
void sample(int16_t,int16_t) {}
size_t batch(const int16_t*,size_t n) { return n; }

struct Library {
    void* handle;
    explicit Library(const char* path) : handle(dlopen(path,RTLD_NOW|RTLD_LOCAL)) {
        if (!handle) throw runtime_error(dlerror());
    }
    ~Library() { dlclose(handle); }
    template<class Signature> Signature* symbol(const char* name) const {
        auto ptr=dlsym(handle,name);
        if (!ptr) throw runtime_error(dlerror());
        return reinterpret_cast<Signature*>(ptr);
    }
};

void run(const char* path) {
    ifstream input("build/roms/2048.gb",ios::binary), keys("build/game.keys",ios::binary);
    vector<char> rom(istreambuf_iterator<char>(input),{});
    if (rom.empty() || !keys) throw runtime_error("missing ROM or keys");
    Library lib(path);
    lib.symbol<void(decltype(&environment))>("retro_set_environment")(environment);
    lib.symbol<void(decltype(&video))>("retro_set_video_refresh")(video);
    lib.symbol<void(decltype(&state))>("retro_set_input_state")(state);
    lib.symbol<void(decltype(&poll))>("retro_set_input_poll")(poll);
    lib.symbol<void(decltype(&sample))>("retro_set_audio_sample")(sample);
    lib.symbol<void(decltype(&batch))>("retro_set_audio_sample_batch")(batch);
    auto step=lib.symbol<void()>("retro_run");
    auto load=lib.symbol<bool(const Game*)>("retro_load_game");
    auto unload=lib.symbol<void()>("retro_unload_game");
    auto deinit=lib.symbol<void()>("retro_deinit");
    lib.symbol<void()>("retro_init")();
    Game game{nullptr,rom.data(),rom.size(),nullptr};
    if (!load(&game)) {
        deinit();
        throw runtime_error("Gambatte rejected ROM");
    }
    char key;
    while (keys.get(key)) {
        buttons=static_cast<unsigned char>(key);
        step();
    }
    unload();
    deinit();
    if (invalid_video || frames.size()!=210) throw runtime_error("invalid Gambatte frames");
    map<uint32_t,unsigned,greater<uint32_t>> colors;
    for (const auto& frame : frames) for (auto v : frame) colors[v]=0;
    if (colors.size()!=4) throw runtime_error("expected four monochrome shades");
    unsigned shade=0;
    for (auto& pair : colors) pair.second=shade++;
    ofstream out("build/gambatte.raw",ios::binary);
    out.exceptions(ios::failbit|ios::badbit);
    for (const auto& frame : frames) for (auto v : frame) out.put(char(colors.at(v)));
    out.close();
}
} // namespace

int main(int argc,char** argv) try {
    if (argc!=2) throw std::runtime_error("expected libretro library path");
    run(argv[1]);
} catch (const std::exception& e) {
    std::cerr << "FAIL Gambatte: " << e.what() << '\n';
    return 1;
}
