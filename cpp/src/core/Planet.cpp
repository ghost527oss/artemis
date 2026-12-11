#include "Planet.h"
#include <algorithm>
#include <map>
#include <array>
#include <cstring>

namespace wc {

float baseElevation(const Vec3& d);

namespace {

const float PI = 3.14159265358979f;
const Vec3 SPAWN = normalize(Vec3{0.40f, 0.85f, 0.15f});

/* ---------- deterministic 3D value noise ---------- */
inline uint32_t hashU(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
inline float hash3(int x, int y, int z, unsigned seed) {
    uint32_t h = hashU((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)z * 83492791u ^ seed * 2654435761u);
    return (float)(h & 0xffffffu) / (float)0xffffff;
}
inline float smoothf(float t) { return t * t * (3.0f - 2.0f * t); }

float vnoise(const Vec3& p, unsigned seed) {
    int xi = (int)std::floor(p.x), yi = (int)std::floor(p.y), zi = (int)std::floor(p.z);
    float xf = p.x - (float)xi, yf = p.y - (float)yi, zf = p.z - (float)zi;
    float u = smoothf(xf), v = smoothf(yf), w = smoothf(zf);
    float c000 = hash3(xi, yi, zi, seed), c100 = hash3(xi + 1, yi, zi, seed);
    float c010 = hash3(xi, yi + 1, zi, seed), c110 = hash3(xi + 1, yi + 1, zi, seed);
    float c001 = hash3(xi, yi, zi + 1, seed), c101 = hash3(xi + 1, yi, zi + 1, seed);
    float c011 = hash3(xi, yi + 1, zi + 1, seed), c111 = hash3(xi + 1, yi + 1, zi + 1, seed);
    float x00 = c000 + (c100 - c000) * u;
    float x10 = c010 + (c110 - c010) * u;
    float x01 = c001 + (c101 - c001) * u;
    float x11 = c011 + (c111 - c011) * u;
    float y0 = x00 + (x10 - x00) * v;
    float y1 = x01 + (x11 - x01) * v;
    return y0 + (y1 - y0) * w;
}

float fbm(Vec3 p, int octaves, unsigned seed) {
    float amp = 0.5f, sum = 0.0f, norm = 0.0f, freq = 1.0f;
    for (int i = 0; i < octaves; ++i) {
        sum += amp * vnoise(p * freq, seed + (unsigned)i * 17u);
        norm += amp;
        freq *= 2.03f;
        amp *= 0.5f;
    }
    return (sum / norm) * 2.0f - 1.0f;
}

/* same ink as the browser version, so both worlds match */
float forestField(const Vec3& d) {
    return fbm(Vec3{d.x * 3.4f + 21.2f, d.y * 3.4f + 5.9f, d.z * 3.4f + 13.1f}, 3, 11u);
}
float dryField(const Vec3& d) {
    return fbm(Vec3{d.x * 2.1f + 41.5f, d.y * 2.1f + 17.3f, d.z * 2.1f + 29.7f}, 3, 23u);
}
float caveField(const Vec3& d) {
    return fbm(Vec3{d.x * 6.0f + 7.7f, d.y * 6.0f + 3.1f, d.z * 6.0f + 12.4f}, 3, 41u);
}

inline uint32_t rgb(float r, float g, float b) {
    auto clamp8 = [](float v) { return (uint32_t)std::max(0.0f, std::min(255.0f, v)); };
    return (clamp8(r) << 16) | (clamp8(g) << 8) | clamp8(b);
}
inline void unpack(uint32_t c, float& r, float& g, float& b) {
    r = (float)((c >> 16) & 0xff);
    g = (float)((c >> 8) & 0xff);
    b = (float)(c & 0xff);
}
inline uint32_t lerpColor(uint32_t a, uint32_t b, float t) {
    float ar, ag, ab, br, bg, bb;
    unpack(a, ar, ag, ab);
    unpack(b, br, bg, bb);
    return rgb(ar + (br - ar) * t, ag + (bg - ag) * t, ab + (bb - ab) * t);
}
inline uint32_t shade(uint32_t c, float k) {
    float r, g, b;
    unpack(c, r, g, b);
    return rgb(r * k, g * k, b * k);
}

float slopeAt(const Vec3& d) {
    Vec3 t1 = cross(Vec3{0.0f, 1.0f, 0.0f}, d);
    if (length(t1) < 1e-4f) t1 = Vec3{1.0f, 0.0f, 0.0f};
    t1 = normalize(t1);
    Vec3 t2 = normalize(cross(d, t1));
    float e = 0.01f;
    float h0 = baseElevation(d);
    float ha = baseElevation(normalize(d + t1 * e));
    float hb = baseElevation(normalize(d + t2 * e));
    return std::max(std::fabs(ha - h0), std::fabs(hb - h0));
}

/* spacing grid, so trees do not grow on top of each other */
struct TreeGrid {
    float spacing = 4.6f;
    float k = 1.0f;
    std::map<std::array<int, 3>, std::vector<Vec3>> cells;
    explicit TreeGrid(float s) : spacing(s), k(1.0f / (s / Planet::R)) {}
    std::array<int, 3> key(const Vec3& p) const {
        return { (int)std::floor(p.x * k), (int)std::floor(p.y * k), (int)std::floor(p.z * k) };
    }
    bool fits(const Vec3& p) const {
        auto c = key(p);
        for (int ax = -1; ax <= 1; ++ax)
            for (int ay = -1; ay <= 1; ++ay)
                for (int az = -1; az <= 1; ++az) {
                    auto it = cells.find({c[0] + ax, c[1] + ay, c[2] + az});
                    if (it == cells.end()) continue;
                    for (const Vec3& q : it->second)
                        if (dot(q - p, q - p) < spacing * spacing) return false;
                }
        return true;
    }
    void add(const Vec3& p) { cells[key(p)].push_back(p); }
};

float rnd01(unsigned i, unsigned salt) {
    return (float)(hashU(i * 2246822519u + salt * 3266489917u) & 0xffffffu) / (float)0xffffff;
}

} // namespace

Vec3 Planet::dirAt(int ix, int iy) const {
    float u = (float)ix / (float)segX;
    float v = (float)iy / (float)segY;
    float theta = v * PI;
    float phi = u * 2.0f * PI;
    float st = std::sin(theta);
    return normalize(Vec3{-std::cos(phi) * st, std::cos(theta), std::sin(phi) * st});
}

float baseElevation(const Vec3& d) {
    float cont = fbm(Vec3{d.x * 1.7f + 11.3f, d.y * 1.7f + 4.7f, d.z * 1.7f + 8.1f}, 3, 1u);
    float hills = fbm(Vec3{d.x * 4.6f + 2.2f, d.y * 4.6f + 9.4f, d.z * 4.6f + 1.6f}, 4, 2u);
    float ridged = 1.0f - std::fabs(fbm(Vec3{d.x * 2.9f + 5.5f, d.y * 2.9f + 7.7f, d.z * 2.9f + 3.3f}, 3, 3u));
    ridged = std::pow(std::max(0.0f, ridged), 1.35f);
    float h = cont * 9.0f + hills * 5.0f + (ridged * ridged - 0.50f) * 16.0f;
    h += fbm(Vec3{d.x * 38.0f + 3.0f, d.y * 38.0f + 8.0f, d.z * 38.0f + 6.0f}, 2, 13u) * 0.9f;
    float dd = dot(d, SPAWN);
    if (dd > 0.88f) {
        float t = (dd - 0.88f) / 0.12f;
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
        h += smoothf(t) * 7.0f;
    }
    if (h < -1.0f) h = -1.0f - (-1.0f - h) * 0.35f;
    return h;
}

float rawElevation(const Vec3& d) {
    float h = baseElevation(d);
    float sl = slopeAt(d);
    if (h > 0.0f && sl > 1.0f) h *= (1.0f - std::min(0.25f, (sl - 1.0f) * 0.18f));
    if (h > 3.0f && h < 15.0f) {
        float t = (h - 3.0f) / 12.0f;
        float terr = std::floor(t * 5.0f) / 5.0f;
        h = h * 0.78f + (3.0f + terr * 12.0f) * 0.22f;
    }
    float flow = fbm(Vec3{d.x * 11.0f + 9.0f, d.y * 11.0f + 2.0f, d.z * 11.0f + 7.0f}, 2, 19u);
    if (flow < -0.25f && h > 1.0f) h -= (-flow - 0.25f) * 4.0f;
    // caves: carve pits where caveField is very low
    float cv = caveField(d);
    if (cv < -0.45f && h > 1.0f) h -= (-cv - 0.45f) * 40.0f;
    return h;
}

float Planet::elevationFor(const Vec3& d) const { return rawElevation(d); }

float Planet::surfaceHeight(const Vec3& d) const {
    if (height.empty()) return rawElevation(d);
    float theta = std::acos(std::max(-1.0f, std::min(1.0f, d.y)));
    float phi = std::atan2(d.z, -d.x);
    if (phi < 0.0f) phi += 2.0f * PI;
    float fx = (phi / (2.0f * PI)) * (float)segX;
    float fy = (theta / PI) * (float)segY;
    int x0 = std::min(segX - 1, (int)std::floor(fx));
    int y0 = std::min(segY - 1, (int)std::floor(fy));
    float tx = fx - (float)x0, ty = fy - (float)y0;
    int w = segX + 1;
    float h00 = height[(size_t)y0 * w + x0], h10 = height[(size_t)y0 * w + x0 + 1];
    float h01 = height[(size_t)(y0 + 1) * w + x0], h11 = height[(size_t)(y0 + 1) * w + x0 + 1];
    float a = h00 + (h10 - h00) * tx;
    float b = h01 + (h11 - h01) * tx;
    return a + (b - a) * ty;
}

void generatePlanet(Planet& p, unsigned seed) {
    (void)seed;
    p.height.assign((size_t)(p.segX + 1) * (p.segY + 1), 0.0f);
    int w = p.segX + 1;
    for (int iy = 0; iy <= p.segY; ++iy)
        for (int ix = 0; ix <= p.segX; ++ix) {
            Vec3 d = p.dirAt(ix, iy);
            p.height[(size_t)iy * w + ix] = rawElevation(d);
        }

    const uint32_t deep = 0x2a6fb0, shallow = 0x5ec6e8, sand = 0xf0e2b0;
    const uint32_t grassDry = 0x9ad97a, grassLush = 0x62c85a, forestFloor = 0x3f8a42;
    const uint32_t rock = 0xa8a49c, rockWarm = 0xc9a07a, savanna = 0xd6c88a, snow = 0xffffff;
    const Vec3 sun = normalize(Vec3{0.45f, 0.55f, 0.7f});

    /* per vertex: position at sea level or terrain, colour, baked light */
    p.verts.assign((size_t)(p.segX + 1) * (p.segY + 1), TerrainVertex{});
    std::vector<Vec3> radius((size_t)(p.segX + 1) * (p.segY + 1));
    for (int iy = 0; iy <= p.segY; ++iy)
        for (int ix = 0; ix <= p.segX; ++ix) {
            size_t i = (size_t)iy * w + ix;
            Vec3 d = p.dirAt(ix, iy);
            float h = p.height[i];
            radius[i] = d * (Planet::R + h);
        }

    for (int iy = 0; iy <= p.segY; ++iy) {
        for (int ix = 0; ix <= p.segX; ++ix) {
            size_t i = (size_t)iy * w + ix;
            Vec3 d = p.dirAt(ix, iy);
            float h = p.height[i];
            const Vec3& P = radius[i];
            Vec3 du = normalize(radius[(size_t)iy * w + std::min(p.segX, ix + 1)] - radius[(size_t)iy * w + std::max(0, ix - 1)]);
            Vec3 dv = normalize(radius[(size_t)std::min(p.segY, iy + 1) * w + ix] - radius[(size_t)std::max(0, iy - 1) * w + ix]);
            Vec3 n = normalize(cross(du, dv));
            if (dot(n, d) < 0.0f) n = -n;

            const float forest = forestField(d);
            const float dry = dryField(d);
            float r, g, b;
            uint32_t c;
            if (h < -2.0f) {
                float t = std::min(1.0f, (-h - 2.0f) / 6.0f);
                c = lerpColor(0x1a1a2au, 0x0a0a12u, t);
            } else if (h < -0.4f) {
                float t = std::min(1.0f, (h + 8.0f) / 8.0f);
                c = lerpColor(deep, shallow, t);
            } else if (h < 1.5f) {
                c = lerpColor(sand, shallow, std::max(0.0f, -h / 1.5f) * 0.5f);
                c = lerpColor(c, grassDry, std::max(0.0f, (h - 0.8f) / 0.7f) * 0.4f);
            } else {
                float moist = 0.5f + forest * 0.5f;
                c = lerpColor(grassDry, grassLush, std::min(1.0f, moist + 0.2f));
                c = lerpColor(c, forestFloor, std::max(0.0f, forest - 0.15f) * 0.8f);
                float dryT = (dry - 0.15f) * 1.4f;
                if (dryT > 0.0f) c = lerpColor(c, savanna, std::min(0.7f, dryT));
                if (h > 14.0f) c = lerpColor(c, dry > 0.1f ? rockWarm : rock, std::min(0.65f, (h - 14.0f) / 10.0f));
                if (h > 19.0f) c = lerpColor(c, snow, std::min(1.0f, (h - 19.0f) / 4.0f));
            }
            float flatness = std::max(0.0f, dot(n, d));
            if (h > 0.5f && flatness < 0.86f) c = lerpColor(c, rock, std::min(0.85f, (0.86f - flatness) * 4.0f));
            float jitter = 0.90f + vnoise(Vec3{d.x * 90.0f, d.y * 90.0f, d.z * 90.0f}, 5u) * 0.20f;
            float patch = vnoise(Vec3{d.x * 26.0f + 7.0f, d.y * 26.0f + 3.0f, d.z * 26.0f + 5.0f}, 9u);
            float detail = vnoise(Vec3{d.x * 70.0f + 1.0f, d.y * 70.0f + 6.0f, d.z * 70.0f + 4.0f}, 17u);
            jitter *= (0.93f + patch * 0.14f) * (0.88f + detail * 0.24f);
            unpack(c, r, g, b);
            float lambert = std::max(0.0f, dot(n, sun));
            float light = 0.40f + 0.68f * lambert;
            // valleys a little darker, tops a little brighter
            light *= 0.94f + std::max(-1.0f, std::min(1.0f, h / 16.0f)) * 0.06f;
            p.verts[i].x = P.x;
            p.verts[i].y = P.y;
            p.verts[i].z = P.z;
            p.verts[i].color = rgb(r * jitter * light, g * jitter * light, b * jitter * light);
        }
    }

    p.tris.clear();
    p.tris.reserve((size_t)p.segX * p.segY * 6);
    for (int iy = 0; iy < p.segY; ++iy)
        for (int ix = 0; ix < p.segX; ++ix) {
            uint32_t a = (uint32_t)(iy * w + ix);
            uint32_t b = a + 1;
            uint32_t c = a + (uint32_t)w;
            uint32_t d = c + 1;
            p.tris.push_back(a); p.tris.push_back(c); p.tris.push_back(b);
            p.tris.push_back(b); p.tris.push_back(c); p.tris.push_back(d);
        }

    /* ---------- forest: even spacing, one size band per type ---------- */
    p.trees.clear();
    p.rocks.clear();
    TreeGrid grid(2.6f);
    const int samples = 9000;
    for (int i = 0; i < samples; ++i) {
        float y = 1.0f - ((float)i + 0.5f) / samples * 2.0f;
        float rr = std::sqrt(std::max(0.0f, 1.0f - y * y));
        float th = PI * (3.0f - std::sqrt(5.0f)) * (float)i;
        Vec3 d = normalize(Vec3{std::cos(th) * rr, y, std::sin(th) * rr});
        float h = p.surfaceHeight(d);
        if (h < 0.4f) continue;
        float forest = forestField(d);
        float dry = dryField(d);
        float sl = slopeAt(d);
        bool nearSpawn = dot(d, SPAWN) > 0.982f;
        if (!(sl < 1.6f && h < 16.0f)) continue;
        if (!(forest > 0.02f || (nearSpawn && rnd01((unsigned)i, 3u) > 0.35f))) continue;
        if (dry >= 0.5f && rnd01((unsigned)i, 4u) <= 0.6f) continue;

        float n = vnoise(Vec3{d.x * 5.5f + 3.3f, d.y * 5.5f + 1.7f, d.z * 5.5f + 9.9f}, 7u);
        int type = (forest > 0.42f && h > 6.0f) ? 1 : (n > 0.62f ? 2 : 0);
        if (n < 0.2f && h < 9.0f) type = 1;
        if (h < 4.0f && n > 0.4f) type = 2;

        float s = type == 1 ? (1.02f + rnd01((unsigned)i, 21u) * 0.18f)
                            : (type == 2 ? 0.92f + rnd01((unsigned)i, 21u) * 0.16f
                                         : 0.94f + rnd01((unsigned)i, 21u) * 0.18f);
        Vec3 pos = d * (Planet::R + h - 0.18f * s);
        if (!grid.fits(pos)) continue;
        grid.add(pos);

        PlanetTree t;
        t.pos = pos;
        t.scale = s;
        t.yaw = rnd01((unsigned)i, 5u) * 2.0f * PI;
        t.type = (uint8_t)type;
        t.hp = 3;
        p.trees.push_back(t);
    }

    /* a near grove, so the first view is not an empty hill */
    Vec3 t1 = cross(Vec3{0.0f, 1.0f, 0.0f}, SPAWN);
    if (length(t1) < 1e-3f) t1 = Vec3{1.0f, 0.0f, 0.0f};
    t1 = normalize(t1);
    Vec3 t2 = normalize(cross(SPAWN, t1));
    for (int i = 0; i < 1500; ++i) {
        float a = rnd01((unsigned)i, 61u) * 2.0f * PI;
        float r = 6.0f + std::sqrt(rnd01((unsigned)i, 62u)) * 180.0f;
        Vec3 d = normalize(SPAWN + t1 * (std::cos(a) * r / Planet::R) + t2 * (std::sin(a) * r / Planet::R));
        float h = p.surfaceHeight(d);
        if (h < 2.5f) continue;
        if (slopeAt(d) > 1.6f) continue;
        float roll = rnd01((unsigned)i, 63u);
        int type = roll < 0.62f ? 0 : (roll < 0.85f ? 2 : 1);
        float s = type == 1 ? (1.02f + rnd01((unsigned)i, 64u) * 0.18f)
                            : (type == 2 ? 0.92f + rnd01((unsigned)i, 64u) * 0.16f
                                         : 0.94f + rnd01((unsigned)i, 64u) * 0.18f);
        Vec3 pos = d * (Planet::R + h - 0.18f * s);
        if (!grid.fits(pos)) continue;
        grid.add(pos);
        PlanetTree t;
        t.pos = pos;
        t.scale = s;
        t.yaw = rnd01((unsigned)i, 65u) * 2.0f * PI;
        t.type = (uint8_t)type;
        t.hp = 3;
        p.trees.push_back(t);
    }

    /* boulders around the spawn, so the first walk has landmarks */
    for (int i = 0; i < 26; ++i) {
        float a = rnd01((unsigned)i, 71u) * 2.0f * PI;
        float r = 8.0f + std::sqrt(rnd01((unsigned)i, 72u)) * 55.0f;
        Vec3 d = normalize(SPAWN + t1 * (std::cos(a) * r / Planet::R) + t2 * (std::sin(a) * r / Planet::R));
        float h = p.surfaceHeight(d);
        if (h < 1.5f) continue;
        if (slopeAt(d) > 2.0f) continue;
        float scl = 0.5f + rnd01((unsigned)i, 73u) * 1.2f;
        PlanetRock rk;
        rk.pos = d * (Planet::R + h + scl * 0.1f);
        rk.scale = scl;
        float roll = rnd01((unsigned)i, 74u);
        rk.type = roll > 0.75f ? (uint8_t)(1 + (int)(rnd01((unsigned)i, 75u) * 4.0f)) : (uint8_t)0;
        rk.hp = rk.type == 0 ? 4 : 5;
        p.rocks.push_back(rk);
    }

    /* ---------- rocks and ore ---------- */
    for (int i = 0; i < 160; ++i) {
        float y = rnd01((unsigned)i, 42u) * 2.0f - 1.0f;
        float rr = std::sqrt(std::max(0.0f, 1.0f - y * y));
        float th = rnd01((unsigned)i, 43u) * 2.0f * PI;
        Vec3 d = normalize(Vec3{std::cos(th) * rr, y, std::sin(th) * rr});
        float h = p.surfaceHeight(d);
        if (h < 0.6f || h > 17.0f) continue;
        if (slopeAt(d) > 1.6f) continue;
        float scl = 0.55f + rnd01((unsigned)i, 44u) * 1.1f;
        PlanetRock rk;
        rk.pos = d * (Planet::R + h + scl * 0.15f);
        rk.scale = scl;
        float roll = rnd01((unsigned)i, 45u);
        rk.type = roll > 0.62f ? (uint8_t)(1 + (int)(rnd01((unsigned)i, 46u) * 4.0f)) : (uint8_t)0;
        rk.hp = rk.type == 0 ? 4 : 5;
        p.rocks.push_back(rk);
    }
}

} // namespace wc
