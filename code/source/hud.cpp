/* What stands on the picture of a fight, see hud.h. The rule for everything here: calm. A thing shows when it matters and fades when it does not. */
#include "view.h"
#include "hud.h"
#include "hints.h"
#include "intro.h"
#include "armoury.h"
#include "bosses.h"
#include "camera.h"
#include "fight.h"
#include "finisher.h"
#include "heart.h"
#include "input.h"
#include "items.h"
#include "kin.h"
#include "menu.h"
#include "mind.h"
#include "mode.h"
#include "profile.h"
#include "sound.h"
#include "style.h"
#include "tutor.h"
#include "ui.h"
#include "world.h"
#include <initializer_list>
#include <math.h>
#include <stdio.h>
#include <string.h>

static const Col RED = {255, 128, 112, 255}, BLUE = {140, 186, 255, 255}, STEEL = {186, 200, 220, 255}, DARK = {20, 9, 13, 255};
static Col fade(Col c, float a) { c.a = (u8)(c.a * clampf(a, 0, 1)); return c; }
static Col mix(Col a, Col b, float k) { return {(u8)lerpf(a.r, b.r, k), (u8)lerpf(a.g, b.g, k), (u8)lerpf(a.b, b.b, k), (u8)lerpf(a.a, b.a, k)}; }
static float go(float v, float to, float step) { return v < to ? fminf(to, v + step) : fmaxf(to, v - step); }

static struct { float a, lost, was; int id; float phase; } big;
/* ------------------------------------------------------------------ what each half remembers */
struct Arc { V3 from; float t; };
struct Warn { int who; float t, all; };
struct Note { char s[40]; int points; float t; };
struct Flying { V3 from; int kind, amount; float t; };
struct Half {
	u16 body; float lost, wait;                                  /* what a blow just took: stays white for a moment */
	float breathA, furyA, figureA, weaponT, supplyA, lowA; int weapon, off;
	Arc arc[4]; Warn warn[4]; Note deed[3]; Flying fly[8]; int gain[GAINS]; float gainT[GAINS], gainPop[GAINS];
	float tagA[MAXF], tagLost[MAXF], tagBlood[MAXF], tagSeen[MAXF];     /* the small bars over the heads */
	float signA, pickA, rankA, rankPop; int rank, rankShown; float comboPop; int combo;
	float infoT, infoA, ownY, praiseY; V3 pickAt; char pickName[24]; float signX, signY; int signSide;                 /* -1, 1: on which side of him the sign stands */
	char said[48]; Col saidC; float saidT, msgWas;                       /* the word in the middle: two lines stay longer than one */
};
static Half halves[2]; static float clock_;                          /* clock_: real time, for pulses */
static struct { char title[48], sub[80]; Col c; float t, all; } banner; bool hudOff;
void hudReset() { for (auto &h : halves) { h = Half(); h.weapon = -1; h.weaponT = 3; h.rank = 0; h.msgWas = 9; } banner.t = 0; }
void hudBanner(const char *title, const char *sub, Col c, float secs) { snprintf(banner.title, sizeof banner.title, "%s", title); snprintf(banner.sub, sizeof banner.sub, "%s", sub ? sub : ""); banner.c = c; banner.t = 0; banner.all = secs; }
void hudGain(int slot, int kind, int amount, V3 from) {
	Half &h = halves[slot & 1]; if (!amount) return;
	int k = 0; for (int i = 0; i < 8; i++) if (h.fly[i].amount == 0) { k = i; break; } else if (h.fly[i].t > h.fly[k].t) k = i;
	if (h.fly[k].amount) { h.gain[h.fly[k].kind] += h.fly[k].amount; }
	h.fly[k] = {from, kind, amount, 0};
}

