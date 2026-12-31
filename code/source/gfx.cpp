#include "gfx.h"
#include "assets.h"
#include <malloc.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "font_bin.h"
#include <ogc/conf.h>
#include <ogc/lwp_watchdog.h>
#include <unistd.h>
static GXRModeObj *mode;
static void *fb[2]; static int cur; static bool first = true;
static u8 *fifo;
static GXTexObj fontTex[2]; static u8 *fontPix[2]; static const u8 *fontW[2];
int scrW, scrH; bool wide; float halfW = 320;
static int viewX, viewW, viewN = 1; static bool cull;
V3 lightDir = {.45f, .78f, .43f}, camPos, camRight, camUp;

static void onPicture(u32);
static u32 lag; static int missed;    /* microseconds from reading the remotes to the picture; pictures that came too late */
#ifdef LL_PROF   /* where the time of a frame goes, reported every four seconds; other parts call profMark */
int profLists, profCorners, profMaps; static int profNow = P_OTHER;
int profMark(int k) {
	static u64 last; static float sum[P_N], top[P_N], cur[P_N]; static int n, late;
	u64 t = gettime(); int was = profNow; cur[was] += ticks_to_microsecs(t - last); last = t; profNow = k;
	if (k != P_OTHER) return was;
	float work = 0; for (int i = 0; i < P_N; i++) { if (i != P_OTHER && i != P_IDLE) work += cur[i]; sum[i] += cur[i]; top[i] = fmaxf(top[i], cur[i]); cur[i] = 0; }
	static float all, worst; all += work; worst = fmaxf(worst, work); if (work > 16600) late++;
	if (++n < 240) return was;
	int nb = 0, nk = 0; for (auto &b : bodies) nb += b.used; for (auto &q : polys) nk += q.used;
	SYS_Report("LL time us avg/worst: input %.0f/%.0f fight %.0f/%.0f physics %.0f/%.0f draw %.0f/%.0f gpu wait %.0f/%.0f | work %.0f/%.0f, %d of %d late, %d bodies %d solids | remote to picture %u, %d missed\n",
		sum[P_INPUT] / n, top[P_INPUT], sum[P_FIGHT] / n, top[P_FIGHT], sum[P_PHYSICS] / n, top[P_PHYSICS], sum[P_DRAW] / n, top[P_DRAW], sum[P_GPU] / n, top[P_GPU], all / n, worst, late, n, nb, nk, (unsigned)lag, missed);
	SYS_Report("LL drawn a picture: %d lists, %d triangles, %d textures, %u KB left in MEM2\n", profLists / n, profCorners / 3 / n, profMaps / n, (unsigned)mem2Left() / 1024); profLists = profCorners = profMaps = 0;
	n = late = 0; all = worst = 0; memset(sum, 0, sizeof sum); memset(top, 0, sizeof top);
	return was;
}
#endif
void gfxInit() {
	assetsInit();                /* takes its part of MEM2 before anybody else does */
	VIDEO_Init();
	mode = VIDEO_GetPreferredMode(NULL);
	wide = CONF_GetAspectRatio() == CONF_ASPECT_16_9;
#ifdef LL_43   /* test: the old shape of television */
	wide = false;
#endif
	if (wide) { mode->viWidth = 704; mode->viXOrigin = (VI_MAX_WIDTH_NTSC - 704) / 2; }
	for (int i = 0; i < 2; i++) fb[i] = MEM_K0_TO_K1(SYS_AllocateFramebuffer(mode));
	VIDEO_Configure(mode);
	VIDEO_SetNextFramebuffer(fb[0]);
	VIDEO_SetBlack(false);
	VIDEO_Flush(); VIDEO_WaitVSync();
	if (mode->viTVMode & VI_NON_INTERLACE) VIDEO_WaitVSync();
	fifo = (u8 *)memalign(32, 512 * 1024);
	memset(fifo, 0, 512 * 1024);
	GX_Init(fifo, 512 * 1024);
	scrW = mode->fbWidth; scrH = mode->efbHeight;
	GX_SetViewport(0, 0, mode->fbWidth, mode->efbHeight, 0, 1);
	GX_SetDispCopyYScale(GX_GetYScaleFactor(mode->efbHeight, mode->xfbHeight));
	GX_SetScissor(0, 0, mode->fbWidth, mode->efbHeight);
	GX_SetDispCopySrc(0, 0, mode->fbWidth, mode->efbHeight);
	GX_SetDispCopyDst(mode->fbWidth, mode->xfbHeight);
	GX_SetCopyFilter(GX_FALSE, NULL, GX_FALSE, NULL);     /* no softening from line to line */
	GX_SetFieldMode(mode->field_rendering, ((mode->viHeight == 2 * mode->xfbHeight) ? GX_ENABLE : GX_DISABLE));
	GX_SetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
	GX_SetDispCopyGamma(GX_GM_1_0);
	GX_SetCullMode(GX_CULL_NONE);
	GX_SetNumChans(1);
	GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
	GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
	GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
	GX_SetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
	GX_SetVtxAttrFmt(GX_VTXFMT1, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
	GX_SetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
	VIDEO_SetPostRetraceCallback(onPicture);
	GX_InvVtxCache(); GX_InvalidateTexAll();
	for (int i = 0; i < 2; i++) {
		const u8 *d = font_bin + i * (96 + 512 * 256);
		fontW[i] = d;
		fontPix[i] = (u8 *)memalign(32, 512 * 256);
		memcpy(fontPix[i], d + 96, 512 * 256);
		DCFlushRange(fontPix[i], 512 * 256);
		GX_InitTexObj(&fontTex[i], fontPix[i], 512, 256, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
	}
}
void gfxView(int i, int n) {
#ifdef LL_TOUR
	void tourTextNew(); tourTextNew();
#endif
	viewN = n; viewW = mode->fbWidth / n; viewX = i * viewW; halfW = (wide ? 640 * (4 / 3.f) / 2 : 320) / n;
	GX_SetViewport(viewX, 0, viewW, mode->efbHeight, 0, 1); GX_SetScissor(viewX, 0, viewW, mode->efbHeight);
#ifdef LL_WALK   /* pictures nobody looks at are hardly drawn */
	extern bool walkFast, postOn; postOn = !walkFast; if (walkFast) GX_SetScissor(viewX, 0, 8, 8);
#endif
}
void gfxPlain() {
	GX_ClearVtxDesc();
	GX_SetVtxDesc(GX_VA_POS, GX_DIRECT); GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
	GX_SetNumChans(1); GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);      /* the models leave their lights on */
	GX_SetNumTexGens(0); GX_SetNumTevStages(1);
	GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
	GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
}
static Col clearC;
void gfxClearColour() { GX_SetCopyClear({clearC.r, clearC.g, clearC.b, 255}, 0x00ffffff); }
void gfxAgain() {
	GX_SetCopyFilter(GX_FALSE, NULL, GX_FALSE, NULL); GX_SetDispCopySrc(0, 0, mode->fbWidth, mode->efbHeight);
	gfxClearColour(); gfxPlain(); gfxView(0, 1);
}
void gfxBegin(Col c) {
#ifdef LL_TOUR
	void tourTextNew(); tourTextNew();
#endif
	clearC = c; GX_SetCopyClear({c.r, c.g, c.b, 255}, 0x00ffffff);
	gfxPlain(); gfxView(0, 1); gfxBlend(B_NONE, true); cull = false;
	profMark(P_FIGHT);
}
/* A frame takes far less than the time between two pictures. Done first and then waiting, the sword would show where
 * the hand was a whole picture ago. So the waiting comes first, before the remotes are read, and the work ends just
 * in time. How long the work takes is watched all the time; after a late picture there is no waiting for a while. */
static volatile u32 pictures; static void onPicture(u32) { pictures = pictures + 1; }
u32 gfxPictures() { return pictures; }
static void lateStart(u32 work) {
	static float need = 16000, wait; static int hold = 120; static u32 count;
	const float period = VIDEO_GetCurrentTvMode() == VI_PAL ? 20000 : 16683;
	u32 now = pictures, gone = count ? now - count : 1; count = now; lag = (u32)(period * gone - wait);
	if (gone > 1) { missed++; hold = 90; }
	if (work < period * .8f || gone < 2) need = fmaxf(fminf(work, 16000), need - 25);   /* not for a single hitch such as saving; remembers a busy moment for several seconds */
	float w = hold > 0 ? 0 : clampf(period - need * 1.2f - 3500, 0, 9000);
	if (hold > 0) hold--;
	wait = w < wait ? w : fminf(w, wait + 60);
	if (wait > 300) usleep((u32)wait);
}
void gfxEnd() {
	static u64 start;
	GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE); GX_SetColorUpdate(GX_TRUE);
	GX_CopyDisp(fb[cur], GX_TRUE);
	profMark(P_GPU);
	GX_DrawDone();
	profMark(P_IDLE);
	VIDEO_SetNextFramebuffer(fb[cur]);
	if (first) { VIDEO_SetBlack(false); first = false; }
	u32 work = ticks_to_microsecs(gettime() - start);
	if (picSkip) return;
	VIDEO_Flush(); VIDEO_WaitVSync();
	cur ^= 1;
	lateStart(work); start = gettime();
	profMark(P_OTHER);
}
static Mtx44 curProj; static Mtx curView;
static float fogN, fogF; static Col fogC;
/* sides of the picture, to skip what is outside: matters most for the narrow halves of the split screen */
static V3 camF; static float sx, cx, sy, cy;
bool inView(V3 p, float r) {
	if (!cull) return true;
	V3 d = p - camPos; float z = dot(d, camF);
	return z > -r && fabsf(dot(d, camRight)) * cx < z * sx + r && fabsf(dot(d, camUp)) * cy < z * sy + r;
}
void gfxCameraUp(V3 e, V3 a, V3 u, float fov) {
	profMark(P_DRAW);
	Mtx44 p; Mtx v;
	guPerspective(p, fov, (wide ? 16 / 9.f : 4 / 3.f) / viewN, .06f, 90);
	GX_LoadProjectionMtx(p, GX_PERSPECTIVE);
#ifdef LL_TOUR
	extern float tourW, tourH; tourW = 1 / p[0][0]; tourH = 1 / p[1][1];
#endif
	guVector E = {e.x, e.y, e.z}, U = {u.x, u.y, u.z}, A = {a.x, a.y, a.z};
	guLookAt(v, &E, &U, &A);
	GX_LoadPosMtxImm(v, GX_PNMTX0); GX_SetCurrentMtx(GX_PNMTX0);
	memcpy(curProj, p, sizeof p); memcpy(curView, v, sizeof v);
	camPos = e; camRight = {v[0][0], v[0][1], v[0][2]}; camUp = {v[1][0], v[1][1], v[1][2]}; camF = {-v[2][0], -v[2][1], -v[2][2]};
	/* p[0][0] and p[1][1] are the inverse tangents of half the opening; a little is added to be safe */
	float tx = 1.01f / p[0][0], ty = 1.01f / p[1][1]; cx = 1 / sqrtf(1 + tx * tx); sx = tx * cx; cy = 1 / sqrtf(1 + ty * ty); sy = ty * cy; cull = true;
}
void gfxCamera(V3 e, V3 a, float fov) { gfxCameraUp(e, a, v3(0, 1, 0), fov); }
void gfxFog(float n, float f, Col c, bool keep) {
	if (keep) { fogN = n; fogF = f; fogC = c; }
	if (f <= 0) GX_SetFog(GX_FOG_NONE, 0, 1, .1f, 1, {0, 0, 0, 0});
	else GX_SetFog(GX_FOG_PERSP_LIN, n, f, .06f, 90, {c.r, c.g, c.b, 255});
}
void gfxFogBlack(bool on) { GX_SetFogColor(on ? GXColor{0, 0, 0, 0} : GXColor{fogC.r, fogC.g, fogC.b, 0}); }
void gfxFogAgain() { gfxFog(fogN, fogF, fogC); }
void gfxBlend(Blend b, bool zw, bool zt) {
	GX_SetBlendMode(b == B_NONE ? GX_BM_NONE : GX_BM_BLEND, GX_BL_SRCALPHA, b == B_ADD ? GX_BL_ONE : GX_BL_INVSRCALPHA, GX_LO_CLEAR);
	GX_SetZMode(zt ? GX_TRUE : GX_FALSE, GX_LEQUAL, zw ? GX_TRUE : GX_FALSE);
	GX_SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
}
void gfx2D() {
	Mtx44 p; Mtx m;
	float ex = halfW; cull = false;
	guOrtho(p, 0, 480, 320 - ex, 320 + ex, 0, 10);
	GX_LoadProjectionMtx(p, GX_ORTHOGRAPHIC);
	guMtxIdentity(m); guMtxTransApply(m, m, 0, 0, -1);
	GX_LoadPosMtxImm(m, GX_PNMTX0);
	gfxFog(0, 0, {0, 0, 0, 0}); gfxBlend(B_ALPHA, false, false);
}
/* a byte as a number: the processor has no direct way to turn one into a float */
static struct Bytes { float f[256]; Bytes() { for (int i = 0; i < 256; i++) f[i] = i; } } num;
struct Lit { float r, g, b; };
V3 lightSun = {.74f, .62f, .44f}, lightSky = {.36f, .33f, .38f}, lightLow = {.20f, .19f, .24f};
static inline Lit light(V3 n) {
	float d = dot(n, lightDir), s = .5f + .5f * n.y, back = fmaxf(0, -d) * .10f; d = fmaxf(0, d);
	return {lightSky.x * s + lightLow.x + d * lightSun.x + back, lightSky.y * s + lightLow.y + d * lightSun.y + back * .6f, lightSky.z * s + lightLow.z + d * lightSun.z + back * .5f};
}
static inline Col lit(Col c, const Lit &l) { return {(u8)(int)fminf(255, num.f[c.r] * l.r), (u8)(int)fminf(255, num.f[c.g] * l.g), (u8)(int)fminf(255, num.f[c.b] * l.b), c.a}; }
Col shade(Col c, V3 n) { return lit(c, light(n)); }
static inline u32 pack(Col c) { return (u32)c.r << 24 | c.g << 16 | c.b << 8 | c.a; }
static inline void vtx(V3 v, u32 c) { GX_Position3f32(v.x, v.y, v.z); GX_Color1u32(c); }
static inline void vtx(V3 v, Col c) { vtx(v, pack(c)); }
/* several solids of one body follow each other, so the last matrix is kept */
static const M3 &matOf(Q q) {
	static Q was = QID; static M3 m = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
	if (q.x != was.x || q.y != was.y || q.z != was.z || q.w != was.w) { was = q; m = mat3(q); }
	return m;
}
void drawPoly(const Poly &p, const Xf &x) {
	const M3 m = matOf(x.q); const V3 o = x.p;
	if (p.rad > 0 && !inView(o + m * p.mid, p.rad)) return;
	for (int i = 0; i < p.nf; i++) {
		const Face &f = p.f[i]; const int n = f.n;
		V3 nr = m * f.nrm; const Lit l = light(nr); const u32 k0 = pack(lit(f.col, l));
		GX_Begin(GX_TRIANGLEFAN, GX_VTXFMT0, n);
		for (int k = 0; k < n; k++) vtx(o + m * f.v[k], k0);
		GX_End();
		if (f.cap && p.mat == M_FLESH) { /* a darker ring of flesh and the bone in the middle */
			V3 v[FACE_V], c = {0, 0, 0};
			for (int k = 0; k < n; k++) { v[k] = o + m * f.v[k]; c += v[k]; }
			c *= 1.f / n;
			const u32 ring = pack(lit({140, 12, 18, 255}, l)), bone = pack(lit({244, 232, 206, 255}, l));
			for (int pass = 0; pass < 2; pass++) {
				float s = pass ? .30f : .52f, h = pass ? .004f : .002f;
				GX_Begin(GX_TRIANGLEFAN, GX_VTXFMT0, n);
				for (int k = 0; k < n; k++) vtx(c + (v[k] - c) * s + nr * h, pass ? bone : ring);
				GX_End();
			}
		}
	}
}
void drawPolyShadow(const Poly &p, const Xf &x) {
	const u32 k = pack({40, 20, 30, 95});
	const M3 m = matOf(x.q); const V3 o = x.p;
	const float kx = lightDir.x / lightDir.y, kz = lightDir.z / lightDir.y;
	if (p.rad > 0) { V3 c = o + m * p.mid; float h = fmaxf(c.y, 0); if (!inView(v3(c.x - kx * h, 0, c.z - kz * h), p.rad * 2.2f)) return; }
	const V3 L = v3(dot(m.x, lightDir), dot(m.y, lightDir), dot(m.z, lightDir)); /* the light as the solid sees it */
	for (int i = 0; i < p.nf; i++) {
		const Face &f = p.f[i];
		if (dot(f.nrm, L) <= 0) continue; /* the lit side covers the whole outline */
		GX_Begin(GX_TRIANGLEFAN, GX_VTXFMT0, f.n);
		for (int j = 0; j < f.n; j++) {
			V3 v = o + m * f.v[j]; float h = fmaxf(v.y, 0);
			vtx(v3(v.x - kx * h, .012f, v.z - kz * h), k);
		}
		GX_End();
	}
}
void shadowBegin() {
	GX_SetColorUpdate(GX_FALSE); GX_SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
	GX_SetViewport(viewX, 0, viewW, mode->efbHeight, 1, 1); GX_SetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
}
void shadowEnd() {
	Mtx44 p; Mtx m;
	GX_SetColorUpdate(GX_TRUE);
	GX_SetViewport(viewX, 0, viewW, mode->efbHeight, .9999f, .9999f);
	GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR); GX_SetZMode(GX_TRUE, GX_LESS, GX_TRUE);
	guOrtho(p, 1, -1, -1, 1, 0, 2); guMtxIdentity(m); guMtxTransApply(m, m, 0, 0, -1);
	GX_LoadProjectionMtx(p, GX_ORTHOGRAPHIC); GX_LoadPosMtxImm(m, GX_PNMTX0);
	float n = fogN, f = fogF; Col c = fogC;
	gfxFog(0, 0, c);
	quad(v3(-1, -1, 0), v3(1, -1, 0), v3(1, 1, 0), v3(-1, 1, 0), {48, 20, 40, 100});
	gfxFog(n, f, c);
	GX_SetViewport(viewX, 0, viewW, mode->efbHeight, 0, 1);
	GX_LoadProjectionMtx(curProj, GX_PERSPECTIVE); GX_LoadPosMtxImm(curView, GX_PNMTX0);
}
void tri(V3 a, V3 b, V3 c, Col k) { GX_Begin(GX_TRIANGLES, GX_VTXFMT0, 3); vtx(a, k); vtx(b, k); vtx(c, k); GX_End(); }
void quad(V3 a, V3 b, V3 c, V3 d, Col k) { quad4(a, k, b, k, c, k, d, k); }
void quad4(V3 a, Col ka, V3 b, Col kb, V3 c, Col kc, V3 d, Col kd) {
	GX_Begin(GX_QUADS, GX_VTXFMT0, 4); vtx(a, ka); vtx(b, kb); vtx(c, kc); vtx(d, kd); GX_End();
}
void box(const Xf &x, V3 l, V3 h, Col c) {
	const M3 m = matOf(x.q); V3 mid = (l + h) * .5f, e = (h - l) * .5f, o = x.p + m * mid;
	if (cull && !inView(o, len(e))) return;
	V3 X = m.x * e.x, Y = m.y * e.y, Z = m.z * e.z, v[8];
	V3 a = o - Z, b = o + Z, s = X + Y, d = X - Y;
	v[0] = a - s; v[1] = a + d; v[2] = a - d; v[3] = a + s; v[4] = b - s; v[5] = b + d; v[6] = b - d; v[7] = b + s;
	static const u8 f[6][4] = {{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 4, 6, 2}, {1, 3, 7, 5}, {2, 6, 7, 3}, {0, 1, 5, 4}};
	const V3 n[6] = {-m.z, m.z, -m.x, m.x, m.y, -m.y};
	GX_Begin(GX_QUADS, GX_VTXFMT0, 24);
	for (int i = 0; i < 6; i++) { const u32 k = pack(shade(c, n[i])); for (int j = 0; j < 4; j++) vtx(v[f[i][j]], k); }
	GX_End();
}
void billboard(V3 p, float r, Col c) {
	if (!inView(p, r * 1.5f)) return;
	V3 x = camRight * r, y = camUp * r;
	quad(p - x - y, p + x - y, p + x + y, p - x + y, c);
}
/* small round things of which there are hundreds; no sine per corner */
void drawSplat(V3 p, float r, float turn, Col c) {
	if (!inView(p, r * 1.2f)) return;
	const u32 k = pack(c); const float S = .782082f, C = .623175f, S2 = .745705f, C2 = -.666276f; /* steps of .898 and 2.3 */
	float s = sinf(turn), q = cosf(turn), s2 = sinf(turn * 7), q2 = cosf(turn * 7), t;
	GX_Begin(GX_TRIANGLEFAN, GX_VTXFMT0, 7);
	for (int i = 0; i < 7; i++) {
		float R = r * (.65f + .5f * fabsf(s2)); vtx(v3(p.x + s * R, p.y, p.z + q * R), k);
		t = s * C + q * S; q = q * C - s * S; s = t; t = s2 * C2 + q2 * S2; q2 = q2 * C2 - s2 * S2; s2 = t;
	}
	GX_End();
}
void drawDrop(V3 p, float r, Col c) {
	if (!inView(p, r)) return;
	const u32 k = pack(c); const V3 a = camUp * r, b = camRight * (r * .8660254f), h = a * .5f;
	GX_Begin(GX_TRIANGLEFAN, GX_VTXFMT0, 6);
	vtx(p + a, k); vtx(p + b + h, k); vtx(p + b - h, k); vtx(p - a, k); vtx(p - b - h, k); vtx(p - b + h, k);
	GX_End();
}
void rect(float x, float y, float w, float h, Col c) { quad(v3(x, y, 0), v3(x + w, y, 0), v3(x + w, y + h, 0), v3(x, y + h, 0), c); }
float textW(Font f, float size, const char *s) {
	float w = 0;
	for (; *s; s++) if (*s >= 32 && *s < 127) w += fontW[f][*s - 32];
	return w * size / 42;
}
#ifdef LL_TOUR   /* writing over other writing and outside of the picture, see tour.cpp */
void tourText(const char *s, float x0, float y0, float x1, float y1, int alpha);
static void textSeen(const char *s, float x, float y, float size, float k, Font f, int a) { float w = 0; for (const char *q = s; *q; q++) if (*q >= 32 && *q <= 126) w += fontW[f][*q - 32] * k; tourText(s, x, y + size * .2f, x + w, y + size * .78f, a); }
#endif
void text(Font f, float x, float y, float size, Col c, int al, const char *fmt, ...) {
	char s[160]; va_list a; va_start(a, fmt); vsnprintf(s, sizeof s, fmt, a); va_end(a);
	float w = textW(f, size, s), k = size / 42;
	x -= al < 0 ? 0 : al == 0 ? w / 2 : w;
#ifdef LL_TOUR
	textSeen(s, x, y, size, k, f, c.a);
#endif
	int n = 0; for (char *q = s; *q; q++) if (*q > 32 && *q < 127) n++;
	if (!n) return;
	GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
	GX_SetNumTexGens(1); GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
	GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
	GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
	GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
	GX_SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
	GX_SetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
	GX_LoadTexObj(&fontTex[f], GX_TEXMAP0);
	for (int pass = 0; pass < 2; pass++) { /* shadow, then letters */
		Col k0 = pass ? c : Col{20, 8, 10, (u8)(c.a * .75f)};
		float px = x + (pass ? 0 : size * .05f), py = y + (pass ? 0 : size * .06f);
		GX_Begin(GX_QUADS, GX_VTXFMT1, n * 4);
		for (char *q = s; *q; q++) {
			if (*q < 32 || *q > 126) continue;
			int i = *q - 32; float cw = fontW[f][i];
			if (*q > 32) {
				float u = (i % 16) * 32 / 512.f, v = (i / 16) * 42 / 256.f, W = 31, U = u + 31 / 512.f, V = v + 42 / 256.f;
				GX_Position3f32(px, py, 0); GX_Color4u8(k0.r, k0.g, k0.b, k0.a); GX_TexCoord2f32(u, v);
				GX_Position3f32(px + W * k, py, 0); GX_Color4u8(k0.r, k0.g, k0.b, k0.a); GX_TexCoord2f32(U, v);
				GX_Position3f32(px + W * k, py + size, 0); GX_Color4u8(k0.r, k0.g, k0.b, k0.a); GX_TexCoord2f32(U, V);
				GX_Position3f32(px, py + size, 0); GX_Color4u8(k0.r, k0.g, k0.b, k0.a); GX_TexCoord2f32(u, V);
			}
			px += cw * k;
		}
		GX_End();
	}
	gfxPlain();
}
