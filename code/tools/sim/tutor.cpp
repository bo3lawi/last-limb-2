/* The tutorial played natively by a made-up hand: does every lesson count the move it asks for, and how often does it take?
 * Both parts, with and without a Nunchuk. T=1: with everything that is reported. */
#include "fight.h"
#include "input.h"
#include "sound.h"
#include "tutor.h"
#include "menu.h"
#include <wiiuse/wpad.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "screens.h"
#include "../../source/mode.h"
#include "../../source/finisher.h"
#include "../../source/rules.h"
#include "../../source/style.h"
#include "../../source/items.h"
#include "../../source/mind.h"
void hudCue(int, const char *, Col, float) {} bool showing() { return false; }
static Pad &p = pads[0]; static float Y0, P0, R0; static int fr; 
static Q hold(float y, float pi, float r) { return rotY(y * M_PI / 180) * rotX(pi * M_PI / 180) * rotZ(r * M_PI / 180); }
static bool step() { const float dt = 1 / 60.f; if (mode) { mode->step(dt, {-1, 0, 0, false, false, false}); fightStep(dt); } else { tutorPads(0); tutorStep(dt); fightStep(dt); } p.down = 0; fr++; return true; }
/* the hand moves there as real hands do: slow, fast, slow */
static void to(float y, float pi, float r, float t) {
	int n = fmaxf(1, t * 60); float a = Y0, b = P0, c = R0;
	for (int i = 1; i <= n; i++) { float x = i / (float)n; x = x * x * (3 - 2 * x); Q q = hold(a + (y - a) * x, b + (pi - b) * x, c + (r - c) * x); p.w = qlog(conj(p.q) * q) * 60; p.q = q; step(); }
	p.w = v3(0, 0, 0); Y0 = y; P0 = pi; R0 = r;
}
static void wait(float t) { for (int i = 0; i < t * 60; i++) step(); }
static void push(float t, float far) { int n = t * 60; for (int i = 0; i <= n; i++) { p.thrust = far * sinf(M_PI * i / n); step(); } p.thrust = 0; }
static void press(u32 b, float t = .1f) { p.held = p.down = b; wait(t); p.held = 0; wait(.03f); }
static void chop() { to(0, 100, 0, .3f); wait(.06f); to(0, -45, 0, .24f); wait(.25f); to(0, 30, 0, .3f); }
static void side() { to(-95, 10, 90, .3f); wait(.06f); to(70, -5, 90, .24f); wait(.25f); to(0, 30, 0, .3f); }
static void foot(float x, float y) { /* C and the stick, or twice on the pad */
	if (p.nunchuk) { p.nbtn = 2; p.nx = x; p.ny = y; wait(.15f); p.nbtn = 0; p.nx = p.ny = 0; wait(.05f); return; }
	const u32 b = y > .5f ? WPAD_BUTTON_UP : x > 0 ? WPAD_BUTTON_RIGHT : WPAD_BUTTON_LEFT; press(b, .05f); press(b, .05f);
}
static void walkTo(float want) { for (int i = 0; i < 90; i++) { const Fighter *D = targetOf(me); if (!D || flat(D->pos - me.pos) < want) break; if (p.nunchuk) p.ny = 1; else p.held = WPAD_BUTTON_UP; step(); } p.ny = 0; p.held = 0; step(); }
static bool part2(const char *const *name) {
	int d; bool good = true; mode = &school; school.start(0, -1); wait(.3f);
	for (int l = 0; l < 9; l++) {
		int k = 0; const int f0 = fr;
		while (schoolAt(d) == l && k < 14) {
			k++; const int e = me.target; const Mind *m = e > 0 ? &minds[e] : NULL;
			switch (l) {
			case 0: walkTo(1.3f); to(0, 0, 0, .3f); push(.3f, .3f); wait(.6f); break;
			case 1: for (int i = 0; i < 12; i++) { to(60, 0, 0, .12f); to(-60, 0, 0, .12f); } to(0, 30, 0, .3f); wait(4); break;
			case 2: { int g = 0; while (m && !(m->st == M_WIND && m->t > m->dur * .75f) && g++ < 400) { step(); } foot(1, 0); wait(.8f); break; }
			case 3: walkTo(1.15f); foot(0, 1); wait(.35f); side(); wait(.4f); break;
			case 4: walkTo(1.3f); to(0, 125, 0, .3f); wait(1.3f); to(0, -45, 0, .24f); wait(.3f); to(0, 30, 0, .4f); wait(1.2f); break;
			case 5: if (me.weapon != W_FIST) { p.held = p.down = WPAD_BUTTON_B; wait(.1f); to(-95, 10, 90, .3f); to(70, -5, 90, .24f); p.held = 0; to(0, 30, 0, .3f); } else { for (int i = 0; i < 60 && itemNear(me) < 0; i++) { if (p.nunchuk) p.ny = 1; else p.held = WPAD_BUTTON_UP; step(); } p.ny = 0; p.held = 0; press(WPAD_BUTTON_B); wait(.4f); } break;
			case 6: press(p.nunchuk ? WPAD_BUTTON_RIGHT : WPAD_BUTTON_MINUS); wait(.3f); break;
			case 7: walkTo(1.7f); for (int i = 0; i < 240 && !finishers[1].offer; i++) step(); wait(.3f); if (finishers[1].offer) { const int w = finishers[1].way; if (w == FW_STAB) { to(0, 0, 0, .2f); push(.3f, .3f); } else if (w == FW_DOWN) chop(); else if (w == FW_UP) { to(0, -50, 0, .3f); to(0, 85, 0, .24f); } else if (w == FW_RIGHT) { to(95, 12, -90, .25f); to(-75, -4, -90, .24f); } else { to(-95, 12, 90, .25f); to(75, -4, 90, .24f); } } wait(1); break;
			case 8: if (!furies[1].on) { to(0, 85, 0, .3f); if (p.nunchuk) { p.nbtn = 1; wait(.1f); p.nbtn = 0; } else press(WPAD_BUTTON_2); wait(.4f); } walkTo(1.4f); side(); break;
			}
			for (int i = 0; i < 200 && schoolAt(d) == l && d < 0; i++) step();
		}
		const bool ok = schoolAt(d) != l; good &= ok; printf("  %-7s %2d tries, %4.1f s%s\n", name[l], k, (fr - f0) / 60.f, ok ? "" : "  NOT DONE");
		if (!ok) { p.held = WPAD_BUTTON_MINUS; wait(.7f); p.held = 0; }
	}
	if (schoolAt(d) != 9) good = false; school.leave(); mode = NULL; return good;
}
int main(int, char **) {
	int d; bool good = true; srand(1); static const char *const name[] = {"centre", "walk", "chop", "side", "block", "shield", "parry"}, *const name2[] = {"stab", "breath", "step", "kick", "heavy", "throw", "target", "finish", "fury"};
	for (int nun = 1; nun >= 0; nun--) {
		p = Pad(); p.conn = p.mp = p.calibrated = true; p.nunchuk = nun; p.q = QID; p.shield = QID; Y0 = P0 = R0 = 0; tutorStart(0); wait(.5f); const int all = fr; printf(nun ? "with a Nunchuk\n" : "without\n");
		for (int l = 0; l < 7; l++) {
			int k = 0; const int f0 = fr; if (l == (nun ? 4 : 5)) continue;
			while (tutorAt(d) == l && k < 12) {
				float left; k++;
				switch (l) {
				case 0: p.down = WPAD_BUTTON_A; wait(.2f); break;
				case 1: if (nun) { p.ny = -1; wait(.8f); p.ny = 1; wait(1.2f); p.ny = 0; } else { p.held = WPAD_BUTTON_DOWN; wait(.8f); p.held = WPAD_BUTTON_UP; wait(1.2f); p.held = 0; } break;
				case 2: to(0, 100, 0, .35f); wait(.2f); to(0, -45, 0, .25f); wait(.3f); to(0, 30, 0, .4f); wait(.8f); break;
				case 3: to(-95, 10, 90, .35f); wait(.2f); to(70, -5, 90, .25f); wait(.3f); to(0, 30, 0, .4f); wait(.8f); break;
				case 4: to(85, 35, 0, .4f); while (foeTell(left) != 2 && tutorAt(d) == l) wait(.02f); wait(1); break;
				case 5: to(0, -70, 0, .4f); p.up = .8f; p.side = 0; wait(2); break;
				case 6: to(0, 30, 0, .3f); { int g = 0; while (!tutorCue() && g++ < 400) step(); } wait(.25f);   /* a quarter of a second to react */ to(80, 15, 60, .17f); for (int i = 0; i < 40 && foe.stagger < .5f; i++) step(); if (foe.stagger > .5f) { to(80, 15, 90, .12f); to(-60, 0, 90, .25f); } wait(.8f); to(0, 30, 0, .3f); break;
				}
				while (tutorAt(d) == l && d < 0) step();   /* well done, and on */
			}
			const bool ok = tutorAt(d) != l; good &= ok; printf("  %-7s %2d tries, %4.1f s%s\n", name[l], k, (fr - f0) / 60.f, ok ? "" : "  NOT DONE"); if (!ok) { p.down = WPAD_BUTTON_MINUS; step(); }
		}
		printf("  first part: %.0f s\n", (fr - all) / 60.f); good &= tutorOver(); tutorLeave(); const int b = fr; good &= part2(name2); printf("  second part: %.0f s\n", (fr - b) / 60.f);
	}
	puts(good ? "all lessons can be done" : "SOMETHING IS WRONG"); return !good;
}
