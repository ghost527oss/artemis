#include "Renderer.h"
#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace wc {

void Camera::aim(const Vec3& eye, const Vec3& radial, float yaw, float pitch) {
    pos = eye;
    up = normalize(radial);
    Vec3 north = cross(Vec3{0.0f, 1.0f, 0.0f}, up);
    if (length(north) < 1e-3f) north = cross(Vec3{1.0f, 0.0f, 0.0f}, up);
    north = normalize(north);
    Vec3 east = normalize(cross(up, north));
    Vec3 head = north * std::cos(yaw) + east * std::sin(yaw);
    fwd = normalize(head * std::cos(pitch) + up * std::sin(pitch));
    right = normalize(cross(fwd, up));
}

Vec3 Camera::heading() const {
    Vec3 h = fwd - up * dot(fwd, up);
    return length(h) < 1e-4f ? Vec3{1.0f, 0.0f, 0.0f} : normalize(h);
}

Vec3 Camera::strafe() const {
    Vec3 s = right - up * dot(right, up);
    return length(s) < 1e-4f ? Vec3{0.0f, 0.0f, 1.0f} : normalize(s);
}

namespace {

struct ScreenV {
    float x, y;      // pixels
    float invZ;      // 1 / view depth
    uint32_t c;      // rrggbb
    float wx, wy, wz; // world position, used for ground grain
    int det = 0;
};

inline float cellNoise(float x, float y, float z) {
    int ix = (int)std::floor(x * 4.0f);
    int iy = (int)std::floor(y * 4.0f);
    int iz = (int)std::floor(z * 4.0f);
    uint32_t h = (uint32_t)ix * 73856093u ^ (uint32_t)iy * 19349663u ^ (uint32_t)iz * 83492791u;
    h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
    float a = (float)(h & 255u) / 255.0f;
    h ^= h >> 9; h *= 2654435761u; h ^= h >> 15;
    float b = (float)(h & 255u) / 255.0f;
    return a * 0.6f + b * 0.4f;
}

inline uint32_t mixColor(uint32_t a, uint32_t b, float t) {
    float ar = (float)((a >> 16) & 0xff), ag = (float)((a >> 8) & 0xff), ab = (float)(a & 0xff);
    float br = (float)((b >> 16) & 0xff), bg = (float)((b >> 8) & 0xff), bb = (float)(b & 0xff);
    uint32_t r = (uint32_t)(ar + (br - ar) * t);
    uint32_t g = (uint32_t)(ag + (bg - ag) * t);
    uint32_t bl = (uint32_t)(ab + (bb - ab) * t);
    return (r << 16) | (g << 8) | bl;
}

} // namespace

struct Renderer::Impl {
    Camera cam;
    int w = 960, h = 600;
    float focal = 520.0f;
    float fogStart = 150.0f;
    float fogEnd = 560.0f;
    uint32_t fogColor = 0xbfe0f5;
    float time = 0.0f;

    std::vector<uint32_t> fb;
    std::vector<float> zbuf;
    void* frameTexture = nullptr;
    void* targetTexture = nullptr;

    int fps = 0;
    float fpsTimer = 0.0f;
    int frames = 0;
    float dayTime = 0.32f;   // 0..1, ~0.25 sunrise, 0.5 noon, 0.75 sunset
    float grassReach = 14.0f;
    float frameMs = 16.0f;

    void resize(int width, int height) {
        w = width;
        h = height;
        focal = (h * 0.5f) / std::tan(1.10f * 0.5f);
        fb.assign((size_t)w * h, 0);
        zbuf.assign((size_t)w * h, 0.0f);
    }

    uint32_t fogged(uint32_t c, float depth) const {
        float t = (depth - fogStart) / (fogEnd - fogStart);
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
        if (t <= 0.0f) return c;
        return mixColor(c, fogColor, t);
    }

