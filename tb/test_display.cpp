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
    key(SDLK_z, SDL_KEYUP); key(SDLK_ESCAPE);
    display.poll();
    assert(display.keys == 2 && !display.running);
    std::printf("PASS display driver=%s\n",SDL_GetCurrentVideoDriver());
}
