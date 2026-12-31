/* Things to cut: see things.h. The blade meets them in clash.cpp like every loose body; what happened is read from blowLog and from the bodies themselves. */
#include "things.h"
#include "fx.h"
#include "mesh.h"
#include "sound.h"
#include <string.h>

const ThingType thingTypes[TK_KINDS] = {
	{"Melon", "fruit/melon", 1, .180f, -.180f, .180f, .10f, M_FLESH, {238, 60, 56, 255}, 1.1f, 10},
	{"Pumpkin", "fruit/pumpkin", 1.08f, .205f, -.145f, .145f, .12f, M_FLESH, {250, 150, 40, 255}, 1.6f, 15},
	{"Cabbage", "fruit/cabbage", 1, .170f, -.145f, .150f, .10f, M_FLESH, {170, 214, 90, 255}, 1.0f, 10},
	{"Apple", "fruit/apple", 1.15f, .118f, -.105f, .100f, .07f, M_FLESH, {250, 236, 190, 255}, .7f, 20},
	{"Orange", "fruit/orange", 1.2f, .105f, -.105f, .105f, .06f, M_FLESH, {255, 170, 40, 255}, .7f, 20},
	{"Turnip", "fruit/turnip", 1.1f, .115f, -.140f, .095f, .05f, M_FLESH, {240, 210, 236, 255}, .9f, 15},
	{"Cheese", "fruit/cheese", 1.05f, .176f, -.062f, .062f, .17f, M_FLESH, {255, 226, 110, 255}, 1.0f, 15},
	{"Ham", "fruit/ham", 1.1f, .115f, -.150f, .160f, .05f, M_FLESH, {200, 40, 36, 255}, 1.2f, 15},
	{"Bomb", "item/bomb", 1.9f, .085f, .005f, .165f, .05f, M_WOOD, {40, 36, 40, 255}, 1e6f, -50},
	{"Straw roll", "fruit/roll", 1, .070f, 0, 1.0f, 0, M_WOOD, {0, 0, 0, 0}, .9f, 0},
	{"Log", "prop/log", 1, .115f, 0, 1.4f, 0, M_WOOD, {0, 0, 0, 0}, 1.5f, 0},
	{"Candle", "fruit/bigcandle", 1, .055f, 0, .48f, 0, M_WOOD, {255, 246, 214, 255}, .5f, 0},
	{"Straw man", "prop/dummy_body", 1, .205f, .56f, 1.50f, 0, M_WOOD, {0, 0, 0, 0}, 2.0f, 0},
	{"Straw head", "prop/dummy_head", 1, .115f, 1.52f, 1.84f, .07f, M_WOOD, {0, 0, 0, 0}, .9f, 0},
	{"Straw arms", "prop/dummy_arms", 1, .055f, -.57f, .57f, 0, M_WOOD, {0, 0, 0, 0}, .9f, 0}};
static const float SWINGING = 6;        /* rad/s of the weapon */
Thing things[THINGS]; static u32 seen;

