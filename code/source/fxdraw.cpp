/* Drawing of fx.h: soft pictures turned to the camera, long drops and sparks, marks on the ground, standing flames, bands behind blades. */
#include "fxdraw.h"
#include "assets.h"
#include "mesh.h"
#include "weapons.h"
#include <string.h>
static inline u32 pack(int r, int g, int b, int a) { return (u32)r << 24 | g << 16 | b << 8 | a; }
static inline int cap(float f) { return f > 255 ? 255 : (int)f; }
static inline void at(V3 p, u32 c, float u, float v) { GX_Position3f32(p.x, p.y, p.z); GX_Color1u32(c); GX_TexCoord2f32(u, v); }
static void quadAt(V3 p, V3 x, V3 y, u32 c, float u, float v, float w, float h) { /* picture upright: v grows downwards */
	at(p - x + y, c, u, v); at(p + x + y, c, u + w, v); at(p + x - y, c, u + w, v + h); at(p - x - y, c, u, v + h);
}
/* a picture times the colour of the corners */
static bool pictures(const char *name, GXTexObj *&t) {
	if (!t && !(t = texFind(name))) return false;
	GX_ClearVtxDesc(); GX_SetVtxDesc(GX_VA_POS, GX_DIRECT); GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT); GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
	GX_SetNumTexGens(1); GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY); GX_SetNumTevStages(1);
	GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE); GX_LoadTexObj(t, GX_TEXMAP0); return true;
}
static V3 daylight() { return lightLow + lightSky * .55f + lightSun * .5f; }

/* ------------------------------------------------------------------ marks and the dark under feet, in the light and shadow of the ground */
static bool under(const Body &b, V3 &p, float &r, float &k) {
	if (b.hidden || b.fade > .5f || b.bone == HELMET || b.bone == SHIELD) return false;
	if (b.bone == SHIN_L || b.bone == SHIN_R) { p = toWorld(b, v3(b.bone == SHIN_L ? .1f : -.1f, .02f, .045f) * (b.org.y / .29f > 1.15f ? b.org.y / .29f : 1) - b.org); r = .20f; k = .62f; }
	else if (b.bone == PELVIS || b.bone == CHEST) { p = b.pos; r = .46f; k = .42f; } else if (b.dyn) { p = b.pos; r = .20f; k = .5f; } else return false;
	k *= clampf(1.15f - p.y / (b.bone <= CHEST ? 1.5f : .45f), 0, 1); return k > .02f;
}
void fxShadeMarks() {
	static GXTexObj *t; if (!t && !(t = texFind("fx/marks"))) return;
	V3 p[80]; float r[80], a[80]; int dark = 0; for (auto &b : bodies) if (b.used && dark < 80 && under(b, p[dark], r[dark], a[dark]) && inView(v3(p[dark].x, 0, p[dark].z), r[dark])) dark++;
	const V3 g = lightLow + lightSky + lightSun * lightDir.y;
	int n = 0; static s16 list[MARKS]; for (int i = 0; i < MARKS; i++) if (marks[i].t > 0 && inView(marks[i].p, fmaxf(len(marks[i].x), len(marks[i].y)) * 1.4f)) list[n++] = i;
	if (!n && !dark) return;
	sceneMarks(t); GX_Begin(GX_QUADS, GX_VTXFMT1, (n + dark) * 4);
	for (int i = 0; i < n; i++) {
		const Mark &m = marks[list[i]]; float k = fminf(1, m.t * .4f); u32 c = pack(cap(m.c.r * g.x), cap(m.c.g * g.y), cap(m.c.b * g.z), (int)(m.c.a * k)); float u = (m.cell & 3) * .25f, v = (m.cell >> 2) * .5f;
		const V3 mx = m.x * m.grow, my = m.y * m.grow; at(m.p - mx + my, c, u, v); at(m.p + mx + my, c, u + .25f, v); at(m.p + mx - my, c, u + .25f, v + .5f); at(m.p - mx - my, c, u, v + .5f);
	}
	for (int i = 0; i < dark; i++) { V3 o = v3(p[i].x, .019f, p[i].z), x = v3(r[i], 0, 0), y = v3(0, 0, r[i]); u32 c = pack(18, 8, 14, (int)(255 * a[i])); at(o - x + y, c, .75f, .5f); at(o + x + y, c, 1, .5f); at(o + x - y, c, 1, 1); at(o - x - y, c, .75f, 1); }
	GX_End();
}

