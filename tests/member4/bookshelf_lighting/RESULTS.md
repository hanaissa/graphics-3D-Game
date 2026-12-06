# Independent bookshelf lighting results

Verified 2026-12-05 (Africa/Cairo) on local `lighting`, base commit `2b99de2`. New test and bookshelf asset files are uncommitted. Production TEAM-004B remains open.

## Observed environment and build

- CMake with Ninja; MSYS2 UCRT64 GCC/G++ 16.2.0, C++17. Final rebuild succeeded without warnings from the test source.
- Runtime: OpenGL 3.3.0, Intel Iris Xe, driver build 31.0.101.4575.
- Final `ctest --test-dir build/bookshelf-lighting-ninja --output-on-failure`: 1/1 passed, 4.80 seconds total, using copied GCC runtime DLLs without adding the compiler directory to PATH for the final test.
- Both file-based GLSL 330 stages compiled and linked. Assimp loaded the actual OBJ/MTL as one mesh, 144 triangles. The diffuse PNG loaded at 512x512.

## Isolated checks

| Check | Observed result |
| --- | --- |
| Diffuse texture | Actual wood grain visible in texture-only and lit screenshots |
| Directional | Changing light direction changes surface shading; opposite-direction comparison passed |
| Point | Near image energy 8.20615, far 1.61191 (about 5.09 times lower); same camera/model and no other lights |
| Spotlight | Centered cone visible, aim-away render matches lights-off; widening outer angle from 9 to 28 degrees increases lit pixels from 20,602 to 155,498 |
| Absent specular map | Synthetic white map gives a positive-control difference; immediately following mapless draw is pixel-identical to original mapless baseline |
| Transforms | Rotated/nonuniformly scaled model renders without GL errors; shader retains inverse-transpose normal matrix |
| Existing camera | Camera rotation changes render; reset exactly restores baseline pixels |

Codex inspected the saved texture-only, directional, point-near/far, centered/narrow/wide spotlight and combined screenshots. They show the imported bookshelf and wood texture, darker far-point lighting and a soft-edged spotlight cone that widens as expected. This is screenshot-based visual verification, not a claim that Hana has personally reviewed the viewer.

Evidence is generated locally under `build/bookshelf-lighting-ninja/evidence/`: `run.log`, `00_off.png` through `15_camera_reset.png`. See README for filenames, controls and rerun commands. Evidence is ignored by Git and is overwritten on the next run.

## Scope and limits

The test is entirely under `tests/member4/bookshelf_lighting/`. The existing asset was read, not modified. `git diff --exit-code` confirmed all tracked production and existing viewer files unchanged. No commit, push, branch change or merge occurred.

Interactive keyboard callbacks were not manually exercised; camera functions and rendering were exercised by the audit. The single-mesh asset uses mapped then mapless draws to simulate stale specular state; this is not a multi-material production-scene test. The transformed frame is a smoke check, not a pixel oracle for normal correctness. There are no shadows or normal-map effects. Other hardware and toolchains are unverified.

The independent test does not prove or replace the missing production draw path. ARC-002 production approval and Member 1's renderer/material integration remain separate gates for TEAM-004B. The user's original Lab 5 example launch is user-reported; its own visual review remains pending.

Initial setup issues were resolved locally: script execution policy required an approved process-only override, and the old MinGW make tool failed compiler detection. The successful build uses bundled Ninja. No system execution policy, library installation or existing game build file was changed.