    void clearSky() {
        float sunH = std::sin(dayTime * 6.2831853f);          // -1..1
        float sf = std::max(0.0f, sunH);                      // day factor
        // lofi pastel palette: soft dawn/day/dusk/night
        uint32_t topN = 0x0a1430u, midN = 0x1a2a55u, botN = 0x2a3a66u;
        uint32_t topD = 0x6fb7ffu, midD = 0xbfe3ffu, botD = 0xfff1d6u;
        uint32_t top = mixColor(topN, topD, sf);
        uint32_t mid = mixColor(midN, midD, sf);
        uint32_t bottom = mixColor(botN, botD, sf);
        uint32_t horizon = mixColor(0x2a3a66u, 0xffe6c8u, sf);
        Vec3 sunDir = normalize(Vec3{std::cos(dayTime * 6.2831853f) * 0.6f, sunH, 0.5f});
        for (int y = 0; y < h; ++y) {
            uint32_t* row = fb.data() + (size_t)y * w;
            for (int x = 0; x < w; ++x) {
                float t = (float)y / (float)(h - 1);
                float k = t * t * 0.6f + t * 0.4f;
                uint32_t sky = (k < 0.5f) ? mixColor(top, mid, k / 0.5f)
                                           : mixColor(mid, bottom, (k - 0.5f) / 0.5f);
                float hd = std::fabs(t - 0.62f);
                float haze = std::max(0.0f, 1.0f - hd * 2.6f) * 0.4f;
                sky = mixColor(sky, horizon, haze);
                // sun/moon glow
                float rx = (float)x - (float)w * 0.5f;
                float ry = (float)h * 0.5f - (float)y;
                Vec3 ray = normalize(cam.fwd * focal + cam.right * rx + cam.up * ry);
                float sd = std::max(0.0f, dot(ray, sunDir));
                float glow = std::pow(sd, 40.0f) * 0.9f + std::pow(sd, 10.0f) * 0.2f;
                if (glow > 0.0f) {
                    uint32_t glowCol = (sunH >= 0.0f) ? 0xfff2c8u : 0xc8d8ffu;
                    sky = mixColor(sky, glowCol, std::min(1.0f, glow));
                }
                // stars at night
                if (sunH < -0.05f) {
                    float star = cellNoise((float)x * 0.7f, (float)y * 0.7f, dayTime * 10.0f);
                    if (star > 0.985f) sky = mixColor(sky, 0xffffffu, (star - 0.985f) * 40.0f);
                }
                row[x] = sky;
            }
        }
        std::fill(zbuf.begin(), zbuf.end(), 0.0f);
    }

    void rasterize(const ScreenV& a, const ScreenV& b, const ScreenV& c) {
        float minXf = std::min(a.x, std::min(b.x, c.x));
        float maxXf = std::max(a.x, std::max(b.x, c.x));
        float minYf = std::min(a.y, std::min(b.y, c.y));
        float maxYf = std::max(a.y, std::max(b.y, c.y));
        int x0 = (int)std::floor(minXf), x1 = (int)std::ceil(maxXf);
        int y0 = (int)std::floor(minYf), y1 = (int)std::ceil(maxYf);
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= w) x1 = w - 1;
        if (y1 >= h) y1 = h - 1;
        if (x0 > x1 || y0 > y1) return;

        float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (std::fabs(area) < 1e-7f) return;
        float invArea = 1.0f / area;

