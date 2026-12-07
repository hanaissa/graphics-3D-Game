# Retest after complete Camera snapshot restoration

Latest executed result: **128 passed, 0 failed**. Rebuilt successfully against the user's updated std::optional<Camera> implementation and ran the unchanged existing numerical/visual suite through CTest. CTest: 1/1 executable passed, exit code 0. The OpenGL application actually launched and regenerated its captures.

The previously failing Top -> focus -> restore -> FirstPerson -> rotateCamera(0,1) regression now passes: maximum view-matrix element difference = 0, up-vector difference = 0 against the sequence without focusing. screenshots/roll_control.bmp and screenshots/roll_after_restore.bmp have identical SHA256 hashes: 22D7C50AAF615B575A3168EB9374C56262220445274D9283EBBAE1A8E9EF35E9. Both were visually inspected. The original 90-degree discrepancy is eliminated in this reproduction.

All 127 previously passing assertions remain passing. Position, target, up and view matrices restore in all five modes; before/restored screenshots match byte-for-byte. Custom orientation restoration and subsequent top-to-first-person rotation pass. Code inspection confirms whole-Camera assignment restores private yaw/pitch/front/right/worldUp as well; those private members are not read directly by the harness.

Repeated interactions remain stable: 200,000 updates, 50,000 switches and 2,942 focus/update/restore cycles; no detected drift, nonfinite matrices or unexpected rotation. All camera switching, focus guards, repeated/coincident focus and horror shake checks pass. 20,000 shake calls produce no permanent displacement. 3,000 GL frames report no OpenGL errors.

The fixed-view framing limitation remains separate and unchanged: corner counts for Top/Front/Side are 0/4/4 at 960x600, 0/0/0 at 600x960 and 0/4/4 at 1200x400, out of 8 bounds corners each, using the original 60-degree perspective and scene bounds. No fixed view fully frames the defined environment. These observations are not counted as newly failed controller assertions.

