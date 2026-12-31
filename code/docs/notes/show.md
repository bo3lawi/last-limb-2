# show: HUD, cameras, introductions, replay, sound from events, hints
Files: hud.cpp/h, camera.cpp/h, intro.cpp/h, replay.cpp/h, hints.cpp/h, audio.cpp/h; world.cpp only draws. Since round 3 also sound.cpp (levels, airs), the opening of the start screen (menu.cpp) and the tests below.

What others need
- hud.h: hudInfo(slot, big, small) each picture from Mode.draw (right corner); hudBanner(title, sub) once, over the whole picture; hudGain(slot, kind, amount, from); hudHint(slot, text, icon) each picture as long as it is wanted; hudOff.
- Words over heads (names, shouts, pick-ups) look for a free place (freePlace, take in hud.cpp). Something new that stands still in a half: call take(x0, y0, x1, y1) at the top of half(). With a boss the bottom from y 355 belongs to him.
- intro.h: a look round the arena comes by itself when the arena or the mode is another one than before. introWish(title, sub) before openFight(): your own lines, in any case. introNone(): not this time. Bosses (FB_BOSS with boss.id set) get name, title, announcer: do not announce them yourselves. showing(): a scene is on, write nothing over it.
- replay.h: replayOn = false for modes without a last blow. Comes after fightEnd(R_WON) and after each round of a duel, when the last kill was a good one. Show results from game.t > 1.4.
- camera.h: scene (the whole screen from one place), cameraShot(slot), cameraReset() (comes by itself with every new fight). lead[] of world.h as before.
- arena.h: arenaEye(from, to) and arenaRoom(from, to): walls as they are SEEN (fxWall), up to 1.1 m beyond where people walk. Shafts of light and mist (material flag add) are no walls any more, also for blood.
- fight.h: fightHold, asked before every fightStep; true = nothing moves. audio.h: everything is heard through events.h.
- sound.h: ambience names must be in airs[] (sound.cpp), an unknown one is silence: gorge and yard were missing. Stands are heard only with 4 seats or more, few seats quieter. announce(): priority 0 not again within 35 s, others 10 s.
- menu.h: titleReady(): the opening of the start screen is over. In LL_WALK builds there is none unless -DLL_OPENING.

Tests (all without a remote)
- tools/sim/eyes.sh [views] [frames] [switches]: the whole game on the PC through all nine arenas (source/tour.cpp), a minute; counts pictures with the lens in a wall or in somebody, player or enemy hidden or outside, jumps. TEXT=40: writing on writing or outside. -DLL_43, -DLL_TOUR_BOSS=0, 16 = duel. `grep "LL look" /tmp/llhosteyes/log`: where.
- tools/sim/loud.sh: the same with sound: LUFS and peak for each arena and bus, limiter, level of every sound, tapes in /tmp/show/snd.
- tools/rig/tour.sh <id> <views> <folder> [switches]: pictures of the same in Dolphin; -DLL_TOUR_SHOTS=8 only one per fight (bits in tour.cpp).
- -DLL_PROF also prints "LL drawn": lists, triangles, textures a picture.

Numbers of 25 December
- Cameras, 60000 pictures in all arenas: lens in a wall or player hidden under .5 % of a fight; the enemy outside of the picture 0 to 5 % (just after a change of target). Replay: the one struck always in the picture, he who struck may walk out of it.
- Sound: -17 to -21 LUFS in all arenas, peaks at most -.7 dB, limiter over 1 dB in at most .9 % of the time, never over 3 dB. Air of the quiet arenas -31 to -36, stands -21 to -26.
- Time in Dolphin, split, 8 to 10 fighters, up to 181 bodies: 4 to 8 ms usual, worst 5 to 12.6, single ones of 14 to 15 in the crypt, 20 while models of new enemies load. 1000 to 1700 lists, 145000 to 205000 triangles, 500 to 900 changes of texture a picture. Dolphin counts no cache misses: a real Wii is slower.
- Start: sounds .4 s, first picture after 1 to 1.5 s, then the opening of 2.6 s (any button ends it). In walk.sh the first picture after w60 is only half drawn: that is the test, not the game.

Weak points
- Nobody has heard it with ears or seen it on a real Wii; a disc or SD card is slower than Dolphin.
- Pillars in the throne room may still fill the edge of a replay when they stand on both sides.

For others
- Challenges: in v2 trials[] has gaps (name NULL) and challengeMenu stops at them. v2-challenges has none; merge it before anybody opens the list.
- Arenas: in the crypt somebody can stand inside a coffin (block 3.9 2.3 .55 .5 is round, the coffin is long).
- Engine: 500 to 900 texture changes in split, sorting props by texture may help (not tried).
