/* Duel for two, see duel.h */
#include "info.h"
#include "duel.h"
#include "arena.h"
#include "armoury.h"
#include "dress.h"
#include "fight.h"
#include "input.h"
#include "intro.h"
#include "profile.h"
#include "sound.h"
#include "stage.h"
#include "ui.h"
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wiiuse/wpad.h>
static const Col RED = {255, 128, 112, 255}, BLUE = {140, 186, 255, 255};
static Worn (&worn)[2] = profile.armoury.duel;           /* 0 red, 1 blue: the order of menuPad; their slots in game.side are 1 and 0 */
enum { M_ARENA, M_WINS, M_ARMS, M_SKIN, M_LOOSE, RULES, M_GO = RULES, MATCH_ROWS }; static u8 (&rule)[8] = profile.set.duel;      /* rule[7]: 1 once something was chosen */
static const u8 winsOf[] = {3, 1, 2, 5, 7}; static const float skinOf[] = {1, .6f, 1.7f};
static const char *const armsText[] = {"Your own choice", "The dice, every round", "The dice, the same for both"}, *const skinText[] = {"Usual", "Thin", "Thick"}, *const looseText[] = {"Yes", "No"};
static const char *const helpOf[MATCH_ROWS] = {"Mind what is at the edge of it", "So many rounds win the duel", "Who chooses the weapons", "How much blood and bone you bring", "May weapons be thrown and knocked away?", "Off with it!"};

/* ------------------------------------------------------------------ what they wear */
static const struct Suit { const char *name, *text; u8 set, helm; } suits[] = {{"Bare", "Quick, and soon dead", AR_NONE, 0}, {"Leather", "Light, takes little", AR_LEATHER, 3}, {"Mail", "Stops an edge, not a hammer", AR_MAIL, 4}, {"Plate", "Slow and hard to open", AR_PLATE, 1}};
enum { D_WEAPON, D_BUILD, D_SUIT, D_SHIELD, D_OFF, D_FACE, D_COLOUR, ROWS };
static const char *const rowName[ROWS] = {"Weapon", "Build", "Armour", "Shield", "Left hand", "Face", "Colour"};
static int suitOf(const Worn &w) { for (int i = 3; i > 0; i--) if (w.armor[A_CHEST] == suits[i].set) return i; return 0; }
static void suitUp(Worn &w, int i) { for (int k = 0; k < ARMORS; k++) w.armor[k] = suits[i].set; warePut(w, SL_HELM, suits[i].helm); }
static void firstTime() {
	if (rule[7]) return; rule[7] = 1; memset(rule, 0, 7);
	for (int p = 0; p < 2; p++) { Worn &w = worn[p]; w = profile.armoury.worn[p]; w.weapon = W_SWORD; w.build = 1; w.fx = 0; w.off = 0; w.wear = 0; suitUp(w, 1); w.colour = p ? 1 : 2; if (p && w.face == worn[0].face) w.face = (w.face + 2) % wareCount(SL_FACE); }
}
/* everything is there in a duel: both have the same choice, so nothing has to be won first */
static bool may(int, int) { return true; }
/* why a shield is no use just now, NULL: it is */
static const char *lacksShield(int p) { return menuPad[p] >= 0 && !pads[menuPad[p]].nunchuk ? "Needs a Nunchuk" : !rule[M_ARMS] && weapons[worn[p].weapon].shield <= 0 ? "Both hands full" : NULL; }
static void turn(Worn &w, int slot, int d) { const int n = wareCount(slot); int i = wareWorn(w, slot); do i = (i + d + n) % n; while (!may(slot, i)); warePut(w, slot, i); }
static void look(int p, Kit &k, Look &l) {
	wornKit(worn[p], k, l); if (rule[M_LOOSE] == 1) k.off = k.offN = 0; if (l.wear == WEAR_RAGS) l.wear = WEAR_USUAL;
	/* red is red and blue is blue, in a tone of their own */
	static const Col tone[2][4] = {{{166, 42, 42, 255}, {196, 74, 34, 255}, {128, 26, 58, 255}, {204, 58, 74, 255}}, {{44, 86, 160, 255}, {38, 122, 150, 255}, {70, 58, 158, 255}, {72, 118, 204, 255}}}; l.cloth = tone[p][worn[p].spare & 3]; l.trousers = p ? Col{50, 58, 92, 255} : Col{92, 42, 44, 255};
}