/* ------------------------------------------------------------------ shapes */
/* part of a ring, angles from the top, clockwise; the inner side fades away when soft */
static void ring(float x, float y, float r0, float r1, float a0, float a1, Col c, bool soft = false, float flat = 1) {
	const int n = 3 + (int)(fabsf(a1 - a0) * 6); Col in = soft ? fade(c, 0) : c;
	for (int i = 0; i < n; i++) {
		float u = a0 + (a1 - a0) * i / n, v = a0 + (a1 - a0) * (i + 1) / n, e0 = soft ? sinf((float)M_PI * i / n) : 1, e1 = soft ? sinf((float)M_PI * (i + 1) / n) : 1;
		auto p = [&](float a, float r) { return v3(x + sinf(a) * r, y - cosf(a) * r * flat, 0); };
		quad4(p(u, r0), fade(in, e0), p(u, r1), fade(c, e0), p(v, r1), fade(c, e1), p(v, r0), fade(in, e1));
	}
}
static void disc(float x, float y, float r, Col c) { for (int i = 0; i < 5; i++) { float a = i * (float)M_PI / 5, b = a + (float)M_PI / 5; quad(v3(x - r * cosf(a), y - r * sinf(a), 0), v3(x - r * cosf(b), y - r * sinf(b), 0), v3(x + r * cosf(b), y + r * sinf(b), 0) , v3(x + r * cosf(a), y + r * sinf(a), 0), c); } }
/* a piece of a person: a line that is thick at both ends */
static void bone_(float x0, float y0, float w0, float x1, float y1, float w1, Col c) {
	float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < .01f) return; dx /= l; dy /= l;
	quad(v3(x0 - dy * w0, y0 + dx * w0, 0), v3(x0 + dy * w0, y0 - dx * w0, 0), v3(x1 + dy * w1, y1 - dx * w1, 0), v3(x1 - dy * w1, y1 + dx * w1, 0), c);
}
/* The figure: what is still there, how much each part took, and the armour over it. x: its middle, 64 high at s 1 */
static void figure(const Fighter &f, float x, float y, float s, float a) {
	struct Part { s8 bone; float x0, y0, w0, x1, y1, w1; };
	static const Part part[] = {{CHEST, 0, 15, 8, 0, 28, 6.4f}, {PELVIS, 0, 29, 6.2f, 0, 35, 6.6f}, {UARM_L, -10.5f, 16, 3.2f, -13, 26, 2.8f}, {FARM_L, -13.2f, 27.5f, 2.8f, -14.5f, 38.5f, 2.5f}, {UARM_R, 10.5f, 16, 3.2f, 13, 26, 2.8f}, {FARM_R, 13.2f, 27.5f, 2.8f, 14.5f, 38.5f, 2.5f},
		{THIGH_L, -4, 37, 3.6f, -5, 48.5f, 3.1f}, {SHIN_L, -5.2f, 50, 3.1f, -5.8f, 62.5f, 2.6f}, {THIGH_R, 4, 37, 3.6f, 5, 48.5f, 3.1f}, {SHIN_R, 5.2f, 50, 3.1f, 5.8f, 62.5f, 2.6f}};
	auto look = [&](int b, bool &on) {
		on = f.state != DOWN && has(f.c, b); if (!on) return Col{120, 34, 38, 130};
		if (f.broken & 1 << b) return Col{190, 60, 70, 255};
		const Body &q = bodies[f.c.body[b]]; return mix({238, 226, 206, 255}, {232, 58, 40, 255}, q.gen ? 1 : clampf(q.dmg / fmaxf(q.tough, 1), 0, 1));
	};
	auto worn = [&](int b) { const int set = f.kit.armor[slotOf[b] < 0 ? 0 : slotOf[b]]; const float full = armorSets[set].tough * (slotOf[b] == A_CHEST ? 1.6f : 1) * f.mods.tough; return slotOf[b] < 0 || !set || full <= 0 ? 0 : clampf(f.armor[b] / full, 0, 1); };
	auto line = [&](const Part &p, float more, Col c) { bone_(x + p.x0 * s, y + p.y0 * s - more * .4f, p.w0 * s + more, x + p.x1 * s, y + p.y1 * s + more * .4f, p.w1 * s + more, c); };
	for (auto &p : part) line(p, 1.9f, fade(DARK, a * .75f));
	disc(x, y + 7 * s, 6.4f * s + 1.6f, fade(DARK, a * .75f)); bool on;
	for (auto &p : part) {
		Col c = look(p.bone, on); line(p, on ? 0 : -1.4f, fade(c, a));
		if (float w = on ? worn(p.bone) : 0; w > 0) line(p, -.9f * s, fade(mix(armorSets[f.kit.armor[slotOf[p.bone]]].col, {150, 172, 204, 255}, .45f), a * (.45f + .55f * w)));      /* steel over it */
	}
	Col c = look(HEAD, on); disc(x, y + 7 * s, (on ? 5.6f : 4) * s, fade(c, a)); if (on && has(f.c, HELMET)) bone_(x, y + 1.4f * s, 4.4f * s, x, y + 7.4f * s, 5.4f * s, fade({150, 172, 204, 255}, a));
}
/* a line that never runs out of the picture. "MAIN - and what to do" becomes two lines */
static void line(float x, float y, float size, float most, Col c, const char *s) { float w = textW(F_TITLE, size, s); text(F_TITLE, x, y, w > most ? size * most / w : size, c, 0, "%s", s); }
/* what is taken already in this half: words over heads look for a free place below it, and are left out when there is none near */
struct Box { float x0, y0, x1, y1; }; static Box taken[28]; static int takenN;
static void take(float x0, float y0, float x1, float y1) { if (takenN < 28 && y1 > y0) taken[takenN++] = {x0, y0, x1, y1}; }
static Box kept[2], keep;                                                  /* keep: what the mode has drawn on itself in this half */
void hudKeep(int slot, float x0, float y0, float x1, float y1) { kept[slot & 1] = {x0, y0, x1, y1}; }
/* the free place at the top between the player's bars and the right corner: its middle and width. Words stand there, not on the faces */
static float topPlace(float &w) { if (game.split) { w = wide ? 230 : 124; return 320; } w = wide ? 290 : 284; return wide ? 320 : 388; }
void hudCue(int slot, const char *s, Col c, float size) { float w; const float x = topPlace(w), y = game.split ? 84 : 14, tw = fminf(textW(F_TITLE, size, s), w); line(x, y, size, w, c, s); hudKeep(slot, x - tw * .5f - 6, y, x + tw * .5f + 6, y + size); }
/* "SHORT SWING - wind up more" comes from the rules; here it is "Short swing" and "Wind up more". True: two lines */
static bool sentences(const char *msg, char *s, int size, char *&more) {
	snprintf(s, size, "%s", msg); more = strstr(s, " - "); if (more) { *more = 0; more += 3; if (*more >= 'a' && *more <= 'z') *more -= 32; }
	for (char *q = s; *q; q++) if (q > s && *q >= 'A' && *q <= 'Z') *q += 32;
	return more != NULL;
}
static bool same(const char *a, const char *b) { for (; *a && *b; a++, b++) if ((*a | 32) != (*b | 32)) return false; return *a == *b; }
/* the right column says it already */
static bool twice(const Half &h) {
	static const char *const pair[][2] = {{"HEAD OFF", "Off with his head"}, {"CUT IN HALF", "In two halves"}, {"RUN THROUGH", "Skewered"}, {"SKULL CRUSHED", "Skull cracker"}, {"LEG OFF", "No leg to stand on"}};
	for (auto &d : h.deed) if (d.t > 0) { if (same(h.said, d.s)) return true; for (auto &p : pair) if (!strcmp(h.said, p[0]) && !strcmp(d.s, p[1])) return true; }
	return false;
}
static float messageY(const Half &h, float x, float w) {
	const float y = game.split ? clampf(h.ownY + 2, 84, 112) : 22; return keep.y1 > y && keep.y0 < y + 36 && keep.x1 > x - w * .5f && keep.x0 < x + w * .5f ? keep.y1 + 4 : y;
}
static void message(const Half &h, bool draw) {
	if (h.saidT <= 0 || twice(h)) return;
	float w; const float x = topPlace(w), y = messageY(h, x, w), size = game.split ? 27 : 32, a = clampf(h.saidT * 2.5f, 0, 1), pop = clampf((h.saidT - (strstr(h.said, " - ") ? 2.08f : 1.18f)) * 8, 0, 1); char s[48], *more; const bool two = sentences(h.said, s, sizeof s, more);
	if (!draw) { const float tw = fminf(w, fmaxf(textW(F_TITLE, size, s), two ? textW(F_TEXT, game.split ? 19 : 21, more) : 0)); take(x - tw * .5f, y, x + tw * .5f, y + size + (two ? 23 : 0)); return; }
	line(x, y - 4 * pop, size + 7 * pop, w, fade(h.saidC, a), s); if (two) fitText(F_TEXT, x, y + size + 1, game.split ? 19 : 21, w, fade(WHITE, a), 0, more);
}
static void trouble(const Pad &p) {
	if (p.conn && (!p.mp || p.calibrated)) return;
#ifdef LL_AUTO                                   /* test builds play by themselves */
	return;
#endif
	const float w = fminf(halfW * 2 - 20, 430); uiNine("panel", 320 - w / 2, 288, w, 92, 22);
	line(320, 300, 32, w - 50, p.conn ? GOOD : BAD, p.conn ? "Lay the remote down" : "Remote lost"); fitText(F_TEXT, 320, 340, 21, w - 50, WHITE, 0, p.conn ? "It has to lie completely still for a second" : "Press A on it to go on");
}

