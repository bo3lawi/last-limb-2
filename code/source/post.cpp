/* The finish. The world is copied out of the frame buffer, its bright parts are blurred small, and everything is put back with the colours of the arena. */
#include "post.h"
#include "assets.h"
#include <initializer_list>
#include <string.h>
PostFx postFx[2]; bool postOn = true;
/* shade, light: what black and white become; contrast 0..1 an S curve, colour 1 = as painted, glow: how much, from: brightness that begins to glow, edge: dark corners, gain: brighter */
struct Grade { const char *name; Col shade, light; float contrast, colour, glow, from, edge, gain; };
static const Grade grades[] = {
	{"",       {0, 0, 0, 255},    {255, 255, 255, 255}, .22f, 1.02f, .55f, .80f, .30f, 1},
	{"warm",   {8, 3, 16, 255},   {255, 253, 246, 255}, .26f, 1.04f, .60f, .84f, .32f, 1},
	{"noon",   {4, 6, 14, 255},   {255, 253, 246, 255}, .28f, 1.10f, .50f, .80f, .28f, 1},
	{"dusk",   {14, 4, 26, 255},  {255, 242, 226, 255}, .36f, 1.14f, .72f, .70f, .42f, 1.05f},
	{"night",  {2, 6, 24, 255},   {244, 248, 255, 255}, .34f, 1.04f, .85f, .58f, .50f, 1.42f},
	{"crypt",  {0, 8, 18, 255},   {240, 252, 250, 255}, .38f, .98f,  .85f, .56f, .52f, 1.2f},
	{"fire",   {16, 2, 12, 255},  {255, 244, 226, 255}, .42f, 1.16f, .95f, .60f, .50f, 1.1f},
	{"hot",    {14, 2, 14, 255},  {255, 246, 230, 255}, .40f, 1.14f, .95f, .60f, .48f, 1.25f},
	{"gold",   {10, 3, 14, 255},  {255, 249, 234, 255}, .30f, 1.10f, .62f, .80f, .34f, 1.04f},
	{"clear",  {4, 6, 14, 255},   {255, 254, 250, 255}, .26f, 1.10f, .50f, .82f, .26f, 1},
	{"cold",   {4, 10, 26, 255},  {246, 251, 255, 255}, .28f, 1.02f, .60f, .80f, .34f, 1},
	{"rich",   {10, 3, 10, 255},  {255, 250, 238, 255}, .30f, 1.14f, .62f, .76f, .36f, 1.12f},
	{"evening", {12, 4, 22, 255}, {255, 245, 232, 255}, .30f, 1.08f, .62f, .78f, .36f, 1.08f},
};
static Grade grade = grades[0];
void postGrade(const char *name, float k) {
	const Grade &z = grades[0]; const Grade *g = &z; for (auto &q : grades) if (!strcmp(q.name, name)) g = &q;
	if (*name && g == &z) SYS_Report("LL no grade %s\n", name);
	k = clampf(k, 0, 1); if (k < .7f) k = .7f;      /* the arenas say how much; below that nothing would be seen of it */
	auto m = [&](u8 a, u8 b) { return (u8)lerpf(a, b, k); }; auto f = [&](float a, float b) { return lerpf(a, b, k); };
	grade = {g->name, {m(z.shade.r, g->shade.r), m(z.shade.g, g->shade.g), m(z.shade.b, g->shade.b), 255}, {m(z.light.r, g->light.r), m(z.light.g, g->light.g), m(z.light.b, g->light.b), 255},
		f(z.contrast, g->contrast), f(z.colour, g->colour), f(z.glow, g->glow), f(z.from, g->from), f(z.edge, g->edge), f(z.gain, g->gain)};
}

