#pragma once
#include <vector>
#include <cstdint>
#include <cmath>

namespace wc {

/* ---------- small vector type ---------- */
struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

inline Vec3 operator+(const Vec3& a, const Vec3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator-(const Vec3& a) { return {-a.x, -a.y, -a.z}; }
inline Vec3 operator*(const Vec3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline Vec3 operator*(float s, const Vec3& a) { return a * s; }
inline Vec3& operator+=(Vec3& a, const Vec3& b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
inline float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float length(const Vec3& a) { return std::sqrt(dot(a, a)); }
inline Vec3 normalize(const Vec3& a) {
    float l = length(a);
    return l > 1e-6f ? a * (1.0f / l) : Vec3{0.0f, 1.0f, 0.0f};
}

/* ---------- planet data ---------- */
struct TerrainVertex {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    uint32_t color = 0xffffffu;
};

struct PlanetTree {
    Vec3 pos;            // trunk base, already sunk into the soil
    float scale = 1.0f;
    float yaw = 0.0f;
    uint8_t type = 0;    // 0 oak, 1 pine, 2 birch
    uint8_t hp = 3;
    bool alive = true;
};

struct PlanetRock {
    Vec3 pos;
    float scale = 1.0f;
    uint8_t type = 0;    // 0 stone, 1 coal, 2 iron, 3 copper, 4 gold
    uint8_t hp = 4;
    bool alive = true;
};

struct PlacedBlock {
    Vec3 pos;
    uint8_t type = 0; // 0 wood, 1 stone
};

struct PlayerState {
    Vec3 pos{0.0f, 410.0f, 0.0f};
    float yaw = 0.0f;
    float pitch = -0.08f;
    int hp = 100;
};

struct Planet {
    static constexpr float R = 400.0f;
    int segX = 160;
    int segY = 80;
    std::vector<float> height;          // (segX+1) * (segY+1)
    std::vector<TerrainVertex> verts;
    std::vector<uint32_t> tris;         // 3 indices per triangle
    std::vector<PlanetTree> trees;
    std::vector<PlanetRock> rocks;
    std::vector<PlacedBlock> blocks;

    Vec3 dirAt(int ix, int iy) const;
    float elevationFor(const Vec3& d) const;   // raw field, not clamped to sea level
    float surfaceHeight(const Vec3& d) const;  // height of the drawn mesh (bilinear)
};

/* build the planet mesh, then the forest and the rocks */
void generatePlanet(Planet& p, unsigned seed = 12345u);

/* raw height field, shared by mesh, trees and player */
float rawElevation(const Vec3& d);

} // namespace wc