        for (int y = y0; y <= y1; ++y) {
            float py = (float)y + 0.5f;
            uint32_t* row = fb.data() + (size_t)y * w;
            float* zrow = zbuf.data() + (size_t)y * w;
            for (int x = x0; x <= x1; ++x) {
                float px = (float)x + 0.5f;
                float w0 = ((b.x - px) * (c.y - py) - (b.y - py) * (c.x - px)) * invArea;
                float w1 = ((c.x - px) * (a.y - py) - (c.y - py) * (a.x - px)) * invArea;
                float w2 = 1.0f - w0 - w1;
                if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
                float iz = w0 * a.invZ + w1 * b.invZ + w2 * c.invZ;
                if (iz <= zrow[x]) continue;
                zrow[x] = iz;

                float wx = w0 * a.wx + w1 * b.wx + w2 * c.wx;
                float wy = w0 * a.wy + w1 * b.wy + w2 * c.wy;
                float wz = w0 * a.wz + w1 * b.wz + w2 * c.wz;
                float grain = a.det ? (0.955f + cellNoise(wx, wy, wz) * 0.09f) : 1.0f;

                uint32_t ar = (a.c >> 16) & 0xff, ag = (a.c >> 8) & 0xff, ab = a.c & 0xff;
                uint32_t br = (b.c >> 16) & 0xff, bg = (b.c >> 8) & 0xff, bb = b.c & 0xff;
                uint32_t cr = (c.c >> 16) & 0xff, cg = (c.c >> 8) & 0xff, cb = c.c & 0xff;
                float r = (w0 * ar + w1 * br + w2 * cr) * grain;
                float g = (w0 * ag + w1 * bg + w2 * cg) * grain;
                float bl = (w0 * ab + w1 * bb + w2 * cb) * grain;
                uint32_t ri = r > 255.0f ? 255u : (uint32_t)r;
                uint32_t gi = g > 255.0f ? 255u : (uint32_t)g;
                uint32_t bi = bl > 255.0f ? 255u : (uint32_t)bl;
                row[x] = (ri << 16) | (gi << 8) | bi;
            }
        }
    }

    static int clipPoly(ScreenV* poly, int n, int axis, float value, bool keepGreater) {
        ScreenV out[12];
        int m = 0;
        for (int i = 0; i < n; ++i) {
            const ScreenV& cur = poly[i];
            const ScreenV& nxt = poly[(i + 1) % n];
            float vc = axis == 0 ? cur.x : cur.y;
            float vn = axis == 0 ? nxt.x : nxt.y;
            bool cin = keepGreater ? (vc >= value) : (vc <= value);
            bool nin = keepGreater ? (vn >= value) : (vn <= value);
            if (cin) out[m++] = cur;
            if (cin != nin) {
                float t = (value - vc) / (vn - vc);
                ScreenV v;
                v.x = cur.x + (nxt.x - cur.x) * t;
                v.y = cur.y + (nxt.y - cur.y) * t;
                v.invZ = cur.invZ + (nxt.invZ - cur.invZ) * t;
                v.c = mixColor(cur.c, nxt.c, t);
                v.wx = cur.wx + (nxt.wx - cur.wx) * t;
                v.wy = cur.wy + (nxt.wy - cur.wy) * t;
                v.wz = cur.wz + (nxt.wz - cur.wz) * t;
                v.det = cur.det;
                out[m++] = v;
            }
        }
        for (int i = 0; i < m; ++i) poly[i] = out[i];
        return m;
    }

    /* project a world triangle, clip it and draw it */
    void addTri(const Vec3& a, const Vec3& b, const Vec3& c, uint32_t ca, uint32_t cb, uint32_t cc, bool ground = false, bool water = false) {
        if (water) {
            float wa = 0.5f + 0.5f * std::sin(time * 2.2f + a.x * 0.07f + a.z * 0.07f);
            float wb = 0.5f + 0.5f * std::sin(time * 2.2f + b.x * 0.07f + b.z * 0.07f);
            float wc = 0.5f + 0.5f * std::sin(time * 2.2f + c.x * 0.07f + c.z * 0.07f);
            ca = mixColor(ca, 0xa8eaffu, 0.22f * wa);
            cb = mixColor(cb, 0xa8eaffu, 0.22f * wb);
            cc = mixColor(cc, 0xa8eaffu, 0.22f * wc);
        }
        struct V { Vec3 p; uint32_t c; };
        const V in[3] = {{a, ca}, {b, cb}, {c, cc}};
        V cut[6];
        int n = 0;
        const float nearZ = 0.8f;
        for (int i = 0; i < 3; ++i) {
            const V& cur = in[i];
            const V& nxt = in[(i + 1) % 3];
            float zc = dot(cur.p - cam.pos, cam.fwd);
            float zn = dot(nxt.p - cam.pos, cam.fwd);
            bool cin = zc >= nearZ, nin = zn >= nearZ;
            if (cin) cut[n++] = cur;
            if (cin != nin) {
                float t = (nearZ - zc) / (zn - zc);
                V v;
                v.p = cur.p + (nxt.p - cur.p) * t;
                v.c = mixColor(cur.c, nxt.c, t);
                cut[n++] = v;
            }
        }
        if (n < 3) return;

        for (int i = 1; i + 1 < n; ++i) {
            ScreenV poly[12];
            const V* src[3] = {&cut[0], &cut[i], &cut[i + 1]};
            bool ok = true;
            for (int k = 0; k < 3; ++k) {
                Vec3 rel = src[k]->p - cam.pos;
                float z = dot(rel, cam.fwd);
                if (z < nearZ * 0.5f) { ok = false; break; }
                poly[k].x = w * 0.5f + dot(rel, cam.right) * focal / z;
                poly[k].y = h * 0.5f - dot(rel, cam.up) * focal / z;
                poly[k].invZ = 1.0f / z;
                poly[k].c = fogged(src[k]->c, z);
                poly[k].wx = src[k]->p.x;
                poly[k].wy = src[k]->p.y;
                poly[k].wz = src[k]->p.z;
                poly[k].det = (ground && z < 75.0f) ? 1 : 0;
            }
            if (!ok) continue;

            int m = 3;
            m = clipPoly(poly, m, 0, -2.0f, true);
            m = clipPoly(poly, m, 0, (float)w + 2.0f, false);
            m = clipPoly(poly, m, 1, -2.0f, true);
            m = clipPoly(poly, m, 1, (float)h + 2.0f, false);
            if (m < 3) continue;

            for (int k = 1; k + 1 < m; ++k) rasterize(poly[0], poly[k], poly[k + 1]);
        }
    }

    void addQuad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, uint32_t col) {
        addTri(a, b, c, col, col, col);
        addTri(a, c, d, col, col, col);
    }

    void addPrism(const Vec3& base, const Vec3& up, const Vec3& right, const Vec3& fwd,
                  float radius, float height, uint32_t col, int sides = 4) {
        Vec3 pts[6], top[6];
        for (int i = 0; i < sides; ++i) {
            float a = (float)i / (float)sides * 6.2831853f;
            Vec3 off = right * (std::cos(a) * radius) + fwd * (std::sin(a) * radius);
            pts[i] = base + off;
            top[i] = base + off + up * height;
        }
        for (int i = 0; i < sides; ++i) {
            int j = (i + 1) % sides;
            addQuad(pts[i], pts[j], top[j], top[i], col);
        }
    }

    void addCone(const Vec3& base, const Vec3& up, const Vec3& right, const Vec3& fwd,
                 float radius, float height, uint32_t col, int sides = 6) {
        Vec3 apex = base + up * height;
        Vec3 ring[8];
        for (int i = 0; i < sides; ++i) {
            float a = (float)i / (float)sides * 6.2831853f;
            ring[i] = base + right * (std::cos(a) * radius) + fwd * (std::sin(a) * radius);
        }
        for (int i = 0; i < sides; ++i) addTri(apex, ring[i], ring[(i + 1) % sides], col, col, col);
    }

    void addOcta(const Vec3& c, const Vec3& right, const Vec3& up, const Vec3& fwd,
                 float rx, float ry, float rz, uint32_t col) {
        Vec3 top = c + up * ry;
        Vec3 bottom = c - up * ry;
        Vec3 ring[4] = {c + right * rx, c + fwd * rz, c - right * rx, c - fwd * rz};
        for (int i = 0; i < 4; ++i) {
            int j = (i + 1) % 4;
            addTri(top, ring[i], ring[j], col, col, col);
            addTri(bottom, ring[j], ring[i], col, col, col);
        }
    }

    void addTree(const PlanetTree& t) {
        float dist = length(cam.pos - t.pos);
        if (dist > 500.0f) return;
        if (dot(normalize(t.pos - cam.pos), cam.fwd) < -0.15f) return;
        Vec3 up = normalize(t.pos);
        Vec3 r0 = cross(up, Vec3{0.0f, 0.0f, 1.0f});
        if (length(r0) < 1e-3f) r0 = cross(up, Vec3{1.0f, 0.0f, 0.0f});
        r0 = normalize(r0);
        Vec3 f0 = normalize(cross(up, r0));
        float cy = std::cos(t.yaw), sy = std::sin(t.yaw);
        Vec3 right = r0 * cy + f0 * sy;
        Vec3 fwd = cross(up, right);
        const float s = t.scale;

        if (dist < 120.0f) {
            uint32_t trunk = t.type == 2 ? 0xe8e2d4u : (t.type == 1 ? 0x3b2a18u : 0x6b4a2bu);
            addPrism(t.pos, up, right, fwd, 0.18f * s, 2.5f * s, trunk);
            if (t.type == 1) {
                addCone(t.pos + up * (1.5f * s), up, right, fwd, 1.30f * s, 2.1f * s, 0x3f8a4cu);
                addCone(t.pos + up * (2.8f * s), up, right, fwd, 1.00f * s, 1.9f * s, 0x4aa058u);
                addCone(t.pos + up * (3.9f * s), up, right, fwd, 0.62f * s, 1.6f * s, 0x56b064u);
            } else if (t.type == 2) {
                addOcta(t.pos + up * (3.2f * s), right, up, fwd, 1.00f * s, 1.50f * s, 1.00f * s, 0x8bcf62u);
                addOcta(t.pos + up * (2.6f * s) + right * (0.45f * s), right, up, fwd, 0.68f * s, 0.65f * s, 0.68f * s, 0x9be070u);
                addOcta(t.pos + up * (2.4f * s) - right * (0.40f * s), right, up, fwd, 0.55f * s, 0.55f * s, 0.55f * s, 0x7bbf52u);
            } else {
                addOcta(t.pos + up * (2.8f * s), right, up, fwd, 1.35f * s, 1.15f * s, 1.30f * s, 0x4fa84au);
                addOcta(t.pos + up * (2.5f * s) + right * (0.90f * s), right, up, fwd, 1.00f * s, 0.90f * s, 1.00f * s, 0x5ab855u);
                addOcta(t.pos + up * (2.6f * s) - right * (0.85f * s), right, up, fwd, 0.90f * s, 0.85f * s, 0.90f * s, 0x449840u);
                addOcta(t.pos + up * (3.4f * s), right, up, fwd, 0.75f * s, 0.65f * s, 0.75f * s, 0x62c05au);
            }
        } else {
            Vec3 cr = cam.right;
            Vec3 side = normalize(cross(up, cr));
            float hgt = (t.type == 1 ? 5.6f : (t.type == 2 ? 4.8f : 4.4f)) * s;
            float wid = (t.type == 1 ? 1.9f : (t.type == 2 ? 1.6f : 2.2f)) * s;
            uint32_t crown = t.type == 1 ? 0x4fa84au : (t.type == 2 ? 0x8bcf62u : 0x5ab855u);
            Vec3 b = t.pos + up * (hgt * 0.32f);
            // two crossed quads for a fuller silhouette
            addQuad(b - cr * (wid * 0.5f), b + cr * (wid * 0.5f),
                    b + cr * (wid * 0.5f) + up * (hgt * 0.68f),
                    b - cr * (wid * 0.5f) + up * (hgt * 0.68f), crown);
            if (dist < 260.0f) {
                float w2 = wid * 0.42f;
                Vec3 b2 = t.pos + up * (hgt * 0.30f);
                addQuad(b2 - side * (w2 * 0.5f), b2 + side * (w2 * 0.5f),
                        b2 + side * (w2 * 0.5f) + up * (hgt * 0.70f),
                        b2 - side * (w2 * 0.5f) + up * (hgt * 0.70f), crown);
            }
            Vec3 tb = t.pos;
            addQuad(tb - cr * (0.09f * s), tb + cr * (0.09f * s),
                    tb + cr * (0.09f * s) + up * (hgt * 0.36f),
                    tb - cr * (0.09f * s) + up * (hgt * 0.36f), 0x7a5a30u);
        }
    }

    void addRock(const PlanetRock& r) {
        if (length(r.pos - cam.pos) > 300.0f) return;
        if (dot(normalize(r.pos - cam.pos), cam.fwd) < -0.15f) return;
        Vec3 up = normalize(r.pos);
        Vec3 right = cross(up, Vec3{0.0f, 0.0f, 1.0f});
        if (length(right) < 1e-3f) right = cross(up, Vec3{1.0f, 0.0f, 0.0f});
        right = normalize(right);
        Vec3 fwd = normalize(cross(up, right));
        uint32_t col = 0x8d8a82u;
        if (r.type == 1) col = 0x2a2a2eu;
        else if (r.type == 2) col = 0x9a6236u;
        else if (r.type == 3) col = 0xb06a34u;
        else if (r.type == 4) col = 0xd8ae48u;
        addOcta(r.pos, right, up, fwd, r.scale, r.scale * 0.8f, r.scale, col);
    }

    void addGrass(const Planet& planet, const PlayerState& player) {
        Vec3 up = normalize(player.pos);
        Vec3 hd = cam.heading();
        Vec3 rt = normalize(cross(hd, up));
        const float step = 1.0f;
        const int reach = (int)grassReach;
        const uint32_t flowers[4] = {0xffd95eu, 0xff8fb1u, 0xffffffu, 0xb18cffu};
        for (int i = -reach; i <= reach; ++i) {
            for (int j = -reach; j <= reach; ++j) {
                unsigned hsh = (unsigned)(i + 32) * 73856093u ^ (unsigned)(j + 32) * 19349663u;
                float jx = ((hsh & 1023u) / 1023.0f - 0.5f) * step * 0.9f;
                float jz = (((hsh >> 10) & 1023u) / 1023.0f - 0.5f) * step * 0.9f;
                Vec3 dir = normalize(up * Planet::R + rt * (i * step + jx) + hd * (j * step + jz));
                float h = planet.surfaceHeight(dir);
                if (h < 0.6f) continue;
                Vec3 base = dir * (Planet::R + h);
                float dist = length(base - cam.pos);
                if (dist < 1.1f) continue;
                float scale = 0.7f + ((hsh >> 20) & 255u) / 255.0f * 0.6f;
                // richer green palette per tuft
                uint32_t greens[5] = {0x6fcf78u, 0x7ee886u, 0x5ec86au, 0x92f09au, 0x52b85eu};
                uint32_t col = greens[(hsh >> 5) % 5];
                Vec3 cr = cam.right;
                Vec3 side = normalize(cross(up, cr));
                float bh = (0.40f + ((hsh >> 17) & 63u) / 63.0f * 0.22f) * scale;
                // five thin blades per tuft, each turned a little
                for (int b = 0; b < 5; ++b) {
                    float ang = (float)b * 0.85f + (float)(hsh >> 3 & 7u) * 0.13f;
                    Vec3 d1 = cr * std::cos(ang) + side * std::sin(ang);
                    Vec3 o = up * (0.02f + 0.04f * (float)b);
                    float hh = bh * (1.0f - 0.10f * (float)b);
                    addQuad(base + o - d1 * 0.04f, base + o + d1 * 0.04f,
                            base + o + d1 * 0.025f + up * hh,
                            base + o - d1 * 0.025f + up * hh, col);
                }
                // occasional flower or pale tip
                if ((hsh % 17u) == 0u && dist < 24.0f) {
                    Vec3 fb = base + up * (0.32f * scale);
                    uint32_t fc = flowers[(hsh >> 7) & 3u];
                    addQuad(fb - cr * 0.10f, fb + cr * 0.10f,
                            fb + cr * 0.10f + up * 0.15f, fb - cr * 0.10f + up * 0.15f, fc);
                }
            }
        }
    }
};

