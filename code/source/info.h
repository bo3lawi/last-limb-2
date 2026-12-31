#pragma once
#include "menu.h"
#include "fight.h"
/* 1 in any menu: a sheet about whatever is chosen there. A menu says once a picture, before menuFoot, what there is to tell; main.cpp does the rest:
 * it listens to the button, keeps the menu still while the sheet is open (up and down still go through, to read one after the other) and draws the sheet over it. */
struct InfoBar { const char *name; float is; };                  /* 0..1 */
void infoOffer(const char *title, const char *special, const char *use, const char *lore, const char *atlas = NULL, const char *pic = NULL, const InfoBar *bar = NULL, int bars = 0);   /* any text may be NULL */
void infoWeapon(int id);
void infoWare(int slot, int item);                               /* a line of the armoury */
void infoShield(int kind);                                       /* SHIELD_... of dress.h; SHIELDS: none */
void infoFoe(const Foe &f);
void infoTrial(int which);
int shieldBars(int kind, InfoBar out[5]);
bool infoOffered(), infoOpen();
void infoClear();                                                /* before the menu of this picture */
void infoStep(const Nav &nav);                                   /* opens and closes it */
void infoDraw(float dt);
