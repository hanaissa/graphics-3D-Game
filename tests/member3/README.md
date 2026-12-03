# Standalone Camera test

## Autonomous audit (latest results)

The original 32 numerical checks still pass unchanged. The added `regression.cpp`
has 27 passes and 7 failures (59 passes, 7 failures combined). The seven failures
are related exact/nearly vertical lookAtTarget-to-rotation roll discontinuities,
not seven independent root causes. Inspect `logs/regression.txt`, `logs/ctest.txt`
and `screenshots/edge-1.bmp` versus `edge-2.bmp`: rotate(0,0) rotates the scene
about 90 degrees after an exact vertical lookAtTarget. The related methods are
lookAtTarget (Camera.cpp:147), synchronizeAngles (161, especially 162), and
updateCameraVectors (84), called through rotate/setOrientation (97/91).

The actual visible application was operated with Windows Computer Use keyboard
input. All WASD and arrow key taps were received in all six modes. GLFW sticky
keys and once-per-frame input sampling were added to the harness so short injected
taps cannot disappear between polls. This does not replace Camera calculations.
The API provides presses, not timed key-down/key-up control: physical OS-level
holds were not verified. F6 instead performs held-key replay through the same
movement/rotation path: each of the eight inputs for 0.6 seconds, then W+Right for
2 seconds, in each mode. These are explicitly logged as replay, separate from
Windows key events. F8 captures the framebuffer. The replay does not assert that
the camera must stay aimed at an object after the user rotates away from it.

`logs/interactive.csv` contains 15,996 rendered frames, input masks, base/rendered
positions, directions, up vectors, projection diagonals, framebuffer dimensions,
focus coordinates and matrix-finiteness checks. `logs/analysis.json` contains
programmatic results from `analyze.mjs`. All live matrices were finite. First-person
height was 1.6, orbit-radius error was below 0.000002, and stationary third-person
drift was zero over 3,100 frame pairs. Movement errors against 4*dt were below
0.000001. Median sampled frame time was 17.08ms, p99 35.03ms, maximum 100ms
(the harness clamps dt). These timings do not establish stutter-free presentation.

Shake on/off, projection switches in every mode, repeated view/focus switching,
saved navigation restore, reset and Escape were exercised. Screenshots and hashes
show exact restoration after shake off, repeated views and reset. Actual maximize
and restore changed framebuffer size from 1280x800 to 3456x2001 and back; projection
aspect error stayed below 0.000001 and square objects remained square. A corner
drag did not change size, so screenshots named `portrait` do NOT establish a
portrait resize. Some Windows captures show the underlying editor during a capture
race and are not valid render evidence (notably 15-third and 14-side); use the
valid mode captures and telemetry instead. Screenshots were inspected directly,
and zero OpenGL errors were not treated as visual proof.

Harness limitations found: first-person view shows the temporary player's yellow
direction marker; third person orbits navigation direction independently of the
player's travel facing (so is not always behind player facing); fixed top view
crops the outer grid because its orthographic vertical span is 20 for a 24-unit
ground. Normal mode changes are instant cuts; interpolation/collision belong to
future controller policy. Raising orbit pitch can move the camera under the
ground; Camera does not provide collision handling. The original manual checklist
below is retained as historical context, not the latest audit result.

The extra regression runner also passed 1,000 view/focus cycles, 100,000 stationary
follow updates, normalized/nonunit/zero follow inputs, exact/nearly vertical finite
bases, zero/negative top heights, 357 ordinary angle roundtrips, six simulated hours
of shake, and rotation at 30/60/144/240 FPS. Nonunit player direction scales follow
distance as before; infinity positions and aspect=0 yield invalid matrices and are
invalid caller inputs. Position 1e8 also loses unit target offsets in float precision.

Build and run the extended checks with:

```powershell
cmake --build tests/member3/build --parallel 4
.\tests\member3\build\camera_regression.exe
.\tests\member3\build\camera_visual.exe --edge-smoke
ctest --test-dir tests/member3/build --output-on-failure
```

CTest currently fails the extended suite on the documented roll discontinuity.
No existing tests were weakened. Hashes in `logs/production-hashes-before.json`
and `logs/production-hashes-after.json` confirm the Camera files and root CMake
file were unchanged. No production files were edited, committed or pushed.

