#pragma once
/* build with EXTRA=-DLL_PROF to see where the time goes ("LL time" in the log) */
enum { P_OTHER, P_INPUT, P_FIGHT, P_PHYSICS, P_DRAW, P_GPU, P_IDLE, P_N };
#ifdef LL_PROF
extern int profLists, profCorners, profMaps;     /* what goes to the graphics chip: lists, corners in them, changes of texture */
#define PROF(x) x
#else
#define PROF(x)
#endif
#ifdef LL_PROF
int profMark(int part);                        /* from here on the time counts for this part; returns the one before */
#else
static inline int profMark(int) { return P_OTHER; }
#endif
