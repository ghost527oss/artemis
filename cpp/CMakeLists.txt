cmake_minimum_required(VERSION 3.16)
project(WorldCraftCpp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

if(EMSCRIPTEN)
    # Jolt 5.2.0 uses std::is_trivial without including <type_traits>.
    # libc++ for wasm does not pull it in indirectly, so force the include.
    add_compile_options(-include type_traits)
endif()

# Jolt Physics
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(TARGET_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(TARGET_HELLO_WORLD OFF CACHE BOOL "" FORCE)
set(TARGET_SAMPLES OFF CACHE BOOL "" FORCE)
set(TARGET_PERFORMANCE_TEST OFF CACHE BOOL "" FORCE)
set(JPH_FLOATING_POINT_EXCEPTIONS_ENABLED OFF CACHE BOOL "" FORCE)
set(JPH_PROFILE_ENABLED OFF CACHE BOOL "" FORCE)
set(JPH_DEBUG_RENDERER OFF CACHE BOOL "" FORCE)
set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "" FORCE)  # /Wall /WX breaks on Windows SDK headers
set(USE_STATIC_MSVC_RUNTIME_LIBRARY OFF CACHE BOOL "" FORCE)  # match the default /MD runtime

FetchContent_Declare(
    JoltPhysics
    GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics.git
    GIT_TAG v5.2.0
    SOURCE_SUBDIR Build
)
FetchContent_MakeAvailable(JoltPhysics)

# SDL2 (system if available, else build from source)
if(NOT EMSCRIPTEN)
    find_package(SDL2 QUIET)
    if(NOT SDL2_FOUND)
        FetchContent_Declare(
            SDL2
            GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
            GIT_TAG release-2.30.0
        )
        FetchContent_MakeAvailable(SDL2)
    endif()
endif()

# Core library (pure C++17, no third-party deps)
add_library(wc_core STATIC
    src/core/Noise.cpp
    src/core/WorldGen.cpp
    src/core/Rules.cpp
    src/core/Planet.cpp
)
target_include_directories(wc_core PUBLIC src src/core)

# Physics library (Jolt wrapper)
add_library(wc_physics STATIC src/physics/PhysicsWorld.cpp)
target_include_directories(wc_physics PUBLIC src src/physics)
target_link_libraries(wc_physics PUBLIC Jolt wc_core)

# Render library (SDL2)
add_library(wc_render STATIC src/render/Renderer.cpp)
target_include_directories(wc_render PUBLIC src src/render)
target_link_libraries(wc_render PUBLIC wc_core)
if(EMSCRIPTEN)
    # PUBLIC so every target that includes <SDL.h> gets the SDL2 port.
    target_compile_options(wc_render PUBLIC -sUSE_SDL=2)
    target_link_options(wc_render INTERFACE -sUSE_SDL=2)
else()
    target_link_libraries(wc_render PUBLIC SDL2::SDL2)
    if(WIN32 AND TARGET SDL2::SDL2main)
        # SDL renames main() to SDL_main on Windows; SDL2main provides the real entry point.
        target_link_libraries(wc_render PUBLIC SDL2::SDL2main)
    endif()
endif()

# Executable
add_executable(worldcraft src/main.cpp)
target_link_libraries(worldcraft PRIVATE wc_core wc_physics wc_render)

if(EMSCRIPTEN)
    set_target_properties(worldcraft PROPERTIES SUFFIX ".html")
    target_compile_options(worldcraft PRIVATE -sUSE_SDL=2)
    target_link_options(worldcraft PRIVATE
        -sUSE_SDL=2
        -sALLOW_MEMORY_GROWTH=1
        -sINITIAL_MEMORY=67108864
    )
endif()
