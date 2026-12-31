#pragma once
#include "fight.h"
#include "menu.h"
/* A way to play that is built from spawn(): brawl, gauntlet, campaign fights, challenges. main.cpp runs it while the screen is FIGHT.
 * Order in every picture: step (it may start something) · fightStep, unless busy() · the world is drawn · draw for each half of the screen, over the usual HUD · screen, over all.
 * Pause, lost remotes and centring are the business of main.cpp. */
struct Mode {
	const char *name;
	void (*start)(int pad, int pad2);            /* pad2 -1: alone. Calls openFight. Also "start over" of the pause menu */
	bool (*step)(float dt, const Nav &nav);      /* false: it is over, back to where it was started from. nav: buttons, for screens of its own; empty while people fight */
	bool (*busy)();                              /* it shows a screen of its own (cards, a bill, an introduction): nobody moves, buttons go to nav. NULL never */
	void (*draw)(int slot, float left, float right);   /* its part of the HUD for the player `slot`; NULL nothing */
	void (*screen)();                            /* 2D over the whole picture while busy, and results; NULL nothing */
	void (*leave)();                             /* the player leaves through the pause menu or it is over: give everything back, save */
	bool hud;                                    /* the usual HUD (health, breath, enemies) is wanted while not busy */
	void (*solid)() = NULL;                      /* things of its own in the world: calls of meshDraw, once a picture, they throw shadows too */
	void (*shine)(int slot) = NULL;              /* light and lines in the world for the picture of the player `slot`: quad, glow ... with B_ADD, after everything solid */
	bool (*talk)() = NULL;                       /* it shows a screen of its own, but the arena goes on behind it: buttons go to nav, the usual HUD is hidden (stories, rewards). NULL never */
	void (*paused)() = NULL;                     /* 2D beside the pause menu: what this fight is about */
};
extern const Mode *mode;                         /* the one that runs, NULL: one of the older ways to play */
void modeStart(const Mode &m, int pad, int pad2 = -1);          /* from any menu, with a soft fade (the start itself runs behind a dark screen: load there); afterwards the same menu is shown again.
                                                                   Before start() everybody is dressed from the armoury: kit, look, clean mods. Change them in start(), not earlier */
void modeArena(const char *name);                /* before openFight: loads the arena, its air and its ground; NULL or a wrong name: keeps the one there is */

/* ---- menus of the modes, and of everything else.
 * A Menu is asked once a picture: it listens to nav and draws the whole picture. It begins with menuStage(dt) (the arena, a slow camera), stageDraw() with people of
 * its own (stage.h) or a picture; gfx2D() is on after both. false: back to where it was opened. While the screen fades it is only drawn, nav and pads[].down are empty.
 * The start screen knows the four below by their names as soon as they are linked in; until then their lines lead to something simple. */
typedef bool (*Menu)(const Nav &nav, float dt);
void menuOpen(Menu m, int pad, int pad2 = -1);   /* on top of the one that is open; pad2 -1: one player */
void menuJoin(Menu m);                           /* the same for two: asks both to press A first */
extern int menuPad[2];                           /* who opened the menu that is shown: [0] first player, [1] second or -1 */
void menuPartner(int pad);                       /* somebody joins (or leaves, -1) while this menu, or the fight begun from it, is shown: menuPad[1] from now on */
bool menuFresh();                                /* true in its first picture, also after a fight or another menu: read what may have changed */
float menuAge();                                 /* seconds since then */
bool gauntletMenu(const Nav &nav, float dt) __attribute__((weak));       /* one player, or two: menuPad */
bool challengeMenu(const Nav &nav, float dt) __attribute__((weak));
bool practiceMenu(const Nav &nav, float dt) __attribute__((weak));
bool leftHandMenu(const Nav &nav, float dt) __attribute__((weak));       /* second remote as the left hand: how it is held, trying it out; opened from the options */