Current evidence: results.txt, matrices.csv, build.log, ctest.log, and screenshots/*.bmp. Existing test source was not changed for this retest. No production code was modified by the test run; no commits or pushes were made. The two modified production files in git status are the user's pre-existing changes.

The report below is the **historical original audit** and describes the previous implementation and its old failure, not the current result. Its reproduction/build commands remain applicable.

---
# CameraController executed audit

Executed 2026-12-07. All additions are isolated in tests/member3/controller. No production or existing member files changed; no fixes, commits or pushes were made.

Build: PASS, GNU C/C++ 16.2.0, C++17, CMake MinGW Makefiles. Reused member3 vendored GLFW/GLAD and copied the existing visual.cpp mesh/shader/grid/axes/BMP helpers; linked the real Camera.cpp and CameraController.cpp. Configure/build logs: configure.log, build.log. Initial compiler discovery failed because the UCRT runtime directory was absent from PATH; prepending C:/msys64/ucrt64/bin resolved that harness setup issue.

Execution: **127 assertions passed, 1 failed (128 total)**. The single CTest executable correctly reports failure (exit 1; CTest also exits nonzero). CTest's 0/1 passing executables is not the assertion count. Results: results.txt; CTest transcript: ctest.log. OpenGL 3.3.0, driver build 32.0.101.7088, Intel Iris Xe Graphics. An actual visible GLFW OpenGL window was launched, rendered, read back and closed automatically.

Coverage and observed results:

- Default mode ThirdPerson; all five selected modes; all 25 ordered mode transitions; first/third toggles: PASS.
- Expected positions using controller constants, player following and changed third-person heading: PASS. Fixed modes remain stationary for player movement with an unchanged scene center. First-person rotation changes view; third/fixed modes ignore controller rotation: PASS.
- All five modes focus the object without moving camera position; 100 updates per focus do not interrupt it. Rotation, set-mode and toggle are blocked. A repeated focus request is ignored and does not replace saved state: PASS.
- For every mode, immediate restore position, target, mode, up and view matrix match (tolerance 1e-5). All five before/restored framebuffer pairs are byte-identical at 960x600. Matrices are recorded column-major in matrices.csv (stages 0 before, 1 focus, 2 restored, 3 horror). Exact vertical top view itself restores correctly.
- Coincident object/camera position is a finite visual no-op and restores correctly for every mode: PASS. The controller still enters focus and freezes updates until restore; this is current behavior, not counted as a defect because no alternate semantics were specified.
- Horror: disabled returns zero, enabled offset varies with elapsed time and has vector magnitude <= intensity (0.08). 20,000 shake calls leave position and view untouched; disabling immediately returns zero: PASS. The returned offset is applied temporarily by the harness; controller itself does not render shake. The formula makes magnitude constant while direction changes, which satisfies the requested bounded/time-dependent behavior.
- Stability: 50,000 mode switches with four updates per iteration (200,000 updates), plus 2,942 focus/update/restore cycles. Finite view elements, determinant near +1 and unchanged views after repeated updates/restores: PASS. 3,000 additional OpenGL render frames across modes report GL_NO_ERROR. These are finite normal-input tests, not proof for arbitrary invalid inputs.

Confirmed implementation failure:

**Restoring vertical top view changes hidden yaw and later rotation behavior.** Reproduction: two identical cameras enter Top and update; only one focuses an object and restores; both enter FirstPerson, update, and rotateCamera(0,1). The resulting view matrices differ by max absolute element 6; up vectors differ in length by about 1.414. Immediate pre/post-restoration matrices still match, so this bug escapes a screenshot-only immediate comparison. Evidence: screenshots/roll_control.bmp versus screenshots/roll_after_restore.bmp (asymmetric ground axes reveal the changed heading).

Exact cause: Camera::setTopView sets yaw=-90 and pitch=-90 (src/camera/Camera.cpp:143-144). CameraController::restoreCamera reconstructs direction with lookAtTarget (src/camera/CameraController.cpp:92-93). lookAtTarget calls synchronizeAngles, whose `length(vec2(front.x,front.z)) >= 0` guard is always true (Camera.cpp:162-163); at vertical direction it assigns an arbitrary atan2(0,0) yaw, observed as 0. At exactly vertical pitch the yaw change is invisible, but the next pitch adjustment exposes a 90-degree heading/up discontinuity. The controller snapshot contains only position, target and mode (CameraController.h:30-32), so it cannot restore hidden yaw/pitch or arbitrary orientation state.

Recommended fixes for user review (not applied):

1. At Camera.cpp:162, use a meaningful epsilon guard for horizontal length, preserving the previous yaw at vertical poles. Verify signed-zero and near-pole behavior.
2. At CameraController.h:30-32 and CameraController.cpp:79-81, save complete orientation state as well as position/target/mode; restore it without rebuilding a potentially different basis at CameraController.cpp:92-93. A Camera snapshot/restore API could include up/front/right/yaw/pitch. Merely saving up would not resolve the hidden-yaw regression.
3. Treat fixed-view scene fitting separately: CameraController.cpp:37,41,45 hardcode distance/height 15 without environment bounds or aspect ratio. If whole-scene framing is required, pass bounds/projection/aspect information or have the application choose a fitted orthographic/perspective projection. This is an integration/design limitation, not another failed state assertion.

Framing measurements (60-degree vertical perspective, near .1, far 100; scene bounds x,z=-12..12, y=0..3):

| Framebuffer | Top corners inside | Front corners inside | Side corners inside |
|---|---:|---:|---:|
| 960x600 | 0/8 | 4/8 | 4/8 |
| 600x960 | 0/8 | 0/8 | 0/8 |
| 1200x400 | 0/8 | 4/8 | 4/8 |

No tested fixed view encloses the entire defined environment. These counts mean bounds corners lie outside the frustum, not that the entire scene is invisible. Top view clips grid borders; portrait front/side views lose peripheral objects; wide views improve horizontal coverage but still clip near-edge scene bounds. Visual evidence agrees with the numerical frustum check. CameraController does not own projection and no scene size contract is declared, so these nine framing observations are reported separately from the 128 assertions. Alternative orthographic projections were not evaluated.

Screenshots and visual review:

- screenshots/contact.png: five rows (First, Third, Top, Front, Side), four columns (before, focus, restored, horror).
- screenshots/aspects.png: fixed views at all three aspect ratios.
- 20 original mode/stage BMPs, 9 aspect BMPs, 2 roll regression BMPs. Stage labels are in filenames; the original captures are direct glReadPixels framebuffer dumps. The two PNG sheets are scaled indexes.
- Ground grid spans +/-12; RGB world axes; yellow player marker; magenta focus object; cyan and orange peripheral objects.
- Before/restored images agree in every mode. Focus brings magenta target onto the viewing axis; top focus changes orientation visibly. Horror offsets give a small visible shift without persistent state changes.
- First-person rendering intentionally hides the harness player body, avoiding self-occlusion; it remains visible in the other modes. This is a harness rendering choice, not a CameraController fix.
- Front/side cameras are level, so the ground appears close to edge-on; consistent with their target at sceneCenter.y. Horror screenshots use elapsed time .17, frequency 12, intensity .08.
- Roll comparison looks down near the player's location, so the ground axes and grid, rather than object visibility, are the evidence. Numerical state comparison is the stronger diagnostic.

Reproduce from project root in PowerShell:

```powershell
$env:PATH = 'C:\msys64\ucrt64\bin;' + $env:PATH
cmake -S tests/member3/controller -B tests/member3/controller/build -G 'MinGW Makefiles' -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/mingw32-make.exe
cmake --build tests/member3/controller/build -j 4
ctest --test-dir tests/member3/controller/build --output-on-failure
```

CTest launches the actual GL window and writes artifacts into tests/member3/controller. A desktop with OpenGL 3.3 and the UCRT toolchain/GLM paths above is required. The nonzero test result is expected until the identified bug is fixed.

Direct automated run / interactive launch (from tests/member3/controller):

```powershell
.\build\controller_audit.exe --capture
.\build\controller_audit.exe
```

Interactive controls: 1 FirstPerson, 2 ThirdPerson, 3 Top, 4 Front, 5 Side; WASD moves player; arrows rotate through the real controller; E focus/restore; H horror; Esc exit. Interactive launch also executes the numerical checks and overwrites results.txt; use --capture again for the full final report. Movement in this simple harness is frame-based; the automated tests use explicit fixed positions and times. No external input replay or manual screenshots are needed for the automated run.


