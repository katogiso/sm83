#pragma once
#include "display.hpp"
#include <algorithm>

namespace dmg {
// Original two-pixel strokes on a 160 x 144 LCD. Rows 8 and 9 hold the descender.
struct LogoGlyph {
    int width;
    uint8_t rows[10];
};
inline constexpr LogoGlyph logo[] = {
    {6,{51,51,51,51,51,51,51,30}},       // U
    {5,{0,0,15,24,30,3,3,30}},          // s
    {6,{0,0,30,51,51,51,51,30}},        // o
    {6,{0,0,31,51,51,51,51,31,3,30}},   // g
    {2,{3,0,3,3,3,3,3,3}},              // i
    {6,{0,0,51,51,51,51,51,31}},        // u
    {5,{12,12,31,12,12,12,12,7}},       // t
    {6,{0,0,30,51,51,51,51,30}},        // o
    {6,{48,48,51,54,60,60,54,51}},      // k
    {6,{0,0,30,3,31,51,51,31}}          // a
};

inline Frame startup_frame(Uint32 ms) {
    Frame lcd{};
    constexpr int scale = 2, top = (height-10*scale)/2;
    int columns = -1;
    for (const auto& glyph : logo) columns += glyph.width+1;
    int x = (width-columns*scale)/2;
    const int y = -20 + int(std::min(ms/20,Uint32(top+20)));
    for (const auto& glyph : logo) {
        for (int row=0; row<10*scale; ++row) {
            if (y+row < 0) continue;
            for (int col=0; col<glyph.width*scale; ++col)
                if (glyph.rows[row/scale] & (1 << (glyph.width-1-col/scale)))
                    lcd[(y+row)*width+x+col] = 3;
        }
        x += (glyph.width+1)*scale;
    }
    return lcd;
}

// Host time only. Do not clock the CPU or advance the cartridge input stream.
inline void startup(Display& display) {
    const Uint32 start = SDL_GetTicks();
    while (display.running) {
        display.poll();
        const Uint32 elapsed = SDL_GetTicks()-start;
        if (!display.running || elapsed >= 2400 || display.keys || display.paused || display.debug)
            break;
        display.draw(startup_frame(elapsed));
        SDL_Delay(10);
    }
}
}
