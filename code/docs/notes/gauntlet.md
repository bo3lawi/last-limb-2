# gauntlet: where it stands
Files: gauntlet.cpp/.h (order of a run, waves, doors, pedlar, renown, no drawing), boons.cpp/.h (88 boons + 8 duets + 8 curses), gauntlet_ui.cpp (cards, pedlar, dare, doors, crown, bill, HUD, light in the world), gauntlet_menu.cpp (menu, renown shop, book, best runs), brawl.cpp/.h (rules), brawl_menu.cpp (menu and bill of the brawl).

## A run
- Four waves an arena (`STAGE`), the fourth is a boss: wave 4 a big fellow with friends, 8 Headsman or Twins, 12 Morcant or Jester, 16 Bone King, 20 (`LAST`) the Mad King. `run.waits` = the boss of this arena, chosen on arrival; "... is next" is announced one wave before.
- After wave 1 of an arena a dare (not always in the first), after 2 a chest or a curse, after 3 the pedlar (sometimes a curse), after 4 a chest and two doors. A boon after every wave.
- The Mad King dead: `GP_CROWN`, go on (every arena a new twist, `runHard()` climbs fast, nobody lasts for ever) or home with the crown (`run.home`, a bill in gold letters). Crowns are counted in `upgrades[UP_CROWNS]`.
- The bill says how close the next boss was or his hint, and what the renown is enough for; B then leads to the menu with the cursor on Renown.
- Strength of enemies: `runHard()` (difficulty of the options included), bosses in `begin()`. For two: stronger, and every time a friend is helped up it takes longer (`falls`).

- Pedlar: the scroll (three rare cards) can be bought again and again, `scrolls` makes it dearer through the whole run; that is where late gold goes.
- `overTheWall()`: 28 s without a hit means a wall between them: the enemies climb over (whisk). Leaving or starting over in the middle still pays the renown.

## Balance (stand-in who thinks, 40 runs each; skill -.5 beginner, 0 usual, .5 good, .9 very good; UP = level of all upgrades)
skill -.5: wave 5.5 · 0: 8.6 · .5: 11.5 · .5 with UP=1: 17 · .5 with UP=2: 19, 42% beat the king · 0 for two: 11. Fights to the king take the stand-in 13 minutes; with cards and slower hands 17 to 25.
A first run of a beginner is 5 to 7 minutes. Boons at their highest level from the start: +0 to +3 waves; strongest Gale, Volunteer (+2.5), Stormcaller, Raise the Dead, Leech. Those for kicks, bash, throwing and heavy blows can't be measured, the stand-in does not use them.
Brawl from the menu: waves 5 / 6 / 8.5 / 11 for the four skills, 2 to 4 minutes.

## Brawl
`brawlMenu` (Training, Together): arena, who comes, first wave. `brawlSet`, `brawlSum`; `brawlScreen` is the bill, best results in `bestWave[2..3]`, gold for the armoury. theme -2 is the plain mix that tools/sim/waves.sh plays; `THEME=-1 tools/sim/waves.sh 10 40` plays it as from the menu.

## Tests
- `tools/sim/gauntlet.sh <runs> [runs|boons|all|log]`, switches in the head of gauntlet.cpp and gauntlet.sh. The stand-in chooses like somebody who thinks (PICK=-2), PICK=-1 at random.
- Pictures: `tools/rig/walk.sh` with the word `=1` before A on "Into the arena" (all pages one after the other), `=2` the bill, `=3` the bill with the crown, `=108` from wave 8 on with some boons.
- `ID=g XTRA=-DLL_WALK MODES=0 tools/host/run.sh 1 100` builds the game with sanitizers so that `WALK="<words>" /tmp/llhost<ID>/soak0 1 <frames> calm talk` walks through menus and whole runs in seconds; about 200,000 pictures without a sanitizer error ("a fighter is nowhere" now and then is only the blade of the stand-in turning too fast).
- Waits of more than about 250 pictures between two `s` in walk.sh crash the emulator's software Vulkan (lavapipe runs out of descriptors), not the game. With a long wait the picture may still be the one before: put a last `s` at the end.

## For others
- Enemies and the stand-in do not walk round walls (snow, bridge corners); a man behind a wall waits there. mind.cpp could try a side step when he does not get nearer.
- Bone King: the skull rolls back into the arena when it lies behind a wall, is thinner, and after three falls any blow on the bones counts.
- Picture names: there is no `stick_sides` or `stick_updown` in the buttons, only `stick_any` and `pad_sides`, `pad_updown`.
