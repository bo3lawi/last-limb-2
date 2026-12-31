#pragma once
#include "fight.h"
/* Short lessons against an instructor who cannot hurt you. Each goes on once you have done the move yourself. */
void tutorStart(int pad);
void tutorStep(float dt);           /* before each fightStep */
bool tutorPads(int i);              /* buttons of remote i; false: the pause menu's turn */
bool tutorOver();                   /* the last lesson is done */
extern int tutorFrom;               /* tests: the lesson it begins with */
void tutorLeave();                  /* gives back the player's own weapon and opponent */
void tutorHud();
bool tutorCue();                    /* "Now!" is on the screen */
int tutorAt(int &done);              /* which lesson, and how often it was done; -1 between two lessons */
/* for school.cpp: the sheet of a lesson */
void lessonSheet(const char *name, const char *right, const char *how, const char *more, const char *atlas, const char *pic, int done, int times, float beat);          /* more: NULL, or what to remember once the lesson is learned */
struct Mode; extern const Mode school;       /* the second part: stab, breath, quick step, kick, heavy blow, throwing, many enemies, finisher, fury */
extern int schoolFrom;                       /* tests: the lesson it begins with */
int schoolAt(int &done);
