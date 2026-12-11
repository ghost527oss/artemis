#include "GameTypes.h"
#include "Planet.h"
#include "PhysicsWorld.h"
#include "Renderer.h"
#include "TouchControls.h"

#if defined(__has_include)
#  if __has_include(<SDL.h>)
#    include <SDL.h>
#  else
#    include <SDL2/SDL.h>
#  endif
#else
#  include <SDL.h>
#endif
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <fstream>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

using namespace wc;

namespace {

const Vec3 SPAWN = normalize(Vec3{0.40f, 0.85f, 0.15f});
const float EYE_HEIGHT = 1.7f;
const float WALK_SPEED = 9.0f;
const float GRAVITY = 16.0f;
const float JUMP_SPEED = 6.5f;

Planet planet;
PlayerState player;
Inventory inv;
PhysicsWorld physics;
Renderer renderer;
TouchControls touch;
Camera camera;

bool running = true;
bool headless = false;
bool demo = false;
int shotFrames = 0;
float startYaw = 0.0f;
float startPitch = -0.06f;
std::string shotPath;

float vy = 0.0f;
float air = 0.0f;
bool grounded = true;
float mineCooldown = 0.0f;
int lastTicks = 0;

float groundRadius(const Vec3& dir) {
    return Planet::R + std::max(0.0f, planet.surfaceHeight(dir));
}

void placePlayer(const Vec3& dir) {
    Vec3 d = normalize(dir);
    player.pos = d * (groundRadius(d) + EYE_HEIGHT);
}

/* nearest mineable thing in front of the camera */
bool mineTarget() {
    Vec3 eye = camera.pos;
    const PlanetTree* bestTree = nullptr;
    const PlanetRock* bestRock = nullptr;
    float bestD = 9.0f;
    for (const PlanetTree& t : planet.trees) {
        if (!t.alive) continue;
        Vec3 to = t.pos - eye;
        float dist = length(to);
        if (dist > bestD) continue;
        Vec3 center = t.pos + normalize(t.pos) * (2.4f * t.scale);
        if (dot(normalize(center - eye), camera.fwd) < 0.55f) continue;
        bestTree = &t;
        bestD = dist;
    }
    float rockD = 9.0f;
    for (const PlanetRock& r : planet.rocks) {
        if (!r.alive) continue;
        Vec3 to = r.pos - eye;
        float dist = length(to);
        if (dist > rockD) continue;
        if (dot(normalize(to), camera.fwd) < 0.55f) continue;
        bestRock = &r;
        rockD = dist;
    }
    if (bestTree && bestTree->hp > 0) {
        PlanetTree& t = planet.trees[(size_t)(bestTree - planet.trees.data())];
        if (--t.hp == 0) {
            t.alive = false;
            inv.add("wood", 4);
            inv.add("sapling", 1);
        }
        return true;
    }
    if (bestRock && bestRock->hp > 0) {
        PlanetRock& r = planet.rocks[(size_t)(bestRock - planet.rocks.data())];
        if (--r.hp == 0) {
            r.alive = false;
            switch (r.type) {
                case 1: inv.add("coal", 2); break;
                case 2: inv.add("iron", 2); break;
                case 3: inv.add("copper", 2); break;
                case 4: inv.add("gold", 2); break;
                default: inv.add("stone", 3); break;
            }
        }
        return true;
    }
    return false;
}

void applyLook(float yawDelta, float pitchDelta) {
    player.yaw -= yawDelta;
    player.pitch -= pitchDelta;
    if (player.pitch > 1.15f) player.pitch = 1.15f;
    if (player.pitch < -1.15f) player.pitch = -1.15f;
}

void updatePlayer(float dt) {
    if (demo) {
        // scripted input for screenshots: walk forward with the stick pushed
        touch.visible = true;
        touch.joyActive = true;
        touch.knobX = 0.0f;
        touch.knobY = -46.0f;
        touch.moveX = 0.0f;
        touch.moveY = 0.92f;
    }

    camera.aim(player.pos, normalize(player.pos), player.yaw, player.pitch);

    Vec3 radial = normalize(player.pos);
    Vec3 heading = camera.heading();
    Vec3 strafe = camera.strafe();

    float fwd = touch.moveY;
    float side = touch.moveX;
    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) fwd += 1.0f;
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) fwd -= 1.0f;
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) side += 1.0f;
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) side -= 1.0f;

    Vec3 wish = heading * fwd + strafe * side;
    float wl = length(wish);
    if (wl > 1.0f) wish = wish * (1.0f / wl);
    if (wl < 0.05f) wish = Vec3{};

    if (length(wish) > 0.0f) {
        Vec3 next = normalize(player.pos + wish * (WALK_SPEED * dt));
        float h = planet.surfaceHeight(next);
        if (h > 0.35f) player.pos = next * (groundRadius(next) + EYE_HEIGHT + air);
        Vec3 keep = normalize(player.pos);
        if (planet.surfaceHeight(keep) < 0.35f) {
            // stepped into the sea: step back to dry land
            player.pos = radial * (groundRadius(radial) + EYE_HEIGHT + air);
        }
    }

    bool jumpNow = touch.jump || keys[SDL_SCANCODE_SPACE];
    if (jumpNow && grounded) { vy = JUMP_SPEED; grounded = false; }
    if (!grounded) {
        vy -= GRAVITY * dt;
        air += vy * dt;
        if (air <= 0.0f) { air = 0.0f; vy = 0.0f; grounded = true; }
    }
    player.pos = normalize(player.pos) * (groundRadius(normalize(player.pos)) + EYE_HEIGHT + air);

    camera.aim(player.pos, normalize(player.pos), player.yaw, player.pitch);

    mineCooldown -= dt;
    if ((touch.mine || keys[SDL_SCANCODE_F]) && mineCooldown <= 0.0f) {
        mineCooldown = 0.35f;
        mineTarget();
    }
}