/* ---------- public API ---------- */
bool Renderer::init(const char* title, int w, int h, bool headless) {
    width_ = w;
    height_ = h;
    headless_ = headless;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    Uint32 flags = headless ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN;
    SDL_Window* win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags);
    if (!win) { SDL_Quit(); return false; }
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, headless ? SDL_RENDERER_SOFTWARE : SDL_RENDERER_ACCELERATED);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { SDL_DestroyWindow(win); SDL_Quit(); return false; }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_ShowCursor(headless ? SDL_DISABLE : SDL_ENABLE);

    impl_ = new Impl();
    impl_->resize(w, h);
    impl_->frameTexture = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888,
                                            SDL_TEXTUREACCESS_STREAMING, w, h);
    if (headless) {
        SDL_Texture* target = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888,
                                                SDL_TEXTUREACCESS_TARGET, w, h);
        if (target) {
            SDL_SetRenderTarget(ren, target);
            impl_->targetTexture = target;
        }
    }
    window_ = win;
    renderer_ = ren;
    return true;
}

void Renderer::shutdown() {
    if (impl_) {
        if (impl_->frameTexture) SDL_DestroyTexture((SDL_Texture*)impl_->frameTexture);
        if (impl_->targetTexture) SDL_DestroyTexture((SDL_Texture*)impl_->targetTexture);
        delete impl_;
        impl_ = nullptr;
    }
    if (renderer_) SDL_DestroyRenderer((SDL_Renderer*)renderer_);
    if (window_) SDL_DestroyWindow((SDL_Window*)window_);
    SDL_Quit();
    renderer_ = nullptr;
    window_ = nullptr;
}