/* ------------------------------------------------------------------ the player's own corner */
static void statusRow(const Fighter &f, float x, float y, float size, float a, int align) {
	static const char *const icon[STATUSES] = {"flame", "drop", "frost", "poison", "lightning", "boot"}; int n = 0; for (int i = 0; i < ST_DOWN; i++) n += f.status[i] > 0;
	if (align == 0) x -= n * (size + 3) * .5f; else if (align > 0) x -= n * (size + 3);
	for (int i = 0; i < ST_DOWN; i++) if (f.status[i] > 0) { uiPic("icons", icon[i], x, y, size, size, fade(statusKinds[i].col, a * (f.status[i] < .8f ? .5f + .5f * sinf(clock_ * 16) : 1))); x += size + 3; }
}
static void own(const Fighter &v, Half &h, float L, float R) {
	const bool small = game.split, narrow = !wide; const float k = small ? .62f : .82f, w = small ? fminf(210, (R - L) * .58f) : narrow ? 218 : 262; float x = L, y = 14;
	const float low = clampf((.3f - v.blood) * 6, 0, 1); Col c = game.split ? v.id ? RED : BLUE : WHITE;
	if (low > 0 && v.state == ALIVE) { float p = .5f + .5f * sinf(clock_ * 9); uiNine("glow", x - 14, y - 12, w + 28, 56 * k + 24, 30, {255, 40, 30, (u8)(170 * low * p)}, true); }
	uiBar("health", x, y, w, v.blood, h.lost, false, k);
	const char *sign = signName(profile.armoury.worn[v.id == SLOT_BLUE].sign);
	if (low > 0) uiPicMid("icons", "heart", x + 25 * k, y + 28 * k, (34 + 5 * sinf(clock_ * 9)) * k, (34 + 5 * sinf(clock_ * 9)) * k, {255, 90, 80, 255}); else uiPicMid("signs", sign, x + 25 * k, y + 28 * k, 32 * k, 32 * k, game.split ? c : GOOD);
	y += 56 * k - 5 * k; const float x2 = x + 40 * k, w2 = w - 46 * k;
	if (h.breathA > .02f) {
		if (v.stamina < .2f) uiNine("glow", x2 - 10, y - 9, w2 + 20, 32 * k * .85f + 18, 26, {255, 210, 90, (u8)(150 * h.breathA * (.5f + .5f * sinf(clock_ * 12)))}, true);
		uiBar("breath", x2, y, w2, v.stamina, 0, false, k * .85f, (u8)(255 * h.breathA)); y += 32 * k * .85f * h.breathA - 2;
	}
	const Fury &q = furies[v.id];
	if (h.furyA > .02f) {
		if (q.ready || q.on) uiNine("glow", x2 - 10, y - 9, w2 + 20, 40 * k * .8f + 18, 26, {255, 120, 30, (u8)(220 * h.furyA * (.6f + .4f * sinf(clock_ * 8)))}, true);
		uiBar("fury", x2, y, w2, q.on && q.all > 0 ? q.left / q.all : q.bar, 0, false, k * .8f, (u8)(255 * h.furyA)); y += 40 * k * .8f * h.furyA;
		if (q.ready && !q.on) { const bool nun = v.pad >= 0 && pads[v.pad].nunchuk; text(F_TITLE, x2 + 8, y, small ? 20 : 23, fade(GOOD, .7f + .3f * sinf(clock_ * 8)), -1, "Fury"); float tx = x2 + 14 + textW(F_TITLE, small ? 20 : 23, "Fury"); uiPic("motions", "raise", tx, y - 1, 26, 26); uiPic("buttons", nun ? "z" : "2", tx + 26, y - 1, 26, 26); y += 27; }
	}
	statusRow(v, x2 + 4, y + 2, small ? 20 : 24, 1, -1); bool any = false; for (int i = 0; i < ST_DOWN; i++) any |= v.status[i] > 0; if (any) y += small ? 24 : 28;
	h.ownY = y; if (h.figureA > .02f) figure(v, x + (small ? 17 : 21), y + 8, small ? .78f : 1, h.figureA);
}
/* what the hands hold: lower left. The name only for a moment after a change, the supply as long as there is one */
static void hands(const Fighter &v, Half &h, float L, float R) {
	const bool small = game.split; const float base = small ? 424 : 420; float x = L;
	if (v.knives) {
		const float s = small ? 40 : 46; uiPic("bars", "slot", x, base - s + 26, s, s, fade(WHITE, .95f)); const char *pic = NULL; (void)pic; uiWeapon(v.kit.off, x + 1, base - s + 26 + s * .25f, s - 2);
		text(F_TITLE, x + s + 2, base - s + 28, small ? 24 : 28, WHITE, -1, "%d", v.knives); uiPic("buttons", v.pad >= 0 && !pads[v.pad].nunchuk ? "2" : "z", x + s + 2, base + 2, 22, 22, fade(WHITE, .85f)); x += s + 34;
	}
	if (h.weaponT < 3) { const float a = clampf((3 - h.weaponT) * 2, 0, 1) * clampf(h.weaponT * 6, 0, 1), w = small ? 92 : 112; uiWeapon(v.weapon, x, base - w * .5f + 26, w, fade(WHITE, a)); text(F_TEXT, x + w + 6, base + (small ? -10 : -8), small ? 20 : 23, fade(WHITE, a), -1, "%s", inHand(v)); }
	/* the heavy blow gathers: a bar that grows from the middle, low in the picture */
	if (v.charge > .12f && v.state == ALIVE) {
		const float w = 64 * v.charge, y = big.a > .1f ? 336 : small ? 398 : 392;      /* with a boss his name and bar lie at the bottom */ Col c = v.charged ? Col{255, 246, 220, 255} : GOOD; rect(320 - 67, y - 3, 134, 11, {20, 9, 13, 150}); rect(320 - w, y, w * 2, 5, c);
		if (v.charged) uiNine("glow", 320 - 67 - 22, y - 25, 134 + 44, 55, 26, {255, 200, 90, (u8)(200 + 55 * sinf(clock_ * 20))}, true);
	}
}

