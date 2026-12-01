# StrangerThings

C++17 team project scaffold for a Stranger Things themed 3D world.
This repository root represents the `StrangerThings/` folder in the proposed layout.

The executable currently prints a scaffold message and exits. All other classes
are placeholders; shaders are incomplete and are not loaded. No OpenGL window,
assets, gameplay, or external dependencies are included yet.

## Build

Install CMake 3.16+ and a C++17 compiler. From the repository root:

```sh
cmake -S . -B build
cmake --build build --config Debug
```
