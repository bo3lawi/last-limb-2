# chars: people, hair, helmets, armour. State: the brief is done.
Picture of all: /tmp/shots/chars/lineup.png (seven enemies, front and back). Make everything anew: `tools/assets/chars_all.sh` (5 minutes, logs in /tmp/chars_cache).
## What exists (assets/out)
- body/man, woman, skeleton, brute (10 bones each) · head/0..7 (5 and 6 women) skull brute ghoul · hair/0..5 · beard/0..3
- helm/ greathelm bascinet nasal kettle barbute sallet horned crown jester hood executioner laurel pumpkin bucket
- armor/<set>/: plate dark gold: all 10 bones · mail: all 10 · leather: no thigh · gambeson: no shin · rags, gladiator: no thigh
- 1.7 MB in all; pictures 128 to 512 pixels, CMPR. Materials: block `# chars` in materials.txt, written by `chars_tex.py mats` from chars_tex.py and chars_list.py.
## What the game has to know
- Left and right differ only in armor/gladiator/uarm, farm (padded sleeve on the sword arm, metal on the left).
- Hair: do not draw it below a helmet, except crown and laurel. Beards go with nasal kettle horned crown laurel, not with closed ones.
- head/brute is 1.13 times larger: scale helmet (hair, beard) by 1.13 round (0, 1.47, -.01). Draw the whole brute 1.15 to 1.25 times larger. No armour is made for him.
- Armour fits man. It also covers woman, and single pieces look good on the skeleton (deadknight, deadguard in WHO); all of them seen in pictures.
- Tint slots used: skin cloth trim hair metal. Not tinted: leather, bone, gold, dark armour (`adark_dark`), executioner, pumpkin, bucket wood.
- Emissive: `eyeglow` (skull, ghoul) and `ember` (fire in the pumpkin). `ember` has no texture, only vertex colours.
- Matcaps asked for: skin cloth leather steel darksteel gold hair bone eye. They come from the engine; mc/bone and the others are there in its branch.
- Weapon in the fist: grip at (±.24, .80, .01) of the forearm, turned half round y (blade along -z leaves the fist at the thumb, +z).
- Triangles without weapon: knight 4860, black knight 4990, golden 4930, gladiator 3800, brute 3000, skeleton 2900. body/skeleton/chest has 588 (separate ribs) and is over the 250 of the contract, the whole skeleton is far below a man.
- Colours and parts of 27 ready people: chars_who.py (WHO), good as a first table for the spawner.
## Tools
- chars_show.py `pose out.png name:pose ...` (poses ref idle guard strike ready shield hunch two) or `part out.png head/0+hair/0 ...`; reads the finished .mesh and .tex. ALSO=<other assets/out> adds weapons and shields.
- chars_kit.py: distance fields to thin meshes. `check(name)` open edges (all files: 0), `peeks(body, armour)` where the body comes through, `clear` (shell(over=, gap=)) keeps worn things outside, `real` + shell(outer=) for hollow things.
- After a change of body/man run chars_armor.py and chars_armor2.py again: they are fitted to its finished triangles.
## Checked
Every file closed (0 open edges), no missing material or texture, reference pose and at least two bent poses for every body and set (Cycles, not the game). peeks(): what is left are wanted openings (necklines, armholes, split skirts) or lies under the next piece.
## Not checked, ideas
- Not seen in the game or Dolphin: matcaps, bloom, cutting and capping of the many small closed solids (ribs, spikes, buckles are separate solids inside one mesh).
- A thigh raised high pokes through the skirt of the pelvis (as in body/man from the start).
- Unused so far: base materials `skin` and `cloth`.
