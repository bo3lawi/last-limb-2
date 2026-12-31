#pragma once
#include "menu.h"
/* Interface pictures (assets/out/ui, read README.txt there): everything in the 640 x 480 units of gfx2D(); on wide screens x runs from uiLeft() to uiRight(). */
void uiPic(const char *atlas, const char *name, float x, float y, float w, float h, Col c = {255, 255, 255, 255}, bool add = false);   /* one picture of an atlas: uiPic("icons", "flame", ...); name NULL: the whole texture ("logo", "map") */
void uiArrow(int way, float x, float y, float size, Col c);        /* its middle; way: -1 to the left, 1 to the right, 0 down */
void uiPicMid(const char *atlas, const char *name, float x, float y, float w, float h, Col c = {255, 255, 255, 255});                   /* x, y: its middle */
void uiNine(const char *tex, float x, float y, float w, float h, float corner = 24, Col c = {255, 255, 255, 255}, bool add = false);    /* "panel", "paper"; uiGlow for "glow" */
void uiGlow(float x, float y, float w, float h, Col c = {255, 190, 90, 220});                                                         /* a bright line round a thing, draw it before the thing */
void uiButton(float x, float y, float w, bool on, const char *label, const char *right = NULL, bool dim = false, const char *icon = NULL);   /* 44 high; icon: name in "icons" */
void uiBar(const char *kind, float x, float y, float w, float frac, float lost = 0, bool mirror = false, float k = 1, u8 alpha = 255);   /* "health" (56 high at k 1), "breath", "fury"; frame, fill and what was just lost */
void uiWeapon(int id, float x, float y, float w, Col c = {255, 255, 255, 255});                                                        /* picture of a weapon, w : w / 2 */
/* The line of buttons at the bottom: "a Take   b Back   pad_sides Choose": every word that names a picture of the atlas buttons becomes that picture */
void uiKeys(const char *s, float y = 442);
void uiCrest(float x, float y, float w, int sign, Col field);                                                                          /* a coat of arms, w wide and 1.0 w high */
void uiCard(int rank, float x, float y, float w, bool on, const char *icon, Col tint, const char *name, const char *text);             /* a boon card, rank 0..3; w 168 usual; text is broken into lines */
void uiWrap(Font f, float x, float y, float size, float maxw, Col c, int align, const char *s, float line = 1.05f);                    /* text in several lines */
int uiWrapN(Font f, float size, float maxw, const char *s);                     /* how many lines that would be */
void uiWrapMid(Font f, float x, float y, float size, float maxw, Col c, int align, const char *s, float line = 1.05f);                 /* the same, y: the middle of all its lines */
void uiTurn(float x, float y);                                                                                                        /* the two arrows beside a line that left and right change; x: middle of the first, 44 wide */
void uiStones(float x, float y, int on, int n = 10, float step = 17.5f);                                                              /* a number as a row of stones, x, y: middle of the first */
float uiLeft(); float uiRight();
bool uiHas(const char *atlas, const char *name);
static const Col INK = {61, 33, 23, 255}, INKRED = {107, 18, 13, 255};                                                                /* writing on paper */
