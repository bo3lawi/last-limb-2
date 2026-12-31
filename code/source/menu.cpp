#include "menu.h"
#include "info.h"
#include "save.h"
#include "arena.h"
#include "armoury.h"
#include "campaign.h"
#include "fight.h"
#include "mode.h"
#include "options.h"
#include "profile.h"
#include "sound.h"
#include "stage.h"
#include "ui.h"
#include "wizard.h"
#include <wiiuse/wpad.h>
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ moving about */
Nav navRead(float dt) {
	static int hx, hy, was = -1; static float wait;
	Nav n = {-1, 0, 0, false, false, false}; int x = 0, y = 0, who = -1;
	for (int i = 0; i < 4; i++) {
		const Pad &p = pads[i]; if (!p.conn) continue;
		if (p.down & (WPAD_BUTTON_A | WPAD_BUTTON_B)) { n.pad = i; n.ok = p.down & WPAD_BUTTON_A; n.back = !n.ok; }
		if (p.down & WPAD_BUTTON_HOME) n.home = true;
		/* the stick lets go later than it takes hold, so it does not flutter */
		float lim = was == i && (hx || hy) ? .35f : .6f; int a = 0, b = 0;
		if (fabsf(p.ny) > lim && fabsf(p.ny) >= fabsf(p.nx)) b = p.ny > 0 ? -1 : 1; else if (fabsf(p.nx) > lim) a = p.nx > 0 ? 1 : -1;
		if (p.held & WPAD_BUTTON_UP) b = -1; else if (p.held & WPAD_BUTTON_DOWN) b = 1; else if (p.held & WPAD_BUTTON_LEFT) a = -1; else if (p.held & WPAD_BUTTON_RIGHT) a = 1;
		if ((a || b) && who < 0) { x = a; y = b; who = i; }
	}
	if (x != hx || y != hy) { hx = x; hy = y; was = who; wait = .42f; n.dx = x; n.dy = y; }
	else if ((x || y) && (wait -= dt) < 0) { wait = .14f; n.dx = x; n.dy = y; }
	if (n.pad < 0 && (n.dx || n.dy)) n.pad = who;
	return n;
}
void menuMove(int &at, int n, const Nav &v) { if (!v.dy) return; at = (at + v.dy + n) % n; play(U_MOVE); }

