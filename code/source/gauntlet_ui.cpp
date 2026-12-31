/* What is seen of the gauntlet: cards, the pedlar, doors, the bill, light of the boons in the world. The rules are in gauntlet.cpp, the screens before a run in gauntlet_menu.cpp. */
#include "gauntlet_ui.h"
#include "kin.h"
#include "bosses.h"
#include "hud.h"
#include "encounter.h"
#include "fx.h"
#include "input.h"
#include "mesh.h"
#include "sound.h"
#include "style.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

float softly(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }
Col thin(Col c, float a) { c.a = (u8)(c.a * clampf(a, 0, 1)); return c; }
void dim(float a) { rect(-140, -10, 920, 500, {14, 7, 11, (u8)(255 * clampf(a, 0, 1))}); }
static const Col RED = {255, 128, 112, 255}, BLUE = {140, 186, 255, 255};
const Col rankTint[4] = {{226, 214, 196, 255}, {130, 190, 255, 255}, {214, 150, 255, 255}, {255, 206, 90, 255}}; const char *const rankWord[4] = {"Common", "Rare", "Epic", "Legendary"};
static float t_;                                  /* seconds, for everything that beats */
static float beat(float speed) { return .5f + .5f * sinf(t_ * speed); }
static const char *sides(int pad) { return pad >= 0 && pads[pad].nunchuk ? "stick_any" : "pad_sides"; }
static const char *updown(int pad) { return pad >= 0 && pads[pad].nunchuk ? "stick_any" : "pad_updown"; }

/* ------------------------------------------------------------------ parts of all screens */
void signOf(int id, float x, float y, float size, float a) { const Boon &b = boons[id]; if (uiHas("icons", b.icon)) uiPicMid("icons", b.icon, x, y, size, size, thin(families[b.family].tint, a)); else uiPicMid("things", b.icon, x, y, size, size, {255, 255, 255, (u8)(255 * a)}); }
static void amount(const char *icon, Col c, int n, float x, float y, float size) {     /* right-aligned: 124 and a coin */
	char s[16]; snprintf(s, sizeof s, "%d", n); uiPicMid("icons", icon, x - size * .55f, y + size * .56f, size * 1.15f, size * 1.15f, c); text(F_TITLE, x - size * 1.25f, y, size, c, 1, "%s", s);
}
static const Col COINS = {255, 206, 90, 255};
/* what somebody carries: icons in a row, a number where he has more than one level */
void carried(int s, float x0, float x1, float y, float size) {
	const Bag &B = bags[s]; int n = B.n + (B.hearts > 0); if (!n) return;
	const float step = fminf(size + 6, (x1 - x0 - size) / fmaxf(1, n - 1)), w = step * (n - 1) + size; float x = (x0 + x1 - w) / 2 + size / 2; rect(x - size / 2 - 8, y - 4, w + 16, size + 8, {20, 9, 13, 140});
	if (B.hearts > 0) { uiPicMid("icons", "heart", x, y + size / 2, size, size, {255, 130, 150, 255}); if (B.hearts > 1) text(F_TEXT, x + size * .5f, y + size - 17, 18, WHITE, 1, "%d", B.hearts); x += step; }
	for (int i = 0; i < B.n; i++, x += step) { const int id = B.order[i]; signOf(id, x, y + size / 2, size); if (B.level[id] > 1) text(F_TEXT, x + size * .52f, y + size - 17, 18, WHITE, 1, "%d", B.level[id]); }
}
static void heading(const char *s, const char *sub = NULL, Col c = GOOD) { fitText(F_TITLE, 320, 16, 42, halfW * 2 - 60, c, 0, s); if (sub) fitText(F_TEXT, 320, 60, 22, halfW * 2 - 50, WHITE, 0, sub); }
static void waiting(int s) { if (!run.each[1 - s].done) fitText(F_TEXT, 320, 446, 21, halfW * 2 - 40, DIM, 0, s == 1 ? "Blue is still choosing" : "Red is still choosing"); }
/* for each of the two in his half, or for one over the whole picture */
static void each(void (*page)(int s)) {
	if (players() == 1) { page(1); return; }
	gfxView(0, 2); gfx2D(); page(1); gfxView(1, 2); gfx2D(); page(0); gfxView(0, 1); gfx2D(); rect(318.5f, 0, 3, 480, {16, 7, 11, 255});
}

