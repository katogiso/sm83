#include "Vsim_top.h"
#include "display.hpp"
#include "startup.hpp"
#include "cartridge.hpp"
#include <chrono>
#include <thread>
#include <filesystem>
#include <cstdio>
#include <string>

int main(int argc, char** argv) try {
    using namespace dmg;
    if (argc < 2) {
        std::fprintf(stderr,"usage: %s game.gb [--debug] [--no-logo] [--steps N | --frames N] [--bmp output.bmp] [--headless] [--input keys.bin] [--video shades.bin]\n",argv[0]);
        return 2;
    }
    int limit = 0;
    int steps = 0;
    bool debug = false, show_logo = true;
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
        else if (option == "--debug") debug = true;
        else if (option == "--no-logo") show_logo = false;
        else if (option == "--steps" && i+1 < argc) {
            steps = std::stoi(argv[++i]);
            if (steps < 1) throw std::runtime_error("Expected a positive step count");
        }
        else if (option == "--headless") SDL_setenv("SDL_VIDEODRIVER","dummy",1);
        else throw std::runtime_error("Unknown or incomplete option: "+option);
    }
    const char* driver = SDL_getenv("SDL_VIDEODRIVER");
    if (steps && (limit || bmp || input_path || !video_path.empty()))
        throw std::runtime_error("--steps cannot be combined with frame limits, replays or captures");
    if (!limit && !steps && (bmp || input_path || !video_path.empty() || (driver && std::string(driver) == "dummy")))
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
    if (show_logo && !debug && !limit && !steps) startup(display);
    if (debug) {
        display.toggle_debug();
        display.paused = !limit;
    }
    Frame frame{}, drawing{};
    Vsim_top core;
    core.clk_i = 0; core.rst_i = 1; core.ce_t_i = 1;
    core.checksum_zero_i = cart.checksum_zero();
    core.eval();
    core.clk_i = 1; core.eval();
    core.rst_i = 0;
    int frames = 0, tick = 0;
    using Clock = std::chrono::steady_clock;
    auto deadline = Clock::now();
    while (display.running && (!limit || frames < limit)) {
        display.poll();
        if (!display.running) break;
        if (display.debug) display.debug->draw(core,display.paused,frames,tick);
        if (!steps && display.paused && !display.step && !display.instruction) {
            display.draw(frame);
            SDL_Delay(30);
            deadline = Clock::now();
            continue;
        }
        const bool single = steps || (display.paused && display.instruction && !display.step);
        display.step = display.instruction = false;
        if (replay.is_open() && !tick) {
            int mask = replay.get();
            if (mask == EOF) throw std::runtime_error("Missing input at frame "+std::to_string(frames+1));
            core.keys_i = mask;
        } else if (!replay.is_open()) core.keys_i = display.keys;
        // retire_o describes the upcoming edge. Sample it before committing T4.
        bool done = false;
        const bool idle = core.halted_o || core.stopped_o;
        const int start = tick;
        while (tick < 70224) {
            core.clk_i = 0; core.eval();
            core.cart_data_i = cart.read(core.cart_addr_o);
            if (core.cart_wr_o) cart.write(core.cart_addr_o,core.cart_data_o);
            if (core.locked_o) throw std::runtime_error("CPU entered LOCK at frame "+std::to_string(frames+1)+
                                                      " T="+std::to_string(tick+1));
            if (core.valid_o) {
                drawing[core.y_o*width+core.x_o] = core.shade_o;
                // The LCD may have restarted mid-host-frame. Present complete scans.
                if (core.y_o == height-1 && core.x_o == width-1) frame = drawing;
            }
            done = single && (idle ? tick-start == 3 : core.retire_o);
            core.clk_i = 1; core.eval();
            ++tick;
            if (done) break;
        }
        if (done && steps && --steps == 0) {
            std::printf("PC=%04X SP=%04X AF=%04X BC=%04X DE=%04X HL=%04X IME=%u HALT=%u STOP=%u T=%lld\n",
                        core.pc,core.sp,core.af,core.bc,core.de,core.hl,core.ime,core.halted_o,
                        core.stopped_o,frames*70224LL+tick);
            break;
        }
        if (tick < 70224) continue;
        // A multi-cycle instruction may span two host frames.
        display.instruction = single && !done;
        tick = 0;
        if (!core.lcd_o) frame.fill(0);
        if (video.is_open())
            video.write(reinterpret_cast<const char*>(frame.data()),frame.size());
        ++frames;
        display.draw(frame,frames == limit ? bmp : nullptr);
        if (!limit && !steps) {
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
