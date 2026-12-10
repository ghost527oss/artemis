#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cstdint>

namespace wc {

enum TileType {
    TILE_GRASS = 0,
    TILE_WATER,
    TILE_STONE,
    TILE_MOUNTAIN,
    TILE_TREE,
    TILE_ROCK,
    TILE_ORE_COAL,
    TILE_ORE_IRON,
    TILE_ORE_COPPER,
    TILE_ORE_GOLD,
    TILE_MINE
};

struct Inventory {
    std::map<std::string, int> items;
    int get(const std::string& k) const {
        auto it = items.find(k);
        return it == items.end() ? 0 : it->second;
    }
    void add(const std::string& k, int n) { items[k] += n; }
    bool remove(const std::string& k, int n) {
        if (get(k) < n) return false;
        items[k] -= n;
        if (items[k] <= 0) items.erase(k);
        return true;
    }
};

struct TechState {
    std::set<std::string> unlocked;
    bool has(const std::string& t) const { return unlocked.count(t) > 0; }
};

struct World {
    int w = 0;
    int h = 0;
    std::vector<int> tile;
    std::vector<int> hp;
    int idx(int x, int y) const { return y * w + x; }
};

struct Player {
    int x = 0;
    int y = 0;
    int hp = 100;
};

} // namespace wc