/* ------------------------------------------------------------------ cards */
void boonCard(int id, int level, float x, float y, float w, bool on) {
	const Boon &b = boons[id]; const float k = w / 256; char t[128]; boonText(t, sizeof t, id, level); if (on && b.rank == R_LEGENDARY) uiGlow(x - 2, y - 2, w + 4, 384 * k + 4, {255, 170, 50, (u8)(90 + 80 * beat(5))});
	uiCard(b.family == FA_CURSE ? R_EPIC : b.rank, x, y, w, on, b.icon, families[b.family].tint, b.name, t);
	if (b.family == FA_DUO) for (int i = 0; i < 2; i++) { const FamilyInfo &f = families[duetPairs[id - D_STEAM][i]]; uiPicMid("icons", f.icon, x + (i ? 206 : 50) * k, y + 62 * k, 46 * k, 46 * k, f.tint); }
	else if (b.most > 1) for (int i = 0; i < b.most; i++) { const float px = x + 128 * k + (i - (b.most - 1) * .5f) * 20 * k; rect(px - 7 * k, y + 341 * k, 14 * k, 9 * k, INK); if (i < level) rect(px - 5 * k, y + 343 * k, 10 * k, 5 * k, i == level - 1 ? Col{255, 190, 60, 255} : Col{190, 110, 50, 255}); }
}
/* what a card belongs to: "Rare   Fire   level 2 of 3" */
static void about(int id, int level, float y, float size) {
	const Boon &b = boons[id]; char f[64];
	if (b.family == FA_DUO) snprintf(f, sizeof f, "Duet of %s and %s", families[duetPairs[id - D_STEAM][0]].name, families[duetPairs[id - D_STEAM][1]].name); else if (b.family == FA_CURSE) snprintf(f, sizeof f, "An offer with a price");
	else if (b.most > 1 && level > 1) snprintf(f, sizeof f, "%s, level %d of %d", families[b.family].name, level, b.most); else snprintf(f, sizeof f, "%s", families[b.family].name);
	const float a = textW(F_TEXT, size, rankWord[b.rank]) + 14, w = a + textW(F_TEXT, size, f), k = fminf(1, (halfW * 2 - 30) / w); const float x = 320 - w * k / 2; if (b.family == FA_DUO || b.family == FA_CURSE) { fitText(F_TEXT, 320, y, size, halfW * 2 - 30, rankTint[b.rank], 0, f); return; }
	text(F_TEXT, x, y, size * k, rankTint[b.rank], -1, "%s", rankWord[b.rank]); text(F_TEXT, x + a * k, y, size * k, families[b.family].tint, -1, "%s", f);
}
static float slide[2];                             /* the row of cards turns softly in half a picture */
static void cardsPage(int s) {
	const Player &p = run.each[s]; const Bag &B = bags[s]; const bool two = players() == 2; const float gone = p.done ? p.doneT : 0; if (!p.n) { if (two) waiting(s); return; }
	auto levelOf = [&](int id) { return (int)B.level[id] + (p.done && id == p.got ? 0 : 1); };
	fitText(F_TITLE, 320, two ? 16 : 10, 42, halfW * 2 - 60, GOOD, 0, p.sealed ? "The scroll" : run.least >= R_EPIC ? "A great boon" : run.least == R_RARE ? "A better boon" : "Choose a boon"); const int pad = run.pad[s == 0];
	const float mainW = two ? 188 : wide ? 204 : 186, y0 = two ? 74 : 66; slide[s] += (p.at - slide[s]) * .25f; if (run.t < .05f) slide[s] = p.at;
	auto draw = [&](int i) {
		const bool on = i == p.at; const float in = softly((run.t - .07f * i) / .22f); float x, w = mainW, y;
		if (two) { const float d = i - slide[s], q = fminf(1, fabsf(d)); w = lerpf(mainW, 118, q); x = 320 + d * (halfW * .60f); } else x = 320 + (i - (p.n - 1) * .5f) * (wide ? 238 : 196);
		y = y0 + (mainW - w) * .75f + (on ? -4 : 4) - 420 * (1 - in); if (p.done) { if (p.offer[i] == p.got) { w *= 1 + .07f * softly(gone / .15f); y -= 6 * softly(gone / .15f); } else y += 520 * softly(gone / .45f); }
		boonCard(p.offer[i], levelOf(p.offer[i]), x - w / 2, y, w, on && !(p.done && p.offer[i] != p.got)); if (two && !on) rect(x - w / 2 + 5, y + 5, w - 10, w * 1.5f - 10, {20, 9, 13, 120});
		if (p.done && p.offer[i] == p.got) { const float z = 1 + 1.6f * (1 - softly((gone - .06f) / .13f)); if (gone > .06f) { static const char *const seal[4] = {"seal_common", "seal_rare", "seal_epic", "seal_legendary"}; uiPicMid("cards", seal[boons[p.got].rank], x + w * .32f, y + w * 1.32f, 66 * z, 66 * z); } }
	};
	for (int i = 0; i < p.n; i++) if (i != p.at) draw(i);
	if (p.at < p.n) draw(p.at);
	const int id = p.done ? p.got : p.offer[p.at]; if (id >= 0 && run.t > .3f) about(id, levelOf(id), two ? 360 : wide ? 376 : 350, two ? 20 : 23);
	carried(s, uiLeft() + 8, uiRight() - 8, two ? 392 : 398, two ? 32 : 34);
	if (p.done) { if (two && !run.each[1 - s].done) waiting(s); return; }
	static const char *const many[] = {"none", "one", "two", "three", "four", "five", "six", "seven", "more"}; char k[80], m[40] = ""; if (p.rerolls > 0) snprintf(m, sizeof m, two ? "   minus New, %s left" : "   minus New cards, %s left", many[p.rerolls > 8 ? 8 : p.rerolls]);
	snprintf(k, sizeof k, "%s %sa Take%s", sides(pad), two ? " " : "Choose   ", m);
	uiKeys(k);
}

