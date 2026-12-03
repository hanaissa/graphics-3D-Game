# Member 3 living-room test

Run from the repository root:

```powershell
.\tests\member3\living_room\run.ps1
```

Uses the real Camera.cpp and the downloaded OBJ/MTL/textures under assets/scene1.
The layout follows the supplied plan: sofa at the rear, lamp left, phone right,
armchair facing inward from the left, bookshelf facing inward from the right,
coffee table on the carpet, TV facing the sofa, entrance at the front left.
The blue marker is the suggested player position. The alphabet panel and colored
light geometry are test-scene decorations. Side/front walls are low for visibility.

Controls: 1 orbit, 2 orthographic top plan, 3 player view, arrows orbit,
scroll zoom, H horror lighting, R reset, Escape close. Player view is stationary.

For automatic captures of all three views, run `run.ps1 -Audit`.
Images are written to screenshots/. The run log reports imports and GL errors.

Requires MSYS2 UCRT64 GCC/CMake/Make and the existing university Assimp lab
headers/DLL. Override the CMake LAB cache path for another installation.
Game variants are used where available; armchair uses its available 4K asset.
The coffee-table Game_2K MTL material name was corrected to match the OBJ's
Byers_Coffee_Table_Atlas.001 reference so its existing texture loads.
This is a separate viewer; existing camera test harnesses are preserved.