/* ------------------------------------------------------------------ signs in the world */
static bool where(int s, V3 p, float &x, float &y) { return worldPoint(s, p, x, y); }
static V3 headOf(const Fighter &f) { int b = f.c.body[HEAD]; if (b < 0 || !bodies[b].used || !has(f.c, HEAD)) b = f.c.body[CHEST]; return b >= 0 && bodies[b].used ? bodies[b].pos + v3(0, (has(f.c, HELMET) ? .33f : .27f) * f.c.size, 0) : f.pos + v3(0, 1.9f * f.c.size, 0); }
static bool bossMan(const Fighter &f) { return f.type && !f.player && f.type->flags & FB_BOSS; }
static bool freePlace(float x0, float x1, float &y, float h, float most) {
	const float from = y; bool moved = true; for (int n = 0; n < 8 && moved; n++) { moved = false; for (int i = 0; i < takenN; i++) { const Box &b = taken[i]; if (x0 < b.x1 && x1 > b.x0 && y < b.y1 && y + h > b.y0) { y = b.y1 + 1; moved = true; } } }
	if (moved || y - from > most) return false;
	take(x0, y, x1, y + h); return true;
}
/* name and health over a head */
static void tag(const Fighter &f, int s, Half &h, float L, float R, bool aim) {
	float x, y; const float a = h.tagA[f.id]; if (a < .02f || !where(s, headOf(f), x, y) || x < L - 30 || x > R + 30 || y > 470 || y < -60) return;
	const float d = len(f.pos - fighters[s].pos), k = clampf(1.25f - d * .055f, .72f, 1) * (game.split ? .85f : 1), w = (aim ? 92 : 58) * k, bh = (aim ? 7 : 5) * k; const char *name = kinTag(f.id); if (!name) name = f.name; const float nw = aim ? fmaxf(w, fminf(textW(F_TEXT, 20 * k, name), 150)) : w, up = bh + 3 + (aim ? 21 * k + 2 : 0); x = clampf(x, L + nw * .5f, R - nw * .5f); y = clampf(y, 10 + up, 440) - up; if (!freePlace(x - nw * .5f, x + nw * .5f, y, up + 2, aim ? 130 : 70)) return;
	y += up;
	const float blood = clampf(f.blood, 0, 1), lost = clampf(h.tagLost[f.id], 0, 1 - blood);
	rect(x - w * .5f - 2, y - bh - 2, w + 4, bh + 4, fade({16, 8, 12, 215}, a)); rect(x - w * .5f - 2, y - bh - 2, w + 4, 1, fade({150, 150, 162, 200}, a));
	rect(x - w * .5f, y - bh, w * blood, bh, fade(f.team == fighters[s].team ? Col{96, 190, 92, 255} : Col{214, 40, 36, 255}, a)); rect(x - w * .5f, y - bh, w * blood, bh * .4f, fade({255, 150, 130, 110}, a)); rect(x - w * .5f + w * blood, y - bh, w * lost, bh, fade({255, 240, 210, 255}, a));
	if (aim) { fitText(F_TEXT, x, y - bh - 21 * k - 2, 20 * k, 150, fade(WHITE, a * .95f), 0, name); y -= 21 * k; }
	statusRow(f, x, y - bh - 21 * k, 18 * k, a, 0);
}
static void shoutsOver(int s, float L, float R);
static void tags(int s, Half &h, float L, float R) {
	const Fighter &v = fighters[s];
	if (v.target >= 0 && fighters[v.target].state != DOWN && v.target != s) tag(fighters[v.target], s, h, L, R, true);
	for (auto &f : fighters) if (f.id != s && f.id != v.target && f.state != DOWN) tag(f, s, h, L, R, false);
	shoutsOver(s, L, R);
}
/* what they shout */
static void shoutsOver(int s, float L, float R) {
	const Fighter &v = fighters[s];
	for (auto &f : fighters) {
		const Shout &q = shouts[f.id]; float x, y; if (q.t <= 0 || !q.text || f.state != ALIVE || !where(s, headOf(f), x, y) || x < L || x > R) continue;
		if (float bt = 0; bossSpeaks(bt) == q.text && bt > 0) continue;      /* a boss has his large line at the bottom */
		const float size = game.split ? 18 : 21, w = textW(F_TEXT, size, q.text), a = clampf(q.t * 3, 0, 1); x = clampf(x, L + w * .5f + 6, R - w * .5f - 6); y = clampf(y - (f.id == v.target ? 60 : 42), 12, 400); if (!freePlace(x - w * .5f - 7, x + w * .5f + 7, y, size + 4, 110)) continue;
		rect(x - w * .5f - 7, y, w + 14, size + 3, fade({20, 9, 13, 150}, a)); text(F_TEXT, x, y + 1, size, fade({255, 236, 190, 255}, a), 0, "%s", q.text);
	}
}
void hudShouts(int slot) { takenN = 0; take(uiLeft() - 10, 0, uiRight() + 10, 106); shoutsOver(slot, uiLeft(), uiRight()); }
/* an arrow at the rim: somebody strikes from where you do not look. It beats faster the nearer the blow is */
static void warnings(int s, Half &h, float L, float R) {
	const Fighter &v = fighters[s]; const float cx = 320, cy = 246, rx = (R - L) * .5f - 26, ry = 172;
	for (auto &q : h.warn) if (q.t > 0) {
		const Fighter &f = fighters[q.who]; if (f.state != ALIVE) { q.t = 0; continue; }
		V3 to = f.pos - v.pos; to.y = 0; to = norm(to); const V3 F = v3(-sinf(v.yaw), 0, -cosf(v.yaw)), Rt = v3(cosf(v.yaw), 0, -sinf(v.yaw)); const float a = atan2f(dot(to, Rt), dot(to, F));
		const float x = cx + sinf(a) * rx, top = (x > R - 130 ? h.praiseY : x < L + 200 ? h.ownY : 0) + 34, y = fmaxf(cy - cosf(a) * ry, fminf(top, 330)) /* below the writing in the corners */, near_ = 1 - clampf(q.t / fmaxf(q.all, .1f), 0, 1), beat = .55f + .45f * sinf(clock_ * (14 + 26 * near_)), z = (game.split ? 15 : 19) * (1 + .35f * near_ + .12f * beat);
		const V3 d = v3(sinf(a), -cosf(a), 0), e = v3(-d.y, d.x, 0), p = v3(x, y, 0); Col c = {255, 48, 34, (u8)(130 + 125 * beat)};
		disc(x, y, z * 1.9f, {255, 30, 20, (u8)(46 * beat)});
		auto head = [&](float g, Col k) { tri(p + d * (z * 1.05f * g + (g > 1 ? 2.f : 0)), p - d * (z * .75f * g) + e * (z * .95f * g), p - d * (z * .28f * g), k); tri(p + d * (z * 1.05f * g + (g > 1 ? 2.f : 0)), p - d * (z * .28f * g), p - d * (z * .75f * g) - e * (z * .95f * g), k); };
		head(1.3f, {24, 6, 8, 220}); head(1, c);
	}
}
static void hurts(int s, Half &h, float L, float R) { /* where the last blows came from */
	const Fighter &v = fighters[s];
	for (auto &q : h.arc) if (q.t > 0) {
		V3 to = q.from - v.pos; to.y = 0; if (len(to) < .05f) continue; to = norm(to); const float a = atan2f(dot(to, v3(cosf(v.yaw), 0, -sinf(v.yaw))), dot(to, v3(-sinf(v.yaw), 0, -cosf(v.yaw)))), r = fminf((R - L) * .40f, 168), k = clampf(q.t * 1.6f, 0, 1);
		ring(320, 246, r - 20, r + 4 * k, a - .42f, a + .42f, {235, 30, 24, (u8)(210 * k)}, true, .86f);
	}
}
static void pickUp(int s, Half &h) {
	const Fighter &v = fighters[s]; float x, y; if (h.pickA < .02f || !where(s, h.pickAt + v3(0, .22f, 0), x, y)) return;
	const float size = game.split ? 18 : 21, w = textW(F_TEXT, size, h.pickName) + 34; bool near_ = v.target >= 0 && alive(v.target) && len(fighters[v.target].pos - v.pos) < 2.4f; const float a = h.pickA * (near_ ? .72f : 1);
	x = clampf(x, 320 - halfW + w * .5f + 12, 320 + halfW - w * .5f - 12); y = clampf(y, 150, big.a > .1f ? 352 : 412) - 28; if (!freePlace(x - w * .5f - 4, x + w * .5f + 4, y, 28, 60)) return;
	y += 28;
	rect(x - w * .5f - 4, y - 28, w + 8, 27, fade({20, 9, 13, 165}, a)); tri(v3(x - 6, y - 1, 0), v3(x + 6, y - 1, 0), v3(x, y + 6, 0), fade({20, 9, 13, 165}, a)); uiPic("buttons", "b", x - w * .5f, y - 28, 27, 27, fade(WHITE, a)); text(F_TEXT, x - w * .5f + 31, y - 26, size, fade(WHITE, a), -1, "%s", h.pickName);
}
/* where the sign of the finisher is: beside the man, not on him, and beside the column on the right */
static void signPlace(const Half &h, float r, float &x, float &y) {
	y = clampf(h.signY, 150 + r, 400 - r); x = clampf(h.signX + (h.signSide < 0 ? -1 : 1) * (r + (game.split ? 36 : 50)), 320 - halfW + r + 14, 320 + halfW - r - (h.praiseY > y - r - 34 ? wide ? 166 : game.split ? 100 : 150 : 14));
}
/* the finisher: which swing, and how long there is */
static void sign(int s, Half &h) {
	static const char *const way[FW_WAYS] = {"left", "right", "up", "down", "stab"}; const Finisher &q = finishers[s]; if (h.signA < .02f) return;
	if (q.offer) { where(s, q.at, h.signX, h.signY); if (!h.signSide) h.signSide = h.signX - (game.split ? 46 * 2 + 36 : 56 * 2 + 50) > 320 - halfW + 14 ? -1 : 1; }
	float x, y; const float r = (game.split ? 46 : 56) * (1 + .18f * (1 - h.signA)), m = q.offer ? clampf(q.match, 0, 1) : 0, a = h.signA; signPlace(h, r, x, y);
	{ const float d = h.signX > x ? 1 : -1, px = x + d * (r + 3); tri(v3(px, y - 9, 0), v3(px, y + 9, 0), v3(px + d * 13, y, 0), fade(GOOD, a)); }        /* points at him */
	disc(x, y, r, fade({20, 9, 13, 190}, a)); if (m > .3f) uiNine("glow", x - r - 18, y - r - 18, 2 * r + 36, 2 * r + 36, 34, {255, 200, 80, (u8)(230 * m * a)}, true);
	const float left = q.offer && q.all > 0 ? clampf(q.left / q.all, 0, 1) : 0; ring(x, y, r - 5, r + 2, 0, 2 * (float)M_PI, fade({80, 60, 56, 220}, a)); ring(x, y, r - 5, r + 2, 0, 2 * (float)M_PI * left, fade(left < .35f ? Col{255, 80, 60, 255} : Col{255, 206, 100, 255}, a));
	const float p = 1 + .05f * sinf(clock_ * 14); uiPicMid("motions", way[q.way < 0 || q.way >= FW_WAYS ? 0 : q.way], x, y, r * 1.62f * p, r * 1.62f * p, fade(WHITE, a)); text(F_TITLE, x, y - r - 31, game.split ? 26 : 32, fade(GOOD, a), 0, "Finish him");
}

