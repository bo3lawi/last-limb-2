#pragma once
#include "track.h"
/* Guided calibration: the remote is turned round completely and put back in the same place,
 * so all measured turning has to add up to exactly nothing. */
struct CalTurn { const CalSample *s; int n; V3 bias0, bias1; }; /* zero point before and after */
Q calReplay(const CalTurn &t, const float m[9], const float ratio[3]);  /* where the gyro says it ended up */
V3 calAngle(const CalTurn &t);                                          /* plain sum per axis, rad */
/* finds matrix and fast range factors; returns the average leftover in degrees */
float calSolve(const CalTurn *t, int n, float m[9], float ratio[3]);