/* ------------------------------------------------------------------ small tools */
static u8 *full, *half_, *soft, *wide_; static GXTexObj fullT, halfT, softT, wideT;
static const int HW = 320, HH = 240, SW = 160, SH = 120, WW = 80, WH = 60;
static bool ready() {
	if (full) return half_ && soft && wide_;
	full = (u8 *)mem2New(640 * 480 * 4); half_ = (u8 *)mem2New(HW * HH * 2); soft = (u8 *)mem2New(SW * SH * 2 + 64); wide_ = (u8 *)mem2New((WW * WH + 512) * 2); if (!full) full = half_;
	if (!full || !half_ || !soft || !wide_) return false;
	/* the picture chip writes here behind the back of the processor: on a real Wii nothing of these places may be left in its cache, or it lands in the picture later */
	DCFlushRange(full, full == half_ ? HW * HH * 2 : 640 * 480 * 4); DCFlushRange(half_, HW * HH * 2); DCFlushRange(soft, SW * SH * 2 + 64); DCFlushRange(wide_, (WW * WH + 512) * 2);
	GX_InitTexObj(&fullT, full, scrW, scrH, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE); GX_InitTexObjLOD(&fullT, GX_NEAR, GX_NEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
	GX_InitTexObj(&halfT, half_, scrW / 2, scrH / 2, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE); GX_InitTexObj(&softT, soft, SW, SH, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE); GX_InitTexObj(&wideT, wide_, WW, WH, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
	for (GXTexObj *t : {&halfT, &softT, &wideT}) GX_InitTexObjLOD(t, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1);
	return true;
}
static void take(u8 *to, int w, int h, int tw, int th, int fmt) { /* the corner of the frame buffer becomes a picture */
	GX_SetTexCopySrc(0, 0, w, h); GX_SetTexCopyDst(tw, th, fmt, tw < w ? GX_TRUE : GX_FALSE); GX_CopyTex(to, GX_FALSE); GX_PixModeSync();
}
static void flat(int w, int h) { /* one unit = one dot of the frame buffer */
	Mtx44 p; Mtx m; guOrtho(p, 0, h, 0, w, 0, 10); GX_LoadProjectionMtx(p, GX_ORTHOGRAPHIC); guMtxIdentity(m); m[2][3] = -1; GX_LoadPosMtxImm(m, GX_PNMTX0); GX_SetViewport(0, 0, w, h, 0, 1); GX_SetScissor(0, 0, w, h);
}
static void sheet(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, Col c) {
	const u32 k = (u32)c.r << 24 | c.g << 16 | c.b << 8 | c.a; auto at = [&](float x, float y, float u, float v) { GX_Position3f32(x, y, 0); GX_Color1u32(k); GX_TexCoord2f32(u, v); };
	GX_Begin(GX_QUADS, GX_VTXFMT1, 4); at(x0, y0, u0, v0); at(x1, y0, u1, v0); at(x1, y1, u1, v1); at(x0, y1, u0, v1); GX_End();
}
static void order(int s, int c, int m, int r = GX_COLORNULL) { GX_SetTevOrder(s, c, m, r); GX_SetTevDirect(s); GX_SetTevSwapMode(s, GX_TEV_SWAP0, GX_TEV_SWAP0); GX_SetTevAlphaIn(s, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA); GX_SetTevAlphaOp(s, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV); }
static void cc(int s, int a, int b, int c, int d, int reg = GX_TEVPREV, int scale = GX_CS_SCALE_1, int op = GX_TEV_ADD, bool clamp = true) { GX_SetTevColorIn(s, a, b, c, d); GX_SetTevColorOp(s, op, GX_TB_ZERO, scale, clamp, reg); }
static void konst(int s, int n, Col c) { GX_SetTevKColor(GX_KCOLOR0 + n, {c.r, c.g, c.b, c.a}); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K0 + n); }
static Col even(float v) { u8 b = (u8)clampf(v * 255 + .5f, 0, 255); return {b, b, b, b}; }
static void corners_() {
	GX_ClearVtxDesc(); GX_SetVtxDesc(GX_VA_POS, GX_DIRECT); GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT); GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT); GX_SetNumChans(1); GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
	GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY); GX_SetCullMode(GX_CULL_NONE); GX_SetNumIndStages(0);
}
/* four looks at the picture, `off` dots away from the middle, into the corner w x h */
static void spread(GXTexObj &t, int tw, int th, int w, int h, float off, u8 *to, float cut = 0, float gain = 1) {
	flat(w, h); GX_LoadTexObj(&t, GX_TEXMAP0); GX_SetNumTexGens(4); GX_SetNumTevStages(cut > 0 ? 5 : 4);
	for (int i = 0; i < 4; i++) {
		static const float o[4][2] = {{-1, -.4f}, {.4f, -1}, {1, .4f}, {-.4f, 1}}; Mtx m = {{1, 0, 0, o[i][0] * off / tw}, {0, 1, 0, o[i][1] * off / th}, {0, 0, 0, 0}}; GX_LoadTexMtxImm(m, GX_TEXMTX0 + i * 3, GX_MTX2x4); GX_SetTexCoordGen(GX_TEXCOORD0 + i, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0 + i * 3);
		order(i, GX_TEXCOORD0 + i, GX_TEXMAP0, GX_COLOR0A0); GX_SetTevKColorSel(i, GX_TEV_KCSEL_1_4); cc(i, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, i ? GX_CC_CPREV : GX_CC_ZERO);
	}
	if (cut > 0) { order(4, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); konst(4, 0, even(cut)); cc(4, GX_CC_KONST, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, GX_TEVPREV, gain > 3 ? GX_CS_SCALE_4 : GX_CS_SCALE_2, GX_TEV_SUB); }
	sheet(0, 0, w, h, 0, 0, 1, 1, {255, 255, 255, 255}); take(to, w, h, w, h, GX_TF_RGB565); GX_InvalidateTexAll();
}
static void plainPicture(GXTexObj *t) { GX_SetNumTexGens(1); GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY); GX_SetNumTevStages(1); order(0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); GX_SetTevOp(0, GX_MODULATE); GX_LoadTexObj(t, GX_TEXMAP0); }