static bool there(const Thing &t) { return t.used && t.body >= 0 && bodies[t.body].used && bodies[t.body].serial == t.serial; }
static int make(int kind, int side) {
	int at = -1; for (int i = 0; i < THINGS; i++) if (!things[i].used) { at = i; break; }
	if (at < 0) { float old = -1; for (int i = 0; i < THINGS; i++) if (!things[i].fixed && !things[i].flying && things[i].age > old) { old = things[i].age; at = i; } if (at < 0) return -1; thingGone(at); }
	const ThingType &K = thingTypes[kind]; int id = bodyNew(); if (id < 0) return -1;
	Body &b = bodies[id]; const float s = K.scale, mid = (K.y0 + K.y1) * .5f * s; const Col c = K.juice.a ? K.juice : Col{200, 160, 100, 255};
	auto add = [&](int p) { if (p >= 0) b.poly[b.np++] = p; };
	if (kind == TK_DARMS) { int p = polyPrism(K.mat, 6, v3(0, K.y0, 0), K.r, K.r, v3(0, K.y1, 0), K.r, K.r, c, c); /* along x at the height of the shoulders */
		if (p >= 0) for (int f = 0; f < polys[p].nf; f++) { Face &F = polys[p].f[f]; for (int k = 0; k < F.n; k++) F.v[k] = v3(F.v[k].y, 1.32f - F.v[k].x, F.v[k].z); F.nrm = v3(F.nrm.y, -F.nrm.x, F.nrm.z); } add(p); }
	else if (K.r1 > 0) { add(polyPrism(K.mat, 8, v3(0, K.y0 * s, 0), K.r1 * s, K.r1 * s, v3(0, mid, 0), K.r * s, K.r * s, c, c)); add(polyPrism(K.mat, 8, v3(0, mid, 0), K.r * s, K.r * s, v3(0, K.y1 * s, 0), K.r1 * s, K.r1 * s, c, c)); }
	else add(polyPrism(K.mat, 8, v3(0, K.y0 * s, 0), K.r * s, K.r * s, v3(0, K.y1 * s, 0), K.r * s, K.r * s, c, c));
	if (!b.np) { bodyFree(id); return -1; }
	b.bone = THING; b.owner = OWN_LOOSE; b.dyn = false; b.tough = K.tough; b.juice = K.juice; b.thing = at + 1; b.hold = 2; { const MeshId m = meshFind(K.model); b.mesh[MESH_BODY] = s == 1 || m < 0 ? m : meshCopy(m, v3(0, 0, 0), v3(s, s, s)); }      /* a copy belongs to its body and goes with it */
	bodyFinish(id, kind <= TK_HAM ? 500 : 250);
	things[at] = {}; Thing &t = things[at]; t.used = true; t.kind = kind; t.side = side; t.body = id; t.serial = b.serial; return at;
}
static void put(Body &b, V3 foot, Q q) { b.q = q; b.pos = foot + rot(q, b.org); }
Xf thingXf(const Thing &t) { if (!there(t)) return {QID, t.foot}; const Body &b = bodies[t.body]; return {b.q, b.pos - rot(b.q, b.org)}; }
V3 thingAt(const Thing &t) { return there(t) ? bodies[t.body].pos : t.foot; }
int thingStand(int kind, V3 foot, Q q, int side) {
	int i = make(kind, side); if (i < 0) return i;
	Thing &t = things[i]; t.fixed = true; t.foot = foot; t.q = q; put(bodies[t.body], foot, q); return i;
}
int thingToss(int kind, int side, V3 from, V3 apex, float up, float fall) {
	int i = make(kind, side); if (i < 0) return i;
	Thing &t = things[i]; t.flying = true; t.from = from; t.apex = apex; t.up = up; t.fall = fall; t.foot = from; t.spin = v3(rnd2(), rnd2(), rnd2()) * (kind == TK_BOMB ? 2.2f : 4.5f);
	Body &b = bodies[t.body]; b.q = qexp(v3(rnd2(), rnd2(), rnd2()) * 2); b.pos = from; return i;
}
void thingFall(int i, V3 v) { Thing &t = things[i]; if (!there(t)) return; Body &b = bodies[t.body]; t.fixed = t.flying = false; t.age = 0; b.dyn = true; b.asleep = false; b.v = v; b.w = t.spin; }
void thingGone(int i) { for (int k = 0; k < MAXBODY; k++) if (bodies[k].used && bodies[k].thing == i + 1) bodyFree(k); things[i].used = false; }
void thingsClear() { for (int i = 0; i < THINGS; i++) if (things[i].used) thingGone(i); memset((void *)things, 0, sizeof things); seen = blowN; }

