# test-heart: people who are afraid
Files: source/heart.cpp/.h, tools/sim/heart.cpp/.sh. Small hooks in fight, hurt, mind, move, stand, finisher, dress, hud, audio, brawl, gauntlet, campaign, story, main, walk.

## How it works
- `openFight()` switches it off, `heartBegin()` right after it switches it on (brawl, gauntlet, campaign, story). Not for bosses, undead, brutes, story figures, runners worth a lot, TEAM_OTHER. Duels and challenges never see it.
- `heartBorn()` before the body is built: character from the seed (HC_...), nerve by tribe, `firm` = will never give up. `nerves()` every frame: blood, limbs, weapon, friends, leader, fury, blood of the player, `shock` (friends killed before his eyes).
- States HE_...: kneel, run, drag, play dead, help up, stand before one who kneels, rage, numb, hello (met before), free (going home). `heartThink()` runs before his brain, `heartShow()` after it (shaking guard, steps back, glances at the gate, lame leg, hand on the wound).
- Kneeling: lowered sword 1.9 times, far away 1.5 times, nothing at all once as quick; 3.6 s needed, a swing stops the clock, 8 s at most. Then E_SPARE, team PLAYER and MF_BYSTANDER: out of `arenaCount()` at once, walks to the nearest open gate, vanishes there.
- The liar: one hand up, the other behind his back after 1.1 s. Stabs from 1.7 s on when you turn away or stand closer than 1.05 m; the stab has the usual warning (at least .4 s).
- E_YIELD, E_SPARE (n 1 let go, 0 got away). Both pay what a kill pays. No finisher sign over one who kneels: an ordinary cut does it.
- Killing him: stands gasp, no announcer, excitement 0 for 2.4 s, favour falls, the others are shocked or furious.
- Book: 16 bytes at `profile.spare + 8`, four people of four bytes (kind, head and hair, beard and colours, character). Earliest 25 s after he left, 35 % for each enemy of the same kind, once a minute at most. Saved whenever the mode saves.
- For kin: `heartSeed`, `heartKneels`, `heartSpared`, also `heartShame` and `heartHides`. Seed 0: not one of ours.

## Checked (on the final code unless said otherwise)
- tools/sim/heart.sh 100: each behaviour by hand, then fights of each theme with and without it: 0 failed. Left alive, of all of ours: village 27 %, bandits 20, army 15, arena 16, court 6, mixed 19 (the stand-in spares half). Longest from giving up to being out 9.8 s.
- check.sh: 67 failures in 120 seeds, 61 before, the same nine checks both times: they are flaky by themselves (finisher, leech, falls, shoulder ...), not all green.
- Gauntlet 4 seeds x 60 runs: wave 13.1 now, 12.9 before, last boss beaten 35 times each, 0 stuck. Campaign 20 games of 32 fights: 93.3 % won, 94.2 before; 56.4 and 56.9 s, 0 stuck. Brawl 3 seeds x 60: wave 9.0 now, 9.1 before; fewer kills (43 against 53 a run) because people live.
- Before the last change (a lowered sword does not cut one who kneels, `struck()` in hurt.cpp): for two, story (the stand-in got stuck twice before, once with it, nobody of ours there), duels (same output).
- Pictures: walk.sh with the word yCS (head of walk.cpp), e.g. `y41` a broken one kneels, `y31` the liar.

## Weak or not checked
- Not played by a person: whether 3.6 s feel right, whether the liar's sign is seen in time, how often people should give up.
- Playing dead, helping up and dragging are rare (0 to 12 in 100 fights). Coming back was only seen in the simulation, not in a picture.
- The picture through the eyes showed a sinking sword cutting off his leg. Fixed and tested in the simulation (0 of 27), not looked at again.
- rival.sh, tutor.sh and most challenges ran out of time: not checked. Time on the Wii not measured.
- Campaign aims that count heads or limbs get a little harder when people give up; aims that count kills count those too.
- Whoever goes home keeps one of the 8 places for up to 20 s.
- 18 lines are spoken when the files are there (`h01` .. `h18`), 42 more are only written.
