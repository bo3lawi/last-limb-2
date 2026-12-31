#pragma once
/* A line of help at the bottom of a player's picture when he seems not to know a move: never parried although blades keep coming, never stepped aside ...
 * One at a time, each at most twice, long pauses between, gone for good as soon as he does it. Settings: profile.set.hints. */
void hintsStep(float dt);                       /* once a picture, by hud.cpp */
void hintsForget();                             /* another player: all of them may come again */
inline bool hintsOff = false;      /* lessons: they say it themselves */