/* ------------------------------------------------------------------ the right side: style, deeds, gains */
static void praise(int s, Half &h, float L, float R) {
	const Style &q = styles[s]; const bool small = game.split; float y = (small ? 74 : 86) + (small ? 34 : 38) * h.infoA;
	/* gains fly in below the upper corner */
	static const char *const icon[GAINS] = {"coin", "star", "crown"}; static const Col tint[GAINS] = {{255, 210, 100, 255}, {255, 236, 190, 255}, {200, 170, 255, 255}}; float gy = (small ? 14 : 16) + (small ? 42 : 50) * h.infoA;
	for (int i = 0; i < GAINS; i++) if (h.gainT[i] > 0) {
		const float a = clampf(h.gainT[i] * 1.5f, 0, 1), z = (small ? 24 : 28) * (1 + .25f * h.gainPop[i]); char t[16]; snprintf(t, sizeof t, "+%d", h.gain[i]); text(F_TITLE, R, gy, z, fade(tint[i], a), 1, "%s", t); uiPic("icons", icon[i], R - textW(F_TITLE, z, t) - (small ? 27 : 32), gy, small ? 24 : 28, small ? 24 : 28, fade(tint[i], a)); gy += small ? 26 : 32;
	}
	for (auto &f : h.fly) if (f.amount) {
		float x, y0; if (!where(s, f.from, x, y0)) { x = 320; y0 = 240; } const float u = clampf((f.t - .25f) / .5f, 0, 1), e = u * u * (3 - 2 * u); x = lerpf(clampf(x, L, R), R - 20, e); y0 = lerpf(clampf(y0, 60, 420) - 26 * fminf(1, f.t * 4), (small ? 26 : 30) + (small ? 42 : 50) * h.infoA, e);
		text(F_TITLE, x, y0, (small ? 22 : 26) * (1 - .25f * e), fade(tint[f.kind], clampf(f.t * 8, 0, 1) * (1 - .4f * e)), 0, "+%d", f.amount);
	}
	bool column = h.rankA > .02f || h.deed[0].t > 0;
	if (h.rankA > .02f) {
		static const Col c[RANKS] = {{170, 160, 150, 255}, {214, 206, 190, 255}, {150, 200, 255, 255}, {255, 190, 80, 255}, {255, 70, 50, 255}}; const float a = h.rankA, z = (small ? 46 : 60) * (1 + .5f * h.rankPop); const int r = h.rankShown < 0 || h.rankShown >= RANKS ? 0 : h.rankShown; const char letter[2] = {"DCBAS"[r], 0};
		const float w = textW(F_TITLE, small ? 46 : 60, letter); text(F_TITLE, R - w * .5f, y - (z - (small ? 46 : 60)) * .5f, z, fade(c[r], a), 0, "%s", letter); fitText(F_TEXT, R - w - 8, y + (small ? 8 : 12), small ? 18 : 21, 110, fade(c[r], a), 1, rankNames[r]);
		const float bw = small ? 60 : 78, by = y + (small ? 30 : 37); rect(R - w - 8 - bw - 1, by - 1, bw + 2, 6, fade({20, 9, 13, 170}, a)); rect(R - w - 8 - bw * clampf(q.meter, 0, 1), by, bw * clampf(q.meter, 0, 1), 4, fade(c[r], a));
		y += small ? 46 : 60;
	}
	if (q.combo >= 3 && q.comboT > 0) { char t[16]; snprintf(t, sizeof t, "%d hits", q.combo); text(F_TITLE, R, y, (small ? 20 : 24) * (1 + .35f * h.comboPop), fade(WHITE, q.comboT * 2), 1, "%s", t); y += small ? 23 : 28; column = true; }
	int lines = 0;
	for (auto &d : h.deed) if (d.t > 0 && lines++ < 2) {                       /* the last two are enough */
		const float a = clampf(d.t * 2, 0, 1), in = clampf((2.6f - d.t) * 7, 0, 1); fitText(F_TITLE, R + 60 * (1 - in), y, small ? 21 : 25, small && !wide ? 84 : (R - L) * .6f, fade(GOOD, a * in), 1, d.s); y += small ? 23 : 28;
	}
	h.praiseY = column ? y : h.gainT[0] > 0 || h.infoA > .1f ? gy : 0;
}