/* ------------------------------------------------------------------ drawing */
void fitText(Font f, float x, float y, float size, float maxw, Col c, int al, const char *s) { if (!s) return; float w = textW(f, size, s); text(f, x, y, w > maxw ? size * maxw / w : size, c, al, "%s", s); }
void menuItem(float x, float y, float w, bool on, const char *name, const char *right, bool dim) {
	if (on) { rect(x, y, w, 30, {176, 44, 48, 210}); rect(x, y, 4, 30, GOOD); }
	Col c = on ? GOOD : dim ? DIM : WHITE; float r = right ? textW(F_TEXT, 21, right) + 14 : 0;
	fitText(F_TITLE, x + 14, y + 1, 28, w - 26 - r, c, -1, name);
	if (right) text(F_TEXT, x + w - 10, y + 4, 21, c, 1, "%s", right);
}
void menuFoot(const char *s) {
	bool any = false; for (auto &p : pads) any |= p.conn;
	if (any && infoOffered()) { static char all[160]; snprintf(all, sizeof all, "%s   1 Info", s); uiKeys(all); } else if (any) uiKeys(s); else { rect(-120, 438, 880, 42, {20, 9, 13, 170}); text(F_TEXT, 320, 446, 23, BAD, 0, "Remote lost. Press any button on it"); }
}
static void grad(float x0, float x1, u8 a0, u8 a1) {
	const Col a = {14, 6, 10, a0}, b = {14, 6, 10, a1}; gfxBlend(B_ALPHA, false, false); quad4(v3(x0, 0, 0), a, v3(x1, 0, 0), b, v3(x1, 480, 0), b, v3(x0, 480, 0), a);
}
void menuShade(float x, float w, u8 a) { grad(x - 60, x, 0, a); grad(x, x + w, a, a); grad(x + w, x + w + 110, a, 0); }
/* one line: big calm writing, the chosen one on iron. The writing stays where it is and as large as it is */
static void entry(float x, float y, float w, bool on, const char *name, const char *icon, float size) {
	if (on) uiButton(x - 8, y - 4, w, true, NULL);
	const float pic = on ? 28 : 24; uiPicMid("icons", icon, x + 28, y + 18, pic, pic, on ? GOOD : Col{255, 236, 210, 170}); fitText(F_TITLE, x + 47, y + 19 - size * .56f, size, w - 84, on ? GOOD : WHITE, -1, name);
}
/* the player as he goes about now, in front of the camera of the menu */
static float opening = -1;                                         /* seconds since the start screen came for the first time; the camera comes down to him from above the gate */
static const float OPEN = 2.6f;
static float opened(float a, float b) { const float x = opening < 0 ? 0 : clampf((opening - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static void knightHere(float dt, float far, float side) {
	V3 eye, at; float fov, yaw; stageView("menu", dt, eye, at, fov); static u32 worn; static char where[24];
	if (!stageOn(0) || menuFresh() || worn != armourySerial() || strcmp(where, arena.name)) {
		Kit k; Look l; armouryKit(k, l); V3 p = stageSpot(eye, at, far, side, &yaw); stageOff(-1); stageCast(0, l, k, p, yaw - .30f, ST_REST); worn = armourySerial(); strcpy(where, arena.name);
	}
	if (const float k = 1 - opened(.5f, OPEN); k > 0) { V3 e, a; float f; stageView("intro", 0, e, a, f); eye = lerp(eye, e, k); at = lerp(at, a, k); fov = lerpf(fov, f, k); }
	stageDraw(dt, eye, at, fov); gfx2D();
}
void menuStage(float dt) { knightHere(dt, 3.3f, wide ? 1.15f : .85f); }

/* ------------------------------------------------------------------ start */
static void logo(float x, float y, float w) { uiPic("logo", NULL, x, y, w, w / 2); }
static void titleOpen(float dt);
void bootDraw(float t, float dt) {
	menuStage(dt); rect(-120, 0, 880, 480, {14, 6, 10, 130}); bool conn = false; for (auto &p : pads) conn |= p.conn;
	const float in = clampf(t * 2, 0, 1); uiGlow(320 - 190, 96, 380, 180, {20, 6, 10, 200}); logo(320 - 210 - 30 * (1 - in), 76 - 15 * (1 - in), 420 + 60 * (1 - in)); if (t < 1) return;       /* a remote that is on already needs no invitation */
	const u8 a = (u8)(180 + 75 * sinf(t * 3)); rect(-120, 322, 880, 44, {20, 9, 13, 150}); text(F_TEXT, 320, 330, 26, {255, 246, 232, a}, 0, conn ? "Looking for Motion Plus..." : "Press any button on your remote"); uiKeys("home Quit");
}
bool titleReady() { return opening > OPEN; }
/* the first seconds of the start screen: the drum, the name, the camera flies down to the knight. Any button ends it */
static void titleOpen(float dt) {
#if defined LL_WALK && !defined LL_OPENING   /* lists of presses do not count on it */
	opening = OPEN + 1;
#endif
	if (opening > OPEN) return; const float was = opening; if (opening < 0) opening = 0; else opening += dt;
	bool any = false; for (auto &p : pads) any |= p.conn && p.down; if (any) opening = OPEN + 1;
	auto now = [&](float t) { return was < t && opening >= t; };
	if (was < 0) { play(S_DRUM, .9f); crowdLevel(.8f); } if (now(.25f)) announce(SAY_WELCOME, 1); if (now(.5f)) play(S_WHOOSH_BIG, .5f, .7f); if (now(.9f)) play(S_CHEER, .7f); if (opening > OPEN) { play(S_DRUM, .7f, .85f); crowdLevel(.15f); }
}
void askDraw(int at, float dt) {
	titleOpen(dt); menuStage(dt); const float in = opened(1.3f, OPEN), z = lerpf(420, 260, opened(.9f, 2.1f)); logo(320 - z * .5f, lerpf(76, 14, opened(.9f, 2.1f)), z); if (in < 1) { uiNine("paper", 130, 150 + 340 * (1 - in), 380, 236, 30); return; }
	uiNine("paper", 130, 150, 380, 236, 30);
	text(F_TITLE, 320, 172, 38, INKRED, 0, "First time here?"); uiWrap(F_TEXT, 320, 220, 23, 320, INK, 0, "The sword does what your hand does. Old Gristle can show you how to use it.");
	uiButton(150, 282, 340, at == 0, "Teach me", "2 minutes"); uiButton(150, 328, 340, at == 1, "I can fight already"); menuFoot("stick_any Choose   a Go");
}
void titleDraw(int at, float dt) {
	titleOpen(dt); menuStage(dt); const float L = uiLeft() + 8, in = opened(1.5f, OPEN);
	if (in < 1) { const float k = opened(.9f, 2.1f), z = lerpf(420, 262, k); if (in > 0) menuShade(-120, L + 120 + 250, (u8)(170 * in)); logo(lerpf(320 - 210, L - 8, k), lerpf(76, 2, k), z); if (in <= 0) return; } else { menuShade(-120, L + 120 + 250); logo(L - 8, 2, 262); }
	static const MenuLine line[T_COUNT] = {
		{"Story", "crown", NULL, "The road from your village to the king, on a map: fights, people to talk to, and choices that are remembered.", "The fights get harder with every step. Spend your gold in the Armoury between them. Stars open more roads.", "It began with a tax on turnips."},
		{"Arena", "wolf", "Wave after wave of them", "Two ways: the Gauntlet with gifts after each wave, and the Brawl, where nobody gives you anything.", "Keep moving, and never let them stand behind you.", "The sand is changed on Sundays. Mostly."},
		{"Duel", "swords", "One against one: the computer or a friend", "You choose the opponent, the weapon, the rounds and the arena.", "The best place to learn one weapon well. With a friend each of you needs a remote.", "They call it a matter of honour. It is usually about a chair."},
		{"Together", "chain", "Two against all of them", "Story, Gauntlet or Brawl with a friend, half the screen each.", "Stand back to back and do not swing at each other's side.", "Friendship is counting to two."},
		{"Challenges", "star", "Short games for a steady hand", "Nine short games with medals. Every new medal pays gold.", "The quickest gold there is. Press 1 on a game to read how it is won.", "The crown medal is real. The crown is not."},
		{"Armoury", "helmet", "Weapons, shields, armour and a good hat", "Everything you wear and carry, in the story, in the arena and in duels.", "Match your weapon with a shield and a build. Plus lets you try it on a volunteer.", "The smith does not give credit. He used to."},
		{"Training", "scroll", "Learn, and try things out", "Lessons for the first steps and for the more difficult moves, and a place to practise.", "Two minutes of First steps save an hour of dying.", "Old Gristle has taught for forty years. Some of them lived."},
		{"Options", "anvil", "Sound, blood, camera, remotes, controls", "Sound, blood, hints, camera, the remotes and a page with all the controls.", "If the sword drifts, open Remotes here.", NULL}};
	for (int i = 0; i < T_COUNT; i++) entry(L - 380 * (1 - opened(1.5f + i * .05f, OPEN - .35f + i * .05f)), 131 + i * 31, 262, i == at, line[i].name, line[i].icon, 27);
	bool mp = false; for (auto &p : pads) mp |= p.mp;
	if (!mp) { rect(-120, 0, 880, 30, {90, 20, 20, 170}); text(F_TEXT, 320, 4, 21, WHITE, 0, "No Motion Plus: the sword only tilts. Options, Remotes helps"); }
	else if (saveWhere() == SAVE_NOWHERE) { rect(-120, 0, 880, 30, {90, 20, 20, 170}); text(F_TEXT, 320, 4, 21, WHITE, 0, "No SD card or USB stick: nothing is saved"); }
	char gold[24]; snprintf(gold, sizeof gold, "%u", (unsigned)profile.gold); const float R = uiRight(); uiPic("things", "coin", R - 34, 14, 32, 32); text(F_TITLE, R - 38, 15, 28, GOOD, 1, "%s", gold);
	rect(-120, 412, 880, 28, {20, 9, 13, 150}); fitText(F_TEXT, 320, 415, 22, 580, WHITE, 0, at == T_CAMPAIGN ? campaignNote() : line[at].help);
	{ const MenuLine &l = line[at]; infoOffer(l.name, l.special, l.use, l.lore, "icons", l.icon); }
	menuFoot("stick_any Choose   a Go   home Quit");
}
void menuList(const char *title, int &at, const MenuLine *line, int n, const Nav &nav, const char *foot) {
	menuMove(at, n, nav); const float L = uiLeft() + 8; menuShade(-120, L + 120 + 250); text(F_TITLE, L + 6, 40, 52, GOOD, -1, "%s", title);
	const float step = n > 5 ? 45 : 50; for (int i = 0; i < n; i++) entry(L, 134 + i * step, 272, i == at, line[i].name, line[i].icon, 32);
	rect(-120, 412, 880, 28, {20, 9, 13, 150}); fitText(F_TEXT, 320, 415, 22, 580, WHITE, 0, line[at].help);
	{ const MenuLine &l = line[at]; if (l.special) infoOffer(l.name, l.special, l.use, l.lore, "icons", l.icon); }
	menuFoot(foot ? foot : "stick_any Choose   a Go   b Back");
}
static const Col RED = {255, 128, 112, 255}, BLUE = {140, 186, 255, 255};
void joinDraw(int first, float dt) {
	menuStage(dt); rect(-120, 0, 880, 480, {14, 6, 10, 120}); text(F_TITLE, 320, 34, 52, GOOD, 0, "Two players"); int on = 0; for (auto &p : pads) on += p.conn;
	text(F_TEXT, 320, 94, 24, WHITE, 0, first < 0 ? "Press A on your remote. The first one is red" : on < 2 ? "Wake the second remote with any button, then press A on it" : "Now press A on the second remote");
	for (int i = 0; i < 2; i++) {
		const float x = i ? 340 : 60; const bool in = !i && first >= 0, next = i ? first >= 0 : first < 0;
		if (next) uiGlow(x + 4, 150, 232, 200, {255, 190, 90, 150});
		uiNine("panel", x, 146, 240, 208, 28); uiPicMid("signs", i ? "eagle" : "lion", x + 120, 206, 84, 84, i ? Col{90, 140, 230, 255} : Col{220, 70, 60, 255});
		text(F_TITLE, x + 120, 244, 38, i ? BLUE : RED, 0, i ? "Blue" : "Red"); text(F_TEXT, x + 120, 288, 20, DIM, 0, i ? "Right half of the picture" : "Left half of the picture");
		if (in) { text(F_TITLE, x + 120, 310, 30, WHITE, 0, "Ready"); if (!pads[first].mp) text(F_TEXT, x + 120, 362, 20, BAD, 0, "No Motion Plus found"); } else if (next) { text(F_TEXT, x + 122, 314, 24, WHITE, 1, "Press"); uiPicMid("buttons", "a", x + 146, 327, 32, 32); }
	}
	menuFoot("a Join   b Back");
}
void pauseDraw(int at, bool eyes) {
	gfx2D(); rect(-120, 0, 880, 480, {14, 6, 10, 140}); uiNine("panel", 150, 36, 340, 364, 30); text(F_TITLE, 320, 50, 46, GOOD, 0, "Pause");
	const bool lesson = !mode && game.mode == G_TUTOR; const char *name[P_COUNT] = {"Continue", lesson || mode ? "Start over" : "New opponent", "Camera", "Photo", "Options", "Leave"}, *icon[P_COUNT] = {"swords", "hourglass", "eye", "scroll", "anvil", "boot"};
	for (int i = 0; i < P_COUNT; i++) uiButton(170, 106 + i * 46, 300, i == at, name[i], i == P_CAMERA ? eyes ? "Eyes" : "Behind" : NULL, false, icon[i]);
	if (mode && mode->paused) mode->paused();
	else if (game.mode == G_OPEN && !game.coop) { /* a second remote as the left hand */
		int l = -1; for (int i = 0; i < 4; i++) if (pads[i].conn && pads[i].mp && i != game.side[1].pad) l = i;
		if (l >= 0) uiKeys(game.side[1].left == l ? "Second remote:   plus Stop using it as your left hand" : "Second remote:   plus Use it as your left hand", 408);
	}
	menuFoot("stick_any Choose   a Go   b Continue   minus Controls   2 Photo");
}

/* ------------------------------------------------------------------ remote check */
void remotesDraw() {
	const float step = 151, box = 146, left = 320 - 1.5f * step, room = box - 26;
	gfx2D(); for (int i = 0; i < 4; i++) uiNine("panel", left + i * step - box / 2, 108, box, 314, 20, {255, 255, 255, (u8)(pads[i].conn ? 255 : 150)});
	gfxCamera(v3(0, 0, 9), v3(0, 0, 0), 38); gfxFog(0, 0, FOG_COL); gfxBlend(B_NONE, true);
	float half = 9 * tanf(19 * M_PI / 180), k = half / 240;           /* world units per screen unit */
	for (int i = 0; i < 4; i++) {
		if (!pads[i].conn) continue;
		float cx = (left + i * step - 320) * k, cy = (240 - 232) * k;
		Xf x = {pads[i].q, v3(cx, cy, 0)}; Q tilt = rotX(.45f); x.q = tilt * x.q;
		drawRemote(x);
	}
	gfx2D();
	text(F_TITLE, 320, 18, 52, GOOD, 0, "Remotes");
	text(F_TEXT, 320, 76, 24, WHITE, 0, "Turn each remote. The picture should follow your hand.");
	const Col faint = {255, 236, 210, 170}; char s[64];
	for (int i = 0; i < 4; i++) {
		Pad &p = pads[i]; const float x = left + i * step; float y = 118;
		auto row = [&](float size, Col c, const char *w) { fitText(F_TEXT, x, y, size, room, c, 0, w); y += size + 1; };
		text(F_TITLE, x, y, 30, p.conn ? WHITE : DIM, 0, "Remote %d", i + 1); y += 34;
		if (!p.conn) { y = 246; row(21, faint, "Not connected"); row(19, faint, "Press any button"); continue; }
		row(20, p.mp ? GREEN : p.searching ? WHITE : BAD, p.mp ? "Motion Plus: yes" : p.searching ? "Looking..." : "Motion Plus: no");
		y = 290; if (p.mp) row(20, !p.calibrated ? GOOD : p.guided > 0 ? GREEN : WHITE, !p.calibrated ? "Lay it still" : p.guided > 0 ? "Calibrated" : "Not calibrated");
		row(20, p.nunchuk ? GREEN : DIM, p.nunchuk ? "Nunchuk: yes" : "Nunchuk: no");
		if (p.nunchuk) { snprintf(s, sizeof s, "Stick %.1f %.1f %s%s", p.nx, p.ny, p.nbtn & 1 ? "Z" : "", p.nbtn & 2 ? "C" : ""); row(18, WHITE, s); }
		/* numbers for reports back: speed of both, learned corrections in percent, drift */
		y = 356; snprintf(s, sizeof s, p.nunchuk ? "Turn %.0f/s   Nun %.0f/s" : "Turn %.0f/s", p.rateMp, p.rateNc); row(16, faint, s);
		if (!p.mp) continue;
		const float *g = p.tr.gain; snprintf(s, sizeof s, "%+.0f %+.0f %+.0f / %+.0f %+.0f %+.0f", g[0] * 100 - 100, g[1] * 100 - 100, g[2] * 100 - 100, g[3] * 100 - 100, g[4] * 100 - 100, g[5] * 100 - 100); row(16, faint, s);
		snprintf(s, sizeof s, "Drift %.1f   Every %.1f ms", p.drift, p.tr.per * 1000); row(16, faint, s);
	}
	menuFoot(useBar ? "plus Calibrate   minus Sensor bar: on   2 Find Motion Plus   b Back" : "plus Calibrate   minus Sensor bar: off   2 Find Motion Plus   b Back");
}
