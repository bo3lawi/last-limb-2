/* Challenges about cutting: Melon Slicer, The Line, Headsman. */
#include "trials.h"
#include "dress.h"
#include "input.h"
#include "mind.h"
#include "mesh.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* ================================================================== Melon Slicer
 * Fruit is thrown so that it hangs for a moment before you. Several in one swing are worth more, a long row without a miss counts up to four times, bombs are better left alone. */
namespace melon {
struct Toss { float wait; u8 kind; bool gold; float x, y; };
static Toss line[32]; static int lineN; static float rest; static int group, lastSort; static float side_;
static struct { int n; float t; V3 at; } swing[2]; static float kickback[2];
static const u8 fruit[] = {TK_MELON, TK_PUMPKIN, TK_CABBAGE, TK_APPLE, TK_ORANGE, TK_TURNIP, TK_CHEESE, TK_HAM};
static int any(int last) { int k; do k = fruit[rand() % 8]; while (k == last); return k; }
static void put(float wait, int kind, float x, float y, bool gold = false) { if (lineN < 32) line[lineN++] = {wait, (u8)kind, gold, x, y}; }
void begin() { lineN = 0; rest = .2f; group = 0; lastSort = -1; memset((void *)swing, 0, sizeof swing); memset(kickback, 0, sizeof kickback); side_ = 1; }
/* the next handful: easy ones first, then rows, piles, slants, bombs among them, at the end everything at once */
static void more() {
	const float k = trialT / 60; int a = any(-1), b = any(a), c = any(b); side_ = -side_; const float s = side_; group++;
	if (trialLeft() < 1.6f) { rest = 9; return; }
	if (trialLeft() < 11) { for (int i = 0; i < 2; i++) put(i * .22f, any(-1), rnd2() * .62f, 1.05f + rnd() * .55f, rnd() < .10f); rest = .62f; return; }
	if (group <= 3) { put(0, group == 1 ? TK_MELON : a, group == 1 ? 0 : s * .4f, 1.3f); rest = 1.75f; return; }
	if (group % 9 == 0) { put(0, TK_ORANGE, s * .5f, 1.45f, true); put(.55f, a, -s * .4f, 1.2f); rest = 2.0f; return; }
	int sort; do sort = rand() % (k < .22f ? 4 : 8); while (sort == lastSort); lastSort = sort; const float y = 1.05f + rnd() * .45f;
	switch (sort) {
	case 0: put(0, a, -.38f, y); put(0, a, .38f, y); rest = 1.9f; break;                                                        /* two side by side */
	case 1: put(0, a, s * .25f, 1.02f); put(0, b, s * .25f, 1.52f); rest = 1.9f; break;                                          /* one above the other */
	case 2: put(0, a, s * .5f, 1.2f); put(.5f, b, -s * .5f, 1.35f); rest = 2.0f; break;
	case 3: put(0, b, -.55f, y); put(.06f, a, 0, y + .06f); put(.12f, b, .55f, y); rest = 2.0f; break;                            /* a row of three */
	case 4: put(0, a, -.48f * s, 1.0f); put(.05f, a, 0, 1.3f); put(.10f, a, .48f * s, 1.6f); rest = 2.0f; break;                  /* a slant */
	case 5: put(0, TK_BOMB, s * .42f, 1.35f); put(0, a, -s * .42f, 1.35f); rest = 1.9f; break;                                    /* the bomb beside it */
	case 6: put(0, TK_BOMB, 0, 1.68f); put(0, a, -.42f, 1.0f); put(0, b, .42f, 1.0f); rest = 2.0f; break;                          /* over it: cut flat */
	default: for (int i = 0; i < 4; i++) put(i * .34f, i % 2 ? b : c, (i % 2 ? .42f : -.42f) * s, 1.15f + .1f * i); rest = 2.5f; }
	rest *= 1.05f - .30f * k; if (trialTwo) rest *= 1.05f;
}
static void on(const ThingEvent &e) {
	Thing &t = things[e.thing]; const int s = t.side; Runner &r = runs[s]; char w[24];
	if (e.what == TE_LAND) { if (t.kind == TK_BOMB || !trialOn) return; r.miss++; chain(s, false); popup(s, e.at + v3(0, .5f, 0), BAD, 24, "Missed"); return; }
	if (t.kind == TK_BOMB) {
		fxBurst(e.at, 1); play(S_BOMB, 1, 1.1f); award(s, -50, e.at, "Bomb!"); r.chain = 0; swing[s].n = 0; kicked[s ? 0 : 1] += rot(rotY(r.yaw), v3(0, .8f, 2.4f)); inputRumble(game.side[s].pad, .5f); game.side[s].shake = 1.4f;
		fighters[s].dull = fmaxf(fighters[s].dull, .45f); game.hitstop = .05f; voice(1, V_HIT, fighters[s].pos, s); thingGone(e.thing); return;
	}
	if (e.what == TE_KNOCK) { popup(s, e.at, BAD, 28, e.edge < .35f ? "Flat!" : "Too soft"); chain(s, false); return; }
	if (e.what == TE_AGAIN) { award(s, 5, e.at, "Again"); return; }
	r.hits++; chain(s, true); swing[s].n++; swing[s].t = .38f; swing[s].at = e.at; inputRumble(game.side[s].pad, .10f + .04f * swing[s].n);
	if (t.gold) { announce(SAY_CROWD_LOVES, 0); play(S_CHEER, .7f); }
	const int f = factor(s), n = (t.gold ? 60 : thingTypes[t.kind].points) * f; if (f > 1) { snprintf(w, sizeof w, "%d x", n / f); popup(s, e.at + v3(0, .22f, 0), WHITE, 22, w); }
	award(s, n, e.at, t.gold ? "Gold" : NULL);
}
void step(float dt) {
	for (int i = 0; i < lineN; i++) if ((line[i].wait -= dt) <= 0) {
		const Toss q = line[i]; line[i--] = line[--lineN];
		for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); if (runs[s].out) continue; const float out = q.x >= 0 ? 1 : -1;
			int k = thingToss(q.kind, s, ahead(s, q.x * .5f + out * 1.25f, .55f, 3.9f), ahead(s, q.x, q.y, 1.12f), q.gold ? .8f : 1.0f, q.gold ? 7 : 4.6f); if (k >= 0) { things[k].gold = q.gold; if (q.kind == TK_BOMB) playAt(S_IGNITE, thingAt(things[k]), .8f, 1.3f); else playAt(S_THROW, thingAt(things[k]), .8f, .75f + .4f * rnd()); } }
	}
	for (int i = 0; i < THINGS; i++) if (things[i].used && things[i].flying && things[i].kind == TK_BOMB) loopAt(20 + i % 4, S_FUSE, thingAt(things[i]), .8f);
	thingsStep(dt, on);
	for (int s = 0; s < 2; s++) { fighters[s].stamina = 1; if (swing[s].n && (swing[s].t -= dt) <= 0) { const int n = swing[s].n; swing[s].n = 0;
		if (n > 1) { static const char *const w[] = {"Two at once", "Three!", "Four!", "Five!"}; award(s, n == 2 ? 10 : n == 3 ? 30 : n * 20, ahead(s, 0, 2.05f, 1.1f), w[n > 5 ? 3 : n - 2]); play(S_COMBO, .9f, .8f + n * .15f); play(n > 2 ? S_CHEER : S_APPLAUSE, .6f); if (n > 2) slowMotion(.45f, .25f); } } }
	if (trialOn && lineN == 0 && (rest -= dt) <= 0) more();
	if (trialOn && lineN) {}
}
void solid() {
	static MeshId cart = -2, barrel, m[3]; if (cart == -2) { cart = meshFind("prop/cart"); barrel = meshFind("prop/barrel"); m[0] = meshFind("fruit/melon"); m[1] = meshFind("fruit/pumpkin"); m[2] = meshFind("fruit/cabbage"); }
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); const Q q = towards(s);
		for (int k = 0; k < 2; k++) { const float x = k ? 1.75f : -1.75f; meshDraw(barrel, {q, ahead(s, x, 0, 4.1f)}); for (int i = 0; i < 3; i++) meshDraw(m[(i + k) % 3], {q * rotX(i * 1.3f), ahead(s, x + .13f * (i - 1), .90f + .05f * (i & 1), 4.1f + .12f * (i % 2 ? 1 : -1))}); } }
	meshDraw(cart, {towards(1) * rotY(1.2f), ahead(1, trialTwo ? 1.8f : 0, 0, 5.6f)}, PLAIN, MD_STILL);
}
}