/* ------------------------------------------------------------------ one half */
static Half *now; static struct { const char *text, *icon, *atlas; float t; char s[80]; } hint[2];
void hudHint(int slot, const char *t, const char *icon, const char *atlas) { auto &q = hint[slot & 1]; if (strcmp(q.s, t)) { snprintf(q.s, sizeof q.s, "%s", t); } q.icon = icon; q.atlas = atlas; q.t = fminf(q.t + .1f, .5f); }
static void hints(int s) {
	auto &q = hint[s]; if (q.t <= 0) return; { float t = 0; const char *b = big.a > .1f ? bossSpeaks(t) : NULL; if (b && *b && t > 0) return; }        /* the boss has the word */ const float a = clampf(q.t * 2, 0, 1), size = game.split ? 18 : 21, w = fminf(textW(F_TEXT, size, q.s) + (q.icon ? 44 : 0) + 24, halfW * 2 - 24), y = big.a > .1f ? 352 : game.split ? 430 : 436;
	rect(320 - w * .5f, y, w, 32, fade({20, 9, 13, 165}, a)); if (q.icon) uiPic(q.atlas, q.icon, 320 - w * .5f + 6, y - 3, 38, 38, fade(WHITE, a)); fitText(F_TEXT, 320 + (q.icon ? 20 : 0), y + 5, size, w - (q.icon ? 60 : 20), fade(WHITE, a), 0, q.s);
}
static void half(const Fighter &v) {
	gfx2D(); const float L = uiLeft(), R = uiRight(); Half &h = halves[v.id]; now = &h; const bool dead = v.state != ALIVE;
	if (finishers[v.id].on) { keep = {}; message(h, true); praise(v.id, h, L, R); return; }                /* the execution has the picture for itself */
	/* the places of the player's own bars, of the line in the middle and of the right column */
	{ const bool small = game.split; takenN = 0; keep = kept[v.id & 1]; kept[v.id & 1] = {}; take(keep.x0, keep.y0, keep.x1, keep.y1); take(L - 10, 0, L + (small ? fminf(210, (R - L) * .58f) : wide ? 262 : 218) + 8, h.ownY); if (h.figureA > .3f) take(L - 6, h.ownY, L + 46, h.ownY + 76); if (h.praiseY > 20) take(R - (small ? 118 : 150), 0, R + 10, h.praiseY);
	  if (game.mode == G_TUTOR && !game.versus) take(0, 330, 640, 480);        /* Gristle's lesson */
	  message(h, false);
	  if (h.signA > .2f) { const float r = small ? 46 : 56; float x, y; signPlace(h, r, x, y); take(x - r - 24, y - r - 36, x + r + 24, y + r + 4); } }
	const bool card = game.versus && (game.state != R_FIGHT || game.t < .9f);                   /* between the rounds of a duel large words stand here */
	if (!dead) { hurts(v.id, h, L, R); if (!card) tags(v.id, h, L, R); pickUp(v.id, h); warnings(v.id, h, L, R); sign(v.id, h); }
	own(v, h, L, R); if (!dead) hands(v, h, L, R);
	praise(v.id, h, L, R); if (!card && !(game.split && h.signA > .3f)) message(h, true); hints(v.id);
	if (v.pad >= 0) trouble(pads[v.pad]);
}
void hudInfo(int slot, const char *big, const char *small) { /* right corner; everything else on that side goes below it */
	Half &h = halves[slot & 1]; h.infoT = .15f; const float R = uiRight(), z = game.split ? 22 : 27; if (cameraShot(slot & 1)) return;
	text(F_TITLE, R, 12, z, fade(GOOD, .92f), 1, "%s", big); if (small) text(F_TEXT, R, 12 + z * 1.05f, game.split ? 17 : 19, fade(WHITE, .7f), 1, "%s", small);
}

/* ------------------------------------------------------------------ over everything: banner, boss */
static void drawBanner() {
	if (banner.t >= banner.all || !banner.title[0]) return;
	const float in = clampf(banner.t * 5, 0, 1), out = clampf((banner.all - banner.t) * 3, 0, 1), a = in * out, y = game.split ? 128 : wide ? 84 : 104, w = (halfW * 2 + 40) * (.4f + .6f * in);
	const float mid = 320; Col c = fade({20, 9, 13, 175}, a), z = fade(c, 0); const float hgt = banner.sub[0] ? 88 : 64;
	quad4(v3(mid - w * .5f, y, 0), z, v3(mid, y, 0), c, v3(mid, y + hgt, 0), c, v3(mid - w * .5f, y + hgt, 0), z); quad4(v3(mid + w * .5f, y, 0), z, v3(mid, y, 0), c, v3(mid, y + hgt, 0), c, v3(mid + w * .5f, y + hgt, 0), z);
	line(mid, y + 4 - 8 * (1 - in), 50 + 16 * (1 - in), halfW * 2 - 60, fade(banner.c, a), banner.title); if (banner.sub[0]) fitText(F_TEXT, mid, y + 58, 23, halfW * 2 - 60, fade(WHITE, a), 0, banner.sub);
}
static void bossBar(float dt) {
	const bool on = boss.id >= 0 && boss.id < BOSSES && boss.slot[0] >= 0 && bossAlive(); big.a = go(big.a, on ? 1 : 0, dt * 2); if (boss.id < 0) { big.a = 0; big.was = 1; big.lost = 0; return; }
	if (boss.health < big.was) { big.lost += big.was - boss.health; }
	big.was = boss.health; big.lost = fmaxf(0, big.lost - dt * .22f); if (big.a <= .02f) return;
	const Boss &b = bosses[boss.id]; const u8 al = (u8)(255 * big.a); const float w = wide ? 440 : 400, k = .84f, x = 320 - w * .5f, y = 478 - 56 * k - 14 + 30 * (1 - big.a);
	if (boss.open) uiNine("glow", x - 14, y - 10, w + 28, 56 * k + 20, 30, {255, 200, 80, (u8)(200 * big.a * (.6f + .4f * sinf(clock_ * 10)))}, true);
	if (b.foes == 2) { /* two hearts */
		const float g = w * .5f - 4; for (int i = 0; i < 2; i++) { uiBar("health", i ? 320 + 4 : x, y, g, boss.part[i], 0, i == 1, k * .85f, al); uiPicMid("icons", boss.part[i] > 0 ? "skull" : "no", i ? 320 + 4 + g - 25 * k * .85f : x + 25 * k * .85f, y + 28 * k * .85f, 30 * k, 30 * k, fade({255, 120, 100, 255}, big.a)); }
	} else {
		uiBar("health", x, y, w, boss.health, big.lost, false, k, al); uiPicMid("icons", "skull", x + 25 * k, y + 28 * k, 34 * k, 34 * k, fade({255, 110, 90, 255}, big.a)); const float x0 = x + 52 * k, in = w - 68 * k;
		for (int i = 0; i + 1 < b.phases && i < 3; i++) { const float m = x0 + in * b.mark[i]; rect(m - 1.5f, y + 15 * k, 3, 26 * k, fade(boss.health > b.mark[i] ? Col{255, 226, 160, 255} : Col{110, 90, 80, 255}, big.a)); tri(v3(m - 5, y + 11 * k, 0), v3(m + 5, y + 11 * k, 0), v3(m, y + 18 * k, 0), fade({255, 226, 160, 255}, big.a)); }
	}
	text(F_TITLE, 320, y - 25, 28, fade({255, 226, 190, 255}, big.a), 0, "%s", b.name);
	float t = 0; if (const char *s = bossSpeaks(t); s && *s && t > 0) { const float a = clampf(t * 2, 0, 1), sw = fminf(textW(F_TEXT, 25, s) + 40, 620); rect(320 - sw * .5f, y - 62, sw, 32, fade({20, 9, 13, 150}, a)); fitText(F_TEXT, 320, y - 59, 25, sw - 24, fade({255, 214, 170, 255}, a), 0, s); }
}

