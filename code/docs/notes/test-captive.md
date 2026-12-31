# Captives (once "Experiment" under Training)

Main menu > Captives. Sir Aldous, undead and vain, tied to a frame in the crypt. No points, no timer. Home leaves, minus puts him together, left/right goes round him, up/down nearer.

## How it is built
- `source/captive.cpp`: the mode, the blade, what falls off, lines, the 16 finds. `source/captive_body.cpp`: nine tubes (trunk, eight limb parts) with four layers each; slits fold the cells back. `source/captive.h` between them.
- `tools/assets/captive_parts.py` writes `assets/out/captive/*.mesh` (127 KB packed). Loaded in this mode only.
- Only cells near a moving slit are made again (`Peel::stir`), about one trunk layer or three limb layers a picture. `dirty` makes the whole layer again.
- Slow: `handHold` (rules.h, called once in move.cpp) pulls the drawn hand back so that the point rests on the outermost closed layer. Quick (over 5.2 m/s across the blade): a blow.
- Finds: `profile.spare[40..41]` bits, `[42]` visits. Lines c01-c34 in /tmp/lines/captive.txt; without sound files only the subtitles come.

## Hooks in shared files
mesh.h/.cpp (`meshMake`, `meshCorners`, `meshTouched`), rules.h (`handHold`), move.cpp (one call), main.cpp (menu line), walk.cpp (word `eN`; walkCamera returns early without a film camera), materials.txt (block "# captive").

## Tests
- `tools/sim/captive.sh 10`: sanitizers, ten times in and out, all steps, wild swings. Two of three rounds without a Nunchuk.
- `HAND="e20 w4000 w4000" FRAMES=9000 tools/sim/captive.sh 1`: a patient hand by blade contact alone. `e21 w900`: sawing and quick blows.
- In the rig: `e1`-`e16` open him step by step, `e17` together, `e100`-`e279` angle, `e300`+ distance.

## Numbers
- Rig (Dolphin, not a Wii), opened and being cut: fight 4.5-5.8 ms average, 14 ms worst, 0 of 240 pictures late. It was 20 ms before.
- Entering costs one picture of about 0.16 s.
- Memory: about 1.3 MB of its own when he is whole, about 1.7 MB fully opened. The brief says 1.2. Another 0.85 MB are the usual head, brow and leg models.

## Weak
- Over the memory limit, see above.
- The blade can saw a limb by accident when it passes through it slowly.
- In the scripted session the lungs were never cut out by the hand (the step `e7` takes them).
- Never tried on a real Wii or with a real hand.
- The first picture of some rig runs is plain blue and moves the others by one. Not explained.

## Second round (2026-12-26, evening)
- Two captives, chosen left/right in the menu: Aldous and Garrick (`capLiving`). Garrick's state is `Soul` in `captive_soul.cpp`: pain, blood, load (faints), fear; sounds `story/x<kind><n>` (cut by `tools/assets/snd_prisoner.py`), words z01..z34. Dies below 30 % blood, without heart, both lungs, brain or head.
- Fingers: `captive_hand.cpp`, pieces `seg_a/b/c` with chained joints; `fingerSweep` for blows, `fingerNear` for a slow sword, the knife is drawn to the nearest joint within 3.2 cm.
- Small knife: A. `knifeHold` maps the remote (2 cm a degree) to a ray on him; B cuts. A also recentres the remote (main.cpp), which is wanted here.
- Test words: e22 knife, e23 some fingers, e24 pain, e25 faint, e26 bleeds, e27 a slow hand with the knife, e28 zoom.
- Finds: spare[43] the finger of Aldous, [44..46] finds of Garrick, [47] visits.
