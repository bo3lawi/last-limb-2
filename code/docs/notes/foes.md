# foes and moves (job "combat"): where it stands
## What there is
- 42 enemies (table and brains in source/foes.cpp, signs on the ground, bones, shouts in tricks.cpp), 6 bosses (bosses.h, one brain and one `each` per boss), waves by theme and 35 named groups (encounter.h), the director of who may attack (mind.cpp).
- Numbers of an enemy: `be(name, hint, weapon, build, tough, health, speed, wind, skill, might, flags, points, cost, tribe)`. tough = limbs, health = blood, wind = seconds of warning, skill = guard, feints, how well he keeps his head, might = force of his blows.
## Rules of the third round (all only in G_OPEN, the classic duels are as before)
- Nobody dies out of the blue: while a player has more than a third of his blood, a blow of the computer that would take his head, cut him in half, run him through or take his last arm only costs blood ("THAT NEARLY KILLED YOU", the helmet flies). hurt.cpp: SPARED, closeCall.
- Skill protects the trunk of an enemy (setFoe): skilled ones are not halved by the first cut, limbs come off as ever.
- Enemies keep their heads: `Mind::poise` shortens stagger after stagger, after it they step back, dodge or answer at once (mindBusy); a blow that is under way comes unless something heavy stops it (unmoved).
- A blow turns after its victim by a few degrees in all, a red one (AT_BREAK) hardly: a step to the side is enough however slow the weapon is. AT_TRACK turns fully.
- A blade that only lies against somebody does nothing and does not keep the next real blow away (struck).
- Thrusts of players are worth more in crowds (thrustOf), enemies cover them less often.
- Whoever faces a heap of bones looks at the skull (focus() in move.cpp).
- Every blow of an enemy is shown for at least .40 s (kick and bash .32 s), except the next ones of a chain (mind.cpp). The sign for a finisher stays 1.6 s; its victim does not guard (marked() in clash.cpp).
- An enemy's guard breaks under two or three heavy blows, a hard parry (knock > 9) knocks the weapon out of his hand.
- A blow that fells and kills counts for the weapon, not as a kick (flyT in style.cpp).
- Duels: `duelForce` in hurt.cpp evens the weapons out. Whoever changes the power of a weapon divides duelForce by the same factor and looks at `TABLE=1 tools/sim/sim.sh 4 16`.
## How to measure
- `tools/sim/foes.sh types|group|boss|wave|weapons [runs] ...` (head of foes.cpp). Three skills: -.6 a beginner (slow, crooked, short swings, no eye for what comes), .3 somebody after an hour, .9 somebody good. SKILL=, WEAPON=, DETAIL=1, COOP=1, MODE=2 (shakes), TALK=1, LATE=1 (weapons against the later groups). Read "early": deaths with more than a third of the blood left, should be near 0.
- `tools/sim/waves.sh 10 12` for the brawl: finishers, fury, gifts, deeds a minute.
- `TABLE=1 tools/sim/sim.sh 4 16`: every weapon against every other in a duel. `tools/sim/check.sh`: the rules, must say 0 failed.
## Numbers (stand-ins, not people; beginner / usual / good)
- Bosses won in %, 24 fights each, length of won fights: Headsman 4/79/100, 74 s; Twins 0/50/83, 95 s; Morcant 0/62/92, 72 to 107 s; Jester 4/79/67, 57 s; Bone King 4/79/100, 65 s; Mad King 0/12/71, 90 s.
- Groups: village1 to 3, bandits1, dead1 92 to 100 for the beginner; the usual one 100 early, 75 to 92 in the middle, 8 to 42 at the end (arena3, court4, siege, dead4, army3); the good one 58 and more.
- Waves for the usual one: w1 100, w5 75 to 100, w10 38 to 75, w15 12 to 25, w20 0 to 25; 7 to 33 s each. Brawl ends at wave 3.6/6.7/11.5.
- A minute of brawl: parries 5.1/6.3/7.6, signs 7.0/7.9/7.6, finishers 1.5/3.0/4.0, fury 0/.7/.9, gifts .4/2.4/3.6, disarmed .1/.4/.5, guard broken .1/.3/.3 (1.7 with a great axe).
- Weapons, usual one, early groups / later groups / duel average, won in %: longsword 94/66/53, great axe 77/47/49, mace 94/59/46, spear 64/40/50, dagger 77/44/51, two swords 73/44/46, greatsword 81/53/53, halberd 81/66/44, hammer 88/50/50, flail 73/46/46, rapier 88/66/50, scimitar 90/66/55, falx 98/62/55, cleaver 88/56/60, club 92/56/50, torch 85/47/53, scythe 71/49/40. 32 to 80 fights each, so give or take 6 to 9.
- Shaking the remote: 0 against all bosses and nearly all groups, but village1 29, dead1 17, village2 8: the first two swings are real ones and these enemies are weak.
## For others
- challenges: challengeMenu hands out trials[].name that is NULL (unfinished challenges). fitText and uiWrap now only skip it.
- camera: the axe the Headsman raises leaves the picture at the top.
- hud: words over a head ("BLOCKED") can lie on top of an enemy's shout.
- items: the hint for picking up is also shown for the weapon one already holds.
- campaign, gauntlet: fights are fairer and a bit longer than before, their steps should be measured again.
## Weak or not looked at
- Nothing was played with a real remote. The stand-in never throws and never charges a blow, so these two are only tested by check.sh.
- Rumble and sound were not judged, only that they grow with the blow. Pictures: Headsman, Mad King and one army wave only.
- A beginner beats almost no boss (Twins, Morcant, Mad King never). The Mad King is meant to be the last one.
- Rare finishers: the Headsman's block, "That was his", those at hazards.
