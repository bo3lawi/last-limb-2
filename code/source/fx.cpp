/* Particles, marks, flames: how they are born, move and end. Drawing: fxdraw.cpp. Has its own dice, so that effects never change a fight. */
#include "fx.h"
#include <string.h>
Bit bits[BITS]; Mark marks[MARKS]; Flame flames[FLAMES]; int flameN; Shine shines[SHINES]; float fxClock;
Drop drops[380]; Splat splats[1]; Print prints[1]; Flash flashes[4]; V3 kicked[2];
static int bitN, markN, shineN;
static u32 dice = 12345;
static float d01() { dice = dice * 1664525u + 1013904223u; return (dice >> 9) * (1 / 8388608.f); }
static float d11() { return d01() * 2 - 1; }
static V3 ball() { return v3(d11(), d11(), d11()); }
__attribute__((weak)) bool fxWall(V3, V3, V3 &, V3 &) { return false; }

/* cells of fx/bits: 0-3 puffs, 4-7 licks of fire, 8 glow, 9 streak, 10 ring, 11 star, 12 drop, 13 lump, 14 dot, 15 splinter */
const BitKind bitKinds[FX_KINDS] = {
	/* cell n draw          life  size   grow  fall  drag  spin   colours at birth and at the end */
	{12, 1, BIT_LONG,       2.5f, .0085f, 0,   12.5f, .4f,  0,     {112, 5, 9, 255}, {84, 3, 6, 255}},          /* blood */
	{0, 4, BIT_SOFT,        .55f, .09f,  2.6f, 1.2f, 3,    1.5f,  {120, 8, 13, 105}, {84, 5, 9, 0}},            /* mist of blood */
	{9, 1, BIT_LONGADD,     .45f, .011f, 0,    7,    1.6f, 0,     {255, 232, 170, 255}, {255, 110, 30, 255}},      /* spark */
	{14, 1, BIT_ADD,        1.6f, .016f, -.3f, -.9f, 1,    0,     {255, 190, 90, 255}, {220, 50, 10, 0}},          /* ember */
	{0, 4, BIT_SOFT,        .95f, .13f,  1.7f, .25f, 2.6f, .8f,   {226, 190, 148, 120}, {214, 178, 140, 0}},       /* dust */
	{0, 4, BIT_SOFT,        2.4f, .20f,  1.3f, -.7f, 1.1f, .5f,   {96, 88, 92, 120}, {74, 70, 80, 0}},             /* smoke */
	{4, 4, BIT_ADD,         .55f, .13f,  .5f,  -2.4f, 1.5f, 2,    {255, 196, 96, 230}, {210, 40, 8, 0}},           /* fire */
	{14, 1, BIT_SOFT,       7,    .016f, 0,    .35f, .5f,  0,     {250, 252, 255, 230}, {250, 252, 255, 230}},     /* snow */
	{15, 1, BIT_SOFT,       1.5f, .022f, 0,    3.2f, 1.8f, 7,     {236, 200, 110, 255}, {220, 180, 96, 255}},      /* straw */
	{15, 1, BIT_SOFT,       1.1f, .022f, 0,    9,    .5f,  11,    {190, 140, 90, 255}, {160, 116, 76, 255}},       /* splinters */
	{13, 1, BIT_SOFT,       1.3f, .017f, 0,    9.4f, .3f,  12,    {240, 228, 200, 255}, {220, 206, 180, 255}},     /* bone */
	{15, 1, BIT_SOFT,       1.1f, .018f, 0,    9.4f, .3f,  14,    {206, 212, 226, 255}, {170, 176, 190, 255}},     /* steel */
	{13, 1, BIT_SOFT,       1.2f, .022f, 0,    9.8f, .2f,  9,     {168, 156, 148, 255}, {150, 140, 134, 255}},     /* stone */
	{15, 1, BIT_ADD,        1.0f, .022f, 0,    8,    .4f,  9,     {150, 210, 255, 220}, {80, 140, 255, 60}},       /* ice */
	{14, 1, BIT_ADD,        1.1f, .014f, 0,    6,    .8f,  0,     {255, 214, 110, 255}, {255, 150, 40, 0}},        /* gold */
	{15, 1, BIT_SOFT,       6,    .035f, 0,    .5f,  1.6f, 2.4f,  {206, 120, 50, 255}, {186, 90, 40, 255}},        /* leaves */
	{14, 1, BIT_ADD,        6,    .009f, 0,    .015f, .4f, 0,     {255, 226, 180, 90}, {255, 226, 180, 90}},       /* dust in the light */
	{0, 4, BIT_ADD,         .8f,  .07f,  1.6f, .3f,  2,    1,     {120, 190, 255, 110}, {60, 110, 230, 0}},        /* frost */
	{14, 1, BIT_ADD,        .9f,  .026f, .5f,  -.7f, 1.4f, 0,     {130, 230, 60, 200}, {30, 130, 20, 0}},          /* poison */
	{14, 1, BIT_ADD,        .8f,  .018f, 0,    -.9f, 1.2f, 0,     {255, 236, 160, 255}, {255, 190, 70, 0}},        /* holy */
	{14, 1, BIT_ADD,        .7f,  .018f, 0,    -.4f, 1.2f, 0,     {255, 40, 60, 230}, {110, 0, 30, 0}},            /* leech */
	{9, 1, BIT_LONGADD,     .16f, .020f, 0,    0,    3,    0,     {200, 220, 255, 255}, {90, 110, 255, 0}},        /* lightning */
	{8, 1, BIT_ADD,         .16f, .32f,  1.5f, 0,    0,    0,     {255, 190, 110, 200}, {255, 120, 40, 0}},        /* glow */
	{11, 1, BIT_ADD,        .15f, .26f,  -2.5f, 0,   0,    0,     {255, 246, 220, 255}, {255, 210, 140, 60}},      /* star */
	{10, 1, BIT_FLAT,       .45f, .35f,  5.5f, 0,    0,    0,     {255, 226, 180, 150}, {255, 200, 140, 0}},       /* ring */
	{9, 1, BIT_LONGADD,     .13f, .030f, 0,    0,    0,    0,     {255, 240, 226, 255}, {255, 150, 120, 0}},       /* line of a cut */
	{0, 4, BIT_SOFT,        9,    1.0f,  .10f, 0,    .2f,  .1f,   {214, 226, 240, 40}, {214, 226, 240, 0}},        /* mist */
	{8, 1, BIT_ADD,         7,    .034f, 0,    0,    .5f,  0,     {206, 255, 96, 235}, {206, 255, 96, 235}},       /* fireflies */
};
u8 bloodLevel = 2; static bool noBlood() { static u8 k; return bloodLevel == 0 || (bloodLevel == 1 && ++k % 3); }
void fx(int kind, int n, V3 p, V3 v, float spread, float size, const Col *col) {
	if ((kind == P_BLOOD || (kind == P_MIST && !bloodLevel)) && noBlood()) return;
	const BitKind &k = bitKinds[kind];
	for (int i = 0; i < n; i++) {
		/* the next free place; if all are taken the one whose turn it is */
		int at = bitN; for (int q = 0; q < 12; q++) { at = (bitN + q) % BITS; if (bits[at].life <= 0) break; } bitN = at + 1;
		Bit &b = bits[at % BITS]; float f = .55f + .9f * d01();
		b.kind = kind; b.cell = k.cell + (k.cells > 1 ? (int)(d01() * k.cells * .999f) : 0); b.all = b.life = k.life * (.7f + .6f * d01()); b.size = k.size * size * f;
		b.p = p + ball() * (.02f * spread); b.v = v * (.6f + .8f * d01()) + ball() * spread; b.turn = d01() * 6.283f; b.spin = k.spin * d11(); b.c = col ? *col : k.a; if (col && kind == P_BLOOD) b.c.a = 254;   /* 254: not blood, its marks keep the colour */
		if (!col && k.draw != BIT_ADD) { float l = .82f + .3f * d01(); b.c = {(u8)fminf(255, b.c.r * l), (u8)fminf(255, b.c.g * l), (u8)fminf(255, b.c.b * l), b.c.a}; }
		if (kind == P_SLASH || kind == P_STAR || kind == P_GLOW || kind == P_RING) { b.v = v; b.p = p; b.size = k.size * size; b.life = b.all = k.life; }
	}
}
void fxStream(int kind, float per, float dt, V3 p, V3 v, float spread, float size, const Col *col) { float want = per * dt; int n = (int)want; if (d01() < want - n) n++; if (n > 0) fx(kind, n, p, v, spread, size, col); }
void fxLight(V3 p, float r, V3 col, float t) { shines[shineN++ % SHINES] = {p, col, r, t, t}; }
void fxFlame(V3 p, float size, float dt) {
	if (flameN < FLAMES) { flames[flameN] = {p, size, p.x * 3.1f + p.z * 1.7f}; flameN++; }
	fxStream(P_EMBER, 5 + 14 * size, dt, p + v3(0, size * 1.6f, 0), v3(0, .5f, 0), .3f, .6f + size); fxStream(P_SMOKE, 1.6f, dt, p + v3(0, size * 4, 0), v3(0, .5f, 0), .12f, .4f + size * 1.8f);
}
void fxBurst(V3 p, float k) {
	fx(P_GLOW, 1, p + v3(0, .3f, 0), {0, 0, 0}, 0, 5 * k); fx(P_STAR, 1, p + v3(0, .3f, 0), {0, 0, 0}, 0, 5 * k); fx(P_RING, 1, v3(p.x, .03f, p.z), {0, 0, 0}, 0, 1.4f * k);
	fx(P_FIRE, 26, p + v3(0, .2f, 0), v3(0, 1.6f, 0), 2.6f * k, 2.2f * k); fx(P_SMOKE, 14, p + v3(0, .3f, 0), v3(0, 1.4f, 0), 1.8f * k, 1.8f * k); fx(P_EMBER, 30, p, v3(0, 2.5f, 0), 3.2f * k, 1.5f);
	fx(P_SPARK, 24, p, v3(0, 2, 0), 5 * k, 1.4f); fx(P_STONE, 16, p, v3(0, 3, 0), 3 * k); fx(P_DUST, 16, v3(p.x, .1f, p.z), v3(0, .5f, 0), 3 * k, 2 * k);
	fxMark(K_SCORCH, v3(p.x, 0, p.z), v3(0, 1, 0), 1.05f * k); fxLight(p + v3(0, .8f, 0), 9 * k, v3(3, 1.7f, .7f), .5f);
}
void fxMark(int kind, V3 p, V3 n, float r, V3 along, const Col *col) {
	if ((kind == K_BLOOD || kind == K_POOL) && noBlood()) return;
	static const struct { u8 cell, cells; Col c; } k[MARKS_KINDS] = {{0, 4, {74, 4, 7, 244}}, {4, 1, {58, 3, 5, 246}}, {5, 1, {18, 14, 16, 220}}, {6, 1, {44, 28, 24, 58}}, {7, 1, {255, 255, 255, 120}}};
	Mark &m = marks[markN % MARKS]; markN++; n = norm(n); bool flat = n.y > .9f; if (flat) p.y = fmaxf(p.y, 0);
	V3 x = fabsf(n.y) > .9f ? v3(1, 0, 0) : v3(0, 1, 0); if (dot(along, along) > 1e-6f) x = along;
	x = norm(x - n * dot(x, n)); V3 y = cross(n, x); float l = len(along), a = dot(along, along) > 1e-6f ? 0 : d01() * 6.283f, c = cosf(a), s = sinf(a), far = kind == K_BLOOD ? 1 + fminf(l * .22f, 1.3f) : 1;
	/* marks that lie on each other must not flicker: each a hair higher than the one before */
	m.p = p + n * (.004f + (markN % 64) * .00022f); m.x = (x * c + y * s) * (r * far); m.y = (y * c - x * s) * (kind == K_FOOT ? (d01() < .5f ? -.62f : .62f) * r : r); m.cell = k[kind].cell + (int)(d01() * k[kind].cells * .999f);
	m.c = col ? *col : k[kind].c; m.t = kind == K_FOOT ? 14 : 1e9f; m.grow = kind == K_POOL ? .12f : 1;
}
void fxClear() { memset((void *)bits, 0, sizeof bits); memset((void *)marks, 0, sizeof marks); memset((void *)shines, 0, sizeof shines); memset((void *)drops, 0, sizeof drops); memset((void *)flashes, 0, sizeof flashes); flameN = 0; }