/* ------------------------------------------------------------------ once a picture: what the events and the state of the fighters mean for it */
static void listen() {
	static u32 seen; static bool known; if (!known) { known = true; seen = eventN; }
	while (const Event *e = eventNext(seen)) {
		const int a = e->who >= 0 && e->who < 2 && fighters[e->who].player ? e->who : -1, d = e->whom >= 0 && e->whom < 2 && fighters[e->whom].player ? e->whom : -1;
		switch (e->type) {
		case E_ROUND: if (e->n == R_FIGHT && game.mode == G_OPEN) hudReset(); if (e->n == R_READY) hudReset(); break;
		case E_SPAWN: for (auto &h : halves) { h.tagA[e->who] = h.tagLost[e->who] = h.tagSeen[e->who] = 0; h.tagBlood[e->who] = 1; } break;
		case E_WARN: if (d >= 0) { Half &h = halves[d]; int k = 0; for (int i = 0; i < 4; i++) { if (h.warn[i].who == e->who && h.warn[i].t > 0) { k = i; break; } if (h.warn[i].t < h.warn[k].t) k = i; } h.warn[k] = {e->who, e->power + .15f, e->power + .15f}; } break;
		case E_HIT: case E_DENT: case E_KICK: case E_BASH: case E_SHOVE: case E_KNOCK: case E_THROWN: if (d >= 0 && e->who >= 0 && e->who != e->whom) { Half &h = halves[d]; int k = 0; for (int i = 1; i < 4; i++) if (h.arc[i].t < h.arc[k].t) k = i; for (int i = 0; i < 4; i++) if (h.arc[i].t > .5f && len(h.arc[i].from - fighters[e->who].pos) < .8f) k = i; h.arc[k] = {fighters[e->who].pos, 1.1f}; } break;
		case E_DEED: if (a >= 0 && e->n >= 0 && e->n < DEEDS && deeds[e->n].show) { Half &h = halves[a]; h.deed[2] = h.deed[1]; h.deed[1] = h.deed[0]; snprintf(h.deed[0].s, sizeof h.deed[0].s, "%s", deeds[e->n].name); h.deed[0].points = (int)e->power; h.deed[0].t = 2.6f; } break;
		case E_RANK: if (a >= 0 && halves[a].rankShown + styles[a].rank > 0) { halves[a].rankA = 1; halves[a].rankPop = e->power > 0 ? 1 : 0; } break;
		case E_FINISHED: if (a >= 0 && e->n >= 0 && e->n < FINISHERS) { Half &h = halves[a]; h.deed[2] = h.deed[1]; h.deed[1] = h.deed[0]; snprintf(h.deed[0].s, sizeof h.deed[0].s, "%s", finishTypes[e->n].name); h.deed[0].t = 2.6f; } break;
		default: break;
		}
	}
}
static void step(Half &h, int s, float dt) {
	const Fighter &v = fighters[s]; if (!v.player) return;
	const int b = v.c.body[CHEST]; if (b >= 0 && bodies[b].serial != h.body) { h.body = bodies[b].serial; h.lost = 0; h.tagBlood[s] = v.blood; }
	/* a new word: one line for 1.3 seconds, two lines long enough to read them. A mode that takes it away (msgT = 0) is obeyed */
	{ const Side &d = game.side[s]; if (d.msgT > h.msgWas + .001f) { snprintf(h.said, sizeof h.said, "%s", d.msg); h.saidC = d.msgC; h.saidT = fmaxf(d.msgT, strstr(d.msg, " - ") ? 2.2f : 0); } else if (d.msgT < h.msgWas - .2f) h.saidT = 0; else h.saidT -= dt; h.msgWas = d.msgT; }
	/* the white piece of the bar waits, then runs out */
	if (v.blood < h.tagBlood[s] - .0005f) { if (h.tagBlood[s] - v.blood > .012f) h.wait = .5f; h.lost += h.tagBlood[s] - v.blood; } h.tagBlood[s] = v.blood; if ((h.wait -= dt) < 0) h.lost = fmaxf(0, h.lost - dt * .4f);
	h.breathA = go(h.breathA, v.stamina < .97f ? 1 : 0, dt * (v.stamina < .97f ? 6 : 1)); const Fury &q = furies[s]; h.furyA = go(h.furyA, q.bar > .01f || q.on ? 1 : 0, dt * 3);
	/* the figure: after a blow, and as long as something is off or broken */
	bool worse = v.hurtAgo < 3.5f || v.broken; for (int i = 0; i < HELMET; i++) worse |= !has(v.c, i); h.figureA = go(h.figureA, v.state == ALIVE && worse ? 1 : 0, dt * (worse ? 6 : 1.5f));
	if (v.weapon != h.weapon || v.held != h.off) { h.weapon = v.weapon; h.off = v.held; h.weaponT = 0; } h.weaponT = fminf(9, h.weaponT + dt);
	if (!picSkip) h.infoT -= dt;              /* a picture that is left out says nothing */
	h.infoA = go(h.infoA, h.infoT > 0 ? 1 : 0, dt * 5);
	for (auto &a : h.arc) { a.t -= dt * 1.1f; }
	for (auto &w : h.warn) { w.t -= dt * game.slow; }
	for (auto &d : h.deed) { d.t -= dt; }
	for (auto &f : fighters) if (f.id != s) {
		float &a = h.tagA[f.id], &lost = h.tagLost[f.id], &was = h.tagBlood[f.id], &seen = h.tagSeen[f.id]; if (f.state == DOWN) { a = 0; was = 1; lost = 0; continue; }
		if (f.blood < was - .001f) { lost += was - f.blood; seen = 2.6f; } was = f.blood; seen -= dt; if (seen < 2.1f) lost = fmaxf(0, lost - dt * .7f);
		const bool foe_ = hostile(v, f), aim = f.id == v.target, show = !bossMan(f) && f.state == ALIVE && ((foe_ && (aim ? len(f.pos - v.pos) < 9 : seen > 0)) || (!foe_ && !f.player && f.blood < .99f) || (f.player && f.team == v.team)) && f.begging <= 0 && !heartHides(f.id);
		a = go(a, show ? aim ? 1 : .85f : 0, dt * (show ? 6 : 3)); if (f.state == DYING) a = go(a, 0, dt * 4);
	}
	const char *what = NULL; int n = v.state == ALIVE && game.disarm && game.state == R_FIGHT && upright(v) && v.busy <= 0 ? itemNear(v, &what) : -1; bool take = n >= 0 && what;
	/* arms, legs and heads lie about everywhere: who holds a weapon is told of them three times, no more */
	static u8 told[2]; if (take && h.pickA <= 0 && v.armed && v.weapon != W_LIMB && v.weapon != W_HEAD && (!strcmp(what, "Arm") || !strcmp(what, "Leg") || !strcmp(what, "Head") || !strcmp(what, "Trunk"))) { if (told[s] >= 3) take = false; else told[s]++; }
	if (take) { h.pickAt = h.pickA < .05f ? itemPlace(n) : lerp(h.pickAt, itemPlace(n), .3f); snprintf(h.pickName, sizeof h.pickName, "%s", what); } h.pickA = go(h.pickA, take ? 1 : 0, dt * 7);
	if (h.signA < .02f) h.signSide = 0;
	h.signA = go(h.signA, finishers[s].offer ? 1 : 0, dt * (finishers[s].offer ? 9 : 6));
	const Style &st = styles[s]; if (st.rank != h.rank) { h.rankPop = st.rank > h.rank; h.rank = st.rank; } if (st.rank > 0) h.rankShown = st.rank; if (st.combo > h.combo) h.comboPop = 1; h.combo = st.combo;
	const bool lively = st.rank > 0;               /* the lowest rank is no news */ h.rankA = go(h.rankA, lively && game.state == R_FIGHT ? 1 : 0, dt * (lively ? 5 : 1)); h.rankPop = fmaxf(0, h.rankPop - dt * 3); h.comboPop = fmaxf(0, h.comboPop - dt * 5);
	for (auto &f : h.fly) if (f.amount && (f.t += dt) > .75f) { if (h.gainT[f.kind] <= 0) h.gain[f.kind] = 0; h.gain[f.kind] += f.amount; h.gainT[f.kind] = 3.2f; h.gainPop[f.kind] = 1; f.amount = 0; }
	for (int i = 0; i < GAINS; i++) { h.gainT[i] -= dt; h.gainPop[i] = fmaxf(0, h.gainPop[i] - dt * 6); }
}


