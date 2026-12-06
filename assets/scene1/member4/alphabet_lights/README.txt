BYERS ALPHABET LIGHTS
The wall has three strands arranged A–H, I–Q, R–Z, hand-painted lettering,
26 individual bulb meshes, 26 sockets, wiring and a skirting board.

Import Byers_Alphabet_Lights.obj. Keep the MTL and textures folder alongside it.
3.85 m wide x 2.62 m tall; origin at the bottom center of the wall front.
Meters, +Y up, +Z faces the room; mount against a wall with a slight offset.
Alphabet_Wall is a separate mesh; its artwork is the supplied wallpaper map.
Exported triangle count: 44642.

Bulb_Map.json maps letters to mesh names, unique lens material names, colors and positions.
To toggle a light, use that mesh/material's own emissive uniform in your shader;
do not merge the bulb materials if you need them to switch independently.
The cinematic preview shows R, U, N brightest and the other bulbs dimmed.
The exported OBJ starts unlit. The optional Ceiling_String_Lights.obj uses
the exact same origin and orientation; skip it if your room already has
ambient lights or if you only want the alphabet puzzle.
Lighting nearby furniture requires an actual light or glow effect in the engine;
an OBJ/MTL cannot contain a working game light or animation.
