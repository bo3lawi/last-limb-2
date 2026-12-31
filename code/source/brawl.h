#pragma once
/* The brawl: wave after wave without gifts, one or two players on the same side. Also the example for all modes with many enemies, and what tools/sim/waves.sh plays:
 * brawl.cpp uses nothing but fight.h, mind.h, items.h and events.h. Menu and bill are in brawl_menu.cpp. */
#include "mode.h"
extern const Mode brawl;
int brawlWave();
extern int brawlOnly;                        /* test builds: only this kind of enemy, -1 all */
struct BrawlSet { const char *arena; int theme, from; };                 /* what the menu chose. arena NULL: the one there is, "": any; theme of encounter.h, -1 everybody, -2 the plain mix of the tests; from: first wave */
struct BrawlSum { int wave, kills, heads, limbs; float time, over; int spared; };    /* over: seconds since they fell; spared: gave up or ran, worth as much as the dead */
extern BrawlSet brawlSet; extern BrawlSum brawlSum;
bool brawlMenu(const Nav &nav, float dt) __attribute__((weak));
void brawlBill() __attribute__((weak));      /* once, when it is over */
void brawlScreen() __attribute__((weak));
