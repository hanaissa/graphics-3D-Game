RANGE MASTER CB-40 | SCENE 2 WALKIE-TALKIE
1980s-inspired fictional handheld radio. Extract at the project root.
Import assets/scene2/walkie_talkie/Walkie_Talkie.obj.
Keep its MTL and textures/ folder beside the OBJ.

Axes and scale: metres, Y up, front faces +Z, base centered at the origin.
Overall width x height x depth: 0.0814 x 0.250 x 0.06275 m.
The extended antenna's tip is at Y=0.250 m; the fixed body and top
hardware reach Y=0.173 m. 20,610 triangles (17,898 body; 2,712 antenna).
Texture maps: nine original PNGs, 128–1024 px, using relative paths.
The stock MTL uses classic shininess and specular color, not PBR.

Animation: the OBJ has two objects, Radio_Body and Antenna. Antenna
contains only the movable telescoping metal stages. Its exclusive
material is Antenna_Chrome. The fixed socket is part of Radio_Body.
Apply a local Y translation to Antenna only: 0 m is extended; -0.066 m
is retracted. The centerline is (X=-0.026 m, Z=-0.002 m).
The asset contains no animation keyframes or game code.

Assimp verified both the named source object and the single independent
Antenna_Chrome mesh produced by the project's pretransform import flags.
If your importer flattens the hierarchy, use that material to identify
the mesh for selective movement.