/* ------------------------------------------------------------------ flames: a shape eaten away by two clouds that rise at different speed */
static void drawFlames() {
	static GXTexObj *shape, *cloud; if (!flameN) return;
	if ((!shape && !(shape = texFind("fx/flame"))) || (!cloud && !(cloud = texFind("fx/flicker")))) return;
	int n = 0; for (int i = 0; i < flameN; i++) n += inView(flames[i].p, flames[i].size * 5); if (!n) return;
	GX_ClearVtxDesc(); GX_SetVtxDesc(GX_VA_POS, GX_DIRECT); GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT); GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT); GX_SetVtxDesc(GX_VA_TEX1, GX_DIRECT);
	GX_SetVtxAttrFmt(GX_VTXFMT2, GX_VA_POS, GX_POS_XYZ, GX_F32, 0); GX_SetVtxAttrFmt(GX_VTXFMT2, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0); GX_SetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0); GX_SetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
	Mtx m = {{1, 0, 0, 0}, {0, .55f, 0, fmodf(fxClock * .85f, 1)}, {0, 0, 0, 0}}; GX_LoadTexMtxImm(m, GX_TEXMTX5, GX_MTX2x4); m[0][0] = 1.7f; m[1][1] = .9f; m[1][3] = fmodf(fxClock * 1.6f, 1); GX_LoadTexMtxImm(m, GX_TEXMTX6, GX_MTX2x4);
	GX_SetNumTexGens(3); GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY); GX_SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_TEXMTX5); GX_SetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX1, GX_TEXMTX6);
	GX_LoadTexObj(shape, GX_TEXMAP0); GX_LoadTexObj(cloud, GX_TEXMAP1); GX_SetNumTevStages(5);
	for (int s = 0; s < 5; s++) { GX_SetTevColorIn(s, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV); GX_SetTevColorOp(s, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV); GX_SetTevKAlphaSel(s, GX_TEV_KASEL_1_2); GX_SetTevSwapMode(s, GX_TEV_SWAP0, GX_TEV_SWAP0); }
	#define ALPHA(s, a, b, c, d, bias, scale) GX_SetTevAlphaIn(s, a, b, c, d); GX_SetTevAlphaOp(s, GX_TEV_ADD, bias, scale, GX_TRUE, GX_TEVPREV)
	GX_SetTevOrder(0, GX_TEXCOORD1, GX_TEXMAP1, GX_COLORNULL); ALPHA(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_ZERO, GX_TB_ZERO, GX_CS_SCALE_1);
	GX_SetTevOrder(1, GX_TEXCOORD2, GX_TEXMAP1, GX_COLORNULL); ALPHA(1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV, GX_TB_ZERO, GX_CS_SCALE_1);
	GX_SetTevOrder(2, GX_TEXCOORD0, GX_TEXMAP0, GX_COLORNULL); ALPHA(2, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, GX_TB_SUBHALF, GX_CS_SCALE_2);
	GX_SetTevOrder(3, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL); ALPHA(3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, GX_TB_SUBHALF, GX_CS_SCALE_2);
	GX_SetTevOrder(4, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); ALPHA(4, GX_CA_ZERO, GX_CA_APREV, GX_CA_RASA, GX_CA_ZERO, GX_TB_ZERO, GX_CS_SCALE_1);
	GX_SetTevColor(GX_TEVREG0, {225, 62, 8, 255}); GX_SetTevColor(GX_TEVREG1, {255, 214, 120, 255}); GX_SetTevColorIn(4, GX_CC_C0, GX_CC_C1, GX_CC_APREV, GX_CC_ZERO);
	GX_Begin(GX_QUADS, GX_VTXFMT2, n * 4);
	for (int i = 0; i < flameN; i++) {
		const Flame &f = flames[i]; if (!inView(f.p, f.size * 5)) continue;
		V3 x = v3(camRight.x, 0, camRight.z); x = norm(x) * (f.size * 1.35f); V3 h = v3(0, f.size * 5.2f, 0), o = f.p - v3(0, f.size * .5f, 0); float s = fmodf(f.seed, 7);
		auto c = [&](V3 p, float u, float v) { GX_Position3f32(p.x, p.y, p.z); GX_Color1u32(0xffffffff); GX_TexCoord2f32(u, v); GX_TexCoord2f32(u + s, v * 1.8f + s * 1.7f); };
		c(o - x + h, 0, 0); c(o + x + h, 1, 0); c(o + x, 1, 1); c(o - x, 0, 1);
	}
	GX_End();
}

