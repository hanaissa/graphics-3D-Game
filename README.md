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
| 5 / 6 | Switch scene, including during an animation |
| WASD | Move the player, respecting scene bounds and furniture |
| Arrow keys / hold right mouse | Look around in first person |
| E | Animate a nearby object you are looking at |
| H | Preview horror lighting and movement of Member 1's objects |
| 1 | Toggle first/third-person camera |
| 2 / 3 / 4 | Top/front/side camera views |
| F7 / F8 / F9 / F10 | Alphabet messages: HELP / RUN / BYERS CASTLE / stop |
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
alphabet wall and ceiling string lights. Eleven supplies the playable character model,
with its GLB export rotation corrected before sizing. The player is hidden in first
person and visible in third person, top, front and side views.
Game variants are preferred over duplicate master versions.
The telephone rings with a short rocking and lifting animation when interacted with.
Press E near the vintage bookshelf to make one book slide out, tip over and fall
to the floor. The shelf stays still, the camera frames the fall, and the book
returns after the interaction so it can be triggered again. The animation uses
simple C++ translation and rotation; no FBX animation is used.
The alphabet artwork spans the full 7.2m by 3m back wall, with its bulbs aligned
to the wallpaper. The room-wide ceiling-light model keeps its original size and height.

`Scene2.cpp` places Castle Byers at the back of the forest clearing, with
the Will Byers character nearby.
The castle GLB includes its textures and is scaled to 3.6 units tall.
Member 1 also adds the abandoned TV and ottoman as forest props. The TV floats
and turns when interacted with; both props have simple horror movement.
The interactive BMX bicycle from main is included alongside these props.
Will uses the textured red-vest OBJ in `assets/characters/will_byers/red_vest`,
with its MTL and `BaseColor.png` kept alongside the model. It is already Y-up.

The floor, wallpaper, green lamp and christmas_lights folders contain only
placeholders. Castle Byers uses the local model at
`assets/scene2/member4/castle_byers/castle_byers.glb`; this large file is stored in Git LFS.
Install Git LFS and run `git lfs pull` if the downloaded file is only a text pointer.
The room uses procedural floor/walls, and the alphabet model supplies its own wall
texture and decorative bulbs. Dedicated Scene 2 props can be added when available.

To add a model, call `addObject(name, path, position, height, interactive, animation,
yaw, horrorAnimated, importRotationX)` in the scene's `load()` function. The last five arguments
are optional. Height sets uniform scale; imported bounds place the model's bottom
at the supplied position. Keep OBJ, MTL and texture files together.
Floors and mounted lights stay fixed when horror mode animates the furniture.
Model loading supports external and embedded diffuse/specular textures. Other
surface maps are not implemented. The shared interaction renderer applies mesh
transforms, color changes and material emission. Movement and object animations
use simple C++ transformations; FBX skeletal animation playback is outside the
project scope.

The application connects the shared Player, PlayerController and InteractionManager
with the camera panel and scene lighting. Scenes supply collision boxes and
interactive objects. Movement pauses during interactions. Switching scenes cancels
the active interaction, restores the camera, respawns the player and changes the
collision/interaction lists. Horror state stays enabled across scene switches.
The castle is left open for exploration; its full bounding box is not treated as
one solid obstacle. Carpet and ceiling lights are also excluded from obstacles.

Member 1's backend checklist is covered: OpenGL/GLFW/GLAD initialization, the render
loop, shared model/texture loading, transformations, scene management and keyboard
switching, per-scene collections, shared delta time, and application integration.
Member 1's four props are the telephone/lamp in Scene 1 and TV/ottoman in Scene 2.
Each scene has an interactive prop, normal animations, horror movement, a ground
surface and boundaries. Other members still own their additional scene objects
and the full horror controller.

## Verify

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

The `member1_smoke` test creates a hidden OpenGL window, loads every distinct model asset and its
textures, renders both scenes, and checks timing, transformations, boundaries,
interaction eligibility, frame-independent animation/reset, scene switching during
interactions, camera integration and restoration of normal rendering after horror.
It saves eight BMP screenshots under `build/member1-evidence`, including the player
and each starting view. It also checks shared player movement, furniture collision,
interaction locking, animation timing and resetting, and player visibility.
A desktop session with an OpenGL 3.3 driver is required for this test.

## Lab references

- DMET502 Lab 4 camera code.
- DMET502 Lab 4 3D models template and manual: Assimp node traversal, mesh buffers,
  cached textures, stb_image uploads and GLM transformations.
- DMET502 Lab 5 template and manual: material uniforms and combined light types.

The supplied code is used as a reference and adapted to this repository's existing
classes. Scene-specific game logic is added in the scene files.
