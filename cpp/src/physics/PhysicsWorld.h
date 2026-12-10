#pragma once
#include <cstdint>

namespace wc {

class PhysicsWorld {
public:
    PhysicsWorld();
    ~PhysicsWorld();
    bool init();
    void shutdown();
    void addPlanet(float radius);
    uint64_t addStaticBox(float x, float y, float z, float hx, float hy, float hz);
    uint64_t addDynamicBox(float x, float y, float z, float hx, float hy, float hz);
    void removeBody(uint64_t id);
    void step(float dt);
    bool getPosition(uint64_t id, float& x, float& y, float& z);
    bool isAvailable() const;
private:
    struct Impl;
    Impl* impl;
};

} // namespace wc
