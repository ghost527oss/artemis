#pragma once
#include "Planet.h"
#include "GameTypes.h"
#include "TouchControls.h"

namespace wc {

/* first-person camera that walks on the planet surface */
struct Camera {
    Vec3 pos;
    Vec3 up{0.0f, 1.0f, 0.0f};
    Vec3 fwd{0.0f, 0.0f, -1.0f};
    Vec3 right{1.0f, 0.0f, 0.0f};
    float fov = 1.20f;

    void aim(const Vec3& eye, const Vec3& radial, float yaw, float pitch);
    Vec3 heading() const;   // forward direction flattened on the ground
    Vec3 strafe() const;    // right direction flattened on the ground
};

class Renderer {
public:
    bool init(const char* title, int w, int h, bool headless);
    void shutdown();

    void render(const Planet& planet, const PlayerState& player,
                const TouchControls& touch, const Inventory& inv, float dt, bool showInv = false);

    /* writes the current frame to a .bmp file */
    bool screenshot(const char* path);

    bool headless() const { return headless_; }
    int width() const { return width_; }
    int height() const { return height_; }
    void setWindowTitle(const char* text);

private:
    struct Impl;
    Impl* impl_ = nullptr;
    void* window_ = nullptr;
    void* renderer_ = nullptr;
    bool headless_ = false;
    int width_ = 800;
    int height_ = 600;
};

} // namespace wc
