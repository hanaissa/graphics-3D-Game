VINTAGE CRT TELEVISION / WALNUT MEDIA CABINET

A custom hand-modeled reconstruction of the supplied reference. The cabinet
includes the two shaped doors, turned feet, open shelves, stacked books,
VHS deck, basket, floral ceramic jar, and amber dish. The TV consists of
a sculpted curved glass face, molded bezel, louvered speaker, controls,
telescoping aerial hardware, real case depth, and inferred rear vents.
The reference is front-only; rear vent layout and depth are inferred.

SCALE AND EXPORT
Metres, Y-up, +Z forward. Origin is floor center (Y=0).
Width x height x depth: 1.181 x 1.480 x 0.545 m.
Game_2K: 33,470 triangles; 18 named objects; five 2048x2048 atlases.
Master_4K: 67,248 triangles; 18 named objects; five 4096x4096 atlases.
Doors, knobs, antenna parts, and shelf accessories are independently named.
No camera, studio floor, or studio reflections are baked into the model.

OPENGL
Extract all files. Load the OBJ in the chosen folder and resolve the MTL
and textures relative to that folder. Base Color is sRGB. Roughness,
tangent-space +Y normal, metallic and AO are linear. The base color will
show correctly under diffuse-only materials; a PBR/normal-capable shader is
needed to reproduce the preview glass reflections and wood microstructure.
The preview uses a studio key and rim lighting and a low-reflectance floor.
Keep the exported object groups if the knobs or doors will be animated.
OBJ stores mesh locations, not animation pivot matrices; assign pivots in-game.

VERIFICATION
Both OBJ files imported successfully in Assimp 5 with triangulation,
data-structure validation, and vertex joining enabled. Assimp found
44 mesh groups/16 materials (game) and 44 groups/16 materials (master).
Triangle indices, finite positions/normals, normalized normals, UV bounds,
texture dimensions, and local filenames passed independent checks. The
six-view preview was rendered in Blender after reimporting the game OBJ.
Performance on the user's GPU and custom shader was not measured.