Integration verdict: basic valid-input Camera operations are usable, but the
class is not yet ready for unrestricted integration; review the vertical-look roll
discontinuity first and define controller policies for orientation restoration,
input normalization, collision, shake lifecycle and transitions.

Everything added for this test is inside this directory. CMake compiles the actual
`../../src/camera/Camera.cpp` directly; it does not include the production CMake
project. Camera.h, Camera.cpp, CameraController, CameraViewPanel and other members'
code were not edited. No commit or push was made.

## Build and launch (PowerShell, from repository root)

```powershell
$env:Path = "C:\msys64\ucrt64\bin;" + $env:Path
cmake -S tests/member3 -B tests/member3/build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/mingw32-make.exe -DCMAKE_BUILD_TYPE=Debug
cmake --build tests/member3/build --parallel 4
.\tests\member3\build\camera_visual.exe
```

After editing your Camera, repeat the build command and launch. Numerical checks:

```powershell
.\tests\member3\build\camera_numerical.exe
ctest --test-dir tests/member3/build --output-on-failure
```

The numerical executable deliberately returns exit code 1 when a contract check
fails. The latest run passes all 32 checks. No failures are suppressed.

Optional GPU smoke test, with a hidden GLFW window:

```powershell
.\tests\member3\build\camera_visual.exe --smoke
```

This renders first person, third person, top, front, side and object focus, writes
`build/smoke-1.bmp` through `build/smoke-6.bmp`, and reports OpenGL errors. Captures
are framebuffer evidence, not a substitute for interactive testing.

## Files and reused dependencies

- `CMakeLists.txt`: independent build; all generated output is in `build/`.
- `visual.cpp`: procedural scene, embedded GLSL 330 shaders, temporary controls,
  projection switching, nonaccumulating shake and optional framebuffer captures.
- `numerical.cpp`: 32 numerical contract checks against the real Camera class.
- `.gitignore`: ignores this test's build folder.
- `README.md`: commands, findings and manual checklist.
- `vendor/glad/`: copied lab GLAD 0.1.36 loader, header and KHR header.
- `vendor/glfw/`: copied existing GLFW source tree, including its license.

GLAD came from `C:/Users/hossa/Desktop/semester 7/graphics/lab/template/Template`
(`src/glad.c`, `include/glad/glad.h`, `include/KHR/khrplatform.h`). Its generator
supports core OpenGL through 4.6, but this test requests a **3.3 Core context** and
uses only 3.3 features. The lab template and `lab 4 code/Lab4Camera.cpp` informed
the basic GLFW/GLAD, shader and projection setup. No lab camera math was copied.
GLFW came from `C:/Users/hossa/Desktop/Graphics-Game/external/glfw` (3.5.1 according
to its CMake project). The lab's MSVC `glfw3.lib` was not used with GCC; GLFW is
compiled locally. Existing GLM headers are read from `C:/msys64/ucrt64/include`
(override `GLM_INCLUDE_DIR` if necessary). No network download is required.

## Controls and harness policy

| Key | Action |
| --- | --- |
| W / A / S / D | Move player along world -Z / -X / +Z / +X; yellow nose/arrow follows travel |
| Arrow keys | Rotate at 70 degrees/second using Camera's time-based methods |
| 1 | First person, perspective |
| 2 | Third person orbit/follow, perspective |
| 3 | Top, orthographic |
| 4 | Front, orthographic |
| 5 | Side, orthographic |
| E | Focus magenta cube at (-3, 1, -3) via lookAtTarget, from current position |
| P | Toggle perspective/orthographic in any mode |
| H | Toggle shake |
| R | Reset player, cameras, projection, shake and mode to initial third person |
| ESC | Close |

The title shows the active mode, projection, shake state and controls. Axes are
X red, Y green and Z blue, with arrowheads and geometric labels. The white player
has a yellow nose and an overhead yellow direction arrow. Objects have different
colors, heights and positions, including a floating purple cube. Depth testing
is enabled. The grid spacing is one world unit.

Navigation is a saved instance of the real Camera, not a replacement class.
1/2 restore that navigation state after inspection views. In third person,
the navigation Camera's direction supplies the follow API's horizontal offset
and orbit height; the view and all projection/angle calculations still come from
Camera. Movement facing and orbit direction are intentionally independent.
Arrows in inspection views rotate the inspection Camera directly, allowing the
top-view bug to be reproduced without changing navigation state. First-person
eye height is 1.6; third-person orbit radius is 6 and target height is 1.2.

