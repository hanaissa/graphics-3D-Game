HAWKINS FOREST TREE PACK

Five reusable modeled trees: tall pine, crooked pine, bare oak, autumn birch, and broken snag.
Each has UVs, normals, 3D bark/branches and modeled foliage where appropriate.
01_Tall_Pine: 11,380 triangles, 02_Crooked_Pine: 11,300 triangles, 03_Bare_Oak: 7,160 triangles, 04_Autumn_Birch: 10,228 triangles, 05_Broken_Snag: 2,252 triangles.
All six OBJs passed Assimp import.

SCENE 2
Use the five individual OBJs and the positions in Tree_Placements.json for separately
placed and culled trees, OR import Hawkins_Forest_25_Trees.obj as one static layout.
The layout includes 25 trees, grouped by shared material, 235,836 triangles.
It leaves space through the center for the spawn-to-Castle-Byers route. The six
original box-tree anchors are included, so do not keep both sets on top of each other.
For individual tree placement, the roots are grounded at Y=0. Units: meters, Y-up.
If using the game's addObject helper for the combined layout, see the preserved
position/height under project_scene_addObject in the JSON. A normal OBJ import uses
the original layout without this correction.
Keep the PNG and MTL files alongside the OBJs. Floor and lighting in previews are not
included. No C++, collision, or horror logic changed. The existing horror effect
was authored for box-tree trunks; check its fit if you replace those trunks.