void Renderer::setWindowTitle(const char* text) {
    if (window_) SDL_SetWindowTitle((SDL_Window*)window_, text);
}

bool Renderer::screenshot(const char* path) {
    if (!renderer_) return false;
    SDL_Surface* shot = SDL_CreateRGBSurfaceWithFormat(0, width_, height_, 24, SDL_PIXELFORMAT_RGB24);
    if (!shot) return false;
    bool ok = SDL_RenderReadPixels((SDL_Renderer*)renderer_, nullptr,
                                   SDL_PIXELFORMAT_RGB24, shot->pixels, shot->pitch) == 0;
    if (ok) ok = SDL_SaveBMP(shot, path) == 0;
    SDL_FreeSurface(shot);
    return ok;
}

void Renderer::render(const Planet& planet, const PlayerState& player,
                      const TouchControls& touch, const Inventory& inv, float dt, bool showInv) {
    Impl& d = *impl_;
    SDL_Renderer* ren = (SDL_Renderer*)renderer_;
    d.time += dt;
    d.frameMs = dt * 1000.0f;
    if (d.frameMs > 28.0f) d.grassReach = std::max(8.0f, d.grassReach - 1.0f);
    else if (d.frameMs < 20.0f) d.grassReach = std::min(14.0f, d.grassReach + 0.5f);
    d.dayTime = std::fmod(d.dayTime + dt * 0.008f, 1.0f);
    if (d.dayTime < 0.0f) d.dayTime += 1.0f;
    float sunH = std::sin(d.dayTime * 6.2831853f);
    float sf = std::max(0.0f, sunH);
    d.fogColor = mixColor(0x1a2a44u, 0xcfe6f8u, sf);
    d.frames++;
    d.fpsTimer += dt;
    if (d.fpsTimer >= 1.0f) { d.fps = d.frames; d.frames = 0; d.fpsTimer = 0.0f; }

    d.cam.aim(player.pos, normalize(player.pos), player.yaw, player.pitch);
    d.clearSky();

    // soft cloud layer: clusters of overlapping round puffs
    {
        Vec3 up = normalize(player.pos);
        for (int i = 0; i < 16; ++i) {
            unsigned hsh = (unsigned)(i * 7919 + 13);
            float ang = (hsh & 1023u) / 1023.0f * 6.283f;
            float alt = 60.0f + (hsh >> 10 & 255u) / 255.0f * 60.0f;
            Vec3 dir = normalize(up + Vec3{std::cos(ang) * 0.45f, 0.0f, std::sin(ang) * 0.45f});
            Vec3 cpos = dir * (Planet::R + alt);
            if (length(cpos - d.cam.pos) > 950.0f) continue;
            float w = 22.0f + (hsh >> 18 & 255u) / 255.0f * 26.0f;
            Vec3 cr = d.cam.right;
            Vec3 cu = d.cam.up;
            // 7 puffs in a rough circle
            for (int k = 0; k < 7; ++k) {
                float a = (float)k / 7.0f * 6.283f;
                float rad = w * 0.35f;
                Vec3 cc = cpos + cr * (std::cos(a) * rad) + cu * (std::sin(a) * rad * 0.6f);
                float ww = w * (0.55f + 0.12f * (float)((hsh >> (k * 3)) & 3u));
                float hh = ww * 0.55f;
                uint32_t col = (k == 0) ? 0xf6faffu : 0xeaf2fau;
                // draw as 4 small quads forming a soft blob
                d.addQuad(cc - cr * ww - cu * hh, cc + cr * ww - cu * hh,
                          cc + cr * ww + cu * hh, cc - cr * ww + cu * hh, col);
            }
        }
    }

    const auto& verts = planet.verts;
    for (size_t i = 0; i + 2 < planet.tris.size(); i += 3) {
        const TerrainVertex& a = verts[planet.tris[i]];
        const TerrainVertex& b = verts[planet.tris[i + 1]];
        const TerrainVertex& c = verts[planet.tris[i + 2]];
        float ra = std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);
        float rb = std::sqrt(b.x*b.x+b.y*b.y+b.z*b.z);
        float rc = std::sqrt(c.x*c.x+c.y*c.y+c.z*c.z);
        bool water = (ra > Planet::R - 2.0f && ra < Planet::R + 1.2f) &&
                    (rb > Planet::R - 2.0f && rb < Planet::R + 1.2f) &&
                    (rc > Planet::R - 2.0f && rc < Planet::R + 1.2f);
        d.addTri(Vec3{a.x, a.y, a.z}, Vec3{b.x, b.y, b.z}, Vec3{c.x, c.y, c.z},
                 a.color, b.color, c.color, true, water);
    }
    for (const PlanetTree& t : planet.trees) if (t.alive) d.addTree(t);
    for (const PlanetRock& r : planet.rocks) if (r.alive) d.addRock(r);
    for (const PlacedBlock& blk : planet.blocks) {
        Vec3 up = normalize(blk.pos);
        Vec3 right = cross(up, Vec3{0.0f, 0.0f, 1.0f});
        if (length(right) < 1e-3f) right = cross(up, Vec3{1.0f, 0.0f, 0.0f});
        right = normalize(right);
        Vec3 fwd = normalize(cross(up, right));
        uint32_t col = (blk.type == 0) ? 0x8a5a30u : 0x9a9a9au;
        d.addPrism(blk.pos, up, right, fwd, 0.5f, 0.6f, col, 4);
    }
    d.addGrass(planet, player);

    // upload the frame and draw it, then the touch overlay goes on top
    SDL_UpdateTexture((SDL_Texture*)d.frameTexture, nullptr, d.fb.data(), d.w * 4);
    SDL_RenderCopy(ren, (SDL_Texture*)d.frameTexture, nullptr, nullptr);

    // gentle weather: light rain streaks (lofi atmosphere)
    {
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        for (int i = 0; i < 90; ++i) {
            unsigned h = (unsigned)(i * 97 + (int)(d.time * 60.0f));
            int x = (int)(h % (unsigned)d.w);
            int y = (int)((h / 7) % (unsigned)d.h);
            SDL_SetRenderDrawColor(ren, 180, 210, 240, 70);
            SDL_RenderDrawLine(ren, x, y, x, y + 7);
        }
    }

    // inventory toggle button (top-right)
    SDL_SetRenderDrawColor(ren, 60, 90, 120, 180);
    SDL_Rect invBtn{width_ - 52, 8, 44, 44};
    SDL_RenderFillRect(ren, &invBtn);
    SDL_SetRenderDrawColor(ren, 220, 235, 250, 220);
    SDL_RenderDrawRect(ren, &invBtn);

    // crosshair
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 220);
    SDL_RenderDrawLine(ren, width_ / 2 - 7, height_ / 2, width_ / 2 + 7, height_ / 2);
    SDL_RenderDrawLine(ren, width_ / 2, height_ / 2 - 7, width_ / 2, height_ / 2 + 7);

    auto fillCircle = [&](float cx, float cy, float r, Uint8 cr, Uint8 cg, Uint8 cb, Uint8 ca) {
        SDL_SetRenderDrawColor(ren, cr, cg, cb, ca);
        for (int y = (int)-r; y <= (int)r; ++y) {
            float half = std::sqrt(std::max(0.0f, r * r - (float)(y * y)));
            SDL_RenderDrawLine(ren, (int)(cx - half), (int)(cy + y), (int)(cx + half), (int)(cy + y));
        }
    };

    if (touch.visible) {
        float jx = touch.joyCX((float)width_), jy = touch.joyCY((float)height_);
        fillCircle(jx, jy, TouchControls::JOY_R, 235, 240, 250, 55);
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 130);
        for (int y = -(int)TouchControls::JOY_R; y <= (int)TouchControls::JOY_R; ++y) {
            float half = std::sqrt(std::max(0.0f, TouchControls::JOY_R * TouchControls::JOY_R - (float)(y * y)));
            SDL_RenderDrawPoint(ren, (int)(jx - half), (int)(jy + y));
            SDL_RenderDrawPoint(ren, (int)(jx + half), (int)(jy + y));
        }
        fillCircle(jx + touch.knobX, jy + touch.knobY, TouchControls::KNOB_R, 255, 255, 255, 150);

        float bx = touch.jumpX((float)width_), by = touch.jumpY((float)height_);
        fillCircle(bx, by, TouchControls::BTN_R, 90, 190, 255, touch.jumpDown ? 170 : 90);
        fillCircle(bx, by - 4, 7, 255, 255, 255, 220);
        SDL_RenderDrawLine(ren, (int)bx - 11, (int)by + 8, (int)bx + 11, (int)by + 8);

        bx = touch.mineX((float)width_);
        by = touch.mineY((float)height_);
        fillCircle(bx, by, TouchControls::BTN_R, 255, 180, 60, touch.mineDown ? 180 : 95);
        SDL_SetRenderDrawColor(ren, 60, 40, 10, 220);
        SDL_RenderDrawLine(ren, (int)bx - 12, (int)by + 12, (int)bx + 10, (int)by - 10);
    }

    // minimap (lofi)
    {
        int mx = width_ - 90, my = height_ - 90, mr = 60;
        SDL_SetRenderDrawColor(ren, 20, 40, 60, 150);
        // circle fill approx
        for (int dy = -mr; dy <= mr; ++dy)
            for (int dx = -mr; dx <= mr; ++dx)
                if (dx * dx + dy * dy <= mr * mr)
                    SDL_RenderDrawPoint(ren, mx + dx, my + dy);
        SDL_SetRenderDrawColor(ren, 220, 235, 250, 200);
        for (int a = 0; a < 360; a += 4) {
            float rad = a * 3.14159f / 180.0f;
            SDL_RenderDrawPoint(ren, mx + (int)(std::cos(rad) * mr), my + (int)(std::sin(rad) * mr));
        }
        // player at center
        SDL_SetRenderDrawColor(ren, 255, 230, 120, 255);
        SDL_RenderDrawPoint(ren, mx, my);
        SDL_RenderDrawPoint(ren, mx + 1, my);
        // nearby trees
        SDL_SetRenderDrawColor(ren, 90, 200, 110, 220);
        for (const PlanetTree& t : planet.trees) {
            if (!t.alive) continue;
            Vec3 rel = t.pos - player.pos;
            float dd = length(rel);
            if (dd > 120.0f) continue;
            // project to player's local horizontal plane
            Vec3 up = normalize(player.pos);
            float px = dot(rel, d.cam.strafe());
            float py = dot(rel, d.cam.heading());
            int sx = mx + (int)(px * (mr / 120.0f));
            int sy = my - (int)(py * (mr / 120.0f));
            if ((sx - mx) * (sx - mx) + (sy - my) * (sy - my) <= (mr - 2) * (mr - 2))
                SDL_RenderDrawPoint(ren, sx, sy);
        }
    }

    // inventory panel (touch-friendly)
    if (showInv) {
        int pw = 340, ph = 260;
        int px = width_ / 2 - pw / 2, py = height_ / 2 - ph / 2;
        SDL_SetRenderDrawColor(ren, 30, 40, 55, 200);
        SDL_Rect panel{px, py, pw, ph};
        SDL_RenderFillRect(ren, &panel);
        SDL_SetRenderDrawColor(ren, 200, 220, 240, 220);
        SDL_RenderDrawRect(ren, &panel);
        // crafting buttons
        SDL_Rect b1{px + 10, py + 40, 140, 40};
        SDL_SetRenderDrawColor(ren, 80, 160, 100, 220);
        SDL_RenderFillRect(ren, &b1);
        SDL_Rect b2{px + 10, py + 90, 140, 40};
        SDL_SetRenderDrawColor(ren, 120, 120, 130, 220);
        SDL_RenderFillRect(ren, &b2);
        SDL_Rect b3{px + 170, py + 40, 140, 40};
        SDL_SetRenderDrawColor(ren, 180, 140, 80, 220);
        SDL_RenderFillRect(ren, &b3);
    }

    SDL_SetRenderDrawColor(ren, 0, 0, 0, 110);
    SDL_Rect bar{12, 12, 176, 26};
    SDL_RenderFillRect(ren, &bar);
    SDL_SetRenderDrawColor(ren, 90, 200, 120, 220);
    SDL_Rect hp{16, 18, (int)((bar.w - 8) * (player.hp / 100.0f)), 14};
    SDL_RenderFillRect(ren, &hp);

    char buf[160];
    std::snprintf(buf, sizeof(buf), "WorldCraft C++  |  wood %d  stone %d  trees %d  fps %d",
                  inv.get("wood"), inv.get("stone"), (int)planet.trees.size(), d.fps);
    setWindowTitle(buf);

    if (!headless_) SDL_RenderPresent(ren);
}

} // namespace wc
