/* The map of the campaign and the parchment that tells its story, see campaign.h. */
#include "campaign.h"
#include "story.h"
#include "arena.h"
#include "armoury.h"
#include "dress.h"
#include "input.h"
#include "profile.h"
#include "sound.h"
#include "stage.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <wiiuse/wpad.h>
static CampaignSave &C = profile.campaign;
int roadAt;

/* ------------------------------------------------------------------ progress */
bool roadWon(int i) { return C.stars[i] & 1; }
int roadStars(int i) { return (C.stars[i] & 1) + (C.stars[i] >> 1 & 1) + (C.stars[i] >> 2 & 1); }
int roadStarsAll() { int n = 0; for (int i = 0; i < roadN; i++) n += roadStars(i); return n; }
static int lastOf(int r) { int k = -1; for (int i = 0; i < roadN; i++) if (road[i].region == r && !(road[i].flags & ROAD_SIDE)) k = i; return k; }      /* the fight that opens the way on */
bool regionDone(int r) { return chapterDone(r) || roadWon(lastOf(r)); }
bool regionOpen(int r) { return r == 0 || regionDone(r - 1); }
bool roadOpen(int i) {
	/* the fights by themselves are there for whoever has been through the chapter, or had already begun with them before there were chapters */
	const Stage &s = road[i]; if (!regionOpen(s.region)) return false; if (chapterDone(s.region)) return true; bool begun = false; for (int k = 0; k < roadN; k++) begun |= road[k].region == s.region && C.stars[k]; if (!begun) return false;
	int won = 0; bool before = true; for (int k = 0; k < i; k++) if (road[k].region == s.region && !(road[k].flags & ROAD_SIDE)) { won += roadWon(k); before &= roadWon(k); }
	return s.flags & ROAD_SIDE ? won >= 2 || regionDone(s.region) : before;
}
static int nextChapter() { for (int r = 0; r < REGIONS; r++) if (!chapterDone(r)) return r; return -1; }
const char *campaignNote() {
	static char s[64]; const int n = nextChapter(); if (!C.begun) return "A new arm, an old story"; if (n < 0) snprintf(s, sizeof s, "%d of %d stars", roadStarsAll(), roadN * 3); else snprintf(s, sizeof s, "Next: %s", chapters[n].name); return s;
}
const char *starText(const Stage &s, int star) {
	static char buf[3][48]; static int k; char *b = buf[k = (k + 1) % 3];
	if (star == 0) return s.kind == KIND_SURVIVE ? "Stay alive" : s.kind == KIND_PROTECT ? "Win, and she lives" : "Win"; if (star == 1) return aimText(s);
	if (s.kind == KIND_SURVIVE) return "Half your blood left"; snprintf(b, sizeof buf[0], "Within %d:%02d", s.seconds / 60, s.seconds % 60); return b;
}
const char *stageIcon(const Stage &s) {
	if (s.kind == KIND_BOSS) return "skull"; if (s.flags & ROAD_UNARMED) return "fist"; if (s.flags & ROAD_BARE) return "feather";
	static const char *const n[] = {"swords", "hourglass", "heart", "arrows", "shield", "skull"}; return n[s.kind];
}

