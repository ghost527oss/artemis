#pragma once
#include "GameTypes.h"
#include <string>
#include <vector>

namespace wc {

struct TechInfo {
    std::string id;
    std::string desc;
    std::vector<std::string> prereqs;
    std::map<std::string, int> cost;
};

struct Recipe {
    std::string id;
    std::map<std::string, int> cost;
    std::map<std::string, int> output;
};

std::vector<TechInfo> allTechs();
std::vector<Recipe> allRecipes();

bool isWalkable(int tile);
bool mineAt(World& world, Inventory& inv, int x, int y);
bool craft(Inventory& inv, const std::string& recipeId);
bool canUnlock(const TechState& ts, const Inventory& inv, const std::string& techId);
bool unlockTech(TechState& ts, Inventory& inv, const std::string& techId);

} // namespace wc