/* ------------------------------------------------------------------ the match */
static struct { int limbs[2], heads[2], parries[2], hits[2]; u32 seen; int same; bool over, shown; float t; } D;      /* index: slot. shown: the sheet after the match */
static void dress() {
	int dice[2] = {-1, -1}; if (rule[M_ARMS]) { static int last[2]; for (int s = 0; s < 2; s++) { do { dice[s] = rand() % (ARMS + 1); dice[s] = dice[s] == ARMS ? W_FISH : armAt(dice[s]); } while (dice[s] == last[s]); last[s] = dice[s]; } if (rule[M_ARMS] == 2) dice[0] = dice[1]; }
	for (int p = 0; p < 2; p++) { Side &d = game.side[1 - p]; look(p, d.kit, d.look); d.dressed = true; if (dice[1 - p] >= 0) { d.kit.weapon = dice[1 - p]; d.kit.fx = 0; } d.mods = Mods(); d.mods.health = skinOf[rule[M_SKIN]]; d.mods.tough = skinOf[rule[M_SKIN]]; }
}
static void start(int a, int b) {
	static char s[40]; snprintf(s, sizeof s, "First to %d", winsOf[rule[M_WINS]]); introWish("Red against Blue", s); memset(&D, 0, sizeof D); D.seen = eventN;
	duelRules.wins = winsOf[rule[M_WINS]]; duelRules.loose = rule[M_LOOSE] == 0; duelRules.hold = true; duelRules.dress = dress; SYS_Report("LL duel in %s, first to %d\n", arena.title, duelRules.wins); fightVersus(a, b);
}
static bool step(float dt, const Nav &nav) {
	while (const Event *e = eventNext(D.seen)) if (e->who >= 0 && e->who < 2 && e->whom != e->who) { D.limbs[e->who] += e->type == E_LIMB; D.heads[e->who] += e->type == E_HEAD; D.hits[e->who] += e->type == E_HIT; if (e->type == E_PARRY && e->whom >= 0 && e->whom < 2) D.parries[e->whom]++; }
#ifdef LL_QUICK   /* tests: red wins the round after so many seconds */
	static float all; if (game.state == R_FIGHT) { if ((all += dt) > LL_QUICK && fighters[0].state == ALIVE) { all = 0; kill(fighters[0], 0, 1, K_BY_BLOOD); } } else all = 0;
#endif
	if (!duelOver()) { if (game.t > 1.4f && nav.ok) fightAgain(); return true; }
	if (!D.shown) { if (game.t > 2.6f && !showing()) { D.shown = true; D.t = 0; SYS_Report("LL duel over, red %d blue %d\n", game.side[1].wins, game.side[0].wins); profile.stats.fights++; play(U_CARD); } return true; }
	D.t += dt; if (D.t < .5f) return true;
	if (nav.ok) { play(U_OK); modeStart(duel, game.side[1].pad, game.side[0].pad); D.t = -9; }
	return !nav.back;
}
static bool talk() { return D.shown; }
static void screen() {
	if (!D.shown) return; const float a = clampf(D.t < -1 ? 1 : D.t * 5, 0, 1), y = 70 + (1 - a) * 16; const bool red = game.side[1].wins > game.side[0].wins; rect(-120, 0, 880, 480, {14, 6, 10, (u8)(120 * a)});
	uiNine("paper", 120, y, 400, 330, 30, {255, 255, 255, (u8)(255 * a)}); text(F_TITLE, 320, y + 22, 44, red ? INKRED : Col{26, 52, 120, 255}, 0, red ? "Red has the duel" : "Blue has the duel");
	text(F_TITLE, 320, y + 76, 64, INK, 0, "%d : %d", game.side[1].wins, game.side[0].wins);
	static const char *const name[] = {"Blows landed", "Limbs taken", "Heads taken", "Blows parried"}; const int *v[] = {D.hits, D.limbs, D.heads, D.parries};
	for (int i = 0; i < 4; i++) { const float Y = y + 162 + i * 34; text(F_TEXT, 320, Y, 24, INK, 0, "%s", name[i]); text(F_TITLE, 200, Y - 3, 28, INKRED, 0, "%d", v[i][1]); text(F_TITLE, 440, Y - 3, 28, {26, 52, 120, 255}, 0, "%d", v[i][0]); }
	uiKeys("a Once more   b Other weapons");
}
static void leave() { duelRules = DuelRules(); }
const Mode duel = {"Duel", start, step, NULL, NULL, screen, leave, true, NULL, NULL, talk};

