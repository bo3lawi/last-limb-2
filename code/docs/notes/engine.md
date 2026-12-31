# engine: pictures, models, arenas, effects
## Where things are
- `assets.*` reads the pack (build: tools/assets/pak.py packs assets/out, the Makefile links it): assetText, assetData, texFind, mem2New/mem2Free (38 MB of MEM2).
- `mesh.*` models, materials (assets/out/materials.txt), light, shadows, blood, cutting (`meshcut.*`). Order of a picture: head of mesh.h, example world.cpp.
- `dress.*` which model sits on which solid, `Outfit` per person (colours, shield, flash, burn, ice, venom, soot), weapons, shields, chain.
- `arena.*` loads arena/<name>.txt and draws it; bounds, walls, blocks, spawns, gates go into `ground`, hazards into `hazards` (place.h). fxWall: ray against the walls as they are seen.
- `fx.*` particles, marks, flames, lights (no graphics); `fxdraw.*` draws them and the ribbons behind blades.
- `react.*` turns events.h into flashes, extra particles, blur, burning and frozen people. Only looks.
- `post.*` glow, grade per arena, corners, wounds, blur, flash. `world.*` cameras and the order of everything; `worldStage` for menus.
- `tools/assets/fx_tex.py`, `fx_mc.py` make tex/fx and mc/. `tools/rig/show.sh <id> 1|2|3|4 <folder>`: pictures of people, arenas, a melee, speed.
- Pictures since v2-full-7: shadow map 512 and softened at 512; `tools/assets/fine_tex.py` makes the grain of metal, cloth and leather (fx/d_*) and the broad stains of walls (fx/broad), both multiplied in twice (half grey = no change); arena textures 512 except cloth, lava, water, snow, plaster, roof (256).
- Mirror floors: `sceneMirror(strength, half width of a matte carpet)`; the scene is drawn upside down first, the depth wiped, then the floor blended over it. Strengths: `polish` in arena.cpp (throne, crypt, forge). Costs about 1.7 ms of processor time in the throne hall.
- MEM1: text + data + bss must stay near 22.3 MB (`powerpc-eabi-size`). Big buffers go to MEM2 with `mem2New`.
