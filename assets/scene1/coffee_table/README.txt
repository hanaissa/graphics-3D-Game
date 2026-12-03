VINTAGE COFFEE TABLE / BYERS LIVING ROOM

Dimensions are in meters. The full assembly is 1.448 m wide, 0.704 m deep,
and approximately 0.545 m high including the props.
The tabletop top surface is at Y=0.438 m. Y up; +Z is the decorated front;
origin is at the ground at the center of the table footprint.

Use either Master_4K or Game_2K, not both. Load Vintage_Coffee_Table.obj.
Keep the OBJ, MTL and images in the same directory. The OBJ export is
pre-triangulated, contains normals and UVs, and was tested via Assimp
and a new Blender OBJ import. No camera, environment or lighting is exported.
Master: 108,668 tris; 96 named parts.
Game:   29,512 tris; 17 named parts.
The game version combines static joinery and book-stack groups, retaining
individual doors and decorative components that may be repositioned.

TEXTURES
BaseColor.jpg: sRGB diffuse. Original book/magazine artwork comes from
rectified reference crops; wood, shellwork, and glazes are recreated.
Normal.png: optional tangent-space RGB normal map (OpenGL +Y convention).
Roughness.png: optional grayscale linear PBR roughness. Classic OBJ loaders
may ignore map_Pr; bind it manually in your shader if desired.
MicroOcclusion.png: optional shallow grain and pore occlusion, not scene
shadows. No metallic map is necessary for these dielectric materials.

A single reference cannot define exact measurements, underside or rear
construction. These surfaces and hidden accessories are modeled estimates.
The preview is rendered from the reimported Game_2K OBJ. Triangle/draw
counts were verified; performance in your own C++ scene was not benchmarked.
