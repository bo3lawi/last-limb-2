/* The screens before a run of the gauntlet: into the arena, the weapon to begin with, renown, the book of boons, the best runs. Reached from the start screen, see mode.h. */
#include "info.h"
#include "gauntlet_ui.h"
#include "arena.h"
#include "armoury.h"
#include "sound.h"
#include "stage.h"
#include <stdio.h>
#include <string.h>

enum { PG_MAIN, PG_RENOWN, PG_BOOK, PG_BEST }; static int page, at_, cell_; static float flash; static bool two; static float clock_;
static GauntletSave &kept() { return profile.gauntlet; }
static void coinsOf(float x, float y, float size) { char s[16]; snprintf(s, sizeof s, "%d", kept().renown); uiPicMid("icons", "crown", x - size * .6f, y + size * .55f, size * 1.2f, size * 1.2f, {255, 226, 130, 255}); text(F_TITLE, x - size * 1.4f, y, size, {255, 226, 130, 255}, 1, "%s", s); }

/* ------------------------------------------------------------------ the arena with those who will go in */
static void behind(float dt) {
	static char where[24]; static int held[2] = {-2, -2}; static u32 worn; V3 eye, at; float fov, yaw; stageView("menu", dt, eye, at, fov);
	if (menuFresh() || strcmp(where, arena.name) || !stageOn(0) || worn != (u32)armourySerial()) { stageOff(-1); held[0] = held[1] = -2; snprintf(where, sizeof where, "%s", arena.name); worn = armourySerial(); }
	for (int i = 0; i < (two ? 2 : 1); i++) {
		const int s = 1 - i; Kit k; Look l; armouryKit(k, l, i); if (two) { l.cloth = i ? Col{44, 86, 160, 255} : Col{166, 42, 42, 255}; l.trousers = i ? Col{50, 58, 92, 255} : Col{92, 42, 44, 255}; } const Kit g = gauntletKit(s, k.build); if (held[i] == g.weapon) continue;
		held[i] = g.weapon; const float side = two ? (wide ? (i ? 1.75f : .75f) : (i ? 1.25f : .45f)) : wide ? .32f : .36f; V3 p = stageSpot(eye, at, two ? 3.7f : 3.4f, side, &yaw); stageCast(i, l, g, p, yaw - .30f, ST_REST);
	}
	stageDraw(dt, eye, at, fov); gfx2D();
}