/* ------------------------------------------------------------------ an offer with a price */
static void cursePage(int s) {
	const Player &p = run.each[s]; const bool two = players() == 2; if (p.curse < 0) { waiting(s); return; }
	const Boon &b = boons[p.curse]; const float w = two ? halfW * 2 - 36 : 400, x = 320 - w / 2, y = two ? 104 : 96, h = two ? 270 : 262; heading("A voice from below", two ? NULL : "It has an offer. It wants something for it.", {200, 170, 255, 255});
	if (p.done && p.got < 0) { fitText(F_TITLE, 320, 210, 34, w, DIM, 0, "You walk away"); if (two && !run.each[1 - s].done) waiting(s); return; }
	if (p.done && p.extra >= 0 && p.doneT > .5f) { const float in = softly((p.doneT - .5f) / .3f); boonCard(p.extra, bags[s].level[p.extra], 320 - 92, 88 - 400 * (1 - in), 184, true); fitText(F_TEXT, 320, 376, 23, w, GOOD, 0, "This is what you get for it"); uiKeys("a Go on"); return; }
	if (!p.done) uiGlow(x + 4, y + 4, w - 8, h - 8, {150, 90, 255, (u8)(110 + 90 * beat(3))});
	uiNine("paper", x, y, w, h, 28); uiPicMid("icons", b.icon, 320, y + 58, 74, 74, INK); fitText(F_TITLE, 320, y + 96, 36, w - 40, INK, 0, b.name);
	char t[128], *n = NULL; boonText(t, sizeof t, p.curse, 1); if ((n = strchr(t, '\n'))) *n++ = 0;      /* first line: what is given, second: what is taken */
	const float size = two ? 23 : 26; uiWrap(F_TEXT, 320, y + 142, size, w - 56, {34, 78, 30, 255}, 0, t); if (n) uiWrap(F_TEXT, 320, y + (textW(F_TEXT, size, t) > w - 56 ? 200 : 178), size, w - 56, INKRED, 0, n);
	if (p.done) { const float z = 1 + 1.6f * (1 - softly(p.doneT / .13f)); uiPicMid("cards", "seal_epic", two ? 320 : x + w - 52, y + h - (two ? 14 : 48), 78 * z, 78 * z); if (two && !run.each[1 - s].done) waiting(s); return; }
	uiKeys("a Take it   b No, thank you");
}

