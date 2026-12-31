#pragma once
#include "menu.h"
/* Everything that can be set, kept in profile.set. */
bool optionsMenu(const Nav &nav, float dt);      /* from the start screen: with the arena behind */
bool optionsRun(const Nav &nav, float dt);       /* over whatever is drawn already: pause menu. false: back */
void optionsControls(int pad);                   /* the next optionsRun() shows the page of the controls and goes back from there at once */
void optionsApply();                             /* gives the settings to sound, rules and picture */
void optionsKeep();                              /* the cameras may have been changed with + during the fight */
