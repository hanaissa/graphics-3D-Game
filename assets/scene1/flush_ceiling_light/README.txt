BYERS FLUSH CEILING LIGHT
Reference-matched, round white ceiling fixture with a shallow housing and
a slightly inset, flat opal diffuser. One reusable fixture per OBJ.

Extract at the project root: assets/scene1/flush_ceiling_light/
Assimp-verified triangulated OBJ, MTL, two PNG textures and light settings.
Dimensions: 0.240 m diameter, 0.0288 m depth. Y is up; fixture hangs along -Y.
Mount at the ceiling plane with the supplied origin (top center, local Y=0).
If your Scene::addObject aligns the bottom automatically, subtract 0.0288 m
from the ceiling Y and use 0.0288 m as model height. Example: Y=2.9712 m
for a 3 m ceiling. Leave the prop non-solid.

The lens material is Spotlight_Lens. Give it emission if you want the diffuser
to look lit. The OBJ itself cannot light the room: aim your Scene 1 spot light
straight down (0,-1,0) from 0.030 m below the ceiling. The included JSON has
starting settings. Duplicate the same OBJ to reproduce the pair shown in the
preview; only add more light sources if your renderer supports them.
