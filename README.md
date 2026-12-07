# StrangerThings

C++17 team project scaffold for a Stranger Things themed 3D world.
This repository root represents the `StrangerThings/` folder in the proposed layout.

The executable currently prints a scaffold message and exits. All other classes
are placeholders; shaders are incomplete and are not loaded. No OpenGL window,
assets or gameplay are included yet. The camera interface uses GLM.

## Build

Install CMake 3.16+, a C++17 compiler, and the GLM headers. CMake also checks
`C:/msys64/ucrt64/include` for a local MSYS2 installation. For other locations,
pass `-DGLM_INCLUDE_DIR=/path/to/include` when configuring. From the repository root:

```sh
cmake -S . -B build
cmake --build build --config Debug
```


heba's 
configure 
cmake -S . -B build -DGLM_INCLUDE_DIR=/opt/homebrew/include

build 
cmake --build build

run 
./build/StrangerThings