/* ------------------------------------------------------------------ the first page */
static int openWeapons() { int n = 0; for (int i = 0; i < ARMS; i++) n += weaponOpen(armAt(i)); return n; }
static int known() { int n = 0; for (int i = 0; i < BOONS; i++) n += kept().known[i >> 5] >> (i & 31) & 1; return n; }
static int cheapest() { int c = 0; for (int i = 0; i < UPGRADES; i++) { const int p = upgradePrice(i); if (p && (!c || p < c)) c = p; } return c; }
static bool front(const Nav &nav) {
	char w[2][48], help[4][96]; MenuLine line[7]; int n = 0, what[7];
	auto add = [&](int id, const char *name, const char *icon, const char *h) { what[n] = id; line[n++] = {name, icon, h}; };
	const int far = kept().bestWave[two]; char goal[96];
	if (!far) snprintf(goal, sizeof goal, "Wave after wave, with gifts between them"); else if (far >= LAST) snprintf(goal, sizeof goal, "Your best: wave %d. How far do you get this time?", far); else snprintf(goal, sizeof goal, "Your best: wave %d. The Mad King waits in wave %d", far, LAST);
	add(0, "Into the arena", "swords", goal);
	for (int i = 0; i < (two ? 2 : 1); i++) {
		int id = kept().upgrades[UP_WEAPON + 1 - i]; if (!weaponOpen(id)) id = W_SWORD; if (two) snprintf(w[i], sizeof w[i], "%s: %s", i ? "Blue" : "Red", weapons[id].name); else snprintf(w[i], sizeof w[i], "%s", weapons[id].name);
		snprintf(help[i], sizeof help[i], "Left and right: another weapon. %d of %d are yours", openWeapons(), ARMS); add(1 + i, w[i], "axe", help[i]);
	}
	const int c = cheapest(); snprintf(help[2], sizeof help[2], c && kept().renown >= c ? "You have %d renown. That buys something" : c ? "You have %d renown, the next thing costs %d" : "You have %d renown, and everything there is", kept().renown, c); add(3, "Renown", "crown", help[2]);
	snprintf(help[3], sizeof help[3], "You have seen %d of %d", known(), BOONS); add(4, "Book of boons", "scroll", help[3]); add(5, "Best runs", "star", "Who got how far");
	if (menuFresh()) { static int runs = -1; if (runs >= 0 && kept().runs != runs) at_ = c && kept().renown >= c ? (two ? 3 : 2) : 0; runs = kept().runs; }      /* after a run that paid: here is what to do with it */
	static bool was; if (was != two) at_ = 0;
	was = two; if (at_ >= n) at_ = n - 1;
	if (what[at_] == 1 || what[at_] == 2) infoWeapon(gauntletKit(what[at_] == 2 ? 0 : 1, 1).weapon);
	menuList(two ? "Gauntlet for two" : "The Gauntlet", at_, line, n, nav);
	const int now = what[at_]; if (c && kept().renown >= c) { const int row = two ? 3 : 2; uiPicMid("icons", "crown", uiLeft() + 8 + 262, 134 + row * (two ? 45 : 50) + 18, 30, 30, {255, 226, 130, (u8)(150 + 100 * sinf(clock_ * 4))}); }
	/* the weapon large, where it is chosen */
	const int s = now == 2 ? 0 : 1, id = gauntletKit(s, 1).weapon; if (now == 1 || now == 2) {
		const float bw = wide ? 300 : 262, x = uiRight() - bw - 4, y = 252; uiNine("paper", x, y, bw, 148, 24); uiWeapon(id, x + bw / 2 - 74, y + 10, 148); fitText(F_TITLE, x + bw / 2, y + 74, 28, bw - 50, INKRED, 0, weapons[id].name); uiWrap(F_TEXT, x + bw / 2, y + 104, 19, bw - 40, INK, 0, weapons[id].desc, .95f);
		uiPicMid("buttons", "arrow_left", x + 20, y + 44, 30, 30); uiPicMid("buttons", "arrow_right", x + bw - 20, y + 44, 30, 30);
	}
	if (nav.back) return false;
	if ((now == 1 || now == 2) && (nav.dx || nav.ok)) { const int d = nav.dx < 0 ? -1 : 1; int k = id; do k = armAt((armOf(k) + d + ARMS) % ARMS); while (!weaponOpen(k)); kept().upgrades[UP_WEAPON + s] = k; play(k == id ? U_DENIED : S_DRAW, .7f); return true; }
	if (!nav.ok) return true;
	play(U_OK);
	switch (now) { case 0: modeStart(gauntlet, menuPad[0], menuPad[1]); break; case 3: page = PG_RENOWN; break; case 4: page = PG_BOOK; break; case 5: page = PG_BEST; break; }
	return true;
}

