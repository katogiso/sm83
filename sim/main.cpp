#include "Vdmg.h"
#include "display.hpp"
#include "cartridge.hpp"
#include <chrono>
#include <thread>
#include <cstdio>
#include <string>

int main(int argc, char** argv) try {
    using namespace dmg;
    if (argc < 2) {
        std::fprintf(stderr,"usage: %s game.gb [--frames N] [--bmp output.bmp] [--headless]\n",argv[0]);
        return 2;
    }
    int limit = 0;
    const char* bmp = nullptr;
    for (int i=2; i<argc; ++i) {
        std::string option = argv[i];
        if (option == "--frames" && i+1 < argc) {
            limit = std::stoi(argv[++i]);
            if (limit < 1) throw std::runtime_error("Expected a positive frame count");
        } else if (option == "--bmp" && i+1 < argc) bmp = argv[++i];
        else if (option == "--headless") SDL_setenv("SDL_VIDEODRIVER","dummy",1);
        else throw std::runtime_error("Unknown or incomplete option: "+option);
    }
    std::ifstream file(argv[1],std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open ROM");
    Cartridge cart(file);
    Display display;
    Frame frame{};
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
        core.keys_i = display.keys;
        for (int i=0; i<70224; ++i) {
            core.clk_i = 0; core.eval();
            core.cart_data_i = cart.read(core.cart_addr_o);
            if (core.cart_wr_o) cart.write(core.cart_addr_o,core.cart_data_o);
            if (core.locked_o) throw std::runtime_error("CPU entered LOCK");
            if (core.valid_o) frame[core.y_o*width+core.x_o] = core.shade_o;
            core.clk_i = 1; core.eval();
        }
        if (!core.lcd_o) frame.fill(0);
        ++frames;
        display.draw(frame,frames == limit ? bmp : nullptr);
        if (!limit) {
            deadline += std::chrono::nanoseconds(70224LL * 1000000000 / 4194304);
            std::this_thread::sleep_until(deadline);
        }
    }
    core.final();
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr,"dmg_sim: %s\n",error.what());
    return 1;
}
