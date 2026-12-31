/* Interface pictures: atlases, nine patches, bars, buttons, cards. The numbers come from assets/out/ui/README.txt. */
#include "ui.h"
#include "armoury.h"
#include "assets.h"
#include "dress.h"
#include "weapons.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ atlases */
struct Cell { char name[20]; s16 x, y, w, h, x0, y0, x1, y1; };
struct Atlas { char name[16]; GXTexObj *tex; Cell cell[52]; int n; };
static Atlas atlases[24]; static int atlasN;      /* more than there are files in assets/out/ui: whoever came too late stayed invisible */
static Atlas *atlas(const char *name) {
	for (int i = 0; i < atlasN; i++) if (!strcmp(atlases[i].name, name)) return &atlases[i];
	if (atlasN >= 24) { static bool told; if (!told) SYS_Report("LL no room for the pictures %s\n", name); told = true; return NULL; }
	Atlas &a = atlases[atlasN++]; memset(&a, 0, sizeof a); strncpy(a.name, name, 15); char path[40];
	snprintf(path, sizeof path, "ui/%s.tex", name); a.tex = texFind(path); snprintf(path, sizeof path, "ui/%s.txt", name);
	if (!assetHas(path)) return &a;
	for (const char *s = assetText(path); *s && a.n < 52; ) {
		Cell c = {}; int v[8] = {}; if (*s != '#' && sscanf(s, "%19s %d %d %d %d %d %d %d %d", c.name, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7) >= 5) { s16 *q = &c.x; for (int i = 0; i < 8; i++) q[i] = v[i]; a.cell[a.n++] = c; }
		while (*s && *s != '\n') s++;
		if (*s) s++;
	}
	return &a;
}
static const Cell *cellOf(const Atlas *a, const char *name) { if (a && name) for (int i = 0; i < a->n; i++) if (!strcmp(a->cell[i].name, name)) return &a->cell[i]; return NULL; }
bool uiHas(const char *at, const char *name) { return cellOf(atlas(at), name); }

