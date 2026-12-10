#include "WorldGen.h"
#include "Noise.h"
#include <cmath>

namespace wc {

void generateWorld(World& world, int w, int h, unsigned seed) {
    world.w = w;
    world.h = h;
    world.tile.assign((size_t)w * h, TILE_GRASS);
    world.hp.assign((size_t)w * h, 0);

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            double nx = (x - w / 2.0) * 0.18 + (double)seed * 0.001;
            double ny = (y - h / 2.0) * 0.18 + (double)seed * 0.002;
            double e = noise2(nx, ny);
            int t = TILE_GRASS;
            if (e < -0.6) t = TILE_WATER;
            else if (e > 1.2) t = TILE_MOUNTAIN;
            else if (e > 0.7) t = TILE_STONE;
            world.tile[world.idx(x, y)] = t;

            double r = std::fabs(noise2(nx * 3.7, ny * 3.7));
            if (t == TILE_GRASS && r > 0.85) { world.tile[world.idx(x, y)] = TILE_TREE; world.hp[world.idx(x, y)] = 3; }
            else if (t == TILE_STONE && r > 0.9) { world.tile[world.idx(x, y)] = TILE_ROCK; world.hp[world.idx(x, y)] = 4; }
            else if (t == TILE_STONE && r > 0.93) {
                double o = noise2(nx * 7.0, ny * 7.0);
                if (o > 0.5) { world.tile[world.idx(x, y)] = TILE_ORE_IRON; world.hp[world.idx(x, y)] = 5; }
                else if (o > 0.0) { world.tile[world.idx(x, y)] = TILE_ORE_COAL; world.hp[world.idx(x, y)] = 5; }
                else if (o > -0.5) { world.tile[world.idx(x, y)] = TILE_ORE_COPPER; world.hp[world.idx(x, y)] = 5; }
                else { world.tile[world.idx(x, y)] = TILE_ORE_GOLD; world.hp[world.idx(x, y)] = 5; }
            }
        }
    }
    // mines
    for (int i = 0; i < 4; ++i) {
        int x = 5 + (int)(std::fabs(noise2(i * 3.1, i * 2.7)) * (w - 10));
        int y = 3 + (int)(std::fabs(noise2(i * 7.1, i * 1.9)) * (h - 6));
        if (x >= 0 && x < w && y >= 0 && y < h && world.tile[world.idx(x, y)] != TILE_WATER) {
            world.tile[world.idx(x, y)] = TILE_MINE;
            world.hp[world.idx(x, y)] = 0;
        }
    }
}

} // namespace wc
