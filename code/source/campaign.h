#pragma once
#include "mode.h"
#include "road.h"
/* The Road to the Crown. roadmap.cpp: the map, what is open, stories on parchment. campaign.cpp: one fight and its reward. road.cpp: all fights as data. */
bool campaignMenu(const Nav &nav, float dt);     /* the map; one player or two (menuPad) */
const char *campaignNote();                      /* one line for the start screen */
extern const Mode campaign;                      /* plays road[roadAt()] */
extern int roadAt;                               /* the fight chosen on the map */

static const Col FACEBACK = {104, 74, 56, 255};  /* behind a face that speaks */

/* progress: profile.campaign.stars[i], a bit for each star; bit 0 = won */
bool roadWon(int i); bool roadOpen(int i); bool regionOpen(int r); bool regionDone(int r);
int roadStars(int i); int roadStarsAll();        /* 0..3; of all fights */
const char *starText(const Stage &s, int star);  /* what it is given for, star 0..2; stays good for two more calls */
const char *stageIcon(const Stage &s);

/* tells a few lines, one after the other: a sheet of parchment, who speaks beside it, letters come one by one */
struct Teller {
	const Tale *t; int n, at; float shown, age;
	void begin(const Tale *t, int most);         /* most: lines at the most; it ends with the first empty one */
	bool step(const Nav &nav, float dt);         /* A: all of it, then the next; B: enough. false: over */
	void draw(bool middle);                      /* middle: a large sheet in the middle of the screen, else a strip at the bottom */
};
