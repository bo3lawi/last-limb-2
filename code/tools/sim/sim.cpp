/* Plays many fights on the PC in a few seconds, with the real rules (fight.cpp) and without a picture.
 * sim <mode> <fights> [weapon] [build] [helmet|plate bits] [weapon of blue] [t: talk]; see sim.sh */
#include "fight.h"
#include "input.h"
#include "sound.h"
#include <stdio.h>
#include <stdlib.h>
bool simTalk; Pad pads[4]; void inputRumble(int, float) {} void inputRecentre(int) {} void play(Snd, float, float) {}
Col shade(Col c, V3) { return c; } void tri(V3, V3, V3, Col) {} void quad(V3, V3, V3, V3, Col) {} void quad4(V3, Col, V3, Col, V3, Col, V3, Col) {} void box(const Xf &, V3, V3, Col) {}
V3 lightDir, camPos, camRight, camUp; bool inView(V3, float) { return true; } extern int autoKind;
int main(int n, char **v) {
	duelRules.loose = getenv("LOOSE");
	autoKind = n > 1 ? atoi(v[1]) : 1; n--; v++;
	auto arg = [&](int i, int d) { return n > i ? atoi(v[i]) : d; };
	int fights = arg(1, 50); Kit a = {(u8)arg(2, 0), (u8)arg(3, 1), (arg(4, 1) & 1) != 0, false, (arg(4, 1) & 2) != 0}, b = a; b.weapon = arg(5, 0); b.build = 1; b.helmet = true; b.plate = false;
	simTalk = n > 6; srand(7);
	if (getenv("ONE")) { /* ONE=<weapon by number> sim.sh 4 <fights a pair>: this one against all others that a duel knows */
		autoKind = 4; const int x = atoi(getenv("ONE")); float s = 0; int n = 0; printf("%-13s", weapons[x].name);
		for (int k = 0; k <= ARMS; k++) { const int y = k == ARMS ? W_FISH : armAt(k); if (y == x) continue; float w = 0; for (int i = 0; i < fights; i++) { const bool turn = i & 1; a.weapon = turn ? y : x; b = a; b.weapon = turn ? x : y; b.build = 1; game.side[1].kit = a; game.side[0].kit = b; game.level = 3; const float P = getenv("POW") ? atof(getenv("POW")) : 1; game.side[1].mods.power = turn ? 1 : P; game.side[0].mods.power = turn ? P : 1;
			fightVersus(0, 1); while (game.state == R_READY) fightStep(1 / 60.f); int f = 0; while (game.state == R_FIGHT && f < 60 * 90) { fightStep(1 / 60.f); f++; } const int who = me.state != ALIVE && foe.state == ALIVE ? 0 : foe.state != ALIVE && me.state == ALIVE ? 1 : -1; w += who < 0 ? .5f : (who == 1) != turn; }
			s += 100 * w / fights; n++; printf(" %3.0f", 100 * w / fights); } printf("   all %3.0f\n", s / n); return 0; }
	if (getenv("TABLE")) { /* two players: every weapon against every other one, TABLE=1 sim.sh 4 <fights a pair> */
		static float win[WEAPONS][WEAPONS]; autoKind = 4; float time = 0, count = 0; for (int x = 0; x < WEAPONS; x++) win[x][x] = 50;
		for (int x = 0; x < WEAPONS; x++) for (int y = x + 1; y < WEAPONS; y++) { float w = 0; for (int i = 0; i < fights; i++) { const bool turn = i & 1; a.weapon = turn ? y : x; b = a; b.weapon = turn ? x : y; b.build = 1; game.side[1].kit = a; game.side[0].kit = b; game.level = 3; rival = knights[3]; fightVersus(0, 1);
				float t = 0; for (; t < 90 && game.state != R_WON && game.state != R_LOST && game.state != R_DRAW; t += 1 / 60.f) { fightStep(1 / 60.f); for (int k = 0; k < MAXBODY; k++) if (bodies[k].used && bodies[k].owner == OWN_LOOSE) bodyFree(k); }
				time += t; count++; w += game.state == R_WON ? !turn : game.state == R_LOST ? turn : .5f; } win[x][y] = 100 * w / fights; win[y][x] = 100 - win[x][y]; }
		printf("%-13s all  against each in the same order; %.0f s a round\n", "", time / count); for (int x = 0; x < WEAPONS; x++) { float s = 0; for (int y = 0; y < WEAPONS; y++) if (y != x) s += win[x][y]; printf("%-13s %3.0f ", weapons[x].name, s / (WEAPONS - 1)); for (int y = 0; y < WEAPONS; y++) printf(" %3.0f", win[x][y]); printf("\n"); }
		return 0;
	}
	if (getenv("NUN")) { pads[0].nunchuk = true; sscanf(getenv("NUN"), "%f,%f", &pads[0].up, &pads[0].side); }   /* NUN=up,side: a shield held in one place, -1..1 */
	int all = 0, won = 0; float time = 0;
	for (int l = getenv("L") ? atoi(getenv("L")) : 0; l < (autoKind == 4 ? 1 : getenv("L") ? atoi(getenv("L")) + 1 : 6); l++) {
		int w = 0, d = 0; float tt = 0;
		for (int i = 0; i < fights; i++) {
			game.side[1].kit = a; game.side[0].kit = b;
			if (autoKind == 4) { game.level = 3; rival = knights[3]; fightVersus(0, 1); } else fightStart(0, l);
			float t = 0; for (; t < 180 && game.state != R_WON && game.state != R_LOST && game.state != R_DRAW; t += 1 / 60.f) {
				if (getenv("ZED")) pads[0].nbtn = (int)(t * 6) & 1;   /* ZED=1: hammers on Z */
				fightStep(1 / 60.f);
				for (int k = 0; k < MAXBODY; k++) if (bodies[k].used && bodies[k].owner == OWN_LOOSE) bodyFree(k);   /* lying limbs only cost time here */
			}
			w += game.state == R_WON; d += game.state != R_WON && game.state != R_LOST; tt += t;
		}
		printf("%5.0f%%", 100.f * w / fights); if (d) printf("(%d open)", d); all += fights; won += w; time += tt;
	}
	printf("  | all %3.0f%%, %.0f s a fight\n", 100.f * won / all, time / all);
}