/* ------------------------------------------------------------------ renown: twelve things for good */
static void renownPage(const Nav &nav) {
	const int cols = 4, rows = UPGRADES / cols; const float gap = 10, w = wide ? 164 : 138, h = 92, x0 = 320 - (cols * w + (cols - 1) * gap) / 2, y0 = 74; dim(.45f); text(F_TITLE, x0 + 2, 14, 44, GOOD, -1, "Renown"); coinsOf(x0 + cols * w + (cols - 1) * gap, 18, 36);
	if (nav.dx) { cell_ = cell_ / cols * cols + (cell_ % cols + nav.dx + cols) % cols; play(U_MOVE, .6f); } if (nav.dy) { cell_ = (cell_ + nav.dy * cols + UPGRADES) % UPGRADES; play(U_MOVE, .6f); }
	for (int i = 0; i < UPGRADES; i++) {
		const Upgrade &u = upgrades[i]; const int l = upgradeLevel(i), price = upgradePrice(i); const bool on = i == cell_, can = price && kept().renown >= price; const float x = x0 + i % cols * (w + gap), y = y0 + i / cols * (h + gap);
		if (on) uiGlow(x + 3, y + 3, w - 6, h - 6, flash > 0 ? Col{255, 250, 220, 255} : Col{255, 190, 90, 220});
		uiNine("panel", x, y, w, h, 20, on || can || !price ? Col{255, 255, 255, 255} : Col{190, 180, 180, 255});
		uiPicMid("icons", u.icon, x + 34, y + 34, 42, 42, l == u.most ? Col{255, 206, 90, 255} : can ? Col{255, 236, 210, 255} : Col{190, 170, 160, 255});
		if (price) text(F_TITLE, x + w - 14, y + 12, 27, can ? GOOD : Col{220, 130, 110, 255}, 1, "%d", price); else uiPicMid("buttons", "done", x + w - 28, y + 28, 32, 32);
		for (int k = 0; k < u.most; k++) { rect(x + w - 18 - (u.most - 1 - k) * 15, y + 45, 11, 8, {20, 9, 13, 220}); if (k < l) rect(x + w - 16 - (u.most - 1 - k) * 15, y + 47, 7, 4, {255, 206, 90, 255}); }
		fitText(F_TEXT, x + w / 2, y + 61, 20, w - 18, on ? GOOD : WHITE, 0, u.name);
	}
	const Upgrade &u = upgrades[cell_]; const int price = upgradePrice(cell_); const float y = y0 + rows * (h + gap) + 2; rect(-120, y, 880, 56, {20, 9, 13, 175}); fitText(F_TEXT, 320, y + 5, 24, 560, WHITE, 0, u.text); char t[64];
	if (!price) snprintf(t, sizeof t, "You have it all"); else if (kept().renown < price) snprintf(t, sizeof t, "Level %d of %d. You need %d more renown", upgradeLevel(cell_) + 1, u.most, price - kept().renown); else snprintf(t, sizeof t, "Level %d of %d for %d renown", upgradeLevel(cell_) + 1, u.most, price);
	fitText(F_TEXT, 320, y + 31, 21, 560, price && kept().renown >= price ? GOOD : DIM, 0, t); menuFoot("stick_any Choose   a Buy   b Back");
	if (nav.ok) { if (upgradeBuy(cell_)) { play(U_BUY); play(U_UNLOCK, .8f); flash = .5f; } else play(U_DENIED); }
	if (nav.back) { page = PG_MAIN; play(U_BACK); }
}

/* ------------------------------------------------------------------ the book: every boon there is, and which have been seen */
static void bookPage(const Nav &nav) {
	/* a column for each family, below them duets and curses */
	dim(.45f); static int col, row; if (nav.dx || nav.dy) play(U_MOVE, .6f);
	const int COLS = 12; const float step = wide ? 54 : 46, x0 = 320 - (COLS - 1) * step / 2, y0 = 108, down = 37; if (nav.dx) col = (col + nav.dx + COLS) % COLS; if (nav.dy) row = (row + nav.dy + 8) % 8;
	auto idOf = [&](int c, int r) { return r < 6 ? c * 6 + r : c >= 2 && c < 10 ? (r == 6 ? D_STEAM : C_GLASS) + c - 2 : -1; };
	if (idOf(col, row) < 0) col = col < 2 ? (nav.dx < 0 ? 9 : 2) : (nav.dx > 0 ? 2 : 9);
	char t[128]; text(F_TITLE, uiLeft() + 6, 12, 42, GOOD, -1, "Book of boons"); snprintf(t, sizeof t, "%d of %d", known(), BOONS); text(F_TITLE, uiRight() - 6, 20, 32, WHITE, 1, "%s", t);
	rect(x0 - step / 2, y0 - 20, step * COLS, down * 6 + 3, {20, 9, 13, 150}); rect(x0 + step * 1.5f, y0 + 6 * down - 15, step * 8, down * 2 - 1, {60, 20, 50, 150}); for (int c = 0; c < COLS; c++) uiPicMid("icons", families[c].icon, x0 + c * step, y0 - 38, 30, 30, families[c].tint);
	for (int r = 0; r < 8; r++) for (int c = 0; c < COLS; c++) {
		const int id = idOf(c, r); if (id < 0) continue;
		const bool seen = kept().known[id >> 5] >> (id & 31) & 1, on = c == col && r == row; const float x = x0 + c * step, y = y0 + r * down + (r > 5 ? 4 : 0); if (on) uiGlow(x - 17, y - 17, 34, 34); if (seen) signOf(id, x, y, on ? 38 : 32); else text(F_TITLE, x, y - 14, 25, {255, 236, 210, 110}, 0, "?");
	}
	const int id = idOf(col, row); const Boon &b = boons[id]; const bool seen = kept().known[id >> 5] >> (id & 31) & 1; rect(-120, 392, 880, 48, {20, 9, 13, 175});
	if (!seen) { snprintf(t, sizeof t, "Not found yet.  %s", families[b.family].name); fitText(F_TEXT, 320, 404, 23, 580, DIM, 0, t); }
	else { const float a = textW(F_TITLE, 27, b.name) + 16; boonText(t, sizeof t, id, 1); for (char *q = t; *q; q++) if (*q == '\n') *q = ' '; const float w = fminf(uiRight() - uiLeft() - a - 8, textW(F_TEXT, 22, t)), x = 320 - (a + w) / 2; text(F_TITLE, x, 401, 27, rankTint[b.rank], -1, "%s", b.name); fitText(F_TEXT, x + a, 405, 22, w, WHITE, -1, t); }
	menuFoot("stick_any Choose   b Back"); if (nav.back) { page = PG_MAIN; play(U_BACK); }
}

