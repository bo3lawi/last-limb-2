#pragma once
#include "mode.h"
/* Two against each other. duelMenu: both choose what they fight with, at the same time, then arena and rules together. duel: the match, and what is said after it.
 * What was chosen last is kept in the profile: ArmourySave::duel, Settings::duel. */
bool duelMenu(const Nav &nav, float dt);
extern const Mode duel;
