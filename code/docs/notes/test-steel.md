# Solid steel (test copy, worker steel)

`source/solid.cpp/.h`, on by default, "Solid steel" in Options (profile.spare[0]: 0 on, 1 off). Off is the old game: `check.sh` prints the same bytes as the code before, seeds 1 2 4 8.

## How it works
- The blade is the hand's pose plus an offset (metres and turn). The offset travels with the hand, so nothing lags along a surface. Without contact it is exactly zero.
- Every frame the offset shrinks (CATCH .038 s, .09 s while touching), then it is pushed out of whatever is in the way.
- In the way: walls, pillars, ground, blocks (tops too), bodies, corpses, shields, the blades of enemies who guard.
- Longer than .45 s far behind the hand (LET_GO): what is in between is let past, so nothing stays stuck.
- Quick blades are not held: below 1.6 m/s for people, 2.2 for steel, 5 for stone. Above that clash.cpp decides as before.
- Catching up never cuts: `solidTame` lowers the speed that counts for harm. `solidLies`: who already has a blade lying against him cannot parry that blade.
- Slow contacts: rest, push, lean, shallow draw cut, scrape, bind of two blades (lever and strength), point leaned on goes in, wood holds the edge about half a second.
- Computer fighters: held at walls and bodies too, but not during their own swings.

## Checks
- `tools/sim/solid.sh`: 15 weapons against walls, ground, pillar, barrel, man, shield, crowd, corpses, blade, passage; free air bit for bit.
- `SOLID=0` before a simulation switches it off, only in LL_AUTO builds (check, waves, road; not challenge.sh, which has LL_TRIAL).
- Cost on the console: build with -DLL_PROF, line "LL solid us avg/worst".
- Rig pictures on against off: use two rig folders. In one folder make keeps the older objects and both pictures show the same build.

## Numbers
- Depth: walls and ground 0 cm, barrel 1, pillar 4, corpses 8, blades 9, men 10, shield 11. Back at the hand in .15 s or less, .20 s in the passage.
- Waves off/on: person 9.1/9.6, mind 3.6/3.2; shaking, poking, point held out 1.1 or less both ways.
- The Mad King (288 fights each): won 92% off, 86% on. Iron Hands 257 points off, 200 on.

## Open
- `check.sh` seed 4 passes, but over many seeds "mods: leech gives blood" fails more often with solid on (about 1 in 5 against 1 in 40): the cut often halves the man at once.
- One Mad King fight stood still for 420 s with an earlier build of this; 312 more did not.
- Worst single frames cost up to 1.15 ms (average .11 to .43).
- Pressed against a wall in first person, the sword drops out of the picture.
