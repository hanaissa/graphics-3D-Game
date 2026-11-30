# graphics-3D-Game

3D game skeleton organized like the previous 2D project: application files at the top of `src/`, then folders by purpose. Headers live beside their corresponding source files. `Name.{h,cpp}` below means two separate files.

```text
graphics-3D-Game/
|-- CMakeLists.txt
|-- Project.sln
|-- Project.vcxproj
|-- Project.vcxproj.filters
|-- README.md
|-- include/                         OpenGL headers (empty glad/ placeholder)
|-- external/                        Third-party dependencies (placeholders only)
|   |-- glad/glad.c
|   |-- include/
|   |-- glm/
|   `-- lib/
|-- shaders/                         Model, light cube, and UI shader pairs
|-- assets/
|   |-- models/                      scene_1/ and scene_2/, each with member_1/ ... member_4/
|   `-- textures/                    Same scene/member structure
`-- src/
    |-- main.cpp                     Entry point; exits immediately for now
    |-- Game.{h,cpp}                  Input, updates, timing, and game flow
    |-- Renderer.{h,cpp}              Drawing
    |-- Shader.{h,cpp}                Shader management
    |-- entities/
    |   |-- Entity.{h,cpp}
    |   |-- Player.{h,cpp}
    |   `-- InteractiveObject.{h,cpp}
    |-- systems/
    |   |-- PlayerController.{h,cpp}
    |   |-- CollisionSystem.{h,cpp}
    |   |-- InteractionSystem.{h,cpp}
    |   |-- AnimationController.{h,cpp}
    |   |-- LightingSystem.{h,cpp}
    |   `-- HorrorController.{h,cpp}
    |-- world/
    |   |-- Scene.{h,cpp}
    |   |-- SceneManager.{h,cpp}
    |   `-- Environment.{h,cpp}
    |-- camera/
    |   |-- Camera.{h,cpp}
    |   |-- CameraController.{h,cpp}
    |   |-- CameraModes.{h,cpp}
    |   `-- CameraTransition.{h,cpp}
    |-- ui/
    |   |-- ViewButtons.{h,cpp}
    |   `-- UI.{h,cpp}
    |-- graphics/
    |   |-- Model.{h,cpp}
    |   |-- Mesh.{h,cpp}
    |   `-- Texture.{h,cpp}
    |-- lighting/
    |   |-- DirectionalLight.{h,cpp}
    |   |-- PointLight.{h,cpp}
    |   `-- SpotLight.{h,cpp}
    `-- utils/
        |-- Constants.h
        |-- Types.h
        `-- ResourceManager.{h,cpp}
```

Use includes relative to `src/`, for example `#include "world/SceneManager.h"`.

## Member responsibilities

| Member | Main areas |
| --- | --- |
| 1 | Game, Renderer, graphics, world, shared resources, and integration infrastructure |
| 2 | Player, interactions, movement, collision, and shared animation infrastructure |
| 3 | Camera perspectives, transitions, four view buttons, and UI |
| 4 | Shader management, lighting, horror state, and GLSL shader files |

Everyone supplies two unique models and one interactive object per scene, including textures, positioning, normal animations, and horror animations. Member 2 also owns the player model. Everyone integrates and verifies their own work.

The 3D systems cover two scenes, imported textured models, player navigation, camera modes, distance/angle interactions, animations, directional/point/spot lighting, and horror state. These are future responsibilities; files contain placeholder comments only. No game logic, third-party code, or model assets are implemented. Shader files are not valid GLSL programs yet.

## Build

The skeleton targets C++17. With CMake 3.20+ and a C++ compiler:

```powershell
cmake -S . -B build
cmake --build build --config Debug
```

Alternatively, open `Project.sln` in Visual Studio 2022 with the C++ desktop workload (x64 Debug or Release). `external/glad/glad.c` is excluded from both builds until the generated lab loader is supplied. The application currently exits immediately.

File references and include paths have been checked. CMake configuration on this machine is blocked because it cannot find a usable Visual Studio 2022 installation; the standalone solution also lacks the C++ build files (`Microsoft.Cpp.Default.props`).