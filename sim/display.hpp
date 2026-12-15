#pragma once
#include <SDL.h>
#include "debugger.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <stdexcept>

namespace dmg {
constexpr int width = 160, height = 144;
using Frame = std::array<uint8_t, width * height>;
constexpr uint32_t palette[] = {0xffe0f8d0, 0xff88c070, 0xff346856, 0xff081820};

class Display {
    struct Video {
        Video() { if (SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError()); }
        ~Video() { SDL_Quit(); }
    } video;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window{nullptr, SDL_DestroyWindow};
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer{nullptr, SDL_DestroyRenderer};
    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> texture{nullptr, SDL_DestroyTexture};
    std::array<uint32_t,width * height> pixels{};
public:
    std::unique_ptr<Debugger> debug;
    bool instruction = false;
    void toggle_debug() {
        if (debug) debug.reset();
        else debug = std::make_unique<Debugger>(window.get());
    }
    bool running = true, paused = false, step = false;
    uint8_t keys = 0; // active high: Start, Select, B, A, Down, Up, Left, Right
    Display() {
        window.reset(SDL_CreateWindow("SM83 | DMG", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                      width*4, height*4, SDL_WINDOW_RESIZABLE));
        if (!window) throw std::runtime_error(SDL_GetError());
        renderer.reset(SDL_CreateRenderer(window.get(), -1, 0));
        if (!renderer || SDL_RenderSetLogicalSize(renderer.get(),width,height))
            throw std::runtime_error(SDL_GetError());
        texture.reset(SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_ARGB8888,
                                        SDL_TEXTUREACCESS_STREAMING, width,height));
        if (!texture) throw std::runtime_error(SDL_GetError());
    }
    void poll() {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_CLOSE) {
                if (debug && e.window.windowID == debug->id()) debug.reset();
                else if (e.window.windowID == SDL_GetWindowID(window.get())) running = false;
            }
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) keys = 0;
            if (e.type != SDL_KEYDOWN && e.type != SDL_KEYUP) continue;
            bool down = e.type == SDL_KEYDOWN;
            auto key = e.key.keysym.sym;
            if (down && !e.key.repeat) {
                if (key == SDLK_ESCAPE) running = false;
                if (key == SDLK_F1) toggle_debug();
                if (key == SDLK_s && paused && debug) instruction = true;
                if (key == SDLK_SPACE) paused = !paused;
                if (key == SDLK_n && paused) step = true;
            }
            constexpr SDL_Keycode mapping[] = {SDLK_RIGHT,SDLK_LEFT,SDLK_UP,SDLK_DOWN,
                                               SDLK_z,SDLK_x,SDLK_RSHIFT,SDLK_RETURN};
            for (int i=0; i<8; ++i) if (key == mapping[i]) {
                if (down) keys |= 1 << i;
                else keys &= ~(1 << i);
            }
        }
    }
    void draw(const Frame& frame, const char* screenshot = nullptr) {
        for (size_t i=0; i<pixels.size(); ++i) pixels[i] = palette[frame[i] & 3];
        if (SDL_UpdateTexture(texture.get(),nullptr,pixels.data(),width*4) ||
            SDL_RenderClear(renderer.get()) || SDL_RenderCopy(renderer.get(),texture.get(),nullptr,nullptr))
            throw std::runtime_error(SDL_GetError());
        SDL_RenderPresent(renderer.get());
        if (screenshot) {
            std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> surface(
                SDL_CreateRGBSurfaceWithFormatFrom(pixels.data(),width,height,32,width*4,
                                                   SDL_PIXELFORMAT_ARGB8888),SDL_FreeSurface);
            if (!surface || SDL_SaveBMP(surface.get(),screenshot)) throw std::runtime_error(SDL_GetError());
        }
    }
};
}
