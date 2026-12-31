/* The challenges played natively by the made up player of source/trialbot.cpp, to set the medals and to see that they work:
 * tools/sim/challenge.sh [number, -1 all] [games of each] [skill, -1: .2 .6 1] [2: two players]; T=1 with everything that is reported */
#include "noinfo.h"
__attribute__((weak)) void menuFoot(const char *) {}
#include "../../source/trialbot.h"
#include "../../source/profile.h"
#include "../../source/input.h"
#include "../../source/arena.h"
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "screens.h"
int main(int n, char **v) {
	auto arg = [&](int i, float d) { return n > i ? (float)atof(v[i]) : d; }; const int which = arg(1, -1), games = arg(2, 4), two = arg(4, 1) > 1; const float sk = arg(3, -1);
	for (int i = 0; i < 4; i++) { pads[i].conn = pads[i].mp = pads[i].calibrated = pads[i].nunchuk = true; pads[i].q = pads[i].shield = QID; }
	for (int c = 0; c < CHALLENGES; c++) if ((which < 0 || c == which) && trials[c].step) for (float s : {-1.f, .15f, .6f, 1.f}) {
		if (sk > -1) s = sk; int all[2] = {}, most = 0, least = 1 << 30; float secs = 0, worst = 0;
		for (int g = 0; g < games; g++) {
			srand(g + 1); profile = {}; botReset(g + 1, s); challengeStart(c, 0, two ? 1 : -1); Nav none = {-1, 0, 0, false, false, false}, ok = {0, 0, 0, true, false, false}; int f = 0; bool done = false;
			for (; f < 60 * 200 && !done; f++) {
				bool busy = mode->busy(); for (int i = 0; i < 1 + two; i++) botPad(1 - i, 1 / 60.f);
				mode->step(1 / 60.f, busy && f > 30 && f < 60 ? ok : none); if (!mode->busy()) fightStep(1 / 60.f); else done = f > 90;
			}
			int sc = runs[1].score; all[0] += sc; all[1] += runs[0].score; most = sc > most ? sc : most; least = sc < least ? sc : least; secs += trialT / games; if (!done) worst = 1;
			if (simTalk) printf("   game %d: score %d (%d) hits %d (%d) missed %d (%d) chain %d time %.0f\n", g, sc, runs[0].score, runs[1].hits, runs[0].hits, runs[1].miss, runs[0].miss, runs[1].bestChain, trialT); mode->leave();
		}
		int m = 0; while (m < 4 && all[0] / games >= (int)trials[c].medal[m]) m++;
		printf("%-14s %s %.2f: %5d on average, %d to %d, %.0f s%s, medal %d", trials[c].name, s < 0 ? "shaking" : "skill  ", s, all[0] / games, least, most, secs, worst ? " NEVER ENDS" : "", m); if (two) printf(", the other %d", all[1] / games); puts("");
		if (sk > -1) break;
	}
}