/* ================================================================== The Line
 * A glowing line on a thing: cut exactly along it. Angle and place count; after each cut the camera shows how far off it was. */
namespace cutline {
struct Job { u8 kind; float x, y, angle, half, fine; const char *name; };      /* x, y: a point of the line before the player; angle: degrees against level, up to the right; half: length to each side; fine: how many metres off cost two thirds */
static const Job jobs[] = {
	{TK_ROLL, 0, 1.22f, 0, .34f, .10f, "Straw roll"}, {TK_ROLL, 0, 1.18f, -45, .38f, .10f, "Straw roll"}, {TK_LOG, .10f, 1.03f, 90, .36f, .10f, "Log"}, {TK_DHEAD, 0, 1.62f, 0, .34f, .07f, "Straw man"},
	{TK_CANDLE, 0, 1.03f, 0, .26f, .05f, "Candle"}, {TK_ROLL, 0, 1.20f, 45, .38f, .10f, "Straw roll"}, {TK_PUMPKIN, 0, .79f, -20, .40f, .07f, "Pumpkin"}, {TK_MELON, 0, 1.30f, 62, .40f, .08f, "Swinging melon"}};
enum { JOBS = sizeof jobs / sizeof *jobs };
static const float FAR = 1.12f;
static struct One { int at, state, thing, tries, got; float t, look; float off, turn; V3 p, d; bool hit; V3 n, at3; float sway; } one[2];    /* state 0 comes, 1 waits for the cut, 2 is looked at, 3 done */
static V3 centre(int s, const Job &j) { const One &o = one[s]; return ahead(s, j.x + (j.kind == TK_MELON ? .30f * sinf(o.sway) : 0), j.y, FAR); }
static void make(int s) {
	One &o = one[s]; const Job &j = jobs[o.at]; o.state = 0; o.t = 0; o.tries = 0; o.hit = false; const Q q = towards(s); V3 foot = ahead(s, 0, .62f, FAR); Q g = q;
	if (j.kind == TK_LOG) { foot = ahead(s, -.70f, j.y, FAR); g = q * rotZ(-M_PI / 2); }
	if (j.kind == TK_DHEAD) { foot = ahead(s, 0, 0, FAR); }
	if (j.kind == TK_PUMPKIN) foot = ahead(s, 0, .62f + .155f, FAR);
	if (j.kind == TK_MELON) foot = centre(s, j);
	o.thing = thingStand(j.kind, foot, g, s); if (o.thing >= 0) things[o.thing].tag = 1;
	if (j.kind == TK_DHEAD) { thingStand(TK_DUMMY, foot, g, s); thingStand(TK_DARMS, foot, g, s); }
	dust(ahead(s, 0, .1f, FAR), 10, 1.2f); playAt(S_WOOD, foot, .7f, .8f);
}
void begin() { memset((void *)one, 0, sizeof one); for (int n = 0; n < playersN(); n++) make(sideOf(n)); }
static float wrap180(float a) { while (a > 90) a -= 180; while (a < -90) a += 180; return a; }
static void on(const ThingEvent &e) {
	Thing &t = things[e.thing]; const int s = t.side; if (s < 0) return;
	One &o = one[s]; const Job &j = jobs[o.at]; if (o.state != 1 || !trialOn) return;
	if (e.what == TE_KNOCK) { if (e.thing != o.thing) return; if (e.arc > .15f && e.speed > 3.5f) o.tries++; else return; SYS_Report("LL line %d: hit, not cut, speed %.1f arc %.2f edge %.2f power %.2f of %.2f\n", o.at, e.speed, e.arc, e.edge, e.blow ? e.blow->power : 0, e.blow ? e.blow->need : 0); popup(s, e.at, BAD, 28, e.edge < .35f ? "Turn the wrist" : "A longer swing"); return; }
	if (e.what != TE_CUT) return;
	const bool mine = e.thing == o.thing || j.kind == TK_DHEAD;       /* chest and arms of the straw man count too: as far off as they are */
	/* where the cut goes through the plane that looks at the player, in his own right and up */
	const Q in = rotY(-runs[s].yaw); V3 n = rot(in, e.n), a = rot(in, e.at - centre(s, j)); float l = sqrtf(n.x * n.x + n.y * n.y); if (l < .05f) l = .05f;
	const float angle = atan2f(-n.x, n.y) * 57.2958f, d = -(n.x * a.x + n.y * a.y + n.z * a.z) / l;      /* the line lies so far beside the cut */
	o.got = 0; o.turn = wrap180(angle - j.angle); o.off = d; const float q = fmaxf(0, fabsf(o.turn) - 1.5f) / 17, w = fmaxf(0, fabsf(d) - .006f) / j.fine; o.got = (int)lrintf(100 * expf(-q * q) * expf(-w * w)) - 5 * (o.tries > 3 ? 3 : o.tries); if (o.got < 0 || !mine) o.got = 0;
	if (!mine || fabsf(d) > .25f) popup(s, e.at, BAD, 28, "Not there!");
	const float c = angle / 57.2958f; o.p = centre(s, j) + rot(rotY(runs[s].yaw), v3(n.x / l * -d, n.y / l * -d, 0)); o.d = rot(rotY(runs[s].yaw), v3(cosf(c), sinf(c), 0)); o.hit = true;
	o.state = 2; o.t = 0; Runner &r = runs[s]; r.hits++; chain(s, o.got >= 60); r.score += o.got; r.pulse = 1; inputRumble(game.side[s].pad, .2f); if (!trialTwo) slowMotion(.22f, 1.5f); game.hitstop = .05f;
	play(o.got >= 90 ? S_CHEER_BIG : o.got >= 60 ? S_APPLAUSE : S_GASP, .7f); if (o.got >= 90) play(S_COMBO, .8f, 1.3f);
	SYS_Report("LL line %d: %.1f degrees and %.1f cm off, %d points, at %.2f %.2f %.2f normal %.2f %.2f %.2f\n", o.at, o.turn, o.off * 100, o.got, a.x, a.y, a.z, n.x, n.y, n.z);
}
void step(float dt) {
	const float real = game.slow > .05f ? dt / game.slow : dt;
	thingsStep(dt, on); bool all = true;
	for (int n = 0; n < playersN(); n++) {
		const int s = sideOf(n); One &o = one[s]; const Job &j = jobs[o.at < JOBS ? o.at : JOBS - 1]; fighters[s].stamina = 1; o.t += real; if (o.state != 2) o.sway += dt * 2.1f;
		if (o.state == 3) { runs[s].out = false; continue; }
		all = false; if (j.kind == TK_MELON && o.state < 2 && o.thing >= 0) { things[o.thing].foot = centre(s, j); things[o.thing].q = towards(s) * rotZ(-.30f * cosf(o.sway) * .3f); }
		if (o.state == 0 && o.t > .35f) { o.state = 1; o.t = 0; }
		if (o.state == 1 && trialOn && o.t > 12) { o.got = 0; o.state = 2; o.t = .8f; popup(s, centre(s, j), BAD, 36, "Too slow"); chain(s, false); runs[s].miss++; }
		const bool on_ = o.state == 2 && o.t > .10f && o.t < 2.0f && o.hit; o.look = clampf(o.look + (on_ ? 5 : -4) * real, 0, 1); if (!trialTwo) dressGone = o.look > .3f ? s : -1;
		if (o.state == 2 && o.t > 2.5f) { for (int i = 0; i < THINGS; i++) if (things[i].used && things[i].side == s) thingGone(i); if (++o.at >= JOBS) { o.state = 3; o.look = 0; } else make(s); }
		if (o.look > 0 && o.at < JOBS) { /* the camera goes near */
			Lead &L = lead[s]; const V3 c = centre(s, j); const float k = o.look * o.look * (3 - 2 * o.look); L.eye = lerp(ahead(s, .62f, 3.02f, -2.25f), c + ahead(s, .30f, .16f, -1.15f) - ahead(s, 0, 0, 0), k); L.at = lerp(ahead(s, .10f, .98f, 1.35f), c, k); L.fov = lerpf(trialTwo ? 60 : 50, trialTwo ? 52 : 42, k); L.k = 1; trialHigh = false; }
		else { trialHigh = true; }
	}
	if (all && trialOn) trialEnd();
}
static void stripe(V3 a, V3 b, V3 to, float w, Col c) { V3 u = norm(cross(b - a, to)) * w; Col z = {0, 0, 0, 255}; quad4(a, c, b, c, b + u, z, a + u, z); quad4(a, c, b, c, b - u, z, a - u, z); }
void shine(int slot) {
	for (int n = 0; n < playersN(); n++) {
		const int s = sideOf(n); if (trialTwo && s != slot) continue;
		const One &o = one[s]; if (o.state == 3 || o.at >= JOBS) continue;
		const Job &j = jobs[o.at]; V3 c = centre(s, j), R = rot(rotY(runs[s].yaw), v3(1, 0, 0)), d = R * cosf(j.angle / 57.2958f) + v3(0, sinf(j.angle / 57.2958f), 0), to = norm(camPos - c); c += rot(rotY(runs[s].yaw), v3(0, 0, thingTypes[j.kind].r * thingTypes[j.kind].scale + .02f)) * (o.state == 2 && o.look > .5f ? .4f : 1);
		const float a = o.state == 0 ? o.t / .35f : 1, p = .75f + .25f * sinf(game.clock * 6); const u8 g = (u8)(255 * a);
		stripe(c - d * j.half, c + d * j.half, to, .020f + .012f * p, {g, (u8)(g * .72f), (u8)(g * .22f), 255}); stripe(c - d * j.half, c + d * j.half, to, .006f, {g, g, (u8)(g * .8f), 255});
		if (o.state == 1) { const float u = fmodf(o.t * 1.1f, 1); drawDrop(c + d * (j.half * (2 * u - 1)), .055f, {255, 220, 120, 255}); }
		if (o.state == 2 && o.hit) { V3 q = o.p + rot(rotY(runs[s].yaw), v3(0, 0, .10f)); stripe(q - o.d * (j.half * 1.15f), q + o.d * (j.half * 1.15f), to, .016f, {255, 40, 30, 255}); }
	}
}
void draw(int slot, float l, float r) {
	const One &o = one[slot]; const float mid = (l + r) * .5f; char s[48]; const bool sm = game.split;
	snprintf(s, sizeof s, "%d of %d", o.at < JOBS ? o.at + 1 : JOBS, JOBS); text(F_TITLE, mid, 20, sm ? 28 : 34, WHITE, 0, "%s", s);
	if (o.state == 3) { text(F_TITLE, mid, 150, sm ? 36 : 48, GOOD, 0, "All done"); return; }
	if (o.state == 1) { fitText(F_TEXT, mid, sm ? 52 : 58, 23, r - l - 40, DIM, 0, jobs[o.at].name); if (o.t > 8) text(F_TITLE, mid, 86, 30, BAD, 0, "%d", (int)ceilf(12 - o.t)); }
	if (o.state != 2 || !o.hit || o.t < .25f) return;
	const float k = clampf((o.t - .25f) * 5, 0, 1), z = (sm ? 74 : 104) * (1.5f - .5f * k); const Col c = o.got >= 90 ? GOOD : o.got >= 60 ? WHITE : BAD; static const char *const w[] = {"Off the line", "Close", "Good", "Great", "Perfect"}; const char *what = w[o.got >= 95 ? 4 : o.got >= 80 ? 3 : o.got >= 60 ? 2 : o.got >= 30 ? 1 : 0];
	const float x = sm ? mid : l + (r - l) * .80f, y = sm ? 300 : 130; text(F_TITLE, x + 3, y + 3 - z * .2f, z, {20, 8, 10, 200}, 0, "%d", o.got); text(F_TITLE, x, y - z * .2f, z, c, 0, "%d", o.got); text(F_TITLE, x, y + (sm ? 50 : 84), sm ? 28 : 36, c, 0, "%s", what);
	const int a = (int)lrintf(fabsf(o.turn)), q = (int)lrintf(fabsf(o.off) * 100); const char *way = jobs[o.at].angle > 60 || jobs[o.at].angle < -60 ? (o.off > 0 ? "left" : "right") : o.off > 0 ? "low" : "high";
	if (o.t > .5f) { text(F_TEXT, x, y + (sm ? 82 : 126), sm ? 21 : 24, WHITE, 0, a ? "%d degrees off" : "The angle is right", a); if (q) snprintf(s, sizeof s, "%d cm too %s", q, way); else snprintf(s, sizeof s, "The place is right"); text(F_TEXT, x, y + (sm ? 104 : 154), sm ? 21 : 24, WHITE, 0, "%s", s); }
}
void solid() {
	static MeshId block = -2, trestle, post; if (block == -2) { block = meshFind("prop/block"); trestle = meshFind("prop/trestle"); post = meshFind("prop/dummy_post"); }
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); const One &o = one[s]; if (o.at >= JOBS) continue; const Q q = towards(s);
		switch (jobs[o.at].kind) {
		case TK_LOG: for (int k = -1; k < 2; k += 2) meshDraw(trestle, {q, ahead(s, .10f + k * .45f, 0, FAR)}); break;
		case TK_DHEAD: meshDraw(post, {q, ahead(s, 0, 0, FAR)}); break;
		case TK_MELON: { V3 c = o.thing >= 0 && things[o.thing].used ? things[o.thing].foot : centre(s, jobs[o.at]), top = ahead(s, 0, 3.6f, FAR); static MeshId pole = meshFind("prop/flagpole"); (void)pole; const V3 d = c + v3(0, .18f, 0) - top; meshDrawScaled(meshFind("fruit/roll"), {qfromto(v3(0, 1, 0), d), top}, v3(.16f, len(d), .16f)); break; }
		default: meshDraw(block, {q, ahead(s, 0, 0, FAR)}); }
	}
}
}

