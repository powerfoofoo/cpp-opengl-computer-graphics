# C++ OpenGL Computer Graphics

Three coursework programs built with C++, fixed-function OpenGL, GLU, and GLUT.

| Program | Executable | Features |
| --- | --- | --- |
| [Geometric Whale](Q1-Geometric-Whale/) | `geometric_whale` | 2D geometry, procedural background, and animation |
| [Hot Air Balloon](Q2-Hot-Air-Balloon/) | `hot_air_balloon` | Parametric balloon, lighting, and orbit camera |
| [Double-Decker Carousel](Q3-Carousel/) | `carousel` | Hierarchical modelling, procedural textures, and interactive animation |

## Build

You need CMake 3.16 or later, a C++ compiler with C++11 support, and OpenGL, GLU, and GLUT development libraries.

- **Windows.** Install Visual Studio Build Tools with Desktop development with C++. With vcpkg, install `freeglut:x64-windows` and configure using `cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="<vcpkg-root>/scripts/buildsystems/vcpkg.cmake"`.
- **Debian or Ubuntu.** Install dependencies with `sudo apt install build-essential cmake freeglut3-dev libglu1-mesa-dev`.
- **macOS.** Install Xcode Command Line Tools and CMake. The code uses the OpenGL and GLUT frameworks supplied by the macOS SDK. These APIs are deprecated on macOS and may emit compiler warnings.

From the repository root, configure and build. If you used the Windows command above, skip the first line.

```sh
cmake -S . -B build
cmake --build build --config Release
```

Run `./build/geometric_whale`, `./build/hot_air_balloon`, or `./build/carousel` with a single-configuration generator. With Visual Studio, run the corresponding `.exe` from `build/Release/`. The programs require a graphical desktop and a driver that supports fixed-function OpenGL. Each project page lists its controls.
