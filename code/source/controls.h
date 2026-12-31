#pragma once
#include "menu.h"
/* The page that says what every button does, with and without the Nunchuk: opened from the options and with - from the pause menu. */
void controlsOpen(int pad);                      /* begins with what this remote has plugged in */
bool controlsRun(const Nav &nav);                /* over whatever is drawn already. false: back */