/* ------------------------------------------------------------------ the pedlar */
static void halo(float x, float y, float rx, float ry, Col c) {          /* light behind a thing: full in the middle, nothing at the rim */
	const Col no = thin(c, 0); const V3 m = v3(x, y, 0); for (int i = 0; i < 16; i++) { const float u = i * 6.2832f / 16, v = (i + 1) * 6.2832f / 16; const V3 p = v3(x + rx * cosf(u), y + ry * sinf(u), 0), q = v3(x + rx * cosf(v), y + ry * sinf(v), 0); quad4(m, c, p, no, q, no, q, no); }
}
static void warePicture(const PedWare &w, float x, float y, float size, float a) {          /* x, y: its middle */
	static const char *const pic[] = {"", "bandage", "meat", "", "", "scroll", "clover", "", "bomb", "heart"}; const Col c = {255, 255, 255, (u8)(255 * a)};
	if (w.kind == WA_WEAPON) { static const Col g[FXS] = {{0, 0, 0, 0}, {255, 120, 40, 200}, {110, 190, 255, 200}, {120, 230, 80, 200}, {230, 40, 60, 200}, {160, 170, 255, 220}, {255, 226, 130, 220}}; if (w.fx) halo(x, y, size * .95f, size * .5f, thin(g[w.fx], a * .8f)); uiWeapon(w.id, x - size, y - size / 2, size * 2, c); return; }
	if (w.kind == WA_KNIVES) { uiWeapon(W_KNIFE, x - size, y - size / 2, size * 2, c); return; }
	if (w.kind == WA_ARMOR) { uiPicMid("icons", w.id == A_HELM ? "helmet" : w.id == A_LEGS ? "boot" : w.id == A_ARMS ? "arm" : "cuirass", x, y, size, size, thin({200, 214, 232, 255}, a)); return; }
	const char *n = pic[w.kind]; const Col tint = w.kind == WA_HEART ? Col{255, 120, 140, 255} : w.kind == WA_REROLL ? Col{150, 230, 140, 255} : Col{255, 226, 170, 255};
	if (uiHas("things", n)) uiPicMid("things", n, x, y, size, size, c); else uiPicMid("icons", n, x, y, size, size, thin(tint, a));
}
static void pedlarPage(int s) {
	const Player &p = run.each[s]; const Bag &B = bags[s]; const bool two = players() == 2; const float L = uiLeft(), R = uiRight(), listW = two ? R - L : wide ? 372 : 318, y0 = two ? 74 : 86, step = two ? 42 : 47; const int pad = run.pad[s == 0]; char name[48], what[96];
	if (two) { text(F_TITLE, L + 6, 14, 30, GOOD, -1, "The Pedlar"); amount("coin", COINS, (int)B.gold, R - 2, 14, 27); } else { text(F_TITLE, L + 6, 12, 44, GOOD, -1, "The Pedlar"); amount("coin", COINS, (int)B.gold, R - 4, 16, 36); }
	{ char q[80]; snprintf(q, sizeof q, "\"%s\"", p.word); fitText(F_TEXT, L + 8, two ? 45 : 58, two ? 19 : 22, R - L - 16, {255, 230, 196, (u8)(255 * softly(p.wordT * 5))}, -1, q); }
	for (int i = 0; i <= p.wares; i++) {
		const float in = softly((run.t - .03f * i) / .2f), y = y0 + i * step, x = L - 300 * (1 - in); const bool on = i == p.at && !p.done;
		if (i == p.wares) { uiButton(x, y, listW, on, "Back to the fight"); break; }
		const PedWare &w = p.ware[i]; wareText(w, name, what, sizeof name); char cost[12]; snprintf(cost, sizeof cost, "%d", w.price); const bool poor = B.gold < w.price;
		uiButton(x, y, listW, on, name, w.sold ? "sold" : cost, w.sold || poor); if (!w.sold && !on && poor) text(F_TEXT, x + listW - 24, y + 11, 21, {255, 120, 100, 255}, 1, "%s", cost);
	}
	const PedWare *w = p.at < p.wares ? &p.ware[p.at] : NULL; if (w) wareText(*w, name, what, sizeof what > sizeof name ? sizeof name : sizeof what);
	if (two) {
		if (w && !w->sold) { char t[48], d[96]; wareText(*w, t, t, 1); wareText(*w, t, d, 48); uiWrap(F_TEXT, 320, y0 + 7 * step + 6, 20, R - L - 10, WHITE, 0, d, .98f); }
		if (p.done) waiting(s); else { char k[48]; snprintf(k, sizeof k, "%s  a Buy   b Leave", updown(pad)); uiKeys(k); }
		return;
	}
	const float x = L + listW + 16, pw = R - x, mid = x + pw / 2; uiNine("paper", x, y0, pw, 326, 26);
	if (!w) { uiPicMid("icons", "boot", mid, y0 + 90, 84, 84, INK); uiWrap(F_TEXT, mid, y0 + 160, 24, pw - 44, INK, 0, "The next wave is waiting."); }
	else if (w->sold) { warePicture(*w, mid, y0 + 100, w->kind == WA_WEAPON || w->kind == WA_KNIVES ? 104 : 116, .45f); fitText(F_TITLE, mid, y0 + 184, 32, pw - 44, INKRED, 0, "Yours now"); }
	else {
		char d[96]; { char a[96], b[96]; wareText(*w, a, b, sizeof a); snprintf(d, sizeof d, "%s", b); snprintf(name, sizeof name, "%.47s", a); }
		warePicture(*w, mid, y0 + 80, w->kind == WA_WEAPON || w->kind == WA_KNIVES ? 104 : 116, 1); uiWrap(F_TITLE, mid, y0 + 146, 31, pw - 36, INKRED, 0, name, .95f); const bool longName = textW(F_TITLE, 31, name) > pw - 36; uiWrap(F_TEXT, mid, y0 + (longName ? 212 : 184), 24, pw - 40, INK, 0, d, 1);
		if (w->kind == WA_WEAPON) { fitText(F_TEXT, mid, y0 + 284, 20, pw - 40, {120, 84, 64, 255}, 0, (snprintf(what, sizeof what, "Now: %s", weapons[fighters[s].weapon].name), what)); }
	}
	char k[64]; snprintf(k, sizeof k, "%s Choose   a Buy   b Back to the fight", updown(pad)); uiKeys(k);
}

/* ------------------------------------------------------------------ a dare, two doors: one choice for both */
static void darePage() {
	const float w = 440, h = 226, x = 320 - w / 2, y = 112 - 300 * (1 - softly(run.t / .25f)); char t[64]; dareText(run.dare, t, sizeof t); heading("The crowd dares you");
	static const char *const icon[DARES] = {"skull", "skull", "heart", "hourglass", "chain", "arm", "boot"}; uiGlow(x + 4, y + 4, w - 8, h - 8, {255, 160, 60, (u8)(90 + 80 * beat(4))}); uiNine("paper", x, y, w, h, 28);
	uiPicMid("icons", icon[run.dare.kind], 320, y + 58, 76, 76, INKRED); fitText(F_TITLE, 320, y + 102, 36, w - 40, INK, 0, t); fitText(F_TEXT, 320, y + 152, 24, w - 50, INK, 0, "In the next wave. Do it for gold, renown"); fitText(F_TEXT, 320, y + 178, 24, w - 50, INK, 0, "and a better boon."); uiKeys("a Let them see   b Not today");
}
static void doorsPage() {
	const float w = wide ? 286 : 268, gap = wide ? 34 : 16, h = 336, gone = run.doorPick >= 0 ? run.t : 0; heading("Two doors", NULL);
	for (int i = 0; i < 2; i++) {
		const Door &d = run.door[i]; const bool on = run.doorAt == i, picked = run.doorPick == i; const float in = softly((run.t - .08f * i) / .3f); float x = i ? 320 + gap / 2 : 320 - gap / 2 - w, y = 74 + (on ? -3 : 3); if (run.doorPick < 0) x += (i ? 1 : -1) * 420 * (1 - in); else if (!picked) x += (i ? 1 : -1) * 520 * softly(gone / .5f);
		const float cx = x + w / 2, pw = w - 28, ph = pw * .62f; if (on) uiGlow(x + 4, y + 4, w - 8, h - 8, {255, 190, 90, (u8)(170 + 60 * beat(5))});
		uiNine("panel", x, y, w, h, 26); uiPic("places", d.arena, x + 14, y + 14, pw, ph); if (!on) rect(x + 14, y + 14, pw, ph, {20, 9, 13, 90});
		for (int k = 0; k < d.danger; k++) { const float sx = x + w - 36 - k * 30; if (!k) rect(x + w - 24 - d.danger * 30, y + 18, d.danger * 30 + 6, 34, {20, 9, 13, 170}); uiPicMid("icons", "skull", sx, y + 35, 32, 32, d.danger == 3 ? Col{255, 110, 90, 255} : Col{255, 226, 190, 255}); }
		fitText(F_TITLE, cx, y + ph + 18, 28, pw, on ? GOOD : WHITE, 0, arenaTitle(d.arena)); fitText(F_TEXT, cx, y + ph + 50, 20, pw, DIM, 0, themes[d.theme].text);
		const GiftInfo &g = giftInfo[d.gift]; const FamilyInfo &f = families[d.patron]; const float gy = y + ph + 80; uiPicMid("icons", g.icon, x + 34, gy + 15, 38, 38, g.tint); fitText(F_TITLE, x + 58, gy + 1, 25, pw - 48, g.tint, -1, g.name);
		char t[48]; snprintf(t, sizeof t, "Many %s boons", f.name); uiPicMid("icons", f.icon, x + 34, gy + 48, 34, 34, f.tint); fitText(F_TEXT, x + 58, gy + 36, 23, pw - 48, f.tint, -1, t);
	}
	if (run.doorPick < 0) uiKeys(pads[run.pad[0] < 0 ? 0 : run.pad[0]].nunchuk ? "stick_any Choose   a Go through" : "pad_sides Choose   a Go through");
}