/* ------------------------------------------------------------------ parchment */
void Teller::begin(const Tale *tale, int most) { t = tale; at = 0; shown = age = 0; for (n = 0; n < most && t[n].text && *t[n].text; n++) {} if (n) play(U_CARD); }
bool Teller::step(const Nav &nav, float dt) {
	if (at >= n) return false; const int all = strlen(t[at].text); age += dt; shown += dt * 46;
	if (nav.back) { play(U_BACK); at = n; return false; }
	if (!nav.ok || age < .15f) return true;
	if (shown < all) { shown = all; play(U_MOVE); return true; }
	at++; shown = age = 0; if (at < n) play(U_CARD); else play(U_OK); return at < n;
}
/* how many lines typed() makes of it */
static int rowsOf(Font f, float size, float w, const char *s) {
	int n = 0; char b[160];
	while (*s) { const char *end = s, *q = s; while (*q) { const char *z = q; while (*z == ' ') z++; while (*z && *z != ' ') z++; const int len = z - s; if (len > 159) break; memcpy(b, s, len); b[len] = 0; if (textW(f, size, b) > w && end > s) break; end = q = z; } if (end == s) break; n++; s = end; while (*s == ' ') s++; }
	return n;
}
/* the first n letters of a text whose lines stay where they are while it is written */
static void typed(Font f, float x, float y, float size, float w, Col c, int align, const char *s, int n, float line) {
	char b[160]; const char *from = s;
	while (*from) {
		const char *end = from, *q = from; while (*q) { const char *z = q; while (*z == ' ') z++; while (*z && *z != ' ') z++; int len = z - from; if (len > 159) break; memcpy(b, from, len); b[len] = 0; if (textW(f, size, b) > w && end > from) break; end = q = z; }
		int len = end - from; if (from - s >= n) return; memcpy(b, from, len); b[len] = 0; const float left = align ? x - textW(f, size, b) * .5f : x; int show = n - (from - s); if (show < len) b[show] = 0;
		text(f, left, y, size, c, -1, "%s", b); y += size * line; from = end; while (*from == ' ') from++;
	}
}
void Teller::draw(bool middle) {
	if (at >= n) return; const Tale &l = t[at]; const float L = uiLeft() + 30, R = uiRight() - 30, a = clampf(age * 5, 0, 1); const bool who = l.who != NOBODY_, done = shown >= strlen(l.text);
	if (middle) {
		const float w = 560, x = 320 - w * .5f, y = 138 + (1 - a) * 12; uiNine("paper", x, y, w, 210, 30, {255, 255, 255, (u8)(255 * a)});
		if (who) { rect(x + 28, y + 38, 134, 134, INK); rect(x + 30, y + 40, 130, 130, FACEBACK); stageFace(speakers[l.who], x + 95, y + 105, 130, !done); text(F_TITLE, x + 182, y + 30, 26, INKRED, -1, "%s", speakers[l.who].name); typed(F_TEXT, x + 182, y + 66, 23, w - 214, INK, 0, l.text, (int)shown, 1.14f); }
		else { const int rows = rowsOf(F_TEXT, 26, w - 90, l.text); typed(F_TEXT, 320, y + 103 - rows * 15.6f, 26, w - 90, INK, 1, l.text, (int)shown, 1.2f); }
	} else {
		const float y = 306 + (1 - a) * 14; uiNine("paper", L, y, R - L, 124, 26, {255, 255, 255, (u8)(255 * a)});
		if (who) { rect(L + 12, y + 8, 108, 108, INK); rect(L + 14, y + 10, 104, 104, FACEBACK); stageFace(speakers[l.who], L + 66, y + 62, 104, !done); text(F_TITLE, L + 134, y + 13, 23, INKRED, -1, "%s", speakers[l.who].name); typed(F_TEXT, L + 134, y + 40, 21, R - L - 160, INK, 0, l.text, (int)shown, 1.14f); }
		else { const int rows = rowsOf(F_TEXT, 23, R - L - 70, l.text); typed(F_TEXT, 320, y + 60 - rows * 13.6f, 23, R - L - 70, INK, 1, l.text, (int)shown, 1.18f); }
	}
	for (int i = 0; i < n; i++) rect(320 + (i - n * .5f) * 14, 435, 8, 3, i == at ? GOOD : Col{255, 236, 210, 90});
	uiKeys(at + 1 < n ? "a Next   b Skip" : "a Go on   b Skip", 446);
}

/* ------------------------------------------------------------------ the map */
static const float S = .98f, TOP = -11;
static int reg, sel; static float walk, off; static Teller teller; static bool telling; static int seenOpen = -1;       /* walk: where the marker is, 0 .. 6; seenOpen: how many regions were open when we last looked */
static float shutT;     /* somebody wants to go where the way is still shut: says why */
static V3 onRoad(float w) {
	w = clampf(w, 0, REGIONS - 1); int r = (int)w; if (r >= REGIONS - 1) return v3(regions[REGIONS - 1].x, regions[REGIONS - 1].y, 0);
	float f = (w - r) * (WAY - 1); int k = (int)f; if (k > WAY - 2) k = WAY - 2; f -= k; return v3(lerpf(way[r][k][0], way[r][k + 1][0], f), lerpf(way[r][k][1], way[r][k + 1][1], f), 0);
}
static int openRegions() { int n = 0; while (n < REGIONS && regionOpen(n)) n++; return n; }
enum { STORY = 100 };      /* in the list: the chapter of the region, before its fights */
static int fightsOf(int r, int *list) { int n = 0; list[n++] = STORY; for (int i = 0; i < roadN; i++) if (road[i].region == r) list[n++] = i; return n; }
static void bestLine(int r) { int f[8], n = fightsOf(r, f); sel = 0; if (!chapterDone(r)) return; for (int i = 1; i < n; i++) if (roadOpen(f[i]) && !roadWon(f[i])) { sel = i; break; } }
static void starRow(float x, float y, float w, int have, float gap = 1.f) { for (int i = 0; i < 3; i++) uiPic("icons", "star", x + i * w * gap, y, w, w, i < have ? Col{255, 214, 110, 255} : Col{150, 125, 105, 110}); }
static const char *lootName(const Loot &l) { static char s[48]; const Ware w = wareOf(l.slot, l.item); if (l.slot >= SL_CHEST && l.slot <= SL_LEGS) { snprintf(s, sizeof s, "%s, %s", slotNames[l.slot], w.name); return s; } return w.name; }

