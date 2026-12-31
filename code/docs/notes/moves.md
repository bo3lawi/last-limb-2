# moves: where it stands
## Interfaces (stable)
- source/finisher.h: finishers[slot] (sign and execution), finishRules, events E_SIGN, E_FINISH, E_FINISHED. MF_NOFINISH in mods.
- source/style.h: styles[slot] (rank, meter, favour, combo, score), deeds[], furies[slot], crowdRules. Events E_DEED, E_RANK, E_GIFT, E_GOOD, E_FURY_READY, E_FURY, E_FURY_END, E_WALL.
- New things of weapons.h: W_FISH (a weapon), goods W_BREAD .. W_TOMATO (WF_GOOD).
- openFight() resets finishers, styles, furies and their rules. A mode that opens a new arena inside of a run copies styles[] and furies[] before and puts them back.
## State
All of it is done and tested (tools/sim/check.sh, checkmoves.h). Balance and numbers: docs/notes/foes.md.
