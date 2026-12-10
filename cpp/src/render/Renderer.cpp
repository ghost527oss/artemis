#include "Renderer.h"
#include "GameTypes.h"
#if defined(__has_include)
#  if __has_include(<SDL.h>)
#    include <SDL.h>
#  else
#    include <SDL2/SDL.h>
#  endif
#else
#  include <SDL.h>
#endif

namespace wc {

bool Renderer::init(const char* title, int w, int h) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    width_ = w;
    height_ = h;
    SDL_Window* win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                      w, h, SDL_WINDOW_SHOWN);
    if (!win) { SDL_Quit(); return false; }
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) { SDL_DestroyWindow(win); SDL_Quit(); return false; }
    window_ = win;
    renderer_ = ren;
    return true;
}

void Renderer::shutdown() {
    if (renderer_) SDL_DestroyRenderer((SDL_Renderer*)renderer_);
    if (window_) SDL_DestroyWindow((SDL_Window*)window_);
    SDL_Quit();
    renderer_ = nullptr;
    window_ = nullptr;
}

bool Renderer::handleEvents() {
    return true;
}

void Renderer::render(const World& world, const Player& player) {
    SDL_Renderer* ren = (SDL_Renderer*)renderer_;
    SDL_SetRenderDrawColor(ren, 10, 15, 30, 255);
    SDL_RenderClear(ren);
    int cell = 8;
    int offX = (width_ - world.w * cell) / 2;
    int offY = (height_ - world.h * cell) / 2;
    for (int y = 0; y < world.h; ++y) {
        for (int x = 0; x < world.w; ++x) {
            int t = world.tile[world.idx(x, y)];
            switch (t) {
                case TILE_WATER: SDL_SetRenderDrawColor(ren, 20, 60, 120, 255); break;
                case TILE_STONE: SDL_SetRenderDrawColor(ren, 120, 120, 120, 255); break;
                case TILE_MOUNTAIN: SDL_SetRenderDrawColor(ren, 80, 80, 90, 255); break;
                case TILE_TREE: SDL_SetRenderDrawColor(ren, 30, 120, 40, 255); break;
                case TILE_ROCK: SDL_SetRenderDrawColor(ren, 100, 90, 70, 255); break;
                case TILE_ORE_COAL: SDL_SetRenderDrawColor(ren, 40, 40, 40, 255); break;
                case TILE_ORE_IRON: SDL_SetRenderDrawColor(ren, 180, 120, 90, 255); break;
                case TILE_ORE_COPPER: SDL_SetRenderDrawColor(ren, 180, 100, 50, 255); break;
                case TILE_ORE_GOLD: SDL_SetRenderDrawColor(ren, 220, 180, 40, 255); break;
                case TILE_MINE: SDL_SetRenderDrawColor(ren, 120, 80, 40, 255); break;
                default: SDL_SetRenderDrawColor(ren, 60, 120, 60, 255); break;
            }
            SDL_Rect r{offX + x * cell, offY + y * cell, cell - 1, cell - 1};
            SDL_RenderFillRect(ren, &r);
        }
    }
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    SDL_Rect pr{offX + player.x * cell, offY + player.y * cell, cell, cell};
    SDL_RenderFillRect(ren, &pr);
    SDL_RenderPresent(ren);
}

} // namespace wc
