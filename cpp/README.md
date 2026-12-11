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
- W/A/S/D: move on the planet surface
- Space: mine the tree or rock in front of you
- Q / E: turn the camera
- Left mouse drag: look around; right click: mine
- Esc: quit

## Touch controls (phones)
- Left side: virtual joystick for movement
- Right side drag: look around
- Bottom right buttons: jump and mine
- The joystick and buttons appear on the screen automatically

## Screenshot mode (headless)
```
./worldcraft --headless --shot out.bmp --frames 90
```
Add `--demo`, `--yaw N` and `--pitch N` to frame a shot.

Core game logic lives in `src/core/` and compiles with `g++ -std=c++17` (no third-party deps).
CI builds via `.github/workflows/build.yml`.
