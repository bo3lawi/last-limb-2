# arenas: notes for the next worker
Nine places, each made by `tools/assets/arena_<name>.py` into assets/out/arena/<name>.txt, .mesh, _floor.mesh, _light.tex and sky/<name>.mesh:
colosseum (day, crowd) · yard (noon, also menus) · crypt (moon, candles) · forge (iron channels) · pit (village, late sun) · snow (ruin, low sun) · throne (coloured windows) · bridge (evening, gaps) · forest (camp at night).

## Tools
- `arena_kit.py`: builder, light bake, export (read its head). `arena_lib.py`: scenery (trees, houses, towers, tents, chains, drapes, candles, snow, ruins ...). `arena_tex.py`: the tiling textures `tex/a_*` (all our own, from noise).
- Bake: `nice /tmp/bl/v/bin/python tools/assets/arena_<name>.py [triangles]`, 40 to 120 seconds. Look: `arena_view.py <name> [folder] [views]` draws the exported files as the game shows them, with stand-ins for people and crowd (`third` = camera behind the player, `eye`, `left`, `right`, `turn`, `top`, or a view of the file).
- `arena_check.py`: sizes, missing names, spawns in blocks or hazards, scenery in the way without a block.
- Props are looked up here, then in /home/user/wt/props. `solid` ones throw a baked shadow, `loose` and `break` ones do not (the program's shadow does it). `still()` in the library bakes a prop into the scenery; such parts keep the materials `p_*` of the props' block in materials.txt, so the arenas need the props branch.

## The description files, beyond docs/V2.md
- `view name ex ey ez ax ay az fov`: camera places (vertical fov). Every arena has `menu` and two more.
- `hazard kind x z width depth yaw`: a rectangle, width across, depth along yaw. spikes, fire, pit.
- `bound`: several lines add up. On the bridge extra boxes reach out over the gaps in the parapet, there one can fall.
- `block x z r h`: pillars, trunks, rubble. `wall x0 z0 x1 z1 h`.
- `crowd x0 y0 z0 x1 y1 z1 n k [1]`: k = brightness of the row against the people in the arena, a last 1 = they stand, else they sit (y is the floor under their feet).
- `air kind amount`: snow, embers, dust, leaves, mist, fireflies; free for the engine.
- `light x y z r g b radius`: places of strong fire, for people near them; free for the engine.
- `lightmap`: only for mesh parts with a second uv (the floor). Vertex colour times texture times light picture, nothing else; `emissive` parts are not darkened by anything. `add` parts fade to black in the fog, not to the fog's colour.
- Textures `a_lava`, `a_fall`, `a_water` move down along v (scroll 0,-x is added to the uv as exported).
- Torches: `torch x y z size`, the light on walls and floor is baked, the flame is the program's.