/* ------------------------------------------------------------------ drawing */
static void texOn(GXTexObj *t, bool add) {
	gfxBlend(add ? B_ADD : B_ALPHA, false, false);
	GX_ClearVtxDesc(); GX_SetVtxDesc(GX_VA_POS, GX_DIRECT); GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT); GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
	GX_SetNumTexGens(1); GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY); GX_SetNumTevStages(1);
	GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE); GX_LoadTexObj(t, GX_TEXMAP0);
}
static void texOff() {
	GX_ClearVtxDesc(); GX_SetVtxDesc(GX_VA_POS, GX_DIRECT); GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT); GX_SetNumTexGens(0);
	GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR); gfxBlend(B_ALPHA, false, false);
}
static void piece(float x, float y, float w, float h, float u0, float v0, float u1, float v1, Col c) {
	if (w == 0 || h == 0) return;
	auto p = [&](float X, float Y, float U, float V) { GX_Position3f32(X, Y, 0); GX_Color4u8(c.r, c.g, c.b, c.a); GX_TexCoord2f32(U, V); };
	GX_Begin(GX_QUADS, GX_VTXFMT1, 4); p(x, y, u0, v0); p(x + w, y, u1, v0); p(x + w, y + h, u1, v1); p(x, y + h, u0, v1); GX_End();
}
void uiPic(const char *at, const char *name, float x, float y, float w, float h, Col c, bool add) {
	Atlas *a = atlas(at); if (!a || !a->tex) return;
	const Cell *k = cellOf(a, name); if (name && !k) return;
	float W = GX_GetTexObjWidth(a->tex), H = GX_GetTexObjHeight(a->tex), e = k ? .5f : 0;
	texOn(a->tex, add);
	if (k) piece(x, y, w, h, (k->x + e) / W, (k->y + e) / H, (k->x + k->w - e) / W, (k->y + k->h - e) / H, c); else piece(x, y, w, h, 0, 0, 1, 1, c);
	texOff();
}
void uiPicMid(const char *at, const char *name, float x, float y, float w, float h, Col c) { uiPic(at, name, x - w / 2, y - h / 2, w, h, c); }
void uiArrow(int way, float x, float y, float size, Col c) {      /* the one that points down is the one to the right, turned */
	if (way) { uiPicMid("buttons", way < 0 ? "arrow_left" : "arrow_right", x, y, size, size, c); return; }
	Atlas *a = atlas("buttons"); const Cell *k = cellOf(a, "arrow_right"); if (!a || !a->tex || !k) return;
	const float W = GX_GetTexObjWidth(a->tex), H = GX_GetTexObjHeight(a->tex), u0 = (k->x + .5f) / W, v0 = (k->y + .5f) / H, u1 = (k->x + k->w - .5f) / W, v1 = (k->y + k->h - .5f) / H, r = size * .5f;
	auto p = [&](float X, float Y, float U, float V) { GX_Position3f32(X, Y, 0); GX_Color4u8(c.r, c.g, c.b, c.a); GX_TexCoord2f32(U, V); };
	texOn(a->tex, false); GX_Begin(GX_QUADS, GX_VTXFMT1, 4); p(x - r, y - r, u0, v1); p(x + r, y - r, u0, v0); p(x + r, y + r, u1, v0); p(x - r, y + r, u1, v1); GX_End(); texOff();
}
static void nine(const char *tex, float x, float y, float w, float h, float b, float c, Col k, bool add) {
	Atlas *a = atlas(tex); if (!a || !a->tex) { rect(x, y, w, h, {30, 14, 22, (u8)(k.a * 3 / 4)}); return; }
	float W = GX_GetTexObjWidth(a->tex), H = GX_GetTexObjHeight(a->tex), X[4] = {x, x + c, x + w - c, x + w}, Y[4] = {y, y + c, y + h - c, y + h}, U[4] = {0, b / W, 1 - b / W, 1}, V[4] = {0, b / H, 1 - b / H, 1};
	texOn(a->tex, add);
	for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) piece(X[i], Y[j], X[i + 1] - X[i], Y[j + 1] - Y[j], U[i], V[j], U[i + 1], V[j + 1], k);
	texOff();
}
void uiNine(const char *tex, float x, float y, float w, float h, float corner, Col c, bool add) { nine(tex, x, y, w, h, 40, corner, c, add); }
void uiGlow(float x, float y, float w, float h, Col c) { const float k = 32, o = k * .75f; nine("glow", x - o, y - o, w + 2 * o, h + 2 * o, 48, k, c, true); }
/* ends keep their shape, the middle is stretched; mirror: right and left changed */
static void three(Atlas *a, const Cell *r, float x, float y, float w, float h, float end, Col c, bool mirror = false) {
	float W = GX_GetTexObjWidth(a->tex), H = GX_GetTexObjHeight(a->tex), rx = r ? r->x : 0, ry = r ? r->y : 0, rw = r ? r->w : W, rh = r ? r->h : H, e = end * h / rh;
	float X[4] = {x, x + e, x + w - e, x + w}, U[4] = {rx / W, (rx + end) / W, (rx + rw - end) / W, (rx + rw) / W};
	texOn(a->tex, false);
	for (int i = 0; i < 3; i++) { float x0 = X[i], x1 = X[i + 1]; if (mirror) { x0 = 2 * x + w - x0; x1 = 2 * x + w - x1; } piece(x0, y, x1 - x0, h, U[i], ry / H, U[i + 1], (ry + rh) / H, c); }
	texOff();
}
void uiButton(float x, float y, float w, bool on, const char *label, const char *right, bool dim, const char *icon) {
	Atlas *a = atlas(on ? "button_on" : "button"); const float h = 44; Col t = on ? GOOD : dim ? DIM : WHITE;
	if (a && a->tex) three(a, NULL, x, y, w, h, 44, {255, 255, 255, (u8)(dim && !on ? 190 : 255)}); else menuItem(x, y + 7, w, on, "");
	float l = x + 26, r = right ? textW(F_TEXT, 21, right) + 20 : 0;
	if (icon) { uiPicMid("icons", icon, x + 36, y + h / 2, 28, 28, t); l += 28; }
	if (label) fitText(F_TITLE, l, y + 7, 28, x + w - (right ? 34 : 24) - r - l, t, -1, label); if (right) text(F_TEXT, x + w - 34, y + 11, 21, t, 1, "%s", right);
}
void uiBar(const char *kind, float x, float y, float w, float frac, float lost, bool mirror, float k, u8 alpha) {
	Atlas *a = atlas("bars"); const Cell *f = cellOf(a, kind); if (!a || !a->tex || !f) return;
	char n[24]; snprintf(n, sizeof n, "fill_%s", kind); const Cell *fill = cellOf(a, n), *gone = cellOf(a, "fill_lost");
	float end = !strcmp(kind, "health") ? 60 : 24, W = GX_GetTexObjWidth(a->tex), H = GX_GetTexObjHeight(a->tex), in = w - (f->w - (f->x1 - f->x0)) * k, h = (f->y1 - f->y0) * k, wx = x + f->x0 * k; const Col all = {255, 255, 255, alpha};
	frac = clampf(frac, 0, 1); lost = clampf(lost, 0, 1 - frac); three(a, f, x, y, w, f->h * k, end, all, mirror);
	auto part = [&](const Cell *c, float from, float to) {
		if (!c || to <= from) return;
		float x0 = wx + in * from, x1 = wx + in * to; if (mirror) { x0 = 2 * x + w - x0; x1 = 2 * x + w - x1; }
		texOn(a->tex, false); piece(x0, y + f->y0 * k, x1 - x0, h, (c->x + .5f + (c->w - 1) * from) / W, (c->y + .5f) / H, (c->x + .5f + (c->w - 1) * to) / W, (c->y + c->h - .5f) / H, all); texOff();
	};
	part(gone, frac, frac + lost); part(fill, 0, frac);
}
void uiWeapon(int id, float x, float y, float w, Col c) {
	const char *m = weaponPicture(id); if (m && uiHas("weapons", m)) uiPic("weapons", m, x, y, w, w / 2, c); else if (m && uiHas("things", m)) uiPic("things", m, x + w / 4, y, w / 2, w / 2, c);
}
/* ------------------------------------------------------------------ writing */
void uiKeys(const char *s, float y) {
	/* the words and their widths once, then all of it in the middle; what is too long for the screen becomes smaller */
	struct Word { const char *s; int n; float x, w; bool pic; }; static Word word[48]; const float pic = 28, room = uiRight() - uiLeft(); float size = 21, total = 0; int n = 0;
	for (const char *q = s; *q && n < 48; ) {
		while (*q == ' ') { q++; total += 6; }
		char w[32]; int k = 0; const char *from = q; while (*q && *q != ' ' && k < 31) w[k++] = *q++;
		w[k] = 0; if (!k) break;
		Word &o = word[n++]; o = {from, k, total, 0, uiHas("buttons", w)}; o.w = o.pic ? pic + 3 : textW(F_TEXT, size, w); total += o.w;
	}
	const float z = total > room ? room / total : 1, x = 320 - total * z / 2, low = y < 436 ? y + 30 : 480;     /* a line above the lowest one ends where that begins */
	rect(uiLeft() - 40, y - 4, uiRight() - uiLeft() + 80, low - y + 4, {20, 9, 13, 150});
	for (int i = 0; i < n; i++) {
		const Word &o = word[i]; char w[32]; memcpy(w, o.s, o.n); w[o.n] = 0;
		if (o.pic) uiPicMid("buttons", w, x + (o.x + pic / 2) * z, y + 2 + pic / 2, pic * z, pic * z); else text(F_TEXT, x + o.x * z, y + 4 + size * (1 - z) / 2, size * z, WHITE, -1, "%s", w);
	}
}
void uiTurn(float x, float y) { uiPicMid("buttons", "arrow_left", x, y, 22, 22); uiPicMid("buttons", "arrow_right", x + 22, y, 22, 22); }
void uiStones(float x, float y, int on, int n, float step) {
	Atlas *a = atlas("bars"); const Cell *c[2] = {cellOf(a, "charge_off"), cellOf(a, "charge_on")}; if (!a || !a->tex || !c[0] || !c[1]) return;
	const float W = GX_GetTexObjWidth(a->tex), H = GX_GetTexObjHeight(a->tex); texOn(a->tex, false);
	for (int i = 0; i < n; i++) { const Cell *k = c[i < on]; piece(x + i * step - 8, y - 8, 16, 16, (k->x + .5f) / W, (k->y + .5f) / H, (k->x + k->w - .5f) / W, (k->y + k->h - .5f) / H, {255, 255, 255, 255}); }
	texOff();
}
static int wrap(bool draw, Font f, float x, float y, float size, float maxw, Col c, int al, const char *s, float line) {
	if (!s) return 0; char row[120]; int n = 0, lines = 0; row[0] = 0;
	auto out = [&] { if (draw) text(f, x, y, size, c, al, "%s", row); y += size * line; lines++; };
	while (*s) {
		char w[40]; int k = 0; while (*s == ' ') s++;
		while (*s && *s != ' ' && *s != '\n' && k < 39) w[k++] = *s++;
		w[k] = 0; char tryIt[160]; snprintf(tryIt, sizeof tryIt, "%s%s%s", row, n ? " " : "", w);
		if (n && textW(f, size, tryIt) > maxw) { out(); strncpy(row, w, 119); } else strncpy(row, tryIt, 119);
		row[119] = 0; n = strlen(row);
		if (*s == '\n') { s++; out(); row[0] = 0; n = 0; }
	}
	if (n) out();
	return lines;
}
void uiWrap(Font f, float x, float y, float size, float maxw, Col c, int al, const char *s, float line) { wrap(true, f, x, y, size, maxw, c, al, s, line); }
int uiWrapN(Font f, float size, float maxw, const char *s) { return wrap(false, f, 0, 0, size, maxw, WHITE, -1, s, 1); }
void uiWrapMid(Font f, float x, float y, float size, float maxw, Col c, int al, const char *s, float line) { wrap(true, f, x, y - wrap(false, f, x, y, size, maxw, c, al, s, line) * size * line / 2, size, maxw, c, al, s, line); }
void uiCard(int rank, float x, float y, float w, bool on, const char *icon, Col tint, const char *name, const char *what) {
	static const char *const frame[4] = {"common", "rare", "epic", "legendary"}; const float k = w / 256, h = 384 * k;
	if (on) uiGlow(x + 4, y + 4, w - 8, h - 8);
	uiPic("cards", frame[rank < 0 ? 0 : rank > 3 ? 3 : rank], x, y, w, h); const bool sign = uiHas("icons", icon); uiPicMid(sign ? "icons" : "things", icon, x + 128 * k, y + 104 * k, 74 * k, 74 * k, sign ? tint : Col{255, 255, 255, 255});
	fitText(F_TEXT, x + 128 * k, y + 161 * k, 27 * k, 200 * k, {255, 246, 232, 255}, 0, name); uiWrap(F_TEXT, x + 128 * k, y + 206 * k, 26 * k, 176 * k, INK, 0, what, .98f);
}
void uiCrest(float x, float y, float w, int sign, Col field) {
	Atlas *a = atlas("crest"); if (!a || !a->tex) return;
	texOn(a->tex, false); piece(x, y, w, w, 0, 0, .5f, 1, field); texOff(); uiPic("signs", signName(sign), x + w * .14f, y + w * .14f, w * .72f, w * .72f, {250, 240, 214, 255});
	texOn(a->tex, false); piece(x, y, w, w, .5f, 0, 1, 1, {255, 255, 255, 255}); texOff();
}
float uiLeft() { return 320 - halfW + (wide ? 24 : 16); }
float uiRight() { return 320 + halfW - (wide ? 24 : 16); }