void saveWorld() {
    std::ofstream f("worldcraft_save.txt");
    f << "inv " << inv.items.size() << "\n";
    for (auto& kv : inv.items) f << kv.first << " " << kv.second << "\n";
    f << "trees " << planet.trees.size() << "\n";
    for (auto& t : planet.trees) f << (t.alive ? 1 : 0) << " " << (int)t.hp << "\n";
    f << "rocks " << planet.rocks.size() << "\n";
    for (auto& r : planet.rocks) f << (r.alive ? 1 : 0) << " " << (int)r.hp << "\n";
    std::printf("saved world\n");
}

void loadWorld() {
    std::ifstream f("worldcraft_save.txt");
    if (!f) { std::printf("no save\n"); return; }
    std::string tag; size_t n;
    f >> tag >> n;
    if (tag == "inv") {
        inv.items.clear();
        for (size_t i = 0; i < n; ++i) { std::string k; int v; f >> k >> v; inv.items[k] = v; }
    }
    f >> tag >> n;
    if (tag == "trees") {
        for (size_t i = 0; i < n && i < planet.trees.size(); ++i) {
            int a, h; f >> a >> h; planet.trees[i].alive = (a != 0); planet.trees[i].hp = (uint8_t)h;
        }
    }
    f >> tag >> n;
    if (tag == "rocks") {
        for (size_t i = 0; i < n && i < planet.rocks.size(); ++i) {
            int a, h; f >> a >> h; planet.rocks[i].alive = (a != 0); planet.rocks[i].hp = (uint8_t)h;
        }
    }
    std::printf("loaded world\n");
}

void plantTree() {
    if (inv.get("sapling") <= 0) return;
    Vec3 dir = normalize(player.pos + camera.heading() * 6.0f);
    float h = planet.surfaceHeight(dir);
    if (h < 0.35f) return;
    PlanetTree t;
    t.pos = dir * (Planet::R + h);
    t.scale = 0.9f + (float)(rand() % 100) / 100.0f * 0.4f;
    t.yaw = (float)(rand() % 628) / 100.0f;
    t.type = (uint8_t)(rand() % 3);
    t.hp = 3;
    t.alive = true;
    planet.trees.push_back(t);
    inv.remove("sapling", 1);
}

