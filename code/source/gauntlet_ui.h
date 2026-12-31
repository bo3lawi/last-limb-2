#pragma once
#include "gauntlet.h"
#include "profile.h"
#include "ui.h"
/* Parts of pictures that gauntlet_ui.cpp and gauntlet_menu.cpp share. */
float softly(float x);                            /* 0..1, begins and ends gently */
Col thin(Col c, float a);                         /* the same colour, less of it */
void dim(float a);                                /* darkens the whole picture */
void signOf(int id, float x, float y, float size, float a = 1);           /* the picture of a boon, x, y: its middle */
void carried(int slot, float x0, float x1, float y, float size);          /* a row with all he has */
void boonCard(int id, int level, float x, float y, float w, bool on);
extern const Col rankTint[4]; extern const char *const rankWord[4];