/* ------------------------------------------------------------------ fights with rounds, practice, tutorial */
static void rounds(const Fighter &v) {
	const float L = uiLeft(), R = uiRight(), most = halfW * 2 - 40; const bool over = game.state == R_WON || game.state == R_LOST || game.state == R_DRAW;
	if (game.versus) {
		const bool left = v.id == SLOT_RED; const Side &d = game.side[v.id], &e = game.side[1 - v.id]; const bool won = game.state == (left ? R_WON : R_LOST), match = d.wins >= duelRules.wins || e.wins >= duelRules.wins;
		for (int i = 0; i < duelRules.wins; i++) { uiPic("bars", i < d.wins ? "charge_on" : "charge_off", R - 24 - i * 20, 14, 24, 24, WHITE); uiPic("bars", i < e.wins ? "charge_on" : "charge_off", R - 20 - i * 16, 40, 18, 18, {190, 190, 200, 200}); }
		if (game.state == R_READY) { line(320, 132, 48, most, left ? RED : BLUE, game.t > 2.2f ? "Ready" : left ? "You are red" : "You are blue"); char s[40]; snprintf(s, sizeof s, "Round %d, first to %d", game.round + 1, duelRules.wins); fitText(F_TEXT, 320, 190, 23, most, WHITE, 0, s); }
		else if (game.state == R_FIGHT && game.t < .9f) line(320, 128, 60, most, GOOD, "Fight!");
		else if (over && game.t > 1.4f) {
			line(320, 136, 52, most, won ? GOOD : game.state == R_DRAW ? WHITE : BAD, game.state == R_DRAW ? "Both fell" : match ? (won ? "The duel is yours" : "The duel is lost") : won ? "Victory" : "You are dead");
			text(F_TITLE, 320, 198, 40, WHITE, 0, "%d : %d", d.wins, e.wins); if (!match || !duelRules.hold) { uiPic("buttons", "a", 320 - 74, 250, 28, 28); text(F_TEXT, 320 - 40, 253, 22, WHITE, -1, match ? "New duel" : "Next round"); }
		}
		return;
	}
	const Knight &K = knight();
	if (game.mode == G_TUTOR) { text(F_TITLE, R, 14, 26, fade(WHITE, .8f), 1, "Tutorial"); tutorHud(); if (!tutorOver()) uiKeys("a Centre the sword   minus Skip   plus Camera   1 Menu", 446); return; }
	if (game.state == R_PRACTICE) { text(F_TITLE, R, 14, 26, fade(WHITE, .8f), 1, "Practice"); text(F_TEXT, R, 42, 20, DIM, 1, "Limbs %d   Heads %d", game.limbs, game.heads); }
	else if (game.state == R_READY) { char s[40]; snprintf(s, sizeof s, "Fight %d", game.level + 1); text(F_TITLE, 320, 92, 28, DIM, 0, "%s", s); line(320, 116, 56, most, GOOD, K.name); fitText(F_TEXT, 320, 178, 24, most, WHITE, 0, K.hint); }
	else if (game.state == R_FIGHT && game.t < .9f) line(320, 96, 64, most, GOOD, "Fight!");
	else if (over && game.t > 1.4f) { line(320, 140, 64, most, game.state == R_WON ? GOOD : BAD, game.state == R_WON ? "Victory" : "You are dead"); uiKeys(game.state == R_WON ? "a Next knight   b Other weapon   1 Menu" : "a Try again   b Other weapon   1 Menu"); return; }
	static float seen; seen += 1 / 60.f; if (seen < 20 || game.state == R_PRACTICE) uiKeys(game.state == R_PRACTICE ? "a Centre the sword   b Weapon   minus Fight   1 Menu" : "a Centre the sword   plus Camera   minus Practice   1 Menu");
	(void)L;
}
bool hudShown;                                                       /* for world.cpp: a picture without it is the pause menu */
void drawHud() {
	hudShown = true;
	static float last; const float t = game.t + game.clock, dt = 1 / 60.f; clock_ += dt; listen();
	if (t != last) { last = t; for (int s = 0; s < 2; s++) step(halves[s], s, dt); banner.t += dt; } for (auto &q : hint) { q.t -= dt; }
	hintsStep(dt);
	if (picSkip || introDraw() || hudOff) return;
	const bool open = game.mode == G_OPEN, shown = !(mode && ((open && (!mode->hud || (mode->busy && mode->busy()))) || (mode->talk && mode->talk())));
	auto part = [&](Fighter &v) { half(v); if (!open) rounds(v); else if (mode && mode->draw) { gfx2D(); mode->draw(v.id, 320 - halfW, 320 + halfW); } };
	if (shown) {
		if (!game.split) part(me); else { gfxView(0, 2); part(me); gfxView(1, 2); part(foe); gfxView(0, 1); gfx2D(); rect(318.5f, 0, 3, 480, {16, 7, 11, 255}); }
		gfx2D(); bossBar(dt);
	}
	gfx2D(); drawBanner();
}
void drawJoin(int left) {
	gfx2D(); text(F_TITLE, 320, 40, 54, GOOD, 0, "Two players"); text(F_TEXT, 320, 96, 24, WHITE, 0, "Press A on your remote. The first one is red.");
	for (int i = 0; i < 2; i++) {
		float x = i ? 340 : 60; bool in = !i && left >= 0; Col c = i ? BLUE : RED;
		rect(x, 150, 240, 190, {30, 14, 22, 130}); text(F_TITLE, x + 120, 164, 44, c, 0, i ? "Blue" : "Red"); text(F_TEXT, x + 120, 214, 22, DIM, 0, i ? "right half" : "left half");
		if (in) { text(F_TITLE, x + 120, 252, 36, WHITE, 0, "Ready"); if (!pads[left].mp) text(F_TEXT, x + 120, 300, 20, BAD, 0, "no Motion Plus found"); }
		else text(F_TEXT, x + 120, 262, 24, WHITE, 0, i && left < 0 ? "..." : "press A");
	}
	rect(-120, 428, 880, 40, {26, 12, 18, 130}); text(F_TEXT, 320, 435, 23, WHITE, 0, "B  back");
}
