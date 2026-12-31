# challenges: where it stands
Eight small games, the tutorial in two parts, practice. All of it is reached from the start screen (Challenges; Training: First steps, More moves, Practice).
## Files
- challenge.cpp: frame of the games (menu, card, countdown, score, chain, medals, gold for new medals, bill, camera over the head). `trial.h` is what a game sees of it.
- trials.cpp: the table (texts, arena, weapon, seconds, medals). trials_cut.cpp: Melon Slicer, The Line, Headsman. trials_fight.cpp: Arrow Wall, Iron Hands, Last Stand. trials_aim.cpp: Knife Thrower, Bowling (knives, bones, ball and pins have their own simple physics, nothing of items.cpp).
- things.cpp: fruit, logs, straw men that can be cut.
- tutor.cpp: six basics (own old mode G_TUTOR). school.cpp: `const Mode school`, nine lessons, each an openFight of its own; hold minus to skip. practice.cpp: `practiceMenu` and its Mode.
- Test builds: trialbot.cpp (made up player for every game), trialtest.cpp (-DLL_TRIAL entry).
## How a game works
begin() after everybody stands, step(dt) also in the countdown (trialOn false), award/chain/popup/banner for points and words, trialEye, trialLook, trialFov for its camera, lead[] for more. T.high: camera over the head. game.stand 2: he stands still, 1: only sideways.
The shield on the Nunchuk is put away (`shieldAllowed`, rules.h) in every game but Last Stand: it only stood in the way.
Nobody dies in Arrow Wall, Iron Hands, Knife Thrower and Bowling: hits cost points and the row.
## Tests
- tools/sim/challenge.sh [game] [games] [skill] [2]: scores of the made up player; T=1 tells everything. Shaking (-1.00) must give no medal.
- tools/sim/tutor.sh: every lesson with and without Nunchuk; ends with "all lessons can be done".
- tools/rig/frames.sh <id> "4 f700,1500;7two f330" out.png: pictures of a game played by the made up player (60 a second, the game begins at about 200). tools/rig/walk.sh for menus.
- tools/sim/screens.h: empty stand-ins for everything that draws or sounds, for programs that play whole modes.
