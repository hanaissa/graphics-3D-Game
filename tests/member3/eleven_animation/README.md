# Eleven skeletal-animation inspection and Member 3 demo

Production files are unchanged. All new demo code lives in this folder.

## Does the engine support skeletal FBX animation?

No. Assimp can import FBX, and the project enables its FBX importer, but the current rendering path only supports static geometry.

| Inspected file | Missing support |
| --- | --- |
| `src/graphics/Model3D.cpp` | Uses `aiProcess_PreTransformVertices`, which removes animation clips and bones. Does not retain node hierarchy, inverse bind matrices, bone weights, or animation channels. Its local importer also destroys the scene on return; animated data must be copied or the importer kept alive. |
| `src/graphics/Mesh.h` and `.cpp` | Vertex format has position, normal, UV only. No bone IDs, weights, integer bone attributes, or skinning palette. |
| `src/navigation/PlayerController.h` and `.cpp` | TODO stub. No motion state, speed-driven clip selection, animation timer, or power action. `Player` is also a stub. |
| `shaders/world.vert` | Applies only model/view/projection transforms. No weighted bone transform for positions or normals. |

The scene's existing whole-object rocking/rotation effects are not skeletal animation.

## What the supplied assets actually contain

- Eleven's original GLB: seven meshes, a skeleton with names such as `joint_Pelvis_01_02`, and three embedded clips: `IdleMenu`, `Interrupt_01`, `Interrupt_02`. None is identified as walking or telekinesis by name.
- `Idle.fbx`: seven skinned meshes, embedded diffuse textures, Mixamo joints, and one 8.33-second idle clip.
- `Female Start Walking.fbx`: the same style of skinned character/rig, embedded textures, and one 1.87-second start-walking clip. This is not a complete looping walk cycle.
- `Running.fbx`: skinned meshes, embedded textures, and one 0.70-second running clip.
- No dedicated telekinesis clip was found under `assets/characters`.

The GLB and FBXs have different joint names and hierarchies. Matching animation names or removing the `mixamorig:` prefix is not sufficient to retarget between them.

## Simplest production integration

1. Use the rigged character mesh from `Idle.fbx` with its compatible FBX clips. This avoids implementing GLB-to-Mixamo retargeting. Keep the static loader unchanged; introduce a separate animated-character loader without `PreTransformVertices`.
2. Retain the hierarchy, bind transforms, per-mesh inverse bind matrices, weighted vertex influences, and TRS channels. Sample translation/scale linearly and rotation with quaternion slerp; use the bind component when a channel has no corresponding keys. Convert seconds with each clip's ticks-per-second.
3. Evaluate globals from root to leaves. In a consistent root coordinate space, form each skin matrix as `inverseRoot * animatedGlobal * inverseBind`. Apply axis correction/model fitting once outside skinning rather than rotating rest vertices independently of the skeleton.
4. For a first character, the CPU skinning in this demo is sufficient to prove the pipeline. For the game, add bone IDs and normalized weights to the vertex data, upload a matrix palette, and skin both positions and normals in an animated vertex shader. Query GPU limits before choosing palette capacity; preserve static meshes' existing shader path.
5. Add Idle / Walk / Telekinesis states driven by actual movement and the power action. Keep clips in place and let the controller move the character to avoid applying root movement twice. Add short pose crossfades after playback works.
6. Export a genuine looping walk and a telekinesis clip on the same FBX rig. Until then, hold the end of the start-walk clip and use the explicitly procedural arm pose shown here. The run clip is a separate preview, not a replacement labeled as walking.

## Run the isolated demo

The demo reuses Assimp's static libraries and generated headers from the existing `build-game` directory. Build the main game first if those do not exist. Set CMake's `ENGINE_BUILD` to use another compatible build directory/compiler.

Use a Release build: CPU skinning is very slow without compiler optimization. CMake defaults this demo to Release, and `run.ps1` explicitly selects it. The optimized smoke run measured about 151 rendering FPS (including captures) and completed in 2.1 seconds; the earlier unoptimized test took 27.5 seconds. These timings are specific to the current machine and hidden-window test.

From the repository root in PowerShell:

```powershell
.\tests\member3\eleven_animation\run.ps1
```

Controls:

- `1`: looping idle.
- `2`: start-walking preview; holds the final pose at the end.
- `3`: procedural telekinesis arm pose over idle.
- `4`: looping run preview.
- `WASD`: move and face the movement direction, with start-walk playback.
- Hold `Space`: power pose; release to return to the selected preview or movement state.
- `Esc`: exit.

Mode switches reset the clock and change immediately. No clip crossfading, full walk cycle, GLB retargeting, gameplay power effect, or production controller integration is claimed.

This small proof uses CPU skinning with all imported bone influences, normalized weights, animated normals, embedded textures, and root X/Z suppression. The pose is sampled from the immutable source vertices each frame. GPU resources are destroyed while the OpenGL context is alive. CPU skinning prioritizes simplicity over production performance.

## Verification

```powershell
cmake --build tests/member3/eleven_animation/build -j 4
ctest --test-dir tests/member3/eleven_animation/build --output-on-failure
```

The hidden-window smoke test renders 120 deterministic frames across all four states, checks finite skinning results, checks that every state produces skeletal motion, checks that start-walking clamps at its duration, and checks OpenGL errors. It writes `build/state_0.bmp` through `state_3.bmp` for inspection. The initial captures were visually checked: the textured character renders upright with idle, walking, extended-arm, and running poses.

Asset provenance remains in `assets/characters/eleven/ATTRIBUTION.txt`. This demo does not change or redistribute the source assets.
