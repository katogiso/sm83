#pragma once
#include <SDL.h>
#include <cstdio>
#include <memory>
#include <stdexcept>

namespace dmg {
class Debugger {
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window{nullptr,SDL_DestroyWindow};
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer{nullptr,SDL_DestroyRenderer};
    static constexpr int w = 420, h = 410;

    // Five columns per glyph, low bit at the top. No external font required.
    void text(int x, int y, const char* str, unsigned color, int scale = 2) {
        static constexpr unsigned char glyph[][5] = {
            {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
            {24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},
            {54,73,73,73,54},{38,73,73,73,62},
            {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
            {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
            {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
            {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
            {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
            {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
            {3,4,120,4,3},{97,81,73,69,67}
        };
        auto* r = renderer.get();
        SDL_SetRenderDrawColor(r,color>>16,color>>8,color,255);
        for (; *str; ++str, x+=7*scale) {
            if (!(*str >= '0' && *str <= '9') && !(*str >= 'A' && *str <= 'Z')) continue;
            const auto& bits = glyph[*str <= '9' ? *str-'0' : *str-'A'+10];
            for (int i=0;i<5;++i) for (int j=0;j<7;++j)
                if (bits[i] & (1<<j)) {
                    SDL_Rect dot{x+i*scale,y+j*scale,scale,scale};
                    SDL_RenderFillRect(r,&dot);
                }
        }
    }
public:
    explicit Debugger(SDL_Window* game) {
        int x,y,gw,gh;
        SDL_GetWindowPosition(game,&x,&y);
        SDL_GetWindowSize(game,&gw,&gh);
        SDL_Rect bounds{};
        if (!SDL_GetDisplayUsableBounds(SDL_GetWindowDisplayIndex(game),&bounds)) {
            if (x+gw+12+w > bounds.x+bounds.w && gw+w+24 <= bounds.w) {
                x = bounds.x+(bounds.w-gw-w-12)/2;
                SDL_SetWindowPosition(game,x,y);
            }
            x = SDL_min(x+gw+12,bounds.x+bounds.w-w);
        }
        window.reset(SDL_CreateWindow("SM83 | CPU debugger",x,y,w,h,SDL_WINDOW_RESIZABLE));
        if (!window) throw std::runtime_error(SDL_GetError());
        renderer.reset(SDL_CreateRenderer(window.get(),-1,0));
        if (!renderer || SDL_RenderSetLogicalSize(renderer.get(),w,h))
            throw std::runtime_error(SDL_GetError());
    }
    Uint32 id() const { return SDL_GetWindowID(window.get()); }

    template<class Cpu>
    void draw(const Cpu& cpu, bool paused, int frame, int tick) {
        constexpr unsigned mint=0x81efbf, ink=0xebf2ff, muted=0xa2b6cd, gold=0xffcb74;
        auto* r = renderer.get();
        SDL_SetRenderDrawColor(r,15,24,36,255);
        SDL_RenderClear(r);
        text(22,20,"SM83  CPU",mint,3);
        text(306,24,paused ? "PAUSED" : "RUNNING",paused ? gold : mint);
        char buf[48];
        auto reg = [&](int x,int y,const char* label,unsigned value,bool pair) {
            text(x,y+4,label,muted);
            if (pair) std::snprintf(buf,sizeof buf,"%02X %02X",value>>8,value&255);
            else std::snprintf(buf,sizeof buf,"%04X",value);
            text(x+52,y,buf,pair ? ink : mint,3);
        };
        reg(22,74,"PC",cpu.pc,false); reg(222,74,"SP",cpu.sp,false);
        reg(22,119,"AF",cpu.af,true); reg(222,119,"BC",cpu.bc,true);
        reg(22,164,"DE",cpu.de,true); reg(222,164,"HL",cpu.hl,true);
        for (int i=0;i<4;++i) {
            bool set = cpu.af & (128>>i);
            std::snprintf(buf,sizeof buf,"%c %d","ZNHC"[i],int(set));
            text(22+i*74,216,buf,set ? gold : muted);
        }
        text(318,216,cpu.ime ? "IME 1" : "IME 0",cpu.ime ? gold : muted);
        text(22,252,cpu.locked_o ? "LOCK" : cpu.stopped_o ? "STOP" :
             cpu.halted_o ? "HALT" : "ACTIVE",ink);
        std::snprintf(buf,sizeof buf,"FRAME %d  T %d",frame,tick);
        text(22,286,buf,muted);
        SDL_SetRenderDrawColor(r,52,72,94,255);
        for (int y : {56,201,322}) SDL_RenderDrawLine(r,22,y,w-22,y);
        text(22,342,"SPACE  PAUSE OR RESUME",ink);
        text(22,374,"S  STEP    N  NEXT FRAME",ink);
        SDL_RenderPresent(r);
    }
};
}