/* ================================================================== Headsman
 * Straw men come up in rows, only their heads count. Then real people run in, and there it is the same: heads, nothing else. */
namespace heads {
enum { ROW = 4 }; static const float STRAW = 32;
static struct { int head[ROW], body[ROW]; float up[ROW], x[ROW]; bool gone[ROW]; int n; float t; bool down; } row[2]; static int rowNo; static struct { int n; float t; } swing[2]; static u32 seen; static bool rush; static float wait_; static int sent; static Foe man[3];
static void clear(int s) { for (int i = 0; i < THINGS; i++) if (things[i].used && things[i].side == s) thingGone(i); row[s].n = 0; }
static void rise(int s, int kind) { /* one, two or three at different heights */
	auto &w = row[s]; clear(s); w.n = kind < 2 ? 1 + kind : kind < 5 ? 3 : 2 + kind % 2; w.t = 0; w.down = false;
	static const float ups[6][3] = {{0, 0, 0}, {-.10f, .02f, 0}, {-.05f, -.05f, -.05f}, {-.32f, -.12f, .08f}, {.08f, -.12f, -.32f}, {-.28f, .05f, -.28f}};
	for (int i = 0; i < w.n; i++) { w.x[i] = w.n == 1 ? .1f : w.n == 2 ? -.36f + i * .84f : -.70f + i * .74f; w.up[i] = ups[kind % 6][i]; w.gone[i] = false; V3 f = ahead(s, w.x[i], -2.0f, 1.18f); w.head[i] = thingStand(TK_DHEAD, f, towards(s), s); w.body[i] = thingStand(TK_DUMMY, f, towards(s), s); const int a = w.n < 3 || kind > 6 ? thingStand(TK_DARMS, f, towards(s), s) : -1; if (w.head[i] >= 0) things[w.head[i]].tag = 10 + i; if (w.body[i] >= 0) things[w.body[i]].tag = 20 + i; if (a >= 0) things[a].tag = 30 + i; }
	playAt(S_CHAIN, ahead(s, 0, 0, 1.2f), .8f, 1.1f); dust(ahead(s, 0, .05f, 1.2f), 14, 1.6f);
}
void begin() {
	memset((void *)row, 0, sizeof row); memset((void *)swing, 0, sizeof swing); rowNo = 0; rush = false; seen = eventN; wait_ = 0; sent = 0;
	for (int i = 0; i < 3; i++) { man[i] = foes[i == 2 ? FOE_SKELETON : FOE_PEASANT]; man[i].mercy = 0; man[i].flags &= ~(u32)(FB_COWARD | FB_GREEDY); man[i].health = 1.6f; man[i].might = .55f; man[i].skill = .15f; man[i].wind = .95f; }
	for (int n = 0; n < playersN(); n++) { rise(sideOf(n), 0); }
}
static void took(int s, V3 at, int points) { Runner &r = runs[s]; r.hits++; chain(s, true); swing[s].n++; swing[s].t = .45f; award(s, points * factor(s), at); inputRumble(game.side[s].pad, .15f); }
static void on(const ThingEvent &e) {
	const int tag = things[e.thing].tag, s = things[e.thing].side; if (s < 0 || !trialOn) return;
	if (e.what == TE_KNOCK) { popup(s, e.at, BAD, 26, e.edge < .35f ? "Flat!" : "Too soft"); return; }
	if (e.what != TE_CUT) return;
	if (tag / 10 == 1) { row[s].gone[tag % 10] = true; play(S_HEAD_DROP, .6f); took(s, e.at + v3(0, .15f, 0), 20); }
	else { award(s, -10, e.at, tag / 10 == 3 ? "No arms!" : "Only heads!"); chain(s, false); play(S_BOO, .4f); }
}
void step(float dt) {
	thingsStep(dt, on);
	for (int s = 0; s < 2; s++) if (swing[s].n && (swing[s].t -= dt) <= 0) { const int n = swing[s].n; swing[s].n = 0; if (n > 1) { award(s, n == 2 ? 20 : 50, ahead(s, 0, 2.1f, 1.2f), n == 2 ? "Two heads" : "Three heads"); play(S_CHEER, .8f); if (n > 2) { slowMotion(.4f, .3f); announce(SAY_CLEAN_CUT, 1); } } }
	if (!rush) {
		for (int n = 0; n < playersN(); n++) {
			const int s = sideOf(n); auto &w = row[s]; fighters[s].stamina = 1; w.t += dt; bool all = true; for (int i = 0; i < w.n; i++) all &= w.gone[i];
			if (!w.down && (all || w.t > 5.0f)) { w.down = true; w.t = 0; if (!all && trialOn) { chain(s, false); runs[s].miss++; } }
			for (int i = 0; i < w.n; i++) { const float k = w.down ? fmaxf(0, 1 - fmaxf(0, w.t - .25f) * 5) : clampf(w.t * 3.6f, 0, 1), y = -2.0f + (2.0f + w.up[i]) * (k * k * (3 - 2 * k)); for (int q = 0; q < THINGS; q++) if (things[q].used && things[q].fixed && things[q].side == s && things[q].tag % 10 == i) { Thing &t = things[q]; const float was = t.foot.y; t.foot.y = y; if (t.pieces) bodies[t.body].pos.y += y - was; } }
			if (w.down && w.t > .60f) { if (trialOn) runs[s].at.y = 0; static int no[2]; if (!trialOn) no[s] = 0; else no[s]++; if (!trialOn || trialT < STRAW - 1) rise(s, no[s] < 6 ? no[s] : 2 + rand() % 7); else w.n = 0; }
		}
		if (trialOn && trialT > STRAW) { /* the straw is gone, now the real ones */
			rush = true; for (int s = 0; s < 2; s++) clear(s); game.stand = 0; trialHigh = false; banner("Real heads!", BAD, 1.4f); play(S_HORN, 1); announce(SAY_THEY_COME, 2); directorLevel(.4f); wait_ = .3f; seen = eventN;
		}
		return;
	}
	const int most = playersN() + (trialT > 48 ? 4 : trialT > 40 ? 3 : 2); if ((wait_ -= dt) <= 0 && trialOn && arenaCount(TEAM_ENEMY) < most && trialLeft() > 2) { spawn(man[sent % 4 == 3 ? 2 : sent & 1]); sent++; wait_ = .7f; }
	for (int n = 0; n < playersN(); n++) { Fighter &f = fighters[sideOf(n)]; f.stamina = fmaxf(f.stamina, .5f); if (f.state == ALIVE && f.blood < 1) heal(f, .05f * dt); }
	while (const Event *e = eventNext(seen)) { if (e->who < 0 || e->who > 1 || e->whom < 0 || fighters[e->whom].player) continue; const V3 at = fighters[e->whom].pos + v3(0, 1.8f, 0);
		if (e->type == E_HEAD) { took(e->who, at, 40); }
		else if (e->type == E_LIMB) { award(e->who, -10, at, "Only heads!"); chain(e->who, false); }
		else if (e->type == E_KILL && e->n != K_BY_HEAD && e->n != K_BY_CRUSH) { popup(e->who, at, BAD, 28, "Still has his head"); chain(e->who, false); } }
}
void draw(int slot, float l, float r) { if (rush && fighters[slot].state == ALIVE) uiBar("health", l + (game.split ? 10 : 28), 420, game.split ? 180 : 220, fighters[slot].blood); }
void solid() {
	static MeshId post = -2; if (post == -2) post = meshFind("prop/dummy_post");
	for (int n = 0; n < playersN(); n++) { const int s = sideOf(n); auto &w = row[s]; for (int i = 0; i < w.n; i++) { V3 p = ahead(s, w.x[i], 0, 1.18f); for (auto &t : things) if (t.used && t.fixed && t.side == s && t.tag == 20 + i) p.y = t.foot.y; if (p.y > -1.9f) meshDraw(post, {towards(s), p}); } }
}
}