/* the two halves of a cut go their ways; of a thing that stands the part that holds on stays where it is */
static void part(Thing &t, int i, int id, V3 way) {
	Body &b = bodies[id]; int o = -1; u16 newest = 0;
	for (int k = 0; k < MAXBODY; k++) if (k != id && bodies[k].used && bodies[k].thing == i + 1 && bodies[k].gen == b.gen && bodies[k].age < .06f && len(bodies[k].bp - b.bp) < 1e-4f && (o < 0 || (u16)(bodies[k].serial - newest) < 1000)) { o = k; newest = bodies[k].serial; }
	V3 n = rot(b.q, b.bn), v = t.flying ? t.v * .5f : v3(0, 0, 0);
	if (t.fixed && id == t.body) { /* which half has the foot? */
		V3 foot = v3(0, thingTypes[t.kind].y0 * thingTypes[t.kind].scale + .02f, 0) - b.org; bool mine = dot(foot - b.bp, b.bn) <= 0;
		if (o >= 0 && !mine) { t.body = o; t.serial = bodies[o].serial; b.dyn = true; b.asleep = false; b.v = bodies[o].v; b.w = bodies[o].w; Body &s = bodies[o]; s.dyn = false; s.v = s.w = v3(0, 0, 0); }
	} else if (!b.dyn) { b.dyn = true; b.asleep = false; b.v = v - n * .9f + way * .25f + v3(0, .5f, 0); b.w = cross(n, way) * -1.5f + v3(rnd2(), rnd2(), rnd2()) * 2; if (o >= 0) { bodies[o].v = v + n * .9f + way * .9f + v3(0, .9f, 0); } }
	b.hold = 2; if (o >= 0) bodies[o].hold = 2;
	t.pieces = t.pieces ? t.pieces + 1 : 2;
}
static void burst(const Thing &t, V3 at, V3 n, V3 way) { /* what a cut looks and sounds like, besides juice */
	const float r = thingTypes[t.kind].r;
	switch (t.kind) {
	case TK_ROLL: case TK_DUMMY: case TK_DHEAD: case TK_DARMS: fx(P_STRAW, 16, at, way * 1.6f + v3(0, 1, 0), 1.3f); play(S_CLOTH, .9f, 1.2f); break;
	case TK_LOG: fx(P_WOOD, 14, at, way * 1.6f + v3(0, 1, 0), 1.4f); play(S_WOOD, 1, 1.1f); break;
	case TK_CANDLE: play(S_SLICE, .5f, 1.5f); break;
	default: play(S_MELON, .9f, .95f + rnd() * .35f - r); play(S_SPLAT, .4f, .8f + rnd() * .5f - r); fx(P_STAR, 1, at, v3(0, 0, 0), 0, .7f); if (t.gold) { fx(P_GOLD, 26, at, v3(0, 2, 0), 2.2f); play(S_COINS, .9f, 1.2f); }
	}
}
void thingsStep(float dt, void (*on)(const ThingEvent &e)) {
	/* what the blades did since the last picture */
	if (blowN - seen > BLOWS) seen = blowN - BLOWS;
	for (; seen != blowN; seen++) {
		const BlowLog &B = blowLog[seen % BLOWS]; if (B.whom >= 0 || B.body < 0) continue;
		Body &b = bodies[B.body]; if (!b.used || b.serial != B.serial || !b.thing) continue;
		const int i = b.thing - 1; Thing &t = things[i]; if (!t.used) continue;
		const bool whole = !t.pieces, now = b.gen > 0 && b.age < .06f && b.bleed > 1.5f; V3 way = norm(B.dir);
		ThingEvent e = {TE_KNOCK, i, B.by, B.at, norm(cross(way, v3(0, 1, 0))), B.speed, B.arc, B.edge, &B};
		if (now) { e.at = toWorld(b, b.bp); e.n = rot(b.q, b.bn); e.what = whole ? TE_CUT : TE_AGAIN; b.bleed = 1.4f; part(t, i, B.body, way); t.cut = true; t.flying = false; burst(t, e.at, e.n, way); }
		else if (t.flying && t.kind != TK_BOMB) { thingFall(i, way * (B.speed * .45f) + v3(0, 1.2f, 0)); b.w = cross(v3(0, 1, 0), way) * 8; }
		if (on) on(e);
	}
	for (int i = 0; i < THINGS; i++) {
		Thing &t = things[i]; if (!t.used) continue;
		t.age += dt;
		/* lifting the sword for the next swing touches nothing: only a real swing meets things */
		if (!t.pieces && there(t) && t.side >= 0 && len(fighters[t.side].w) < SWINGING) bodies[t.body].cool = fmaxf(bodies[t.body].cool, .03f);
		if (t.flying && there(t)) {
			Body &b = bodies[t.body]; V3 was = b.pos; t.t += dt; b.hold = 1;
			/* up to the apex: quick at first, there it nearly stands still; then it falls a little towards the player */
			float k = fminf(1, t.t / t.up), q = 1 - k; V3 p = lerp(t.from, t.apex, 1 - powf(q, 1.45f)); p.y = t.apex.y - (t.apex.y - t.from.y) * q * q;
			if (t.t > t.up) { float s = t.t - t.up; p.y -= t.fall * .5f * s * s; V3 d = t.apex - t.from; d.y = 0; p += norm(d) * (.35f * s); }
			b.pos = p; b.q = qnorm(qexp(t.spin * dt) * b.q); if (dt > 1e-5f) t.v = (p - was) * (1 / dt);
			if (t.t > t.up && p.y < thingTypes[t.kind].r * .8f) {
				ThingEvent e = {TE_LAND, i, -1, p, v3(0, 1, 0), 0, 0, 0, NULL};
				if (t.kind == TK_BOMB) { fx(P_SMOKE, 6, p, v3(0, .8f, 0), .4f); playAt(S_DROP, p, .6f, .7f); if (on) on(e); thingGone(i); continue; }
				b.juice.a ? juice(p, v3(0, 1, 0), v3(1, .3f, 0), 1.4f, b.juice, 8) : (void)0; playAt(S_SPLAT, p, .5f, .7f); thingFall(i, v3(t.v.x * .4f, 1.0f, t.v.z * .4f)); if (on) on(e);
			}
		} else if (t.fixed && there(t)) { bodies[t.body].hold = 1; if (!t.pieces) put(bodies[t.body], t.foot, t.q); }
		/* what lies about goes away soon, so that the ground stays clean and there is room */
		if (!t.flying) { bool any = false; for (int k = 0; k < MAXBODY; k++) { Body &b = bodies[k]; if (!b.used || b.thing != i + 1) continue; any = true; if (b.dyn && b.age > 2.2f && b.fade <= 0) b.fade = .01f; } if (!any) t.used = false; }
	}
}
void thingsShine() {
	for (auto &t : things) if (t.used && t.flying && there(t)) {
		V3 p = bodies[t.body].pos;
		if (t.gold) { drawDrop(p, .34f + .04f * sinf(t.t * 17), {120, 84, 20, 255}); if (rnd() < .5f) fx(P_GOLD, 1, p, v3(0, .3f, 0), .4f, .7f); }
		if (t.kind == TK_BOMB) { Xf x = thingXf(t); V3 tip = x.p + rot(x.q, v3(0, .22f * thingTypes[TK_BOMB].scale, 0)); drawDrop(tip, .07f + .03f * rnd(), {255, 190, 90, 255}); drawDrop(p, .30f, {90, 14, 8, 255}); fx(P_SPARK, 1, tip, v3(0, .8f, 0), 1.0f, .7f); }
	}
}
