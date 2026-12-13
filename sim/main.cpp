#include "Vdmg.h"
#include "display.hpp"
#include "cartridge.hpp"
#include <chrono>
#include <thread>
#include <filesystem>
#include <cstdio>
#include <string>

int main(int argc, char** argv) try {
    using namespace dmg;
    if (argc < 2) {
        std::fprintf(stderr,"usage: %s game.gb [--frames N] [--bmp output.bmp] [--headless] [--input keys.bin] [--video shades.bin]\n",argv[0]);
        return 2;
    }
    int limit = 0;
    std::ifstream replay;
    const char* input_path = nullptr;
    std::string video_path;
    const char* bmp = nullptr;
    for (int i=2; i<argc; ++i) {
        std::string option = argv[i];
        if (option == "--frames" && i+1 < argc) {
            limit = std::stoi(argv[++i]);
            if (limit < 1) throw std::runtime_error("Expected a positive frame count");
        } else if (option == "--bmp" && i+1 < argc) bmp = argv[++i];
        else if (option == "--input" && i+1 < argc) {
            input_path = argv[++i];
            replay.open(input_path, std::ios::binary);
            if (!replay) throw std::runtime_error("Cannot open input replay");
        } else if (option == "--video" && i+1 < argc) video_path = argv[++i];
        else if (option == "--headless") SDL_setenv("SDL_VIDEODRIVER","dummy",1);
        else throw std::runtime_error("Unknown or incomplete option: "+option);
    }
    const char* driver = SDL_getenv("SDL_VIDEODRIVER");
    if (!limit && (bmp || input_path || !video_path.empty() || (driver && std::string(driver) == "dummy")))
        throw std::runtime_error("Use --frames N for headless runs, replays or captures");
    // Validate all paths before opening a capture for writing.
    namespace fs = std::filesystem;
    auto overlaps = [](const fs::path& a, const fs::path& b) {
        return fs::weakly_canonical(a) == fs::weakly_canonical(b) ||
               (fs::exists(a) && fs::exists(b) && fs::equivalent(a,b));
    };
    for (const std::string& output : {video_path, std::string(bmp ? bmp : "")}) {
        if (!output.empty() && (overlaps(output,argv[1]) ||
            (input_path && overlaps(output,input_path))))
            throw std::runtime_error("Capture would overwrite an input file");
    }
    if (bmp && !video_path.empty() && overlaps(bmp,video_path))
        throw std::runtime_error("Choose different paths for --video and --bmp");
    std::ifstream file(argv[1],std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open ROM");
    Cartridge cart(file);
    std::ofstream video;
    if (!video_path.empty()) {
        video.exceptions(std::ios::badbit | std::ios::failbit);
        video.open(video_path, std::ios::binary);
    }
    Display display;
    Frame frame{}, drawing{};
    Vdmg core;
    core.clk_i = 0; core.rst_i = 1; core.ce_t_i = 1;
    core.checksum_zero_i = cart.checksum_zero();
    core.eval();
    core.clk_i = 1; core.eval();
    core.rst_i = 0;
    int frames = 0;
    using Clock = std::chrono::steady_clock;
    auto deadline = Clock::now();
    while (display.running && (!limit || frames < limit)) {
        display.poll();
        if (!display.running) break;
        if (display.paused && !display.step) {
            SDL_Delay(10);
            deadline = Clock::now();
            continue;
        }
        display.step = false;
        if (replay.is_open()) {
            int mask = replay.get();
            if (mask == EOF) throw std::runtime_error("Missing input at frame "+std::to_string(frames+1));
            core.keys_i = mask;
        } else core.keys_i = display.keys;
        for (int i=0; i<70224; ++i) {
            core.clk_i = 0; core.eval();
            core.cart_data_i = cart.read(core.cart_addr_o);
            if (core.cart_wr_o) cart.write(core.cart_addr_o,core.cart_data_o);
            if (core.locked_o) throw std::runtime_error("CPU entered LOCK at frame "+std::to_string(frames+1)+
                                                      " T="+std::to_string(i+1));
            if (core.valid_o) {
                drawing[core.y_o*width+core.x_o] = core.shade_o;
                // The LCD may have restarted mid-host-frame. Present complete scans.
                if (core.y_o == height-1 && core.x_o == width-1) frame = drawing;
            }
            core.clk_i = 1; core.eval();
        }
        if (!core.lcd_o) frame.fill(0);
        if (video.is_open())
            video.write(reinterpret_cast<const char*>(frame.data()),frame.size());
        ++frames;
        display.draw(frame,frames == limit ? bmp : nullptr);
        if (!limit) {
            deadline += std::chrono::nanoseconds(70224LL * 1000000000 / 4194304);
            std::this_thread::sleep_until(deadline);
        }
    }
    if (video.is_open()) video.close();
    core.final();
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr,"dmg_sim: %s\n",error.what());
    return 1;
}
