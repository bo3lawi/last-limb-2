#pragma once
#include "mode.h"
/* A duel against the computer: one enemy, rounds, a winner. rivalMenu: whom, how hard, with what, how many rounds and where; kept in the profile (Settings::spare). */
bool rivalMenu(const Nav &nav, float dt);
extern const Mode rivals;
struct RivalSum { int round, wins[2]; bool over; };      /* wins: 0 the player, 1 the enemy */
extern RivalSum rivalSum;