/* ------------------------------------------------------------------ what the bodies ask for */
void juice(V3 p, V3 n, V3 dir, float force, Col c, int drops) {
	V3 side = norm(cross(n, dir));
	for (int i = 0; i < drops; i++) {
		float a = d11() * 1.2f, s = force * (.2f + d01() * .8f), k = .8f + .4f * d01(); Col q = {(u8)fminf(255, c.r * k), (u8)fminf(255, c.g * k), (u8)fminf(255, c.b * k), 255};
		fx(P_BLOOD, 1, p + side * (d11() * .08f), (dir * cosf(a) + side * sinf(a) + n * (d11() * .35f) + v3(0, .3f, 0)) * s, 0, .8f + 2.0f * d01() * d01(), &q);
	}
	if (drops > 12) fx(P_MIST, 4, p, dir * (force * .2f), .5f, 1, &c);
}
void splat(V3 p, float r, V3 v) { fxMark(K_BLOOD, v3(p.x, 0, p.z), v3(0, 1, 0), r * 1.9f, v3(v.x, 0, v.z)); }
void bleed(V3 p, V3 dir, int n, float speed, float spread) {
	for (int i = 0; i < n; i++) fx(P_BLOOD, 1, p, (dir + ball() * spread) * speed, 0, .75f + 1.7f * d01() * d01());
	if (n >= 5) fx(P_MIST, n / 5, p, dir * (speed * .3f), .4f);
	if (n >= 7) stain(p, .11f);
}
void spray(V3 p, V3 n, V3 dir, float force) {
	V3 side = norm(cross(n, dir));
	for (int i = 0; i < 28; i++) {
		float a = d11() * .75f, s = force * (.15f + d01() * d01() * .95f); V3 d = dir * cosf(a) + side * sinf(a) + n * (d11() * .10f) + v3(0, .22f, 0);
		fx(P_BLOOD, 1, p + side * (d11() * .05f), d * s, 0, .6f + 2.1f * d01() * d01());
	}
	fx(P_MIST, 7, p, dir * (force * .25f), .5f, 1.2f);
	flashes[0] = {p, dir, .14f, .14f, .55f};
}
void dust(V3 p, int n, float s) { for (int i = 0; i < n; i++) { float a = d01() * 6.283f; fx(P_DUST, 1, p, v3(sinf(a) * s, .2f + d01() * .5f, cosf(a) * s), .1f, .7f + .25f * s); } }
void sparks(V3 p, int n) {
	fx(P_SPARK, n + n / 2, p, v3(0, 1.1f, 0), 2.9f, 1);
	if (n > 3) { static int at; flashes[1 + at++ % 3] = {p, {0, 0, 0}, .16f, .16f, clampf(n * .028f, .18f, .5f)}; }
}
void chips(V3 p, V3 dir, int n, Col c) { int kind = c.b > c.r ? P_ICE : c.b > 170 ? P_BONE : P_WOOD; fx(kind, n, p, dir * 1.6f + v3(0, 1.1f, 0), 1.7f, 1, kind == P_ICE ? NULL : &c); }

