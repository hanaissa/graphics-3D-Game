# StrangerThings

C++17 / OpenGL team project. Member 1's engine now loads textured models,
renders two scenes, handles scene switching, and updates simple object animations.
The code follows the supplied Lab 4 model/mesh/texture structure and Lab 5 lighting uniforms.

## Build and run

Requires CMake 3.22+, a C++17 compiler and a build tool such as Ninja or Visual Studio.
The `external` folders supply GLFW, GLAD 2, GLM, stb_image and Assimp.
GLFW, GLM and Assimp are pinned Git submodules. After cloning or pulling this
branch, initialize them before building:

```powershell
git submodule update --init --recursive
```

Assimp is built from source with OBJ, FBX, glTF and STL import enabled.

```powershell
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
Run `build/StrangerThings.exe` (Ninja), or `build/Debug/StrangerThings.exe`
(Visual Studio). The game opens fullscreen. Add `--windowed` for a window.
Asset and shader paths are based on the configured project directory, so the
working directory does not matter. Reconfigure after moving the project.

For the MSYS2 compiler installed on this machine, configure with Ninja:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe
cmake --build build --parallel 4
```

## Controls

| Key | Action |
| --- | --- |
| 1 / 2 | Switch scene, including during an animation |
| WASD | Move the preview position inside the active scene's bounds |
| Arrow keys / hold right mouse | Look around in first person |
| E | Animate a nearby object you are looking at |
| H | Preview horror lighting and movement of Member 1's objects |
| C | Toggle first/third-person camera |
| F1 / F2 / F3 | Existing top/front/side camera modes |
| Escape | Exit |

The window title shows the active scene, horror state and eligible interaction.
Interactions run for two seconds, then restore the original object transform and
camera. Leaving a scene resets its interaction. Horror state persists across scenes.

## Member 1 files

- `engine/Application`: OpenGL initialization and system integration.
- `engine/FrameTime`: shared delta time and elapsed time, passed to scene updates.
- `graphics/Model3D`, `Mesh`, `Texture`: Assimp import, texture caching and drawing.
- `common/Transform`: reusable translation, rotation and scale.
- `scenes/Scene`, `SceneManager`: object collections, updates and scene switching.
- `scenes/Environment`: ground, room walls and forest boundaries.

`Scene1.cpp` loads all available room props: telephone, brown lamp, sofa, armchair,
vintage bookshelf, carpet, coffee table, TV/cabinet, ottoman, wooden bookshelf,
alphabet wall and ceiling string lights. Eleven stands in the room as a static
character, with its GLB export rotation corrected before sizing.
Game variants are preferred over duplicate master versions.
The telephone rocks when interacted with.

`Scene2.cpp` places Castle Byers at the back of the forest clearing, with
the Will Byers character nearby.
The castle GLB includes its textures and is scaled to 3.6 units tall.
Will uses the textured red-vest OBJ in `assets/characters/will_byers/red_vest`,
with its MTL and `BaseColor.png` kept alongside the model. It is already Y-up.

The floor, wallpaper, green lamp and christmas_lights folders contain only
placeholders. Castle Byers uses the local model at
`assets/scene2/member4/castle_byers/castle_byers.glb`; this large file is ignored by Git
and must be copied separately when setting up another checkout.
The room uses procedural floor/walls, and the alphabet model supplies its own wall
texture and decorative bulbs. Dedicated Scene 2 props can be added when available.

To add a model, call `addObject(name, path, position, height, interactive, animation,
yaw, horrorAnimated, importRotationX)` in the scene's `load()` function. The last five arguments
are optional. Height sets uniform scale; imported bounds place the model's bottom
at the supplied position. Keep OBJ, MTL and texture files together.
Floors and mounted lights stay fixed when horror mode animates the furniture.
Model loading supports external and embedded diffuse/specular textures. Other maps,
skeletal animation and model-part animation are not implemented.

The application connects the existing camera and lighting code. WASD is a lab-style
preview until Member 2 supplies the player. Member 2's shared interaction system,
Member 3's camera buttons and Member 4's full horror controller remain their work.
The basic scene interaction methods and horror flag are integration points for them.

## Verify

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

The `member1_smoke` test creates a hidden OpenGL window, loads every distinct model asset and its
textures, renders both scenes, and checks timing, transformations, boundaries,
interaction eligibility, frame-independent animation/reset, scene switching during
interactions, camera integration and restoration of normal rendering after horror.
It saves six BMP screenshots under `build/member1-evidence`, including each starting view.
A desktop session with an OpenGL 3.3 driver is required for this test.

## Lab references

- DMET502 Lab 4 camera code.
- DMET502 Lab 4 3D models template and manual: Assimp node traversal, mesh buffers,
  cached textures, stb_image uploads and GLM transformations.
- DMET502 Lab 5 template and manual: material uniforms and combined light types.

The supplied code is used as a reference and adapted to this repository's existing
classes. Scene-specific game logic is added in the scene files.
