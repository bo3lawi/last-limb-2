# Last Limb 2: source code

This is the source of version 27, the same version as the downloads. A build gives the same game files.

## Build it

1. Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) with the Wii packages (`wii-dev`), or Docker, plus Python 3.
2. Run `./build.sh` in this folder.
3. Open `lastlimb.dol` in Dolphin. For a real Wii, `bash tools/release_wii.sh 27 wii.zip` makes the folder for the SD card.

## Licence

- The code is under the GNU General Public License, version 3: see LICENSE. You may use, change and share it. If you give out a changed version, you have to share its code under the same licence.
- `wiiuse/` comes from libogc, with changes. See `wiiuse/license_libogc.txt` and `wiiuse/CHANGES.txt`.
- The fonts are under the SIL Open Font License (https://openfontlicense.org).
- Sounds: `assets/CREDITS.md` lists every recording. The voices and some sound effects are AI generated with a paid service. They are here so the game builds, but are not covered by the GPL. The raw takes are not included, so the `tools/assets/snd_*.py` scripts can't remake those sounds. The finished ones are in `assets/out/snd`.

The code was written by Claude and so were the notes in `docs/notes`. They are working notes, so some mention files that are not here.

## Where things are

- `./build.sh` builds `lastlimb.dol` with the official devkitPro container. With devkitPro installed, `make` does the same.
- `source/` is the game. `input.cpp` turns Motion Plus data into a sword angle, `body.cpp` cuts and simulates bodies, `main.cpp` holds the game rules.
- `wiiuse/` is libogc's remote library with a new part, `ll_ext.c`, that reads Motion Plus and the Nunchuk together. See `wiiuse/CHANGES.txt` and `wiiuse/license_libogc.txt`.
- `tools/font.py` makes `data/font.bin` from the fonts in `fonts/` (Pirata One and Alegreya Sans SC, both under the SIL Open Font License).

The game writes `LL ...` lines to Dolphin's OSREPORT log: what each remote has, how fast it reports, and the numbers behind every hit.

Version 2: tracking moved to source/track.cpp. Measure it with:

    mkdir -p /tmp/host && echo "typedef unsigned u32; typedef unsigned char u8;" > /tmp/host/gctypes.h
    g++ -O2 -I/tmp/host -Isource tools/tracktest.cpp source/track.cpp -o /tmp/tracktest && /tmp/tracktest

Speed and soundness: `./build.sh "EXTRA=-DLL_PROF"` logs `LL time` lines (microseconds per frame and part, and the time from reading the remotes to the picture). `tools/host/run.sh [seeds] [frames]` runs the whole game on a PC with address and undefined-behaviour sanitizers while made-up remotes press, swing, disconnect and come back. `tools/rig/pic.sh` takes the same frame of two versions for comparing. `-DLL_DROP=14` throws the first remote out every 14 seconds.

The tutorial is source/tutor.cpp; `drill` in fight.h is its hold on the rules. `tools/sim/tutor.sh` plays all lessons natively in seconds, `tools/rig/tutor.py` in Dolphin (SPEED=.5 SLOW=2 on a busy machine), `tools/pushtest.cpp` shows how pushes of the remote come out as stabs.

The Nunchuk shield is source/shield.h, checked by `tools/shieldtest.cpp`. The game writes what a Nunchuk sent to /shared2/lastlimb.nun on every pause; `tools/readnun.py` prints it. There is no music, only sounds. The cover in art/ is made by `tools/cover/cover.sh` from the game's own models with Blender's Python module; Dolphin shows `Last Limb.cover.png` and `Last Limb.png` when they lie next to the .dol.

Pictures: models, textures and arenas lie finished in `assets/out` (made by `tools/assets/*.py`); the Makefile packs them with `tools/assets/pak.py` into the program. `tools/assets/fx_tex.py` and `fx_mc.py` make the pictures of particles and shine. Who does what: docs/notes/engine.md. `tools/rig/show.sh <id> 1 <folder>` takes pictures of people, armour and helmets, `2` of every arena, `3` of a melee, `4` measures speed; `tools/rig/pic.sh` of a real fight. `tools/mesh/cut.sh` cuts all models thousands of times and checks that every piece is closed.