void processEvents() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
            case SDL_QUIT:
                running = false;
                break;
            case SDL_FINGERDOWN: {
                float w = (float)renderer.width(), h = (float)renderer.height();
                touch.down((int)(e.tfinger.fingerId + 1), e.tfinger.x * w, e.tfinger.y * h, w, h);
                break;
            }
            case SDL_FINGERMOTION: {
                float w = (float)renderer.width(), h = (float)renderer.height();
                touch.motion((int)(e.tfinger.fingerId + 1), e.tfinger.x * w, e.tfinger.y * h, w, h);
                break;
            }
            case SDL_FINGERUP:
                touch.up((int)(e.tfinger.fingerId + 1));
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (e.button.button == SDL_BUTTON_LEFT) {
                    touch.down(900, (float)e.button.x, (float)e.button.y,
                               (float)renderer.width(), (float)renderer.height());
                }
                break;
            case SDL_MOUSEMOTION:
                touch.motion(900, (float)e.motion.x, (float)e.motion.y,
                             (float)renderer.width(), (float)renderer.height());
                break;
            case SDL_MOUSEBUTTONUP:
                touch.up(900);
                break;
            case SDL_KEYDOWN:
                if (e.key.keysym.sym == SDLK_ESCAPE) running = false;
                if (e.key.keysym.sym == SDLK_SPACE) { /* handled in update via key state */ }
                if (e.key.keysym.sym == SDLK_q) applyLook(-0.06f, 0.0f);
                if (e.key.keysym.sym == SDLK_e) applyLook(0.06f, 0.0f);
                if (e.key.keysym.sym == SDLK_F5) saveWorld();
                if (e.key.keysym.sym == SDLK_F9) loadWorld();
                if (e.key.keysym.sym == SDLK_b) plantTree();
                if (e.key.keysym.sym == SDLK_p) {
                    char buf[64]; std::snprintf(buf, sizeof(buf), "photo_%d.bmp", (int)SDL_GetTicks());
                    renderer.screenshot(buf);
                }
                break;
            default:
                break;
        }
    }
    applyLook(touch.lookX, touch.lookY);
    touch.beginFrame();
}

void frame(float dt) {
    updatePlayer(dt);
    renderer.render(planet, player, touch, inv, dt);
}

void setupWorld() {
    generatePlanet(planet, 12345u);
    placePlayer(SPAWN);
    player.yaw = startYaw;
    player.pitch = startPitch;
    player.hp = 100;
    inv.add("wood", 2);
    inv.add("planks", 4);
    physics.init();
    physics.addPlanet(Planet::R);
}

void parseArgs(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--headless") == 0) headless = true;
        else if (std::strcmp(argv[i], "--demo") == 0) { demo = true; headless = true; }
        else if (std::strcmp(argv[i], "--shot") == 0 && i + 1 < argc) { shotPath = argv[++i]; headless = true; }
        else if (std::strcmp(argv[i], "--frames") == 0 && i + 1 < argc) shotFrames = atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--yaw") == 0 && i + 1 < argc) startYaw = (float)atof(argv[++i]);
        else if (std::strcmp(argv[i], "--pitch") == 0 && i + 1 < argc) startPitch = (float)atof(argv[++i]);
    }
    if (!shotPath.empty() && shotFrames <= 0) shotFrames = 90;
}

} // namespace

#ifdef __EMSCRIPTEN__
static void emLoop() {
    static int last = 0;
    int now = SDL_GetTicks();
    float dt = last ? std::min(0.05f, (now - last) / 1000.0f) : 0.016f;
    last = now;
    processEvents();
    if (!running) { emscripten_cancel_main_loop(); return; }
    frame(dt);
}
#endif

int main(int argc, char** argv) {
    parseArgs(argc, argv);
    setupWorld();

    if (!renderer.init("WorldCraft C++", 960, 600, headless)) {
        std::fprintf(stderr, "Renderer init failed\n");
        return 1;
    }
    if (headless) touch.visible = true;

    if (!shotPath.empty()) {
        int alive = 0, near = 0;
        for (const PlanetTree& t : planet.trees) {
            if (!t.alive) continue;
            ++alive;
            if (length(t.pos - player.pos) < 120.0f) ++near;
        }
        std::printf("planet: %d trees (%d near), %d rocks, %d terrain triangles\n",
                    alive, near, (int)planet.rocks.size(), (int)(planet.tris.size() / 3));
        float dt = 1.0f / 60.0f;
        for (int i = 0; i < shotFrames; ++i) frame(dt);
        bool ok = renderer.screenshot(shotPath.c_str());
        std::printf(ok ? "wrote %s\n" : "screenshot failed: %s\n", shotPath.c_str());
        renderer.shutdown();
        physics.shutdown();
        return ok ? 0 : 2;
    }

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(emLoop, 0, 1);
#else
    lastTicks = SDL_GetTicks();
    while (running) {
        int now = SDL_GetTicks();
        float dt = (now - lastTicks) / 1000.0f;
        lastTicks = now;
        if (dt > 0.05f) dt = 0.05f;
        if (dt < 0.0f) dt = 0.0f;
        processEvents();
        if (!running) break;
        frame(dt);
    }
#endif
    physics.shutdown();
    renderer.shutdown();
    return 0;
}