/* ------------------------------------------------------------------ the whole thing */
/* the way back: colours stronger or weaker, an S curve, black and white moved, glow on top */
static void finish(float x0, float x1, const PostFx &f) {
	float colour = grade.colour * (1 - f.grey); int s = 0; GX_SetNumTexGens(3);
	for (int i = 0; i < 3; i++) GX_SetTexCoordGen(GX_TEXCOORD0 + i, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);     /* each picture has its own: the chip multiplies them by its size */
	GX_LoadTexObj(&fullT, GX_TEXMAP0); GX_LoadTexObj(&softT, GX_TEXMAP1); GX_LoadTexObj(&wideT, GX_TEXMAP2);
	/* how bright, without colour -> C0 */
	static const u8 ch[3] = {GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE}; for (int i = 0; i < 3; i++) GX_SetTevSwapModeTable(GX_TEV_SWAP1 + i, ch[i], ch[i], ch[i], GX_CH_ALPHA);
	GX_SetTevKColor(GX_KCOLOR0, {77, 150, 28, 255});      /* the four constants: weights of the brightness; what black becomes; contrast; glow near, glow wide, gain / 2, colour */
	for (int i = 0; i < 3; i++, s++) { order(s, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); GX_SetTevSwapMode(s, GX_TEV_SWAP0, GX_TEV_SWAP1 + i); GX_SetTevKColorSel(s, i == 0 ? GX_TEV_KCSEL_K0_R : i == 1 ? GX_TEV_KCSEL_K0_G : GX_TEV_KCSEL_K0_B); cc(s, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, i ? GX_CC_C0 : GX_CC_ZERO, GX_TEVREG0); }
	if (colour <= 1) { order(s, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K3_A); cc(s, GX_CC_C0, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO); s++; }
	else {
		order(s, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K3_A); cc(s, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_TEXC, GX_TEVPREV, GX_CS_SCALE_1, GX_TEV_ADD, false); s++;
		order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K3_A); cc(s, GX_CC_ZERO, GX_CC_C0, GX_CC_KONST, GX_CC_CPREV, GX_TEVPREV, GX_CS_SCALE_1, GX_TEV_SUB); s++;
	}
	if (grade.gain > 1.01f) { order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K3_B); cc(s, GX_CC_ZERO, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO, GX_TEVPREV, GX_CS_SCALE_2); s++; }
	/* c c -> C1, 2 c - c c -> C2, one into the other by c: the S curve */
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); cc(s, GX_CC_ZERO, GX_CC_CPREV, GX_CC_CPREV, GX_CC_ZERO, GX_TEVREG1); s++;
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); cc(s, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, GX_TEVREG2, GX_CS_SCALE_1, GX_TEV_ADD, false); s++;
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); cc(s, GX_CC_C1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C2, GX_TEVREG2, GX_CS_SCALE_1, GX_TEV_SUB); s++;
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); cc(s, GX_CC_C1, GX_CC_C2, GX_CC_CPREV, GX_CC_ZERO, GX_TEVREG1); s++;
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); konst(s, 2, even(grade.contrast)); cc(s, GX_CC_CPREV, GX_CC_C1, GX_CC_KONST, GX_CC_ZERO); s++;
	order(s, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0); GX_SetTevKColor(GX_KCOLOR3, {(u8)(255 * clampf(grade.glow * .62f, 0, 1)), (u8)(255 * clampf(grade.glow * .8f, 0, 1)), even(grade.gain * .5f).r, even(colour <= 1 ? colour : colour - 1).r}); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K3_R); cc(s, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV); s++;
	order(s, GX_TEXCOORD2, GX_TEXMAP2, GX_COLOR0A0); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K3_G); cc(s, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV); s++;
	/* black and white last: a stage of its own needs two colours at once, one of them from the corners */
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); konst(s, 1, grade.shade); cc(s, GX_CC_KONST, GX_CC_RASC, GX_CC_CPREV, GX_CC_ZERO); s++;
	GX_SetNumTevStages(s); sheet(x0, 0, x1, scrH, x0 / scrW, 0, x1 / scrW, 1, {grade.light.r, grade.light.g, grade.light.b, 255});
}
void postDraw(int parts) {
	if (!postOn || !ready()) { postFx[0] = postFx[1] = PostFx(); gfxAgain(); return; }
	GX_SetCopyFilter(GX_FALSE, NULL, GX_FALSE, NULL); gfxFog(0, 0, {0, 0, 0, 0}, false); gfxBlend(B_NONE, false, false); corners_(); GX_InvalidateTexAll();
	if (postFx[0].blur > .01f || postFx[1].blur > .01f) { /* the picture on top of itself, larger and larger */
		take(half_, scrW, scrH, scrW / 2, scrH / 2, GX_TF_RGB565); GX_InvalidateTexAll(); flat(scrW, scrH); plainPicture(&halfT); gfxBlend(B_ALPHA, false, false);
		for (int p = 0; p < parts; p++) { const PostFx &f = postFx[parts == 1 ? 1 : 1 - p]; float u0 = p / (float)parts, u1 = (p + 1) / (float)parts, um = (u0 + u1) * .5f; GX_SetScissor((int)(u0 * scrW), 0, scrW / parts, scrH);
			if (f.blur > .01f) for (int i = 1; i <= 5; i++) { float z = 1 - .030f * i * f.blur; sheet(u0 * scrW, 0, u1 * scrW, scrH, um + (u0 - um) * z, .5f - .5f * z, um + (u1 - um) * z, .5f + .5f * z, {255, 255, 255, (u8)(255 / (i + 1))}); } }
		GX_SetScissor(0, 0, scrW, scrH); gfxBlend(B_NONE, false, false);
	}
	take(full, scrW, scrH, scrW, scrH, GX_TF_RGBA8); take(half_, scrW, scrH, scrW / 2, scrH / 2, GX_TF_RGB565); GX_InvalidateTexAll();
	spread(halfT, HW, HH, SW, SH, .9f, soft, grade.from, 4); spread(softT, SW, SH, SW, SH, 1.6f, soft); spread(softT, SW, SH, SW, SH, 2.7f, soft); spread(softT, SW, SH, WW, WH, 2, wide_); spread(wideT, WW, WH, WW, WH, 1.7f, wide_); spread(wideT, WW, WH, WW, WH, 3, wide_);
	flat(scrW, scrH); for (int p = 0; p < parts; p++) finish(p * scrW / parts, (p + 1) * scrW / parts, postFx[parts == 1 ? 1 : 1 - p]);
	/* corners, wounds, flashes */
	for (int i = 0; i < 3; i++) GX_SetTevSwapModeTable(GX_TEV_SWAP1 + i, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
	GXTexObj *edge = texFind("fx/corners"); gfxBlend(B_ALPHA, false, false); static float beat; beat += .1f;
	if (edge) { plainPicture(edge); for (int p = 0; p < parts; p++) { const PostFx &f = postFx[parts == 1 ? 1 : 1 - p]; float x0 = p * scrW / parts, x1 = (p + 1) * scrW / parts; if (grade.edge > 0) sheet(x0, 0, x1, scrH, 0, 0, 1, 1, {12, 4, 14, (u8)(255 * grade.edge)}); if (f.hurt > .01f) sheet(x0, 0, x1, scrH, 0, 0, 1, 1, {150, 0, 8, (u8)(255 * clampf(f.hurt * (.86f + .14f * sinf(beat)), 0, 1))}); } }
	gfxPlain(); for (int p = 0; p < parts; p++) { const PostFx &f = postFx[parts == 1 ? 1 : 1 - p]; if (f.flash > .01f) { Col c = f.flashC; c.a = (u8)(255 * clampf(f.flash, 0, 1)); rect(p * scrW / parts, 0, scrW / parts, scrH, c); } if (f.dark > .003f) rect(p * scrW / parts, 0, scrW / parts, scrH, {8, 2, 6, (u8)(255 * clampf(f.dark, 0, 1))}); }
	postFx[0] = postFx[1] = PostFx(); gfxAgain(); gfxBlend(B_NONE, true);
}
