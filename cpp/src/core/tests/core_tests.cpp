#include "GameTypes.h"
#include "WorldGen.h"
#include "Rules.h"
#include <cassert>
#include <iostream>

using namespace wc;

int main() {
    // World generation
    World w;
    generateWorld(w, 20, 12, 42);
    assert(w.w == 20 && w.h == 12);
    assert((int)w.tile.size() == 20 * 12);
    assert((int)w.hp.size() == 20 * 12);

    // Walkability
    assert(isWalkable(TILE_GRASS));
    assert(!isWalkable(TILE_WATER));
    assert(!isWalkable(TILE_MOUNTAIN));

    // Inventory
    Inventory inv;
    inv.add("wood", 5);
    assert(inv.get("wood") == 5);
    assert(inv.remove("wood", 2));
    assert(inv.get("wood") == 3);
    assert(!inv.remove("wood", 10));

    // Mining a tree
    World w2;
    generateWorld(w2, 40, 24, 7);
    // find a tree
    int tx = -1, ty = -1;
    for (int y = 0; y < w2.h && tx < 0; ++y)
        for (int x = 0; x < w2.w; ++x)
            if (w2.tile[w2.idx(x, y)] == TILE_TREE) { tx = x; ty = y; break; }
    assert(tx >= 0);
    int beforeWood = inv.get("wood");
    // mine hp times
    for (int i = 0; i < 3; ++i) assert(mineAt(w2, inv, tx, ty));
    assert(w2.tile[w2.idx(tx, ty)] == TILE_GRASS);
    assert(inv.get("wood") >= beforeWood + 4);

    // Crafting
    Inventory inv2;
    inv2.add("wood", 4);
    assert(craft(inv2, "planks"));
    assert(inv2.get("planks") == 2);
    assert(inv2.get("wood") == 2);
    assert(craft(inv2, "planks")); // second craft uses remaining wood
    assert(inv2.get("wood") == 0);
    assert(inv2.get("planks") == 4);

    // Tech tree
    TechState ts;
    ts.unlocked.insert("stone_age");
    Inventory inv3;
    inv3.add("copper", 4);
    inv3.add("coal", 2);
    assert(canUnlock(ts, inv3, "bronze"));
    assert(unlockTech(ts, inv3, "bronze"));
    assert(ts.has("bronze"));
    assert(inv3.get("copper") == 0);

    // Cannot unlock iron without bronze? bronze present, need iron+coal
    assert(!canUnlock(ts, inv3, "iron")); // missing resources

    std::cout << "All core tests passed.\n";
    return 0;
}