/* ------------------------------------------------------------------ the pieces */
void fxLights() { for (auto &s : shines) if (s.t > 0) { float k = s.t / s.all; lightAdd(s.p, s.r, s.col * (k * k)); } }
static void drawBits(bool add) {
	static s16 list[BITS]; int n = 0;
	for (int i = 0; i < BITS; i++) { const Bit &b = bits[i]; if (b.life <= 0) continue; int d = bitKinds[b.kind].draw; if ((d == BIT_ADD || d == BIT_LONGADD || d == BIT_FLAT) != add || !inView(b.p, b.size * 6)) continue; list[n++] = i; }
	if (!n) return;
	gfxBlend(add ? B_ADD : B_ALPHA, false); const V3 day = daylight(); GX_Begin(GX_QUADS, GX_VTXFMT1, n * 4);
	for (int q = 0; q < n; q++) {
		const Bit &b = bits[list[q]]; const BitKind &k = bitKinds[b.kind]; float t = 1 - b.life / b.all, w = 1 - t; V3 e = b.p - camPos; float near_ = clampf(dot(e, e) * 3.2f - .10f, 0, 1);   /* nothing sticks to the eye */
		float r = b.c.r * w + k.b.r * t, g = b.c.g * w + k.b.g * t, l = b.c.b * w + k.b.b * t, a = (b.c.a * w + k.b.a * t) * near_ * fminf(1, (1.02f - w) * 9); if (!add) { r *= day.x; g *= day.y; l *= day.z; if (k.b.a) a *= fminf(1, b.life * 5); }
		if (k.b.a && k.draw == BIT_ADD) a *= fminf(1, b.life * 2);
		if (b.kind == P_FLY) a *= .5f + .5f * sinf(fxClock * 2.3f + list[q]);
		u32 c = pack(cap(r), cap(g), cap(l), cap(a)); float u = (b.cell & 3) * .25f, v = (b.cell >> 2) * .25f; const float o = .004f, s = .242f;
		if (k.draw == BIT_LONG || k.draw == BIT_LONGADD) { /* along its way as the eye sees it */
			float sp = len(b.v); V3 f = b.v * (1 / fmaxf(sp, .001f)), side = norm(cross(f, e)) * b.size; float long_ = b.size * (k.draw == BIT_LONG ? 1.25f + fminf(sp, 7) * .42f : 2.2f + sp * 1.9f); quadAt(b.p, f * long_, side, c, u + o, v + o, s, s);
		} else if (k.draw == BIT_FLAT) quadAt(b.p, v3(b.size, 0, 0), v3(0, 0, b.size), c, u + o, v + o, s, s);
		else { float S = sinf(b.turn) * b.size, C = cosf(b.turn) * b.size; if (b.kind == P_FIRE) S *= .3f, C = b.size * 1.3f; quadAt(b.p, camRight * C + camUp * S, camUp * C - camRight * S, c, u + o, v + o, s, s); }
	}
	GX_End();
}
void fxDraw() {
	static GXTexObj *t; if (pictures("fx/bits", t)) drawBits(false);
	gfxBlend(B_ADD, false); gfxFogBlack(true); drawFlames(); if (pictures("fx/bits", t)) drawBits(true);
	gfxFogBlack(false); gfxPlain(); gfxBlend(B_NONE, true);
}

/* ------------------------------------------------------------------ bands behind blades */
void ribbon(const Edge *e, int n, int kind) {
	static GXTexObj *t; if (n < 2 || !pictures("fx/ribbon", t)) return;
	static const struct { Col tip, hand; } look[FXS + 2] = {{{255, 96, 80, 255}, {255, 40, 40, 255}}, {{255, 236, 214, 255}, {196, 190, 220, 255}}, {{236, 240, 255, 255}, {150, 170, 220, 255}}, {{255, 196, 84, 255}, {255, 70, 10, 255}}, {{170, 226, 255, 255}, {60, 120, 255, 255}},
		{{190, 255, 90, 255}, {40, 160, 30, 255}}, {{255, 70, 90, 255}, {120, 0, 30, 255}}, {{220, 226, 255, 255}, {120, 100, 255, 255}}, {{255, 240, 170, 255}, {255, 180, 50, 255}}};
	auto &k = look[kind + 2 > FXS + 1 ? 1 : kind + 2 < 0 ? 1 : kind + 2]; const bool gift = kind > 0; gfxBlend(B_ADD, false);
	enum { STEPS = 3 }; int last = 0; while (last + 1 < n && e[last + 1].s > 0 && len(e[last].b - e[last + 1].b) < 1.1f) last++;
	if (last < 1) { gfxPlain(); gfxBlend(B_NONE, true); return; }
	GX_Begin(GX_TRIANGLESTRIP, GX_VTXFMT1, (last * STEPS + 1) * 2);
	for (int i = 0; i <= last; i++) for (int s = 0; s < (i < last ? STEPS : 1); s++) { /* through the points in a smooth line */
		const Edge &a = e[i ? i - 1 : 0], &b = e[i], &c = e[i < last ? i + 1 : last], &d = e[i + 2 <= last ? i + 2 : last]; float x = s / (float)STEPS, x2 = x * x, x3 = x2 * x;
		float A = -.5f * x3 + x2 - .5f * x, B = 1.5f * x3 - 2.5f * x2 + 1, C = -1.5f * x3 + 2 * x2 + .5f * x, D = .5f * x3 - .5f * x2; V3 h = a.a * A + b.a * B + c.a * C + d.a * D, p = a.b * A + b.b * B + c.b * C + d.b * D;
		float age = (i + x) / (n - 1), f = (1 - age) * (1 - age) * lerpf(b.s, c.s, x) * (gift ? 1 : .72f) * fminf(1, (i + x) * .8f + .35f), u = (i + x) * .11f;
		at(p, pack(k.tip.r, k.tip.g, k.tip.b, cap(f * 255)), u, 0); at(h, pack(k.hand.r, k.hand.g, k.hand.b, cap(f * 170)), u, 1);
	}
	GX_End(); gfxPlain(); gfxBlend(B_NONE, true);
}
