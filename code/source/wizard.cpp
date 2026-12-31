/* Guided calibration: three full turns slowly, three quickly, then a few swings to measure the result. */
#include "wizard.h"
#include "input.h"
#include "calib.h"
#include "save.h"
#include "sound.h"
#include <gccore.h>
#include <wiiuse/wpad.h>
#include <string.h>

static const Col WHITE = {255, 246, 232, 255}, GOLD = {255, 214, 120, 255}, GREEN = {150, 230, 140, 255}, RED = {255, 150, 130, 255};
enum { PLACE, TURN, SWING = TURN + 6, WORK, RESULT, FAILED };
enum { MAXS = 5000 };
static struct {
	int pad, step, rests; float t, note; const char *msg;
	V3 up, bias0; CalTurn turn[7]; float m[9], r[3], m0[9], r0[3], fit, was, now; bool shown;
} wz;
static CalSample samples[7][MAXS];

void drawRemote(Xf x) {
	box(x, v3(-.17f, -.14f, -.75f), v3(.17f, .14f, .75f), {240, 236, 230, 255});
	box(x, v3(-.07f, .14f, -.36f), v3(.07f, .17f, -.22f), {200, 60, 56, 255});
	box(x, v3(-.05f, .14f, -.68f), v3(.05f, .165f, -.52f), {120, 120, 130, 255});
	box(x, v3(-.15f, -.08f, -.82f), v3(.15f, .08f, -.75f), {40, 36, 44, 255});
}
static void go(int step) {
	Pad &p = pads[wz.pad]; Track &t = p.tr;
	wz.step = step; wz.t = 0; wz.msg = NULL; wz.shown = false; wz.rests = t.rests; wz.bias0 = t.restMean;
	int k = step - TURN;
	if (k >= 0 && k <= 6) { t.rec = samples[k]; t.recMax = MAXS; t.recN = 0; } else t.rec = NULL;
	inputRecordMark(step);
}
void wizardStart(int pad) { memset((void *)&wz, 0, sizeof wz); wz.pad = pad; memcpy(wz.m0, pads[pad].tr.mat, sizeof wz.m0); memcpy(wz.r0, pads[pad].tr.ratio, sizeof wz.r0); inputRecord(pad); go(PLACE); }

static void note(const char *s) { wz.msg = s; wz.note = 4; }

/* called each time the remote has been lying still for a moment */
static void rested() {
	Pad &p = pads[wz.pad]; Track &t = p.tr;
	V3 up = norm(t.accL);
	if (wz.step == PLACE) {
		if (wz.t < 1.5f) return;
		wz.up = up; play(S_CLANG, .5f, 1.3f); go(TURN); return;
	}
	int k = wz.step - TURN;
	CalTurn c = {samples[k], t.recN, wz.bias0, t.restMean};
	V3 a = calAngle(c); float moved = 0;
	for (int i = 0; i < c.n; i++) moved += len(c.s[i].g - c.bias0) * c.s[i].h;
	if (moved < .5f) { t.recN = 0; wz.bias0 = t.restMean; return; }      /* nothing happened yet */
	if (t.recN >= MAXS) { note("That took too long. Same step again, please."); t.recN = 0; wz.bias0 = t.restMean; return; }
	if (len(cross(up, wz.up)) > .10f || dot(up, wz.up) < 0) { note("Put it back exactly as before: flat, buttons up, against the book."); return; }
	if (k < 6) {
		int ax = k % 3 == 0 ? 1 : k % 3 == 1 ? 0 : 2;
		/* the scale is not known yet, so only sort out half turns and the wrong direction here */
		float ang = fabsf((&a.x)[ax]) * 57.2958f * t.mat[ax * 4], other = 0;
		for (int i = 0; i < 3; i++) if (i != ax) other = fmaxf(other, fabsf((&a.x)[i]) * 57.2958f * t.mat[i * 4]);
		if (ang < 210 || other > ang * .5f) { note(other > ang ? "That was a different turn. Look at the picture and try again." : "That was not a full turn. Finish it, or turn it back and try again."); return; }
	} else if (moved < 8) { note("Swing a bit more, then put it back."); return; }
	wz.turn[k] = c; play(S_CLANG, .5f, 1.3f + k * .06f);
	if (k == 5) { go(WORK); return; }
	if (k < 6) { go(wz.step + 1); return; }
	wz.was = len(qlog(calReplay(c, wz.m0, wz.r0))) * 57.2958f; wz.now = len(qlog(calReplay(c, wz.m, wz.r))) * 57.2958f;
	SYS_Report("LL guided calibration: before %.1f, after %.1f degrees, fit %.2f\n", wz.was, wz.now, wz.fit);
	t.q = t.nowQ = QID;       /* it lies flat and points at the screen now */
	p.guided = wz.now; inputSaveNow(wz.pad); inputRecordEnd(); play(S_CHEER, .8f); go(RESULT);
}

