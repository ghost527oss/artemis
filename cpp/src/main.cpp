#include "GameTypes.h"
#include "WorldGen.h"
#include "Rules.h"
#include "PhysicsWorld.h"
#include "Renderer.h"

#if defined(__has_include)
#  if __has_include(<SDL.h>)
#    include <SDL.h>
#  else
#    include <SDL2/SDL.h>
#  endif
#else
#  include <SDL.h>
#endif
#include <cstdio>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

using namespace wc;

static World world;
static Player player;
static Inventory inv;
static TechState ts;
static PhysicsWorld physics;
static Renderer renderer;
static bool running = true;

static void initGame() {
    generateWorld(world, 40, 24, 12345);
    player.x = world.w / 2;
    player.y = world.h / 2;
    while (player.x >= 0 && player.x < world.w && player.y >= 0 && player.y < world.h &&
           !isWalkable(world.tile[world.idx(player.x, player.y)])) {
        player.x++;
        if (player.x >= world.w) { player.x = 0; player.y++; }
    }
    inv.add("wood", 2);
    inv.add("planks", 4);
    ts.unlocked.insert("stone_age");
    physics.init();
    physics.addPlanet(400.0f);
}

static void doMine() {
    mineAt(world, inv, player.x, player.y);
}

static void processEvents() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) { running = false; return; }
        if (e.type == SDL_KEYDOWN) {
            switch (e.key.keysym.sym) {
                case SDLK_w:
                    if (player.y > 0 && isWalkable(world.tile[world.idx(player.x, player.y - 1)])) player.y--;
                    break;
                case SDLK_s:
                    if (player.y < world.h - 1 && isWalkable(world.tile[world.idx(player.x, player.y + 1)])) player.y++;
                    break;
                case SDLK_a:
                    if (player.x > 0 && isWalkable(world.tile[world.idx(player.x - 1, player.y)])) player.x--;
                    break;
                case SDLK_d:
                    if (player.x < world.w - 1 && isWalkable(world.tile[world.idx(player.x + 1, player.y)])) player.x++;
                    break;
                case SDLK_SPACE:
                    doMine();
                    break;
                case SDLK_ESCAPE:
                    running = false;
                    break;
                default:
                    break;
            }
        }
    }
}

static void loop() {
    processEvents();
    if (!running) {
#ifdef __EMSCRIPTEN__
        emscripten_cancel_main_loop();
#endif
        return;
    }
    physics.step(1.0f / 60.0f);
    renderer.render(world, player);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    initGame();
    if (!renderer.init("WorldCraft C++", 800, 600)) {
        std::fprintf(stderr, "Renderer init failed\n");
        return 1;
    }
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(loop, 0, 1);
#else
    while (running) loop();
#endif
    physics.shutdown();
    renderer.shutdown();
    return 0;
}
