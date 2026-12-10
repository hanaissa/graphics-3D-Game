UPSIDE DOWN VEINS — STRANGER THINGS

Apply from the root of graphics-3D-Game. Put the extracted patch in that
directory and run:

  git apply --check Horror_Veins.patch
  git apply Horror_Veins.patch

Then rebuild the project normally. The new C++ file is registered in
CMakeLists.txt, and the two GLSL files load from the existing shaders directory.
If the check fails, stop before applying; it means your local files differ
from the revision this patch targets (main, 315e809).

In the game, press H. Branches spread across the room's walls and floor, with
hanging ceiling tendrils and surface-following growth on selected furniture.
In the forest, they cross the ground, coil around the existing trees and
creep over the Castle Byers shelter and BMX. Growth starts over on scene
entry or when Horror Mode is reactivated. Press H again to remove the effect
immediately. No new keys, models, textures, collision, or lights.

This is a separate, depth-tested 3D pass, with static buffers cached across
toggles and growth/pulses handled by the shaders. At most five effect draws in
the room and three in the forest. No effect draws occur with Horror Mode off.
Existing scene, camera, input, light, and interaction code is unchanged.

Verified:
- The patch applied to a clean copy of the target files.
- All game C++ sources compiled and linked on Linux.
- Offscreen OpenGL 3.3 tests used the production renderer, with room and
  forest fixtures and selected actual assets. Growth and motion changed the
  rendered frames; disabling the effect restored the original frame exactly;
  reactivating matched the initial growth frame. No OpenGL errors.
- Full Windows gameplay and the complete asset set were not run here.