static void bestPage(const Nav &nav) {
	dim(.40f); const float w = wide ? 340 : 280, gap = 14;
	fitText(F_TITLE, 320, 16, 44, 560, GOOD, 0, "Best runs");
	for (int t = 0; t < 2; t++) {
		const float x = t ? 320 + gap / 2 : 320 - gap / 2 - w, y = 84; uiNine("paper", x, y, w, 236, 26); text(F_TITLE, x + w / 2, y + 16, 32, INKRED, 0, t ? "Together" : "Alone");
		for (int i = 0; i < 3; i++) {
			const u8 *b = kept().top[t][i]; const u32 pts = (u32)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3]; const float ry = y + 62 + i * 54; if (!pts) { text(F_TEXT, x + 26, ry + 8, 23, {61, 33, 23, 120}, -1, "%d.  nobody yet", i + 1); continue; }
			text(F_TITLE, x + 26, ry - 2, 31, INK, -1, "%u", (unsigned)pts); text(F_TITLE, x + w - 26, ry, 27, INKRED, 1, "Wave %d", b[4]); char s[64]; snprintf(s, sizeof s, "%s, %d min, %d down", choosable(b[5]) ? weapons[b[5]].name : "", b[6], b[7] * 4); fitText(F_TEXT, x + 26, ry + 27, 19, w - 52, INK, -1, s);
		}
	}
	char s[80]; rect(-120, 344, 880, 62, {20, 9, 13, 150}); { const int c = kept().upgrades[UP_CROWNS]; if (c) snprintf(s, sizeof s, c == 1 ? "Runs: %d    Enemies down: %d    Crowns: 1" : "Runs: %d    Enemies down: %d    Crowns: %d", kept().runs, (int)kept().kills, c); else snprintf(s, sizeof s, "Runs: %d    Enemies down: %d", kept().runs, (int)kept().kills); } fitText(F_TITLE, 320, 350, 30, 560, WHITE, 0, s); snprintf(s, sizeof s, "Furthest wave: %d alone, %d together", kept().bestWave[0], kept().bestWave[1]); fitText(F_TEXT, 320, 382, 21, 560, DIM, 0, s);
	menuFoot("b Back"); if (nav.back || nav.ok) { page = PG_MAIN; play(U_BACK); }
}

bool gauntletMenu(const Nav &nav, float dt) {
	two = menuPad[1] >= 0; clock_ += dt; flash = fmaxf(0, flash - dt); if (menuFresh()) page = PG_MAIN;
#ifdef LL_PAGE
	if (menuFresh()) page = LL_PAGE;
#endif
	behind(dt);
	switch (page) { case PG_MAIN: return front(nav); case PG_RENOWN: renownPage(nav); break; case PG_BOOK: bookPage(nav); break; case PG_BEST: bestPage(nav); break; }
	return true;
}