/* ------------------------------------------------------------------ the last boss is dead */
static void crownPage() {
	const float k = (1 + 1.4f * (1 - softly((run.t - .25f) / .16f))) * (1 + .02f * beat(3)); char t[80]; heading("The king is dead", "You have beaten the gauntlet");
	if (run.t > .25f) uiPicMid("icons", "crown", 320, 196, 190 * k, 190 * k, {255, 214, 96, 255});
	snprintf(t, sizeof t, "%d waves in %d:%02d.  %d enemies, %d heads", run.wave, (int)run.time / 60, (int)run.time % 60, run.kills, run.heads); fitText(F_TEXT, 320, 304, 24, halfW * 2 - 50, WHITE, 0, t);
	if (run.t > .9f) { const int n = profile.gauntlet.upgrades[UP_CROWNS]; if (n > 1) snprintf(t, sizeof t, "Your crown number %d. Take it home, or see what lies behind the throne?", n); else snprintf(t, sizeof t, "Take the crown home, or see what lies behind the throne?"); uiWrap(F_TITLE, 320, 340, 27, halfW * 2 - 60, GOOD, 0, t); }
	if (run.t > 1.4f) uiKeys("a Go on   b Home with the crown");
}

/* ------------------------------------------------------------------ the bill */
/* one line that makes him want to try again: how close it was, or what helps against the one who won */
static void why(char *t, int size) {
	static const char *const word[] = {"The crowd is still finding its seats.", "Somebody clapped. Once.", "The butcher sends his thanks."}; const int left = (STAGE - run.wave % STAGE) % STAGE; const bool boss = run.waits >= 0;
	if (run.home) snprintf(t, size, "The crown is yours. Next time it is somebody else's again."); else if (run.won) snprintf(t, size, "But the king fell first.");
	else if (!left && boss) snprintf(t, size, "%s: %s.", bosses[run.waits].name, bosses[run.waits].hint); else if (boss) { if (left == 1) snprintf(t, size, "One wave more, and you would have met %s.", bosses[run.waits].name); else snprintf(t, size, "%s waves more, and you would have met %s.", left == 2 ? "Two" : "Three", bosses[run.waits].name); }
	else snprintf(t, size, "%s", word[run.wave < 2 ? 0 : run.wave < 4 ? 1 : 2]);
}
/* what his renown is good for now */
static bool nextThing(char *t, int size) {
	int id = -1, p = 0; for (int i = 0; i < UPGRADES; i++) { const int q = upgradePrice(i); if (q && (id < 0 || q < p)) { id = i; p = q; } } if (id < 0) { *t = 0; return false; }
	const int have = profile.gauntlet.renown; if (have >= p) { /* the dearest he can pay */ for (int i = 0; i < UPGRADES; i++) { const int q = upgradePrice(i); if (q > p && q <= have) { id = i; p = q; } } snprintf(t, size, "Enough for: %s", upgrades[id].name); return true; }
	snprintf(t, size, "%d more for: %s", p - have, upgrades[id].name); return false;
}
static void billPage() {
	const float in = softly(run.t / .3f), top = 84 - 480 * (1 - in), gap = 14, lw = wide ? 330 : 292, rw = wide ? 330 : 270, x = 320 - (lw + gap + rw) / 2, x2 = x + lw + gap; const int tab = players() - 1; const GauntletSave &g = profile.gauntlet;
	char t[96], sub[96]; why(sub, sizeof sub); if (run.home) snprintf(t, sizeof t, "You walked out alive"); else snprintf(t, sizeof t, run.wave > 1 ? tab ? "You both fell in wave %d" : "You fell in wave %d" : "You fell at once", run.wave); heading(t, sub, run.home ? GOOD : BAD);
	uiNine("paper", x, top, lw, 300, 26); uiNine("paper", x2, top, rw, 300, 26);
	const int min = (int)run.time / 60, sec = (int)run.time % 60; struct { const char *name; int v; } row[] = {{"Enemies down", run.kills}, {"Heads", run.heads}, {"Limbs", run.limbs}, {"Bosses", run.bosses}, {"Dares won", run.dares}, {"Gold found", run.gold}}; const int rows = sizeof row / sizeof *row;
	int seen = 0; for (int i = 0; i < rows + 1; i++) {
		const float q = (run.t - .45f - .13f * i) / .2f; if (q <= 0) break;
		seen = i + 1; const float y = top + 20 + i * 27; if (i < rows) { text(F_TEXT, x + 24, y, 23, INK, -1, "%s", row[i].name); text(F_TITLE, x + lw - 24, y - 2, 25, INK, 1, "%d", (int)(row[i].v * clampf(q, 0, 1) + .5f)); } else { text(F_TEXT, x + 24, y, 23, INK, -1, "Time in the fight"); text(F_TITLE, x + lw - 24, y - 2, 25, INK, 1, "%d:%02d", min, sec); }
	}
	const float z = (run.t - 1.5f) / .7f, s = clampf(z, 0, 1); rect(x + 22, top + 214, lw - 44, 2, {61, 33, 23, 110}); text(F_TITLE, x + 24, top + 226, 34, INKRED, -1, "Score"); text(F_TITLE, x + lw - 24, top + 222, 42, INKRED, 1, "%u", (unsigned)(run.score * s * s * (3 - 2 * s)));
	/* right: renown and the best three */
	uiPicMid("icons", "crown", x2 + 48, top + 46, 58, 58, {150, 90, 20, 255}); text(F_TITLE, x2 + 84, top + 16, 34, INKRED, -1, "+%d", (int)(run.earned * clampf((run.t - 1.1f) / .8f, 0, 1) + .5f)); fitText(F_TEXT, x2 + 84, top + 50, 21, rw - 110, INK, -1, (snprintf(t, sizeof t, "renown, %d in all", g.renown), t));
	const bool rich = nextThing(t, sizeof t); if (*t && run.t > 1.9f) fitText(F_TEXT, x2 + rw / 2, top + 76, 21, rw - 44, rich ? Col{34, 78, 30, 255} : INK, 0, t);
	rect(x2 + 22, top + 104, rw - 44, 2, {61, 33, 23, 110}); text(F_TITLE, x2 + 24, top + 111, 27, INK, -1, tab ? "Best together" : "Best runs");
	for (int i = 0; i < 3; i++) {
		const u8 *b = g.top[tab][i]; const u32 pts = (u32)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3]; const float y = top + 145 + i * 32; const bool mine = run.place == i; if (mine) rect(x2 + 16, y - 3, rw - 32, 30, {200, 120, 40, (u8)(60 + 60 * beat(4))}); const Col c = mine ? INKRED : INK; if (!pts) { text(F_TEXT, x2 + 24, y, 23, {61, 33, 23, 120}, -1, "%d.  nobody yet", i + 1); continue; }
		text(F_TEXT, x2 + 24, y, 23, c, -1, "%d.", i + 1); text(F_TITLE, x2 + 50, y - 2, 25, c, -1, "%u", (unsigned)pts); text(F_TEXT, x2 + rw - 24, y, 22, c, 1, "wave %d", b[4]);
	}
	if (run.t > 2.4f && (run.newWave || run.newScore)) { const float k = 1 + 1.8f * (1 - softly((run.t - 2.4f) / .13f)); const float sx = x2 + rw - 56, sy = top + 262; uiPicMid("cards", "seal_legendary", sx, sy, 84 * k, 84 * k); fitText(F_TITLE, sx - 46, sy - 16, 30, rw - 120, INKRED, 1, run.newWave ? "New best wave" : "New best score"); }
	if (run.t > .9f) { if (players() == 1) carried(1, uiLeft() + 6, uiRight() - 6, 396, 34); else { carried(1, uiLeft() + 6, 312, 396, 32); carried(0, 328, uiRight() - 6, 396, 32); } }
	if (run.t > 1.2f) uiKeys(rich ? "a Once more   b Spend renown" : "a Once more   b Leave");
	/* sounds of the counting */
	static int was; if (seen != was) { if (seen > was && seen) play(S_COIN, .5f, .9f + .05f * seen); was = seen; }
	static bool stamp; const bool st = run.t > 2.42f && (run.newWave || run.newScore); if (st && !stamp) { play(S_STAMP, 1); play(S_CHEER, .8f); for (int i : run.pad) if (i >= 0) inputRumble(i, .2f); } stamp = st;
}

