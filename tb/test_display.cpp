#include "display.hpp"
#include <cstdio>
#include <cassert>

void key(SDL_Keycode code, Uint32 type = SDL_KEYDOWN) {
    SDL_Event e{};
    e.type = type;
    e.key.keysym.sym = code;
    if (SDL_PushEvent(&e) != 1) throw std::runtime_error(SDL_GetError());
}
int main() {
    dmg::Display display;
    dmg::Frame frame{};
    for (int y=0; y<144; ++y)
        for (int x=0; x<160; ++x) frame[y*160+x] = (x/40 + y/36) % 4;
    display.draw(frame, "build/display.bmp");
    auto* image = SDL_LoadBMP("build/display.bmp");
    assert(image && image->w == 160 && image->h == 144);
    for (int i=0;i<4;++i)
        assert(static_cast<Uint32*>(image->pixels)[40*i] == dmg::palette[i]);
    SDL_FreeSurface(image);
    key(SDLK_z); key(SDLK_LEFT); key(SDLK_SPACE); key(SDLK_n);
    display.poll();
    assert(display.keys == 0x12 && display.paused && display.step);
    display.step = false;
    key(SDLK_F1); key(SDLK_s);
    display.poll();
    assert(display.debug && display.instruction && !display.step);
    struct Registers {
        unsigned af=0x01b0, bc=0x0013, de=0x00d8, hl=0x014d, pc=0x100, sp=0xfffe;
        bool ime=false, locked_o=false, stopped_o=false, halted_o=false;
    } cpu;
    display.debug->draw(cpu,true,0,0);
    SDL_Event close{};
    close.type = SDL_WINDOWEVENT;
    close.window.event = SDL_WINDOWEVENT_CLOSE;
    close.window.windowID = display.debug->id();
    assert(SDL_PushEvent(&close) == 1);
    display.poll();
    assert(!display.debug && display.running);
    key(SDLK_LEFT); key(SDLK_z); key(SDLK_z, SDL_KEYUP); key(SDLK_ESCAPE);
    display.poll();
    assert(display.keys == 2 && !display.running);
    std::printf("PASS display driver=%s\n",SDL_GetCurrentVideoDriver());
}