Shake uses `calculateShakeOffset(totalElapsedTime, 18, 0.08)` on a fresh render copy
each frame. The unshaken camera is preserved, and both its position and target
receive the same offset; disabling shake returns immediately to the base pose.

## Latest retest

After your manual Camera changes, compilation succeeded and **32 checks passed,
0 failed**. CTest also passed. The old zero-direction expectation was replaced by
a check that zero-height top view preserves the previous valid state, matching
your new early-return policy. The five original failing checks now pass.
The GPU smoke test again rendered all six modes with zero OpenGL errors.
Interactive controls and motion still require the manual checks below.

`updateThirdPerson()` still requires normalized playerFront. Passing (0,0,-2)
with distance 6 still produces horizontal distance 12.

These checks cover their specific inputs, not every possible numerical edge case.
For example, the top-to-rotation continuity check allows the 1-degree change
introduced by the pitch clamp. The current `synchronizeAngles()` horizontal-length
condition `>= 0.0f` is always true for finite vectors, so it does not preserve yaw
at vertical directions if that was the intent. No Camera changes were made here.

## Original numerical results (before your fixes)

**Compilation succeeded. 27 checks passed, 5 failed.**

Passing checks: constructor/basis, valid direction/right/up helpers, position
translation, first-person eye height, third-person placement/target, front/side/top
views at valid distances, all four rotation helpers, time partition independence,
pitch clamp, object focus, focus-to-rotation angle synchronization, coincident
look target, upward/downward parallel look targets, front/side rotation continuity,
perspective extents/clipping, orthographic extents/clipping, deterministic bounded
shake, shake isolation, normalized zero-direction getter, zero-distance front/side
views, coincident third-person target and saved-navigation restore.

| Failed check | Finding in unmodified Camera.cpp |
| --- | --- |
| Top view to raw rotation continuity | `setTopView()` (line 126) sets front/right/up but leaves yaw/pitch from the previous view. A tiny rotation reconstructs the basis from stale angles and can jump roughly 90 degrees. Reproduce: R, 3, briefly press Right. |
| calculateRight with zero front | Line 68 normalizes a zero cross product, producing nonfinite values. |
| calculateRight with parallel front/up | Same zero cross-product problem at line 68. |
| calculateUp with zero right | Line 72 normalizes a zero cross product, producing nonfinite values. |
| Zero-height top view | Position equals target when height is zero; getViewMatrix() passes this degenerate pair into glm::lookAt and produces a nonfinite matrix. |

The helper and zero-height failures reveal missing input guards; if you intend
these APIs to require nonzero/nonparallel inputs and positive height, document
those preconditions. No repairs were applied. `updateThirdPerson()` also assumes
normalized playerFront: (0,0,-2) with distance 6 produces horizontal distance 12.
The harness passes a unit horizontal vector. This is an input-contract observation,
not classified as an additional failure.

## Visual evidence and manual checks

The hidden-window GPU run succeeded on Intel Iris Xe, OpenGL 3.3.0, with no GL
errors. Third-person and top framebuffer captures were visually inspected during
development: the grid and differently colored objects were visible. Interactive
keyboard behavior, shake motion, resizing and navigation transitions have not
been observed and are **not claimed to pass**.

Perform these checks manually:

1. Start with 2. Move using WASD; confirm player facing, follow behavior and
   foreground/background occlusion. Rotate with all arrows, including vertical
   orbiting. Test 1 for eye-level movement and rotation.
2. Use 3, 4 and 5. Confirm the expected top/front/side directions and colored axes.
   Move the player while the inspection camera stays fixed.
3. Press P in each mode. Perspective should shrink distant objects; orthographic
   should preserve their apparent scale with depth. Resize the window and check
   aspect ratio and minimize/restore behavior.
4. Press E while the magenta cube is away from screen center; verify it becomes
   centered. Arrows then rotate away from that target.
5. Press H, wait, move and change views. Shake should remain bounded. Press H again
   and confirm there is no residual position drift. Test this after top view too.
6. Rotate in 1/2, inspect with 3/4/5/E, then return with 1/2. Confirm saved
   navigation heading resumes. This saved-state policy does not repair the raw
   original top-view rotation bug: test 3 then Right separately and verify your fix.
7. Verify R restores defaults and ESC closes. Degenerate input cases are exercised
   by the numerical runner rather than injecting NaNs into the live renderer.