/* ------------------------------------------------------------------ over everything */
void gauntletScreen() {
	t_ += 1 / 60.f; const float in = clampf(run.t * 4, 0, 1);
	switch (run.phase) {
	case GP_CARDS: dim(.62f * in); each(cardsPage); break;
	case GP_CURSE: dim(.70f * in); each(cursePage); break;
	case GP_PEDLAR: dim(.66f * in); each(pedlarPage); break;
	case GP_DARE: dim(.55f * in); darePage(); break;
	case GP_DOORS: dim(.66f * in); doorsPage(); if (run.doorPick >= 0) dim(softly((run.t - .3f) / .45f)); break;
	case GP_CROWN: dim(.66f * in); crownPage(); break;
	case GP_DEAD: dim(.35f * clampf(run.t - .6f, 0, 1)); if (run.t > .5f) { const float a = softly((run.t - .5f) * 2); text(F_TITLE, 320, 168, 64 + 20 * (1 - a), thin(BAD, a), 0, players() == 2 ? "You both fell" : "You fell"); } break;
	case GP_BILL: if (kinPage()) return; dim(.72f * clampf(run.t * 2, 0, 1)); billPage(); break;
	default: break;
	}
	if (run.dark > 0) dim(run.dark);
}

/* ------------------------------------------------------------------ in the fight */
void gauntletHud(int s, float left, float right) {
	const Fighter &f = fighters[s]; const Player &p = run.each[s]; const bool two = players() == 2; const float mid = 320, R = uiRight(), off = two ? wide ? 40 : 30 : 0; char a[32], b[40]; (void)left; (void)right;
	const int n = arenaCount(TEAM_ENEMY); snprintf(a, sizeof a, "Wave %d", run.wave < 1 ? 1 : run.wave); if (run.fighting) { snprintf(b, sizeof b, "%d left", n); hudInfo(s, a, n > 0 ? b : NULL); } else if (run.phase == GP_FIGHT) hudInfo(s, run.wave ? "Get ready" : a);
	/* the dare: what, how much of it, how long */
	const Dare &d = run.dare; static float shown[2]; shown[s] += ((d.on ? 1 : 0) - shown[s]) * .12f; if (d.on && shown[s] > .05f) {
		char t[64]; if (d.failed) snprintf(t, sizeof t, "They wanted more"); else dareText(d, t, sizeof t); const bool good = d.kind != DA_UNHURT && d.kind != DA_QUICK && d.have >= d.need; const float size = two ? 19 : 22, lo = uiLeft() + (wide ? 262 : 218) + 14, w = fminf(textW(F_TEXT, size, t) + 78, two ? halfW * 2 - 30 : R - 96 - lo), y = two ? 56 : 14, x = two ? mid + off * .5f - w / 2 : fmaxf(lo, 320 - w / 2); hudKeep(s, x, y, x + w, y + size + 10);
		rect(x, y, w, size + 8, thin({20, 9, 13, 215}, shown[s])); fitText(F_TEXT, x + 10, y + 3, size, w - 78, thin(d.failed ? BAD : good ? GREEN : GOOD, shown[s]), -1, t);
		if (d.kind == DA_QUICK) snprintf(t, sizeof t, "%d", (int)ceilf(d.left)); else if (d.kind == DA_UNHURT) snprintf(t, sizeof t, "%d%%", d.have); else snprintf(t, sizeof t, "%d / %d", d.have, d.need);
		if (!d.failed) text(F_TITLE, x + w - 10, y + 1, size + 3, good ? GREEN : WHITE, 1, "%s", t);
		if ((d.kind == DA_QUICK || d.kind == DA_STREAK) && !d.failed && d.left > 0) rect(x, y + size + 6, w * clampf(d.left / (d.kind == DA_QUICK ? d.need : 5), 0, 1), 3, d.left < 5 && d.kind == DA_QUICK ? BAD : GOOD);
	}
	/* the purse, and lives that are left */
	const float gy = two ? 392 : wide ? 424 : 400; amount("coin", COINS, (int)bags[s].gold, R, gy, two ? 23 : 26); if (bags[s].hearts > 0) { uiPicMid("icons", "heart", R - 16, gy - 18, 32, 32, {255, 130, 150, 255}); if (bags[s].hearts > 1) text(F_TITLE, R - 34, gy - 30, 23, {255, 160, 170, 255}, 1, "%d", bags[s].hearts); }
	/* the chest wants a blow */
	float x, y; const Chest &c = run.chest; if (c.on && !c.open && c.t > 1 && worldPoint(s, c.p + v3(0, .95f, 0), x, y)) {
		const float size = two ? 21 : 25, w = textW(F_TITLE, size, "Break it open"), k = 5 * sinf(t_ * 6); x = clampf(x, 320 - halfW + w / 2 + 20, 320 + halfW - w / 2 - 20); y = clampf(y, 120, 380); rect(x - w / 2 - 12, y - 40 + k, w + 24, size + 10, {20, 9, 13, 170}); text(F_TITLE, x, y - 37 + k, size, GOOD, 0, "Break it open"); tri(v3(x - 9, y - 30 + size + k, 0), v3(x + 9, y - 30 + size + k, 0), v3(x, y - 20 + size + k, 0), GOOD);
	}
	/* two: somebody lies there */
	if (two && run.phase == GP_FIGHT) {
		const Fighter &o = fighters[1 - s]; const Player &q = run.each[1 - s];
		if (f.state == DOWN && o.state == ALIVE) { fitText(F_TITLE, mid, 196, 34, halfW * 2 - 40, s == 1 ? RED : BLUE, 0, "You are down"); fitText(F_TEXT, mid, 236, 22, halfW * 2 - 40, WHITE, 0, s == 1 ? "Blue can help you up" : "Red can help you up"); if (p.help > 0) { rect(mid - 80, 268, 160, 10, {20, 9, 13, 190}); rect(mid - 78, 270, 156 * p.help, 6, GOOD); } }
		if (f.state == ALIVE && o.state == DOWN && q.rise > .5f && worldPoint(s, o.pos + v3(0, .5f, 0), x, y)) {
			x = clampf(x, 320 - halfW + 90, 320 + halfW - 90); y = clampf(y, 140, 370); rect(x - 82, y - 36, 164, 30, {20, 9, 13, 170}); fitText(F_TEXT, x, y - 32, 21, 154, s == 1 ? BLUE : RED, 0, q.help > 0 ? "Stay with your friend" : "Help your friend up"); rect(x - 60, y - 2, 120, 9, {20, 9, 13, 190}); rect(x - 58, y, 116 * q.help, 5, GOOD);
		}
	}
}

