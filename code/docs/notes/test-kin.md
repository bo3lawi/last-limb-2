# kin: people who will be missed (26 December)
Files: `kin.cpp` rules, `kin_words.cpp` all words, `kin_ui.cpp` card, things, last page, `kin.h`; models `tools/assets/kin_things.py` -> `item/kin_*` (130 to 340 triangles). Spoken lines k01..k26: /tmp/lines/kin.txt.

## What there is
- Every human enemy of brawl, gauntlet, road and story is somebody: 108 names, 111 facts (91 lives, 10 pairs), 39 things, 55 lines. No bosses, dead, brutes, fools, champions of the first game (they have names already), nobody in challenges, lessons, duels. About one in five in village, bandits and arena is a woman now (looks only, strength the same). Glowing champions and leaders keep their title over the head: it is a warning.
- Pairs (brothers, twins, father and son, sisters, a couple, friends, two old soldiers) come one after the other, look alike when they are family, drift together while they wait, call each other by name. A son calls "Dad!".
- Waiting they tug a strap, cross themselves, touch what is in their coat, look for the other one, wave to the stands, stamp. Only with nobody after them and 2.7 m from the player. Now and then one line.
- One kill in 4.3 counts, never two in a row, never while somebody winds up near the player, during a finisher or when he is nearly dead: stands and announcer fall silent for 2.2 s, no jokes for 4 s, a thing falls from the coat, and a friend who is free calls the name and kneels (4 to 6 s) or drags the body away (3 to 4 s). Hit him and he is up at once. Near the thing: card with name, home, one sentence.
- "Who died today" after the last bill (brawl, gauntlet, road won or lost, end of a story chapter): six with their fact, the other names, who went home, children in all. A or B closes it, and the button that led there works again.
- A man with five children: 37 % of brawls. The last five whose death counted are in profile.spare[24..38] (name + 1, life, place); about every third run somebody comes because of one of them.

## Hooks in shared files (for the merge)
fight.cpp setFoe (kinCome), openFight (kinOff), end of fightStep (kinStep) · mind.cpp think (kinMind before the brain) · move.cpp walk (kinKneels in `want`) · tricks.cpp shoutAt (kinQuiet), two village shouts with wrong names · sound (soundHush) · hud.cpp tag name, card in half() · world.cpp (kinSolid) · brawl, gauntlet, campaign, story: kinBegin after openFight, kinAfter where the bill is left, kinPage first in screen() · walk.cpp word `o` · rules.sh.
From heart, weak in kin.h: heartKneels, heartSpared. Whoever is gone without E_KILL, or heartSpared, is listed as gone home. If heart kneels somebody through Fighter::begging, kin leaves him alone. heart's own mind hook belongs before kinMind.
`shout(..., -2)` is not silent: audio.cpp answers E_SHOUT with an old taunt when the mouth is free. kin writes shouts[] itself; heart and captive should too, or play their voice line first.

## Checked
- `tools/sim/kin.sh words`: no name, fact, thing or line twice, all fit at 4:3 (measured with data/font.bin). `kin.sh page`: 19 checks of the last page and its button. `kin.sh 150`: 23 people a brawl, 5.2 deaths that count (one of 4.3 kills), 5.6 children among 29 dead, 8.9 lines, nobody strikes from his knees, no repeats, save bytes only 24..38. Broken save bytes and co-op with address and undefined sanitizers: clean.
- Length, same dice: 148 s and 53 % through wave 8 with names, 153 s and 57 % without (150 brawls); better player 122 s / 87 % against 120 s / 80 %. That is noise.
- check.sh: one failure ("a pillar stops the blade"), the same in e74b305. gauntlet.sh, road.sh, tale.sh (one chapter) run through, nothing stuck.
- Rig 43 pictures in the brawl: names, kneeling, card, things on the ground, bill, page. `XTRA=-DLL_KIN` makes every death count and kneel for long; `o` in walk.sh stands at the thing.
## Weak or not checked
- Voices, the silence of the stands and the announcer: never heard. The gestures are counted (15 a brawl) but never seen well in a picture; two-handed and shield men only stamp or look.
- Dragging was not seen in a picture. Page not seen in gauntlet, road and story, split screen not seen. CPU not measured with LL_PROF.
- A long gauntlet (over about 50 people) runs out of facts: later people have a name only.
- Old shouts ("I was braver at home!") still come between the new lines.
