# Independent bookshelf lighting test

Standalone Member 4 viewer for the supplied Wooden_Bookshelf OBJ, MTL and diffuse PNG in `assets/scene1/member4/wooden_bookshelf/`. This is not the production game target and does not complete TEAM-004B. Production integration and ARC-002 remain separate.

No production source, world shader, root build file, existing viewer, or camera implementation is modified. The test compiles the existing `src/camera/Camera.cpp` and uses Member 3's existing GLAD/GLFW sources without changing them.

## Dependencies and build

Windows x64, CMake 3.16+, a C++17 compiler, and the supplied model-loading lab ZIP are required. That ZIP must contain `Template/External/include/assimp`, `Template/include/glm`, `Template/stb_image.h`, and `Template/x64/Debug/assimp-vc143-mt.dll`.

From the repository root, prepare a new empty directory under the ignored build folder:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests/member4/bookshelf_lighting/prepare_lab.ps1 -Archive "PATH/TO/GUC_312_70_70225_2026-10-14T08_16_06 (1).zip" -Destination "$PWD/build/member4-lab-model"
```

The process-only execution-policy override may require local approval. The script does not change system policy, execute archive code, overwrite existing files, or install libraries. It extracts only the required original headers and Assimp DLL. Alternatively, point `LAB_ROOT` directly at a complete existing lab `Template` directory.

With a configured x64 compiler and Ninja available:

```powershell
cmake -S tests/member4/bookshelf_lighting -B build/bookshelf-lighting-ninja -G Ninja -DLAB_ROOT:PATH="$PWD/build/member4-lab-model"
cmake --build build/bookshelf-lighting-ninja --parallel 4
ctest --test-dir build/bookshelf-lighting-ninja --output-on-failure
```

On this machine the compiler is `C:/msys64/ucrt64/bin/g++.exe` (and `gcc.exe` for C). Prepend that bin directory to PATH so its runtime DLLs are available. Configure with explicit `CMAKE_C_COMPILER` and `CMAKE_CXX_COMPILER` if the old `C:/MinGW` compiler is first on PATH. Ninja is bundled at `C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe`; pass this as `CMAKE_MAKE_PROGRAM` if Ninja is not on PATH. The old MinGW make executable on this machine fails its own directory-reading check.

The test uses the lab's Assimp **C API** through its original Windows DLL, matching the existing Member 3 viewer. This allows x64 MinGW to import the model without linking against the incompatible MSVC C++ ABI. The Assimp runtime and headers must come from the same supplied lab. No binary dependency is added to Git.

## Interactive inspection

Launch `build/bookshelf-lighting-ninja/bookshelf_lighting.exe`. The MinGW build copies its three runtime DLLs beside the executable; dependencies and images remain in the ignored build folder.

| Key | Action |
| --- | --- |
| 0 | All lights off (black model) |
| 1 | Directional light only |
| 2 | Point light only |
| 3 | Spotlight only |
| 4 | All three lights |
| 5 | Diffuse texture only, bypass lighting |
| P | Move the point source between near and far positions |
| F | Aim the spotlight at the model or away from it |
| [ / ] | Narrow / widen the spotlight cone, keeping a soft outer edge |
| Arrow keys | Rotate the existing camera |
| W / A / S / D | Move the camera |
| Q / E | Move down / up |
| R | Reset camera, light mode, source distance and cone |
| Escape | Close |

For the first review, select 5 to inspect wood grain, then 1, 2 with P, and 3 with F and the brackets. Only the bookshelf is drawn; there is no floor or unrelated scene geometry. Lighting positions are test settings, not approved production placements. There are no shadows, normal maps, horror effects or scene changes in this test.

## Audit and evidence

`bookshelf_lighting.exe --audit` creates a hidden OpenGL context, renders fixed cases and exits. The CTest entry runs this mode. Images and `run.log` go to `build/bookshelf-lighting-ninja/evidence/` and are overwritten on the next run.

The audit checks:

- GLSL compilation/linking, real Assimp import and actual diffuse image loading.
- Texture-only pixels and directional shading response to a reversed light.
- Near/far point-source image energy (far must be dimmer).
- Centered/away spotlight output and narrow/wide cone coverage.
- A positive-control draw with a synthetic white specular map, followed by a draw without that map. The mapless draw must be pixel-identical to the original mapless render.
- Rendering under rotation and nonuniform scaling, camera rotation, exact reset and OpenGL errors.

These framebuffer comparisons support the inspection; they do not establish production behavior. The transformed image is a smoke check; correctness of the inverse-transpose normal calculation also follows from the retained lab expression in the vertex shader. Human visual interpretation of the saved PNGs is recorded separately from automated results.

## Lab reuse and changes

- **Lab 5 `6_multiple_lights.cpp`, lines 64-231:** retained `CalcDirLight`, `CalcPointLight`, `CalcSpotLight`, Phong terms, attenuation, smooth inner/outer cutoff math, world-space positions and inverse-transpose normals. Reduced four point sources to one; added source-isolation flags and texture-only inspection. Changed GLSL 430 to the team's GLSL 330 baseline.
- **Lab 5 `shader.h` and model lab `Template/shader.h`:** compile/link/use/uniform-setter flow, plus file reading with streams. The local `Shader.h` fails immediately on file, compile or link errors and deletes the GL program before context shutdown.
- **Model lab `Template/model.h` and `Template/mesh.h`:** Assimp triangulation, UV flipping, normals, per-mesh material/texture lookup and cache, Vertex attributes 0/1/2, indexed upload/draw and sampler naming. Assimp's C import entry point and static node pretransform follow Member 3's existing bridge. The instance transform is uploaded only once in the shader. The single `STB_IMAGE_IMPLEMENTATION` is in `Model.h`, compiled only through this test's `main.cpp`.
- **Sampler adaptation:** use `material.texture_diffuse1` and `material.texture_specular1`. Every mesh explicitly sets both flags and binds both units, binding zero for absent maps. A mesh without a specular map contributes zero specular light; missing diffuse maps use the imported material color. No sampler relies on previous draw state.

Exact archive names: `GUC_312_70_72083_2026-11-11T09_30_43 (1).zip` and `GUC_312_70_70225_2026-10-14T08_16_06 (1).zip`. Original course files remain outside the repository. No course requirements or production acceptance are changed by this independent test.

## Alphabet wall inspection (Stage 4.1)

Run the same executable with `--alphabet`. Select a letter with A-Z and use Space to toggle the selected lens. Key 1 toggles the selected bulb's point light, 2 toggles the test fill, and 3 applies a translated, rotated, nonuniformly scaled wall transform. The source OBJ, MTL, textures and Bulb_Map.json come from assets/scene1/member4/alphabet_lights. CTest also runs `--alphabet-audit` and writes alphabet.log and alphabet PNGs to the same evidence directory.

Production binder contract for Member 1: preserve Assimp material names and upload material.emissionColor (linear RGB) and material.emissionIntensity (float) per mesh draw. Use zero intensity for ordinary and switched-off materials. Texture-only mode displays albedo. The selected bulb's point light is a separate LightingManager entry using the same instance matrix as the wall. Test fill, emission strength and attenuation are viewer settings.


## Alphabet message playback (Stage 4.2)

In --alphabet mode, Enter plays the next story message (HELP, RUN, BYERS CASTLE), 0 stops and rewinds the story sequence, and Backspace stops the current message. A-Z selects a letter and Space toggles manual illumination. The number controls retain their Stage 4.1 behavior.

Construct stranger_things::AlphabetLightController with Bulb_Map.json. Member 2 can call startMessage(message, timing), stop(), and replay(). Call update(deltaSeconds) once per frame. Defaults are 0.55 seconds lit, 0.18 seconds between letters, 0.65 seconds between words, and no repeat. ASCII letters are case-insensitive and repeated spaces collapse into one gap. Invalid input returns false, leaving the current playback intact.

Member 1 should call emissionFor(materialName) for each draw and upload both returned values. After advancing playback, call activePointLight(wallModel) with the same model matrix used for drawing. Copy the scene light manager for the frame and append the bulb if a slot is free, or reserve one stable point slot and update only that slot, uploading a disabled Light when no bulb is active. Budget 15 environmental points when reserving one of 16 slots. The returned Light contains the bulb color and position; spill tuning remains with the scene.
