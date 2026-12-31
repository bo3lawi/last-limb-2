#pragma once
#include "gfx.h"
#include "input.h"
/* What all menus share: buttons of any remote as one set of moves, a list, and the screens that belong to no mode. */
static const Col GOOD = {255, 214, 120, 255}, BAD = {255, 150, 130, 255}, WHITE = {255, 246, 232, 255}, DIM = {255, 236, 210, 180}, GREEN = {150, 230, 140, 255}, PANEL = {30, 14, 22, 150};
struct Nav { int pad, dx, dy; bool ok, back, home; };          /* pad: who pressed something, or -1 */
Nav navRead(float dt);                                         /* once a frame */
void menuMove(int &at, int n, const Nav &nav);                 /* up and down, with a click */
void menuStage(float dt);                                      /* the empty arena, seen by a slow camera; gfx2D() is on afterwards */
void menuItem(float x, float y, float w, bool on, const char *name, const char *right = NULL, bool dim = false);
void menuFoot(const char *s);                                  /* the line of buttons as in uiKeys(); says so instead when no remote is there */
void fitText(Font f, float x, float y, float size, float maxw, Col c, int align, const char *s);
void menuShade(float x, float w, u8 a = 170);                  /* darkens a strip of the picture from top to bottom, soft at the sides: writing on it can be read */
/* a short list on the left with a line of help at the bottom; moves `at` by itself */
struct MenuLine { const char *name, *icon, *help, *special = NULL, *use = NULL, *lore = NULL; };      /* the last three: for the sheet behind button 1, info.h */
void menuList(const char *title, int &at, const MenuLine *line, int n, const Nav &nav, const char *foot = NULL);   /* foot: other buttons than Choose, Go, Back */
/* the start screen */
enum { T_CAMPAIGN, T_ARENA, T_DUEL, T_TOGETHER, T_CHALLENGES, T_ARMOURY, T_TRAINING, T_OPTIONS, T_COUNT };
bool titleReady();                                              /* the opening of the start screen is over: its lines can be chosen */
void titleDraw(int at, float dt);
void askDraw(int at, float dt);
void bootDraw(float t, float dt);
void joinDraw(int first, float dt);                            /* pad of the first player, or -1 */
void remotesDraw();
void remotesOpen();                                            /* main.cpp: goes there from any menu and comes back to it */
enum { P_GO, P_AGAIN, P_CAMERA, P_PHOTO, P_SET, P_LEAVE, P_COUNT };
void pauseDraw(int at, bool eyes);