/* ------------------------------------------------------------------ one step */
static int airKind = -1, airMost; static V3 airAt;
void fxAir(int kind, int count) { for (auto &b : bits) if (b.kind == airKind) b.life = 0; airKind = kind; airMost = count; }
void fxAirAt(V3 eye) { airAt = eye; }
static void meet(Bit &b) { /* blood that flies into somebody stays on him */
	for (int i = 0; i < MAXBODY; i++) { const Body &o = bodies[i]; if (!o.used || o.bone >= HELMET || o.hidden) continue; V3 d = o.pos - b.p; if (dot(d, d) > .032f) continue; meshBodyStain(i, toLocal(o, b.p), .02f + b.size * 2.4f, .75f); b.life = 0; return; }
}
void fxStep(float dt) {
	fxClock += dt;
	/* the old way to ask */
	for (auto &d : drops) if (d.life > 0) { if (d.blood) fx(P_BLOOD, 1, d.p, d.v, 0, d.size / .014f); else fx(d.c.a == 255 ? P_EMBER : P_DUST, 1, d.p, d.v, 0, 1); d.life = 0; }
	for (auto &f : flashes) if (f.t > 0) {
		if (dot(f.d, f.d) > 0) { fx(P_SLASH, 1, f.p, norm(f.d) * (f.r * 10), 0, 1); fx(P_GLOW, 1, f.p, {0, 0, 0}, 0, f.r * .9f); }
		else { fx(P_GLOW, 1, f.p, {0, 0, 0}, 0, f.r * 2); fx(P_STAR, 1, f.p, {0, 0, 0}, 0, f.r * 2.4f); fxLight(f.p, 2 + 4 * f.r, v3(.95f, .48f, .16f), .16f); }
		f.t = 0;
	}
	static int turn; turn++; int stained = 0;
	for (int i = 0; i < BITS; i++) {
		Bit &b = bits[i]; if (b.life <= 0) continue;
		const BitKind &k = bitKinds[b.kind]; b.life -= dt; if (b.life <= 0) continue;
		V3 was = b.p; b.v.y -= k.fall * dt; if (k.drag > 0) b.v *= fmaxf(0, 1 - k.drag * dt); b.p += b.v * dt; b.turn += b.spin * dt; if (k.grow) b.size *= 1 + k.grow * dt * (k.grow > 0 ? b.life / b.all : 1);
		if (b.kind == P_FLY) { float w = fxClock * .9f + i; b.v = v3(sinf(w) + sinf(w * 2.3f), .4f * sinf(w * 1.7f), cosf(w * 1.3f)) * .22f; }
		if (b.kind == P_MOTE || b.kind == P_SNOW || b.kind == P_LEAF) { float w = fxClock * .7f + i; b.p.x += sinf(w) * .0016f; b.p.z += cosf(w * .8f) * .0016f; }
		if (b.kind == P_BLOOD) {
			V3 at, n; if (b.p.y < .01f) { if (d01() < .62f) fxMark(K_BLOOD, v3(b.p.x, 0, b.p.z), v3(0, 1, 0), b.size * (2.6f + 3.6f * d01()), v3(b.v.x, 0, b.v.z), b.c.a == 254 ? &b.c : NULL); b.life = 0; }
			else if (((i + turn) & 3) == 0 && fxWall(was, b.p + b.v * (dt * 4), at, n)) { fxMark(K_BLOOD, at, n, b.size * (2.6f + 3 * d01()), b.v - n * dot(b.v, n) + v3(0, -1, 0), b.c.a == 254 ? &b.c : NULL); b.life = 0; }
			else if (stained < 2 && b.c.a != 254 && ((i + turn) & 7) == 0 && b.all - b.life > .09f) { meet(b); stained += b.life <= 0; }
		} else if (b.p.y < .012f && k.fall > .3f) { b.p.y = .012f; if (b.v.y < 0) { b.v.y *= -.38f; b.v.x *= .6f; b.v.z *= .6f; b.spin *= .5f; } if (b.kind == P_SNOW) b.life = 0; }
	}
	for (auto &s : shines) if (s.t > 0) s.t -= dt;
	for (auto &m : marks) if (m.t > 0) { m.t -= dt; if (m.grow < 1) m.grow = fminf(1, m.grow + dt * (.16f + .5f * (1 - m.grow))); }
	if (airKind >= 0) { /* a box round the camera is kept full */
		int here = 0; for (auto &b : bits) here += b.life > 0 && b.kind == airKind;
		for (int i = here; i < airMost && i < here + 6; i++) {
			V3 p = airAt + v3(d11() * 6, d11() * 2.4f, d11() * 6), v = v3(.04f, .01f, .02f); float spread = .2f; p.y = fmaxf(p.y, .1f);
			switch (airKind) {
			case P_SNOW: p.y = fmaxf(p.y, 1.6f + 2 * d01()); v = v3(.35f, -.7f, .1f); break;
			case P_LEAF: p.y = fmaxf(p.y, 1 + 2 * d01()); v = v3(.6f, -.3f, .2f); break;
			case P_HAZE: p.y = .12f + .5f * d01(); v = v3(.12f, 0, .05f); spread = .05f; break;
			case P_EMBER: p.y = .1f + 1.6f * d01(); v = v3(.1f, .5f, 0); break;
			case P_FLY: p.y = .3f + 1.7f * d01(); v = v3(0, 0, 0); spread = .3f; break;
			case P_MOTE: spread = .05f; break;
			}
			fx(airKind, 1, p, v, spread);
		}
	}
}
/* What soaks a man runs down him: a few drops at a time find their way over the cloth, slower and thinner the further they get */
struct Run { int body; u16 serial; V3 p; float left, wait, r; }; static Run runs[14]; static int runN;
void fxRun(int body, V3 at, float far) {
	if (!bloodLevel || body < 0 || !bodies[body].used || bodies[body].bone > HELMET) return;
	Run &q = runs[runN++ % 14]; q = {body, bodies[body].serial, toLocal(bodies[body], at), far, .10f, .070f};
}
static void runsStep(float dt) {
	bool one = false;                       /* colouring a model costs time: one drop in a picture */
	for (auto &q : runs) if (q.left > 0) {
		Body &b = bodies[q.body]; if (!b.used || b.serial != q.serial) { q.left = 0; continue; }
		if ((q.wait -= dt) > 0 || one) continue;
		one = true; const float s = .032f + .02f * d01(); q.p += rot(conj(b.q), v3(d11() * .010f, -s, d11() * .010f)); q.left -= s; q.r = fmaxf(.040f, q.r * .97f); q.wait = .07f + .10f * d01();
		if (q.p.y < b.lo.y - .02f || q.p.y > b.hi.y + .02f) { q.left = 0; fx(P_BLOOD, 2, toWorld(b, q.p), v3(0, -.2f, 0), .06f, .8f); continue; }
		meshBodyStain(q.body, q.p, q.r, .85f);
	}
}
/* wounds go on bleeding; everything else is above */
void effectsStep(float dt) {
	fxStep(dt); runsStep(dt);
	for (auto &b : bodies) if (b.used && b.bleed > 0 && b.bone < HELMET && b.np && polys[b.poly[0]].mat != M_FLESH) b.bleed = 0;
	for (auto &b : bodies) if (b.used && b.bleed > 0 && b.bone < HELMET) {
		b.bleed -= dt;
		if (d01() < dt * 2) fxRun(&b - bodies, toWorld(b, b.bp), .30f);
		float beat = fmaxf(0, sinf(b.bleed * 9)); V3 w = toWorld(b, b.bp);
		if (d01() < beat * dt * 48) { V3 n = rot(b.q, b.bn); bleed(w, n, 1, 1.1f + 1.3f * beat * b.bleed * .4f, .22f); }
		if (beat < .2f && w.y > .35f && d01() < dt * 9) fx(P_BLOOD, 1, w, v3(0, -.3f, 0), .05f, .7f + .8f * d01());      /* between two beats it only drips */
		if (b.dyn && w.y < .3f && d01() < dt * 2.2f) fxMark(K_POOL, v3(w.x + d11() * .10f, 0, w.z + d11() * .10f), v3(0, 1, 0), .13f + d01() * .20f);   /* a pool under what lies there */
	}
}
