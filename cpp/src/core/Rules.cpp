#include "Rules.h"
#include <algorithm>

namespace wc {

std::vector<TechInfo> allTechs() {
    return {
        {"stone_age", "Stone Age: basic tools from stone and wood.", {}, {{"wood",2},{"stone",2}}},
        {"bronze", "Bronze: needs copper; stronger tools.", {"stone_age"}, {{"copper",4},{"coal",2}}},
        {"iron", "Iron: smelt iron ore; harder gear.", {"bronze"}, {{"iron",3},{"coal",2}}},
        {"steel", "Steel: iron + coal in a furnace.", {"iron"}, {{"iron",4},{"coal",4}}},
        {"electricity", "Electricity: copper wire + generator.", {"steel"}, {{"copper",6},{"iron",2}}},
        {"rocket", "Rocket: steel + fuel + electronics.", {"electricity"}, {{"steel",8},{"copper",4},{"coal",6}}},
    };
}

std::vector<Recipe> allRecipes() {
    return {
        {"planks", {{"wood",2}}, {{"planks",2}}},
        {"stick", {{"wood",1}}, {{"stick",2}}},
        {"stone_pick", {{"stone",3},{"stick",2}}, {{"stone_pick",1}}},
        {"brick", {{"stone",1},{"coal",1}}, {{"brick",1}}},
    };
}

bool isWalkable(int tile) {
    return tile != TILE_WATER && tile != TILE_MOUNTAIN;
}

static const TechInfo* findTech(const std::string& id) {
    static std::vector<TechInfo> ts = allTechs();
    for (auto &t : ts) if (t.id == id) return &t;
    return nullptr;
}

static const Recipe* findRecipe(const std::string& id) {
    static std::vector<Recipe> rs = allRecipes();
    for (auto &r : rs) if (r.id == id) return &r;
    return nullptr;
}

bool mineAt(World& world, Inventory& inv, int x, int y) {
    if (x < 0 || y < 0 || x >= world.w || y >= world.h) return false;
    int t = world.tile[world.idx(x, y)];
    int &h = world.hp[world.idx(x, y)];
    if (t == TILE_TREE || t == TILE_ROCK || t == TILE_ORE_COAL || t == TILE_ORE_IRON ||
        t == TILE_ORE_COPPER || t == TILE_ORE_GOLD) {
        --h;
        if (h <= 0) {
            if (t == TILE_TREE) { inv.add("wood", 4); inv.add("sapling", 1); }
            else if (t == TILE_ROCK) { inv.add("stone", 3); }
            else if (t == TILE_ORE_COAL) { inv.add("coal", 2); }
            else if (t == TILE_ORE_IRON) { inv.add("iron", 2); }
            else if (t == TILE_ORE_COPPER) { inv.add("copper", 2); }
            else if (t == TILE_ORE_GOLD) { inv.add("gold", 2); }
            world.tile[world.idx(x, y)] = TILE_GRASS;
            h = 0;
        }
        return true;
    }
    if (t == TILE_MINE) {
        inv.add("coal", 1);
        inv.add("iron", 1);
        return true;
    }
    return false;
}

bool craft(Inventory& inv, const std::string& recipeId) {
    const Recipe* r = findRecipe(recipeId);
    if (!r) return false;
    for (auto &kv : r->cost) if (inv.get(kv.first) < kv.second) return false;
    for (auto &kv : r->cost) inv.remove(kv.first, kv.second);
    for (auto &kv : r->output) inv.add(kv.first, kv.second);
    return true;
}

bool canUnlock(const TechState& ts, const Inventory& inv, const std::string& techId) {
    const TechInfo* t = findTech(techId);
    if (!t || ts.has(techId)) return false;
    for (auto &r : t->prereqs) if (!ts.has(r)) return false;
    for (auto &kv : t->cost) if (inv.get(kv.first) < kv.second) return false;
    return true;
}

bool unlockTech(TechState& ts, Inventory& inv, const std::string& techId) {
    if (!canUnlock(ts, inv, techId)) return false;
    const TechInfo* t = findTech(techId);
    for (auto &kv : t->cost) inv.remove(kv.first, kv.second);
    ts.unlocked.insert(techId);
    return true;
}

} // namespace wc
