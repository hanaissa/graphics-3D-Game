VINTAGE BROWN LAMP TABLE

Cylindrical amber ceramic with three oval-relief bands, woven cane shade with braided rim, brass fittings, and turned oak legs with a lower shelf.

Sizes (width × height × depth): 0.593 × 1.295 × 0.501 m.
Axis Y up, front +Z, tables centered on the floor at Y = 0.
Lamp body, shade, fitter and cord are named OBJ objects. Geometry includes
a double-wall fitted shade, visible underside, and the inferred back.
Reference proportions were estimated from a single image.

Game_2K: 26,180 triangles; 2048 × 2048 atlases.
Master_4K: 85,896 triangles; 4096 × 4096 atlases.
Atlas maps per version: diffuse color (sRGB), tangent normal (linear),
roughness (linear). Metallic is a scalar assigned to metal material slots.
Diffuse is not a projection of the photograph. No studio reflections,
cast shadows, backdrop or floor are included in the mesh or atlases.

Use either OBJ; retain its adjacent MTL, maps and relative paths.
In your OpenGL loader, diffuse is map_Kd. Read norm / map_Pr explicitly
if your Assimp version does not surface them. A single UV-V flip is enough
if your loader and image upload use opposite origins.
The light in the preview is studio lighting plus a subtle presentation glow
on the shade. Use your own light in-game if you want the lamp switched on.

Validation: both OBJs import with Assimp's data-structure checks. Game model
was re-imported into Blender to produce the attached multi-angle preview.
Actual frame timing with your OpenGL scene is not measured.
