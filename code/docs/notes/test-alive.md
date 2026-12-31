# The arena that answers (alive, cleaner, fire)
- `alive.cpp`: free look (d-pad when nobody is within 7.5 m; down glances down in a fight), heads on the blade, the vote over the last enemy, crows, the wounded who hold a leg. Fury on d-pad up only works with an enemy near; weapon up and Z always.
- `cleaner.cpp`: Old Wendel, parries everything. `fire.cpp`: a blade held in a torch or brazier burns 14 s, hay burns, burning people run and roll.
- `heart.cpp` crawls(): the badly hurt crawl up to 9 s. It made brawls harder for the stand-in (55 % to 40 % through wave 8), chances lowered: 47 % now.
- Test: `tools/sim/alive.sh`; rig word vN (alive.h).

## Third round (26 December, late evening)
- Cleaner: `cleanerWanted()` is called every step by brawl.cpp and gauntlet.cpp only; he works up to 18 s between waves and never comes in story, road or duel. The vote needs an arena with stands (4 seats or more).
- `bodyMost` = 64 loose pieces, oldest fade first. alive.cpp (test) sets MAXBODY, or he is done before all blows came.
- Lag: every slow picture had a mirror floor. `mesh.cpp` Far lists (assets/out/far, made by tools/assets/far.py) serve shadows, reflections and everything beyond 6.5 m. `speed.cpp` measures true speed and lowers drawing in two levels until the next arena. Late wave in King's Hall 230,000 -> 85,000 triangles, 1,700 -> 530 draw lists (cloud, not the laptop).
- Bone King: his blood stayed at the phase mark, so he fell apart again the moment he stood. `tools/sim/foes.sh king` checks that he stands up and stays up.
- `ui.cpp` held 16 atlases and there are 18 files: the last one asked for stayed blank (blue road map). Now 24. Version 19 probably has the same limit.
- heart.sh, theme dead: one stand-in fight never ended once, not seen again in 200 more fights.
- Voices (26 December, 21:20 to 21:40): none of the new lines were heard. `tools/sim/voices.sh` counts them: a minute of brawl had 8.5 shouts that were only text (tricks.cpp) with an old taunt under them, and most spoken lines were the cleaner's. Now 238 shouts t001.. are recorded (12 kHz), what stands over the head is what is heard: 2.5 to 3 a minute are still only text (names called out, drunkards, bosses). Bosses of brawls still speak old taunts under their text.
- Cleaner: only from 50 loose pieces on the ground (about five bodies), and never sooner than 100 s after his last visit: 1.7 visits in eight waves instead of 6.
- sounds.pak is full (27.15 of 27.26 MB). Old taunts were cut to two per voice for it.

## Version 20 (27 December): all of this is in the real game
- 26 December: the crowd vote is gone, crows are written anew, everything else went into v2. The branch test-copy ends here.
- Ten new weapons (W_KATANA to W_STORM). Loops over weapons use `ARMS`, `choosable()`, `armAt()`, `armOf()` of weapons.h; the armoury's list has 32 places and is full. Duels: everything is free, `duelOther()` in hurt.cpp balances what is not in `duelForce[]`. Check with `ONE=<id> tools/sim/sim.sh 4 <fights>`.
- A short quick swing counts (graze in hurt.cpp: only below 6.3 m/s AND an arc below .20). A cut that does not sever stays in the body for .07 s (solidBite).
- Stutter: a new kind of enemy unpacked his models when he walked in (33 ms in one step). `dressWarm()` loads them ahead, one a picture.
- `smooth()` in move.cpp melts jumps of the joints between two poses; hand and blade are left alone.
- The save test (tools/sim/save.sh) has two old expectations about the former campaign that fail in version 19 as well.
- sounds.pak: 26,598 of 26,624 KB. New sounds need room first.
