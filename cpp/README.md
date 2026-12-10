# WorldCraft (C++)

Graphical C++ version of WorldCraft. Built with CMake, Jolt Physics, SDL2.

## Build locally (Linux)
```
sudo apt-get install cmake ninja-build libsdl2-dev
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/worldcraft
```

## Build for Web (Emscripten)
```
emcmake cmake -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web -j
# open build-web/worldcraft.html
```

## Controls
- W/A/S/D: move
- Space: mine
- Esc: quit

Core game logic lives in `src/core/` and compiles with `g++ -std=c++17` (no third-party deps).
CI builds via `.github/workflows/build.yml`.
