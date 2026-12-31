/* Duels against the computer on the PC: how often does a stand-in win? rival.sh <kind of player as in rules.h> <duels each> <skill 0..1> */
#include "noinfo.h"
#include "../../source/fight.h"
#include "../../source/mind.h"
#include "../../source/arena.h"
#include "../../source/gauntlet.h"
#include "../../source/hud.h"
#include "../../source/intro.h"
#include "../../source/stage.h"
#include "../../source/rival.h"
#include "screens.h"
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern int autoKind; extern float autoSkill; Arena arena; const ArenaInfo arenaInfo[9] = {{"pit", "Pit"}};
bool showing() { return false; } void introNone() {} void introWish(const char *, const char *) {} void hudInfo(int, const char *, const char *) {} void hudBanner(const char *, const char *, Col, float) {}
void stageClear() {} bool stageOn(int) { return true; } void stageView(const char *, float, V3 &, V3 &, float &) {} V3 stageSpot(V3, V3, float, float, float *) { return {}; } void stageCast(int, const Look &, const Kit &, V3, float, int) {} void stageMove(int, V3) {} void stageDraw(float, V3, V3, float) {}
bool menuFresh() { return false; } void menuFoot(const char *) {} void uiTurn(float, float) {} void uiWrapMid(Font, float, float, float, float, Col, int, const char *, float) {}
int main(int n, char **v) {
	autoKind = n > 1 ? atoi(v[1]) : 10; const int runs = n > 2 ? atoi(v[2]) : 12; autoSkill = n > 3 ? atof(v[3]) : .6f; srand(5); if (!autoKind) { pads[0] = {}; pads[0].conn = pads[0].mp = pads[0].calibrated = true; pads[0].q = QID; }   /* 0: a remote that nobody moves */ const Nav none = {-1, 0, 0, false, false, false}; int stuck = 0; u8 *set = profile.set.spare;
	printf("%-14s easy  normal  hard  cruel   seconds a round (normal)\n", "");
	for (int f = 0; f < 17; f++) { float won[4] = {}, time = 0; int rounds = 0; const char *name = "";
		for (int l : {3, 0, 1, 2}) for (int r = 0; r < runs; r++) {
			Kit k = {}; k.weapon = getenv("WEAPON") ? atoi(getenv("WEAPON")) : W_SWORD; k.build = 1; k.helmet = true; game.side[1].kit = k; memset(set, 0, 12); set[0] = f; set[1] = l; rivals.start(0, -1); float t = 0;
			for (; t < 1500 && !rivalSum.over; t += 1 / 60.f) { if (!rivals.busy()) fightStep(1 / 60.f); rivals.step(1 / 60.f, none); if (l == 0) time += 1 / 60.f; }
			name = ""; for (auto &x : fighters) if (!x.player && x.name) name = x.name;
			stuck += !rivalSum.over; won[l] += rivalSum.wins[0] > rivalSum.wins[1]; if (l == 0) rounds += rivalSum.wins[0] + rivalSum.wins[1];
		}
		printf("%-14s %3.0f%%   %3.0f%%   %3.0f%%   %3.0f%%   %.0f\n", name, 100 * won[3] / runs, 100 * won[0] / runs, 100 * won[1] / runs, 100 * won[2] / runs, time / rounds);
	}
	printf("%d duels without an end\n", stuck); return stuck > 0;
}