/* ------------------------------------------------------------------ choosing */
static struct Hand { int row; bool ready; int hx, hy; float wait, swap; } H[2]; static int page, at; static u32 shown[2]; static float wants, dark; static char wanted[24];
/* the stick or the pad of one of them, with repeat */
static void moves(int p, float dt, int &dx, int &dy) {
	Hand &h = H[p]; const Pad &q = pads[menuPad[p]]; int x = 0, y = 0; const float lim = h.hx || h.hy ? .35f : .6f;
	if (fabsf(q.ny) > lim && fabsf(q.ny) >= fabsf(q.nx)) y = q.ny > 0 ? -1 : 1; else if (fabsf(q.nx) > lim) x = q.nx > 0 ? 1 : -1;
	if (q.held & WPAD_BUTTON_UP) y = -1; else if (q.held & WPAD_BUTTON_DOWN) y = 1; else if (q.held & WPAD_BUTTON_LEFT) x = -1; else if (q.held & WPAD_BUTTON_RIGHT) x = 1;
	dx = dy = 0; if (x != h.hx || y != h.hy) { h.hx = x; h.hy = y; h.wait = .42f; dx = x; dy = y; } else if ((x || y) && (h.wait -= dt) < 0) { h.wait = .15f; dx = x; dy = y; }
}
static void change(int p, int row, int d) {
	Worn &w = worn[p]; H[p].swap = 1;
	switch (row) {
	case D_WEAPON: turn(w, SL_WEAPON, d); play(S_DRAW, .5f); break; case D_BUILD: turn(w, SL_BUILD, d); play(U_MOVE); break; case D_SUIT: suitUp(w, (suitOf(w) + d + 4) % 4); play(S_MAIL, .5f); break;
	case D_SHIELD: if (lacksShield(p)) { play(U_BACK, .6f); break; } turn(w, SL_SHIELD, d); play(S_BONK, .3f, 1.3f); break;
	case D_OFF: turn(w, SL_OFF, d); play(U_MOVE); break; case D_FACE: turn(w, SL_FACE, d); play(U_MOVE); break; case D_COLOUR: w.spare = (w.spare + d) & 3; play(U_MOVE); break;
	}
}
static void cast(bool fresh) {      /* both stand in the arena, as they will fight */
	V3 eye, at_; float fov, yaw; stageView("menu", 0, eye, at_, fov);
	for (int p = 0; p < 2; p++) {
		u32 h = 2166136261u; for (u8 c : {worn[p].weapon, worn[p].build, worn[p].armor[A_CHEST], worn[p].off, worn[p].shieldKind, (u8)(lacksShield(p) != NULL), worn[p].face, worn[p].spare, rule[M_LOOSE]}) h = (h ^ c) * 16777619u; if (!fresh && h == shown[p]) continue; shown[p] = h;
		Kit k; Look l; look(p, k, l); k.shield = weapons[k.weapon].shield > 0 && !lacksShield(p) && l.shieldKind != Look::NO_SHIELD; if (page == 0 && H[p].row == D_FACE) k.armor[A_HELM] = 0, k.helmet = false, l.helm = 0; const V3 at0 = stageSpot(eye, at_, wide ? 4.3f : 4.9f, (p ? 1 : -1) * (wide ? .82f : .56f), &yaw); stageCast(p, l, k, at0, yaw + (p ? .45f : -.45f), H[p].ready || page ? ST_GUARD : ST_REST);
	}
}
static const char *arrow(char *b, const char *s) { snprintf(b, 48, "%s", s); return b; }
static void sheet(int p, float x, float w) {
	const Hand &h = H[p]; const Worn &o = worn[p]; const Col c = p ? BLUE : RED; char b[48]; if (!h.ready) uiGlow(x, 14, w, 414, {c.r, c.g, c.b, 60}); uiNine("panel", x, 14, w, 414, 26); text(F_TITLE, x + w * .5f, 22, 36, c, 0, p ? "Blue" : "Red");
	uiWeapon(o.weapon, x + w * .5f - 78 * (1 + .08f * h.swap), 62 - 4 * h.swap, 156 * (1 + .08f * h.swap));
	for (int i = 0; i < ROWS; i++) {
		const float y = 145 + i * 28; const char *const lack = i == D_SHIELD ? lacksShield(p) : NULL; const bool on = i == h.row && !h.ready, no = lack || (i == D_OFF && rule[M_LOOSE] == 1); const char *v = "";
		if (on) { rect(x + 8, y, w - 16, 27, {150, 36, 38, 210}); rect(x + 8, y, 4, 27, GOOD); }
		switch (i) { case D_WEAPON: v = weapons[o.weapon].name; break; case D_BUILD: v = wareOf(SL_BUILD, o.build).name; break; case D_SUIT: v = suits[suitOf(o)].name; break; case D_SHIELD: v = lack ? lack : wareOf(SL_SHIELD, wareWorn(o, SL_SHIELD)).name; break; case D_OFF: v = no ? "No throwing" : wareOf(SL_OFF, o.off).name; break; case D_FACE: v = wareOf(SL_FACE, o.face).name; break; case D_COLOUR: { static const char *const n[2][4] = {{"Crimson", "Rust", "Wine", "Rose"}, {"Royal", "Sea", "Violet", "Sky"}}; v = n[p][o.spare & 3]; break; } }
		text(F_TEXT, x + 18, y + 4, 18, on ? GOOD : DIM, -1, "%s", rowName[i]); fitText(F_TITLE, x + w - (on ? 28 : 16), y + 1, 23, w - 60 - textW(F_TEXT, 18, rowName[i]), on ? WHITE : no ? DIM : Col{255, 246, 232, 220}, 1, arrow(b, v)); if (on) text(F_TITLE, x + w - 14, y + 1, 22, GOOD, 1, ">");
	}
	/* what it is good for */
	static const char *const name[] = {"Reach", "Speed", "Power", "Guard", "Armour", "Feet"}; float t[7]; Worn q = o; wareTraits(q, t);
	if (h.ready) { uiPicMid("buttons", "done", x + w * .5f, 362, 40, 40); text(F_TITLE, x + w * .5f, 384, 30, GOOD, 0, "Ready"); }
	else for (int i = 0; i < 6; i++) { const float X = x + 16 + (i & 1) * (w - 26) * .5f, Y = 346 + (i >> 1) * 23, bw = (w - 26) * .5f - 60; text(F_TEXT, X, Y - 4, 17, DIM, -1, "%s", name[i]); rect(X + 50, Y + 2, bw, 9, {10, 5, 8, 220}); rect(X + 51, Y + 3, (bw - 2) * clampf(t[i], 0, 1), 7, {236, 186, 92, 255}); }
}
static const char *arenaAt(int n) { int i = 0, k = 0; const char *first = NULL; while (const char *s = arenaNext(i)) { if (!first) first = s; if (k++ == n) return s; } return first; }
static int arenas() { int i = 0, n = 0; while (arenaNext(i)) n++; return n; }
bool duelMenu(const Nav &nav, float dt) {
	if (menuFresh()) { firstTime(); if (page > 1) page = 0; if (page == 1 && menuAge() == 0) {} for (auto &h : H) h = {h.row, false, 1, 1, .42f, 0}; page = 0; at = M_GO; dark = 0; wants = 0; rule[M_ARENA] %= arenas(); modeArena(arenaAt(rule[M_ARENA])); cast(true); }
	bool back = false; const float L = uiLeft(), R = uiRight();
	/* another arena is loaded behind a short darkness, once the choice stands still */
	if (wants > 0 && (wants -= dt) <= .16f) { dark = fminf(1, dark + dt * 8); if (dark >= 1) { modeArena(wanted); cast(true); wants = 0; } else wants = fmaxf(wants, .001f); } else if (wants <= 0) dark = fmaxf(0, dark - dt * 5);
	if (menuAge() > .25f) {
		if (page == 0) {
			for (int p = 0; p < 2; p++) {
				Hand &h = H[p]; h.swap = fmaxf(0, h.swap - 6 * dt); if (menuPad[p] < 0 || !pads[menuPad[p]].conn) continue; const Pad &q = pads[menuPad[p]]; int dx, dy; moves(p, dt, dx, dy);
				if (q.down & WPAD_BUTTON_B) { play(U_BACK); if (h.ready) { h.ready = false; stagePose(p, ST_REST); } else back = true; }
				else if (!h.ready) { if (dy) { h.row = (h.row + dy + ROWS) % ROWS; play(U_MOVE, .8f, p ? .9f : 1.1f); shown[p] = 0; } if (dx) change(p, h.row, dx); if (q.down & WPAD_BUTTON_A) { h.ready = true; inputRecentre(menuPad[p]); inputRumble(menuPad[p], .15f); play(U_READY); stagePose(p, ST_GUARD); } }
			}
			if (H[0].ready && H[1].ready) { page = 1; at = M_GO; play(U_CARD); }
		} else {
			menuMove(at, MATCH_ROWS, nav); static const u8 many[RULES] = {0, sizeof winsOf, 3, 3, 2};
			if (nav.back) { play(U_BACK); page = 0; for (int p = 0; p < 2; p++) { H[p].ready = false; stagePose(p, ST_REST); } }
			else if (at < RULES && (nav.dx || nav.ok)) { const int n = at == M_ARENA ? arenas() : many[at], d = nav.dx ? nav.dx : 1; rule[at] = (rule[at] + d + n) % n; play(U_MOVE); if (at == M_ARENA) { snprintf(wanted, sizeof wanted, "%s", arenaAt(rule[M_ARENA])); wants = .5f; } }
			else if (at == M_GO && nav.ok) { play(U_OK); play(S_DRUM, .7f); profileSave(); modeArena(arenaAt(rule[M_ARENA])); modeStart(duel, menuPad[0], menuPad[1]); }
		}
	}
	cast(false); V3 eye, to; float fov; stageView("menu", dt, eye, to, fov); stageDraw(dt, eye, to, fov); gfx2D();
	if (page == 0) {
		const float w = wide ? 232 : 214; sheet(0, L - 4, w); sheet(1, R + 4 - w, w); text(F_TITLE, 320, 18, 34, GOOD, 0, "Duel");
		{ static int last; for (int p = 0; p < 2; p++) if (menuPad[p] >= 0 && pads[menuPad[p]].down) last = p; const Hand &h = H[last]; const Worn &o = worn[last]; if (h.row == D_WEAPON) infoWeapon(o.weapon); else if (h.row == D_BUILD) infoWare(SL_BUILD, o.build); else if (h.row == D_SHIELD) infoWare(SL_SHIELD, wareWorn(o, SL_SHIELD)); else if (h.row == D_OFF) infoWare(SL_OFF, o.off); else if (h.row == D_SUIT) infoWare(SL_CHEST, o.armor[A_CHEST]); }
		menuFoot("stick_any Choose   a Ready   b Back");
	} else {
		const float w = 400, x = 320 - w * .5f; uiNine("panel", x, 86, w, 336, 28); text(F_TITLE, 320, 99, 40, GOOD, 0, "The duel"); char s[24]; snprintf(s, sizeof s, "First to %d", winsOf[rule[M_WINS] % sizeof winsOf]);
		static const char *const rn[RULES] = {"Arena", "Rounds", "Weapons", "Skin", "Throwing"}; const char *v[RULES] = {wants > 0 || dark > 0 ? "..." : arena.title, s, armsText[rule[M_ARMS] % 3], skinText[rule[M_SKIN] % 3], looseText[rule[M_LOOSE] % 2]};
		for (int i = 0; i < RULES; i++) { const float y = 154 + i * 35; const bool on = at == i; if (on) { rect(x + 14, y, w - 28, 33, {150, 36, 38, 210}); rect(x + 14, y, 4, 33, GOOD); } text(F_TEXT, x + 28, y + 6, 21, on ? GOOD : DIM, -1, "%s", rn[i]); fitText(F_TITLE, x + w - (on ? 42 : 26), y + 3, 26, 250, WHITE, 1, v[i]); if (on) text(F_TITLE, x + w - 24, y + 3, 24, GOOD, 1, ">"); }
		uiButton(x + 70, 340, w - 140, at == M_GO, "Fight!", NULL, false, "swords"); fitText(F_TEXT, 320, 385, 18, w - 40, DIM, 0, helpOf[at]);
		menuFoot("stick_any Choose   a Go   b Back");
	}
	if (dark > 0) rect(L - 40, 0, R - L + 80, 480, {8, 4, 6, (u8)(255 * dark)});
	return !back;
}