static const struct { const char *title, *a, *b; } words[] = {
	{"Get ready", "Unplug the Nunchuk. Lay the remote flat on the table, buttons up,", "with its long side against a thick book. Then let go."},
	{"1 of 7   Spin it flat", "Spin it once all the way round on the table, slowly.", "Push it back against the book exactly as before and let go."},
	{"2 of 7   Flip it over", "Flip it once all the way over, front end first, slowly.", "Push it back against the book exactly as before and let go."},
	{"3 of 7   Roll it", "Roll it once all the way round, like a pencil, slowly.", "Push it back against the book exactly as before and let go."},
	{"4 of 7   Spin it, quick", "The flat spin again, but quickly, in one second.", "Then back against the book and let go."},
	{"5 of 7   Flip it, quick", "The flip again, but quickly, in one second.", "Then back against the book and let go."},
	{"6 of 7   Roll it, quick", "The roll again, but quickly, in one second.", "Then back against the book and let go."},
	{"7 of 7   The proof", "Pick it up, swing it hard about five times,", "then put it back against the book and let go."},
	{"One moment", "Working out how your remote measures.", ""},
	{"Done", "", ""},
	{"That did not add up", "It was probably not put back in the same place. Nothing was changed.", "Use something heavy, so it cannot slide."},
};
bool wizardRun(float dt) {
	Pad &p = pads[wz.pad];
	/* Unplugging the Nunchuk, as asked, makes the Motion Plus disappear for a second. */
	bool search = !p.mp && p.searching; if (search && wz.step > PLACE && wz.step <= SWING) go(PLACE);
	if (!p.conn || (!p.mp && !search) || (p.down & WPAD_BUTTON_1)) { p.tr.rec = NULL; inputRecordEnd(); return false; }
	wz.t += dt; if ((wz.note -= dt) < 0) wz.msg = NULL;
	if (wz.step == WORK) {
		if (wz.shown) {
			wz.fit = calSolve(wz.turn, 6, wz.m, wz.r);
			SYS_Report("LL matrix %.4f %.4f %.4f / %.4f %.4f %.4f / %.4f %.4f %.4f fast %.4f %.4f %.4f fit %.2f\n", wz.m[0], wz.m[1], wz.m[2], wz.m[3], wz.m[4], wz.m[5], wz.m[6], wz.m[7], wz.m[8], wz.r[0], wz.r[1], wz.r[2], wz.fit);
			if (wz.fit < 7) { p.tr.calibrated3(wz.m, wz.r); go(SWING); } else { inputRecordEnd(); go(FAILED); }
		}
	} else if (wz.step >= RESULT) {
		if (p.down & WPAD_BUTTON_A) return false;
	} else if (p.tr.rests != wz.rests) { wz.rests = p.tr.rests; rested(); }

	const float half = 9 * tanf(19 * M_PI / 180);
	gfxCamera(v3(0, 0, 9), v3(0, 0, 0), 38); gfxFog(0, 0, {74, 44, 58, 255}); gfxBlend(B_NONE, true);
	Q view = rotX(.75f) * rotY(.5f); Xf at = {view, v3(0, half * .02f, 0)}; int k = wz.step - TURN;
	if (wz.step <= SWING) {
		box(at, v3(-1.6f, -.2f, -1.4f), v3(1.6f, -.15f, 1.4f), {120, 82, 62, 255});
		box(at, v3(-.62f, -.15f, -1.0f), v3(-.19f, .22f, 1.0f), {176, 44, 48, 255});
		box(at, v3(-.63f, -.09f, -.97f), v3(-.24f, .16f, 1.01f), {240, 232, 214, 255});
		float len = k >= 3 && k < 6 ? 2.2f : 4.5f, u = clampf(fmodf(wz.t, len) / len * 1.6f - .3f, 0, 1), s = u * u * (3 - 2 * u), h = sinf(M_PI * u); Q r = QID;
		if (k >= 0 && k < 6) r = qexp((k % 3 == 0 ? v3(0, 1, 0) : k % 3 == 1 ? v3(-1, 0, 0) : v3(0, 0, -1)) * (s * 2 * (float)M_PI));
		else if (k == 6) r = rotY(h * sinf(wz.t * 5) * 1.2f) * rotX(h * .7f);
		Xf x = {view * r, at.p + rot(view, v3(h * .7f, k >= 0 ? h * (k % 3 == 0 && k < 6 ? .05f : .8f) : 0, 0))}; drawRemote(x);
	}
	gfx2D();
	text(F_TITLE, 320, 22, 46, GOLD, 0, "%s", words[wz.step].title);
	text(F_TEXT, 320, 78, 23, WHITE, 0, "%s", words[wz.step].a); text(F_TEXT, 320, 104, 23, WHITE, 0, "%s", words[wz.step].b);
	if (wz.step == RESULT) {
		text(F_TEXT, 320, 120, 25, WHITE, 0, "After your swings the game's sword was off by this many degrees:");
		text(F_TITLE, 200, 170, 54, RED, 0, "%.1f", wz.was); text(F_TEXT, 200, 232, 23, WHITE, 0, "before");
		text(F_TITLE, 440, 170, 54, GREEN, 0, "%.1f", wz.now); text(F_TEXT, 440, 232, 23, WHITE, 0, "now");
		text(F_TEXT, 320, 300, 23, WHITE, 0, "Saved. You only have to do this once for this remote.");
	} else if (wz.step <= SWING) {
		if (wz.msg) { rect(20, 366, 600, 34, {26, 12, 18, 200}); text(F_TEXT, 320, 372, 22, RED, 0, "%s", wz.msg); }
		else text(F_TEXT, 320, 372, 22, p.tr.still ? GREEN : WHITE, 0, p.tr.still ? "lying still" : "moving");
	}
	rect(-120, 428, 880, 40, {26, 12, 18, 130});
	text(F_TEXT, 320, 435, 23, WHITE, 0, wz.step >= RESULT ? "A  back" : "1  cancel");
	wz.shown = true;
	return true;
}
