VINTAGE ROTARY TELEPHONE AND TELEPHONE TABLE
Model-specific vintage asset reconstructed from one front reference. Real
curved shells, a genuinely perforated dial, separate handset parts, coiled
cord, worn wood and a steel frame. Rear/underside features are inferred.

VERSIONS
game/Vintage_Rotary_Telephone.obj: 23,294 triangles and 2048² atlas maps.
master/Vintage_Rotary_Telephone.obj: 43,886 triangles and 4096² atlas maps.
Each version includes relative MTL references. Keep each variant's files
together. Do not load both versions into the game.

SIZE AND AXES
Estimated dimensions of assembly: 0.612 m wide × 0.865 m tall ×
0.412 m deep. Y-up, +Z-front, grounded at Y=0, with origin at floor
center. The OpenGL direct import should not apply a second axis correction.

MATERIALS
basecolor.png: sRGB color atlas with neutralized reference wood scuff detail.
normal.png: linear +Y/OpenGL tangent space; use tangents if enabling it.
roughness.png and metallic.png: linear grayscale. norm, map_Pr and map_Pm
are MTL extensions, so add explicit bindings if your loader does not
read them. Use map_Kd diffuse and MTL coefficients with Phong fallback.
The tinted fingerwheel is represented as solid acrylic in this OBJ workflow;
its ten modeled openings reveal the plate instead of using transparency.

ANIMATION
Group prefixes: Handset_, Acrylic_, Dial_, Center_Dial_, Label_, and
Coiled_Phone_Cord. The handset's named components and rotary dial
are independent; group handset objects before an animation, and
animate its cord separately. Decorative hardware is split for editing.

VERIFICATION
Both OBJ variants imported through libassimp.so.5 with triangulation and
validation flags. Exported game OBJ also successfully reimported to Blender
to render the attached contact sheet. Texture indices, UV bounds, unit
normals, file paths and map dimensions checked. No frame-rate benchmark
was run in the host game; budget and atlas size are provided.

Source is one view; true dimensions and hidden factory hardware unknown.