/* ------------------------------------------------------------------ in the world */
void gauntletSolid() {
	const Chest &c = run.chest; if (!c.on || (c.open && c.t > 6)) return;
	static MeshId box_ = meshFind("item/chest"), lid = meshFind("item/chest_lid"); const float k = 1.45f, open = c.open ? softly(c.t * 5) * 1.9f : 0, sink = c.open && c.t > 5 ? (c.t - 5) * .7f : 0, shake = !c.open && c.near > .2f ? sinf(t_ * 40) * .03f : 0;
	const Q q = rotY(c.yaw + shake); const V3 p = c.p + v3(0, c.y - sink, 0), s = v3(k, k, k); meshDrawScaled(box_, {q, p}, s); meshDrawScaled(lid, {q * rotX(-open), p + rot(q, v3(0, .21f, -.17f) * k)}, s);
}
static void ringOn(V3 p, float r0, float r1, float r2, Col c, float wobble = 0) {          /* light on the ground: nothing at r0 and r2, most at r1 */
	const int N = 20; V3 a[3][N + 1]; const Col no = {c.r, c.g, c.b, 0}; for (int i = 0; i <= N; i++) { const float u = i * 6.2832f / N, w = 1 + wobble * sinf(u * 5 + t_ * 7) + wobble * .6f * sinf(u * 8 - t_ * 5); const V3 d = v3(sinf(u), 0, cosf(u)); a[0][i] = p + d * r0; a[1][i] = p + d * (r1 * w); a[2][i] = p + d * (r2 * w); }
	for (int i = 0; i < N; i++) { quad4(a[0][i], no, a[0][i + 1], no, a[1][i + 1], c, a[1][i], c); quad4(a[1][i], c, a[1][i + 1], c, a[2][i + 1], no, a[2][i], no); }
}
/* what the boons leave in the world; the story shows it too */
void boonsShine(int) {
	for (auto &z : zones) if (z.kind) {
		const float a = clampf(z.t * 1.5f, 0, 1) * clampf((z.all - z.t) * 5, 0, 1); const Col c = z.kind == Z_FIRE ? Col{255, 96, 24, 150} : z.kind == Z_ICE ? Col{80, 160, 255, 130} : Col{255, 214, 110, 130}; const V3 p = v3(z.p.x, .035f, z.p.z);
		ringOn(p, z.r * .1f, z.r * .88f, z.r * 1.06f, thin(c, a * (z.kind == Z_FIRE ? .75f + .25f * beat(11) : 1)), z.kind == Z_FIRE ? .05f : z.kind == Z_ICE ? .03f : 0); if (z.kind == Z_HOLY) ringOn(p, z.r * .5f, z.r * .56f, z.r * .62f, thin(c, a * .7f));
	}
	for (auto &g : gusts) if (g.t > 0) {                                                     /* a sickle of wind that flies along */
		const V3 side = cross(g.dir, v3(0, 1, 0)); const float a = clampf(g.t * 4, 0, 1); const Col c = {190, 230, 255, (u8)(150 * a)}, no = {190, 230, 255, 0};
		for (int i = -5; i < 5; i++) { auto at = [&](int k, float back) { const float u = k / 5.f; return g.p + side * (u * .95f) - g.dir * (u * u * .55f + back * (1 - u * u)) + v3(0, u * .22f, 0); }; quad4(at(i, 0), c, at(i + 1, 0), c, at(i + 1, .55f), no, at(i, .55f), no); }
	}
	for (auto &h : shades) if (h.t > 0) {                                                     /* the second cut: a thin line of light */
		const float a = h.t / .3f; const V3 d = norm(h.dir), n = norm(cross(d, camPos - h.at)); const Col c = {214, 180, 255, (u8)(230 * a)}, no = {150, 90, 255, 0}; const V3 l = d * (.95f * (1.3f - .3f * a)); for (int k = -1; k <= 1; k += 2) quad4(h.at - l, no, h.at, c, h.at + l, no, h.at + n * (.10f * k * a), no);
	}
}
void gauntletShine(int slot) {
	boonsShine(slot); const Chest &c = run.chest; if (c.on && !c.open) ringOn(c.p + v3(0, .035f, 0), .2f, .62f, .9f, {255, 190, 80, (u8)(70 + 60 * beat(5))});
}
