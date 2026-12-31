# core: where it stands
All ten points of the brief are in and tested; a list of the files is at the top of source/fight.h, what they share is in rules.h.
Modes need fight.h, mind.h, items.h, events.h, place.h only. Example of a mode: source/brawl.cpp (120 lines): openFight(), spawn(), arenaClear(), playerRise(), fightEnd().

## How to
- New enemy: a `Foe` (name, look, kit, numbers, FB_ flags), in the table of foes.cpp or anywhere that stays in memory; `spawn(foe, delay)` or `spawn(Spawn)`.
- New attack: an `Attack` in a list of your own, `foe.attacks / nAttacks`. `next` chains, AT_ flags break guards, knock down, track, resist.
- New brain or boss: a function `Brain`. First line `if (mindBusy(A, D, m, w, dt)) return;`, then mindSee, mindKeep or mindRing, `if (mindTurn(...)) mindStrike(..., *mindChoose(...))`. Phases: m.phase, m.mem[8]. Example brainBrute. FB_BOSS: never waits for his turn.
- Difficulty: directorLevel(0..2) or the four numbers of `director`; per enemy might, wind, skill, health, mods.
- Boons: write into game.side[slot].mods before openFight() or playerRise(); during a fight also into fighters[slot].mods. `tough` counts only when he is spawned.
- Finishers: set `busy` on both (neither mind nor remote moves them) and `safe`, move them, then cutOff() / kill() / slowMotion(). Good moments: E_GUARD, E_PARRY, stagger > .5, fallen > 0, begging > 0.
- Events: own `static u32 seen; while (const Event *e = eventNext(seen))`. 128 are kept: read them every frame.
- Arena: fill `ground` (bounds, walls, blocks, spawns, gates: same fields as arena.h) and hazards[] / hazardN, then placeReady(). AH_ and HZ_ numbers are the same. ground.margin is how far loose things may go beyond the bounds (0.5 in the plain arena).

## Tests (all take ID=<id>)
- tools/sim/check.sh: 66 rules and buttons once each. tools/sim/sim.sh: duels. tools/sim/waves.sh: brawls. tools/sim/tutor.sh: tutorial. tools/host/run.sh: everything with sanitizers (MODES, LIMIT).
- Dolphin: tools/rig/stat.sh <id> 8 <s> with XTRA=-DLL_PROF, pic.sh with several frames, brawl.py for play.sh.
- Stand-ins for players: stand.cpp. autoKind 10 = somebody with a remote, autoSkill 0..1 how much he sees coming.

## Numbers to keep
- sim.sh 1: 55 to 70% wins. 2 (waggling) up to 15%, 3, 5, 7: 0%. waves.sh 2, 3, 5: dead in wave 1.
- waves.sh 10 with a longsword, SKILL 0 / .5 / .9: wave 4 / 6 / 8 or so, 3 swings a kill, a kill every 3 to 4 s.

## Decided
- Crowds (G_OPEN): flailing begins later, enemy blows do 0.6 of a duel's damage to players, enemies turn only a little in the swing, so stepping aside works.
- Moves are off in the tutorial. Picking up, throwing the weapon and disarming only in G_OPEN (game.disarm).
- save.cpp writes lastlimb3.dat; the first game keeps lastlimb2.dat. Its room is 240 bytes: a campaign needs more.
- Photos: photo.cpp. 1 then 2 on the remote writes /shared2/llphoto/photoNN.bmp and .txt (events and everybody's place in the last twelve seconds, ten a second). Dolphin gives the game its picture only with `[Video_Hacks] EFBAccessEnable = True` in `GameSettings/ID-<name of the dol>.ini` (off by default): without it only the .txt is written and the game says so.
- settle() in move.cpp brings down whoever is in the air without a leap; check.sh has four cases for it.

- Which shoulder (move.cpp, acrossNow): with the remote pointing back the angle is nearly the same over both shoulders, so the way there decides: point up and over the head = own shoulder, point round the far side = the other one (hand there, arm in front of the chest). Kept while the blade is behind. Players only. checks "shoulder:" in tools/sim/check.cpp. Not yet confirmed with a real remote.

- The body follows the blade (actStep in move.cpp, coil/dip/tilt/sink/step of Act): for the eye only, hand and blade are untouched. Computer fighters only do it in quick swings (hold, brisk): when their stance changed, swings that used to land on the chest landed elsewhere and the balance moved.
- Light touch: graze() in clash.cpp, event E_GRAZE. No harm, no stop, no cooldown. check.cpp "touch:" watches over it.
- check.sh takes SEED=n: some checks fail with some seeds in old versions too (falls, That was his, leech, shoulder blow). Compare many seeds before blaming a change.
- Two rigs at once need numbers as ids: words share one display and film each other.
