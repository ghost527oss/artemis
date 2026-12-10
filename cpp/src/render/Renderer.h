#pragma once
#include "GameTypes.h"

namespace wc {

class Renderer {
public:
    bool init(const char* title, int w, int h);
    void shutdown();
    bool handleEvents();
    void render(const World& world, const Player& player);
private:
    void* window_ = nullptr;
    void* renderer_ = nullptr;
    int width_ = 800;
    int height_ = 600;
};

} // namespace wc