/* ------------------------------------------------------------------ the ending: the throne room, the crown, and what it has cost */
static bool endingMenu(const Nav &nav, float dt) {
	static Teller tale; static float t; V3 eye, at; float fov, yaw;
	if (menuFresh()) {
		modeArena("throne"); Kit k; Look l; armouryKit(k, l); k.armor[A_HELM] = AR_GOLD; k.helmet = true; l.helm = HELM_CROWN; if (wareOwned(SL_WEAPON, wareWeapon(W_KINGSWORD))) k.weapon = W_KINGSWORD;
		stageView("menu", 0, eye, at, fov); const V3 spot = stageSpot(eye, at, 3.2f, wide ? .5f : .3f, &yaw); stageOff(-1); stageCast(0, l, k, spot, yaw - .2f, ST_REST); tale.begin(epilogue, epilogueN); t = 0; play(S_CHEER_BIG, .5f);
	}
	static float low; low = menuFresh() ? 1 : lerpf(low, tale.at < tale.n ? 1 : 0, fminf(1, dt * 2)); stageView("menu", dt, eye, at, fov); at.y -= .85f * low; stageDraw(dt, eye, at, fov); gfx2D();      /* above the parchment while it tells */
	if (tale.at < tale.n) { if (!tale.step(nav, dt)) { stagePose(0, ST_PROUD); play(S_BOOM, .7f); play(S_CHEER_BIG); announce(SAY_CHAMPION, 2); } else { tale.draw(false); return true; } }
	t += dt; const float a = clampf(t * 1.5f, 0, 1), L = uiLeft(), y = 60 + (1 - a) * 14; menuShade(L - 40, 330, (u8)(170 * a)); const Stats &s = profile.stats; const struct { const char *name; unsigned n; } line[] = {{"Stars", (unsigned)roadStarsAll()}, {"Men cut down", (unsigned)s.kills}, {"Limbs taken", (unsigned)s.limbs}, {"Heads taken", (unsigned)s.heads}, {"Times you fell", C.deaths}};
	text(F_TITLE, L + 14, y, 58, GOOD, -1, "The end"); text(F_TEXT, L + 16, y + 66, 23, WHITE, -1, "Long live the turnip king.");
	for (int i = 0; i < 5; i++) { if (t < .8f + .35f * i) break; const float Y = y + 116 + i * 38; text(F_TEXT, L + 16, Y + 3, 23, DIM, -1, "%s", line[i].name); if (i) text(F_TITLE, L + 300, Y, 30, WHITE, 1, "%u", line[i].n); else text(F_TITLE, L + 300, Y, 30, GOOD, 1, "%u of %d", line[i].n, roadN * 3); }
	if (t > 2.8f) { uiWrap(F_TEXT, L + 16, y + 316, 20, 300, WHITE, -1, roadStarsAll() < roadN * 3 ? "The road stays open. Some stars are still out there." : "Every star is yours. Gristle has nothing left to say."); uiKeys("a To the map"); }
	return !(t > 1 && (nav.ok || nav.back));
}
bool campaignMenu(const Nav &pressed, float dt) {
	const float L = uiLeft(), R = uiRight(), W = R - L, w = 306; Nav nav = pressed;
	/* a second player joins here with A and leaves with B, both on his own remote */
	if (!telling && menuPad[0] >= 0) {
		if (menuPad[1] < 0) { for (int i = 0; i < 4; i++) if (pads[i].conn && i != menuPad[0] && i != game.side[1].left && pads[i].down & WPAD_BUTTON_A) { menuPartner(i); inputRecentre(i); inputRumble(i, .2f); play(U_READY); nav.ok = false; break; } }
		else if (pads[menuPad[1]].conn && pads[menuPad[1]].down & WPAD_BUTTON_B) { menuPartner(-1); play(U_BACK); nav.back = false; }
	}
#ifdef LL_ROAD    /* tests: the first so many fights are won */
	{ static bool did; if (!did) { did = true; C.begun = 1; for (int r = 0; r < REGIONS && r < LL_ROAD / 5; r++) C.stars[32 + r] = r % 2 ? 3 : 5; for (int i = 0; i < LL_ROAD; i++) C.stars[i] = 1 + i % 4 * 2; C.step = LL_ROAD < roadN ? LL_ROAD : roadN - 1; } }
#ifdef LL_HELM
	profile.armoury.helms |= 1u << LL_HELM; profile.armoury.worn[0].helm = LL_HELM; profile.armoury.worn[0].armor[A_HELM] = AR_GOLD;
#endif
#endif
	if (menuFresh()) {
		const int open = openRegions(); if (C.step >= roadN) C.step = 0; reg = road[C.step].region; int f[8]; fightsOf(reg, f); telling = false;
		if (seenOpen < 0) { const int n = nextChapter(); if (n >= 0 && regionOpen(n)) reg = n; walk = reg; } bestLine(reg);
		if (seenOpen >= 0 && open > seenOpen) { reg = open - 1; play(U_UNLOCK, .8f); bestLine(reg); }
		seenOpen = open;
		C.begun = 1;
	}
	int f[8]; const int n = fightsOf(reg, f); const bool two = menuPad[1] >= 0;
	const bool told = telling;      /* the B that ends the story does not leave the map as well */
	if (telling) { if (!teller.step(nav, dt)) telling = false; }
	else {
		if (nav.dx) { int to = reg + nav.dx; if (to >= 0 && to < REGIONS && regionOpen(to)) { reg = to; bestLine(reg); play(U_MOVE); shutT = 0; } else { play(U_DENIED, .6f); if (to >= 0 && to < REGIONS) shutT = 2.6f; } }
		else menuMove(sel, n, nav);
		if (menuPad[0] >= 0 && (pads[menuPad[0]].down & WPAD_BUTTON_PLUS) && !two) { play(U_OK); menuOpen(armouryMenu, menuPad[0]); }
		if (menuPad[0] >= 0 && (pads[menuPad[0]].down & WPAD_BUTTON_MINUS)) { if (chapterDone(REGIONS - 1)) { play(U_OK); menuOpen(endingMenu, menuPad[0], menuPad[1]); } else { telling = true; teller.begin(prologue, prologueN); } }
		if (nav.ok && f[sel] == STORY) { play(U_OK); play(S_DRUM, .7f); for (int i = 0; i < roadN; i++) if (road[i].region == reg) { C.step = i; break; }
#ifdef LL_WALK    /* tests: =12 the third part of the second chapter */
			extern int walkPlay; if (walkPlay) { storyBegin(walkPlay / 10 % 10, walkPlay % 10, menuPad[0], menuPad[1]); walkPlay = 0; } else
#endif
			storyBegin(reg, chapterFrom(reg), menuPad[0], menuPad[1]); }
		else if (nav.ok) { if (roadOpen(f[sel])) { play(U_OK); play(S_DRUM, .7f); C.step = roadAt = f[sel]; modeStart(campaign, menuPad[0], menuPad[1]); } else play(U_DENIED); }
	}
	/* the marker walks along the road, the map follows it */
	const float d = reg - walk, v = dt * (fabsf(d) > 1.5f ? 2.6f : .95f); static float stepT; if (fabsf(d) > .002f) { walk = fabsf(d) < v ? reg : walk + (d > 0 ? v : -v); if ((stepT -= dt) < 0) { stepT = .24f; play(S_STEP, .35f); } }
	const float edge = L - (320 - halfW), most = 1024 * S - W - edge, free = W - w - 14; auto place = [&](bool right, float mx) { return clampf(right ? mx - free * .5f : mx - (W - free * .5f), edge, most); };
	const float mx = regions[reg].x * S, sides = place(true, mx); const bool right = mx - sides < free - 20; const float want = telling ? clampf(onRoad(walk).x * S - W * .5f, edge, most) : right ? sides : place(false, mx);
	off = menuFresh() ? want : off + (want - off) * fminf(1, dt * 3.2f);
	gfx2D(); const float X = L - off; uiPic("map", NULL, X, TOP, 1024 * S, 512 * S); static float t; t += dt;
	for (int r = 0; r < REGIONS; r++) {
		const bool open = regionOpen(r), done = regionDone(r); const float x = X + regions[r].x * S, y = TOP + (regions[r].y - 34) * S, k = r == reg ? 46 + 2 * sinf(t * 3) : 38;
		uiPicMid("buttons", !open ? "place_shut" : done ? "place_done" : "place_next", x, y, k, k, {255, 255, 255, (u8)(open ? 255 : 190)});
	}
	const V3 m = onRoad(walk); const float bx = X + m.x * S, by = TOP + (m.y - 92 - (fabsf(d) > .002f ? 5 * fabsf(sinf(t * 9)) : 2 * sinf(t * 2.2f))) * S; const Worn &worn = profile.armoury.worn[0];
	uiCrest(bx - 25, by - 25, 50, worn.sign, signColour(worn.colour));
	if (telling) { rect(-120, 0, 880, 480, {16, 8, 6, 150}); teller.draw(true); return true; }
	/* the sheet beside it */
	static float px; const float to = right ? R - w - 12 : L + 12; if (menuFresh()) px = to; px += (to - px) * fminf(1, dt * 9); const float x = px; uiNine("panel", x, 16, w, 416, 28, {255, 255, 255, 245});
	fitText(F_TITLE, x + 20, 26, 31, w - 40, GOOD, -1, regions[reg].name); char b[96];
	if (shutT > 0) { shutT -= dt; snprintf(b, sizeof b, "First the story: %s", chapters[reg].name); fitText(F_TEXT, x + 20, 60, 19, w - 40, BAD, -1, b); } else fitText(F_TEXT, x + 20, 60, 19, w - 40, DIM, -1, regions[reg].text);
	const float step = n > 5 ? 32 : 35;      /* six lines and the text below them just fit */
	for (int i = 0; i < n; i++) {
		const bool tale = f[i] == STORY; const Stage &s = road[tale ? 0 : f[i]]; const bool open = tale || roadOpen(f[i]), on = i == sel; const float y = 86 + i * step; if (on) { uiGlow(x + 12, y, w - 24, 32, {255, 190, 90, 150}); rect(x + 12, y, w - 24, 32, {120, 48, 26, 210}); }
		if (tale) { uiPicMid("icons", "scroll", x + 32, y + 16, 27, 27, {255, 214, 110, 255}); fitText(F_TITLE, x + 52, y + 3, 23, w - (chapterDone(reg) ? 110 : 70), GOOD, -1, chapters[reg].name); if (chapterDone(reg)) uiPic("icons", chapterSpared(reg) ? "heart" : "skull", x + w - 46, y + 5, 22, 22, chapterSpared(reg) ? Col{150, 220, 140, 255} : Col{255, 130, 104, 255}); continue; }
		uiPicMid(open ? "icons" : "buttons", open ? stageIcon(s) : "lock", x + 32, y + 16, 24, 24, {255, 255, 255, (u8)(open ? 255 : 120)}); fitText(F_TEXT, x + 50, y + 5, 21, w - 128, open ? WHITE : Col{255, 236, 210, (u8)(on ? 210 : 130)}, -1, open ? s.name : "An extra fight");
		if (open) starRow(x + w - 72, y + 8, 17, roadStars(f[i]), 1.05f);
	}
	const bool tale = f[sel] == STORY; const Stage &s = road[tale ? 0 : f[sel]]; const bool open = tale || roadOpen(f[sel]); float y = 86 + n * step + 5; rect(x + 24, y, w - 48, 1, {255, 236, 210, 60}); y += 7;
	if (tale) {
		uiWrap(F_TEXT, x + 20, y, 20, w - 40, WHITE, -1, chapters[reg].what); y += 48; const int from = chapterFrom(reg), all = chapterRooms(reg);
		if (from) snprintf(b, sizeof b, "Goes on at part %d of %d", from + 1, all); else if (chapterDone(reg)) snprintf(b, sizeof b, "%s   Best: %d:%02d", chapterSpared(reg) ? "You spared the end of it." : "You struck.", C.best[32 + reg] / 6, C.best[32 + reg] % 6 * 10); else snprintf(b, sizeof b, "%d parts, and somebody at the end", all);
		fitText(F_TEXT, x + 20, y, 19, w - 40, DIM, -1, b); y += 26; uiPic("things", "coin", x + 18, y, 24, 24); text(F_TEXT, x + 46, y + 1, 20, GOOD, -1, "%d", chapterDone(reg) ? chapters[reg].gold / 3 : chapters[reg].gold); if (turnipFound(reg)) fitText(F_TEXT, x + w - 20, y + 1, 19, w - 130, GOOD, 1, "Golden turnip found");
	}
	else if (!open) {
		snprintf(b, sizeof b, "Opens when you have been through the story here.");
		uiPicMid("buttons", "lock", x + 31, y + 13, 22, 22); uiWrap(F_TEXT, x + 50, y + 2, 20, w - 70, BAD, -1, b);
	}
	else {
		fitText(F_TEXT, x + 20, y, 20, w - 40, WHITE, -1, s.what); y += 27;
		for (int i = 0; i < 3; i++, y += 23) { const bool have = C.stars[f[sel]] >> i & 1; uiPic("icons", "star", x + 20, y, 18, 18, have ? Col{255, 214, 110, 255} : Col{150, 125, 105, 110}); fitText(F_TEXT, x + 44, y - 1, 20, w - 62, have ? GOOD : DIM, -1, starText(s, i)); }
		y += 4; uiPic("things", "coin", x + 18, y, 24, 24); text(F_TEXT, x + 46, y + 1, 20, GOOD, -1, "%d", roadWon(f[sel]) ? s.gold / 3 : s.gold);
		if (s.loot.slot >= 0) { const Ware q = wareOf(s.loot.slot, s.loot.item); const bool own = wareOwned(s.loot.slot, s.loot.item); const float iw = !strcmp(q.atlas, "weapons") ? 40 : 24; if (q.pic) uiPic(q.atlas, q.pic, x + 92, y - 1, iw, 24, {255, 255, 255, (u8)(own ? 110 : 255)}); fitText(F_TEXT, x + 98 + iw, y + 1, 20, w - 116 - iw, own ? DIM : WHITE, -1, own ? "Yours" : lootName(s.loot)); }
	}
	/* all stars, and the purse, on a plate below all places of the map: the map is too bright to write on */
	char c[16]; snprintf(b, sizeof b, "%d of %d", roadStarsAll(), roadN * 3); snprintf(c, sizeof c, "%u", (unsigned)profile.gold);
	const float bw = textW(F_TITLE, 24, b), cw = textW(F_TITLE, 24, c), pw = bw + cw + 100, sx = right ? L : fminf(px + w + 12, R - pw);
	uiNine("panel", sx, 390, pw, 42, 16, {255, 255, 255, 240}); uiPicMid("icons", "star", sx + 25, 411, 23, 23, {255, 214, 110, 255}); text(F_TITLE, sx + 41, 397, 24, WHITE, -1, "%s", b); uiPicMid("things", "coin", sx + bw + 65, 411, 23, 23); text(F_TITLE, sx + bw + 81, 397, 24, GOOD, -1, "%s", c);
	if (two || partnerWaits(menuPad[0]) >= 0) { /* who plays along, above the purse */
		const char *t1 = two ? "Two players" : "Second player?", *t2 = two ? "B on the second remote: leave" : "A on the other remote: join"; const float qw = fmaxf(textW(F_TITLE, 22, t1), textW(F_TEXT, 18, t2)) + 32, qx = right ? L : R - qw;
		uiNine("panel", qx, 16, qw, 62, 18, {255, 255, 255, 240}); text(F_TITLE, qx + 16, 23, 22, two ? GOOD : WHITE, -1, "%s", t1); text(F_TEXT, qx + 16, 48, 18, DIM, -1, "%s", t2);
	}
	menuFoot(two ? open ? "pad_sides Travel   pad_updown Choose   a Fight   minus Story   b Back" : "pad_sides Travel   pad_updown Choose   minus Story   b Back" : !open ? "pad_sides Travel   pad_updown Choose   plus Armoury   minus Story   b Back" : "pad_sides Travel   pad_updown Choose   a Fight   plus Armoury   minus Story   b Back");
	return told || !nav.back;
}
