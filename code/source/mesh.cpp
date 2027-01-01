/* Models: from the pack, copied, cut; materials; light, shadows and drawing with the graphics chip. */
#include "mesh.h"
#include "prof.h"   /* LL_PROF: counts what is drawn */
#include "meshcut.h"
#include "assets.h"
#include "fx.h"
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ogc/lwp_watchdog.h>
#include <initializer_list>
const Paint PLAIN = {{{255, 255, 255, 255}, {255, 255, 255, 255}, {255, 255, 255, 255}, {255, 255, 255, 255}, {255, 255, 255, 255}}, 0, 0, 0, 0};

/* ------------------------------------------------------------------ materials (assets/out/materials.txt) */
enum { MF_SHINY = 1, MF_EMIT = 2, MF_ALPHA = 4, MF_ADD = 8, MF_TWO = 16, MF_CUT = 32, MF_SCROLL = 64 };
struct Material { char name[24], tex[40], cap[40]; u16 flags; u8 in; bool ready; float su, sv; GXTexObj *t, *c, *d; float ds;  u32 seen; };      /* d: the fine structure of what it is made of, ds: how often it repeats across the picture */
enum { MATS = 200 };
static Material mats[MATS]; static int nMat; static s16 lidMat[INSIDES];
static Inside guess(const char *s) { /* what a solid is made of inside, from the name of what is painted on it */
	static const struct { const char *word; Inside in; } k[] = {{"steel", IN_STEEL}, {"iron", IN_STEEL}, {"metal", IN_STEEL}, {"gold", IN_STEEL}, {"mail", IN_STEEL}, {"plate", IN_STEEL}, {"bronze", IN_STEEL}, {"copper", IN_STEEL}, {"silver", IN_STEEL}, {"glass", IN_STEEL}, {"ice", IN_STEEL}, {"wood", IN_WOOD}, {"plank", IN_WOOD}, {"bark", IN_WOOD}, {"straw", IN_STRAW}, {"hay", IN_STRAW}, {"wick", IN_STRAW}, {"bone", IN_BONE}, {"skull", IN_BONE}, {"stone", IN_STONE}, {"rock", IN_STONE}, {"cloth", IN_CLOTH}, {"leather", IN_CLOTH}, {"wrap", IN_CLOTH}, {"fur", IN_CLOTH}, {"hair", IN_CLOTH}, {"beard", IN_CLOTH}};
	for (auto &q : k) if (strstr(s, q.word)) return q.in;
	return IN_FLESH;
}
static int material(const char *name) {
	for (int i = 0; i < nMat; i++) if (!strcmp(mats[i].name, name)) return i;
	if (nMat >= MATS) return 0;
	SYS_Report("LL material not in materials.txt: %s\n", name);
	Material &m = mats[nMat]; memset(&m, 0, sizeof m); snprintf(m.name, sizeof m.name, "%s", name); m.in = guess(name); return nMat++;
}
static void readMaterials() {
	memset(mats, 0, sizeof mats); nMat = 1; strcpy(mats[0].name, "plain"); mats[0].in = IN_FLESH; mats[0].ready = true;
	const char *s = assetText("materials");
	while (*s && nMat < MATS) {
		char line[160]; int n = 0; while (*s && *s != '\n') { if (n < 159) line[n++] = *s; s++; } if (*s) s++; line[n] = 0;
		char *save, *w = strtok_r(line, " \t\r", &save); if (!w || *w == '#') continue;
		int old = -1; for (int i = 0; i < nMat; i++) if (!strncmp(mats[i].name, w, 23)) old = i;
		Material &m = mats[old >= 0 ? old : nMat++]; memset(&m, 0, sizeof m); snprintf(m.name, sizeof m.name, "%s", w); m.in = guess(w);
		for (int k = 0; (w = strtok_r(NULL, " \t\r", &save)); k++) {
			if (k < 2 && !strchr(w, '=')) { if (strcmp(w, "-")) snprintf(k ? m.cap : m.tex, 40, "%s", w); continue; }
			if (!strcmp(w, "shiny")) m.flags |= MF_SHINY; else if (!strcmp(w, "emissive")) m.flags |= MF_EMIT; else if (!strcmp(w, "alpha")) m.flags |= MF_ALPHA; else if (!strcmp(w, "add")) m.flags |= MF_ADD;
			else if (!strcmp(w, "twosided")) m.flags |= MF_TWO; else if (!strcmp(w, "cutout")) m.flags |= MF_CUT;
			else if (!strncmp(w, "scroll=", 7)) { char *e; m.su = strtof(w + 7, &e); m.sv = *e ? strtof(e + 1, NULL) : 0; m.flags |= MF_SCROLL; }
			else if (!strncmp(w, "inside=", 7)) { static const char *const in[] = {"flesh", "cloth", "steel", "wood", "straw", "bone", "stone", "melon", "pumpkin", "pale", "green", "citrus", "cheese"}; for (int i = 0; i < IN_OVER; i++) if (!strcmp(w + 7, in[i])) m.in = i; }
		}
	}
	static const char *const lids[INSIDES] = {"lid_flesh", "lid_flesh", "lid_steel", "lid_wood", "lid_straw", "lid_bone", "lid_stone", "lid_wet", "lid_soft", "lid_soft", "lid_soft", "lid_wet", "lid_soft", "lid_over"};
	for (int i = 0; i < INSIDES; i++) lidMat[i] = material(lids[i]);
}
static GXTexObj white, grey, black, rampTex, rugTex, clear_;                     /* stand-ins, so that one set-up of the chip draws everything */
static GXTexObj *noiseTex, *rimTex;
static GXTexObj *broadTex;
static void small(GXTexObj &t, int w, int h, int fmt, int bytes, u8 (*f)(int x, int y, int k)) {
	u8 *d = (u8 *)memalign(32, bytes * w * h < 32 ? 32 : bytes * w * h); int i = 0;
	for (int by = 0; by < h; by += 4) for (int bx = 0; bx < w; bx += bytes == 1 ? 8 : 4) for (int y = by; y < by + 4; y++) for (int x = bx; x < bx + (bytes == 1 ? 8 : 4); x++) for (int k = 0; k < bytes; k++) d[i++] = f(x, y, k);
	DCFlushRange(d, i); GX_InitTexObj(&t, d, w, h, fmt, GX_CLAMP, GX_CLAMP, GX_FALSE);
}
static u32 pictures = 1000;
static void ready(Material &m) {
	m.seen = pictures; if (m.ready) return;
	m.t = m.tex[0] ? texFind(m.tex) : NULL; m.c = m.cap[0] ? texFind(m.cap) : NULL;
	auto lost = [](const char *n, const GXTexObj *t) { char f[96]; snprintf(f, sizeof f, "%s.tex", n); return *n && !t && assetHas(f); }; m.ready = !lost(m.tex, m.t) && !lost(m.cap, m.c);      /* no room just now: asked for again when it is drawn */
	/* cloth, leather and metal have a grain of their own, finer than the picture that is painted on them */
	static const struct { const char *cap, *tex; float n; } grain[] = {{"mc/steel", "fx/d_metal", 3}, {"mc/darksteel", "fx/d_metal", 3}, {"mc/gold", "fx/d_metal", 3}, {"mc/bronze", "fx/d_metal", 3}, {"mc/p_steel", "fx/d_metal", 2}, {"mc/p_iron", "fx/d_metal", 2}, {"mc/p_gold", "fx/d_metal", 2}, {"mc/cloth", "fx/d_cloth", 7}, {"mc/leather", "fx/d_leather", 5}};
	for (auto &g : grain) if (!strcmp(g.cap, m.cap) && strcmp(m.tex, "tex/mail") && strcmp(m.tex, "tex/cloth") && strcmp(m.tex, "tex/leather")) { m.d = texFind(g.tex); m.ds = strcmp(m.tex, "tex/steel") ? g.n : 1; }
}

/* ------------------------------------------------------------------ models */
struct Part { s16 mat; s8 slot; u8 in; u32 first, count; void *list; u32 bytes; };
/* the coarser list of triangles over the same corners (tools/assets/far.py): for the shadow, the polished floor and far away */
struct Far { u32 first, count; void *list; u32 bytes; };
struct Mesh {
	char *name;                      /* only those of the pack have one */
	bool used, two; s16 lists;       /* two: a second pair of picture coordinates; lists: the model whose lists this one uses, -1 its own */
	bool gone; u32 seen;                                                 /* gone: only the name is left, it is read again when somebody asks; seen: the picture in which somebody last did */
	s16 refs; u16 nv; u8 np; u32 ni;
	V3 lo, hi, mid; float rad;
	u8 *v; u16 *i; Part *part; void *block, *corners;                    /* block: parts, indices and lists in one piece */
	Far *away; u16 *awayI; void *awayBlock;                              /* NULL: there is none */
};
enum { MODELS = 1100, TRASH = 512 };
static Mesh meshes[MODELS]; static int freeAt = 1; static bool begun;
static void *trash[TRASH]; static int nTrash;                            /* the chip may still be reading: given back when the picture is done */
static void later(void *p) { if (!p) return; if (nTrash < TRASH) trash[nTrash++] = p; else { GX_DrawDone(); mem2Free(p); } }
static bool makeRoom();
void meshInit() {
	if (begun) return;
	begun = true; assetsInit(); mem2Short = makeRoom;
	small(white, 8, 4, GX_TF_I8, 1, [](int, int, int) -> u8 { return 255; }); small(grey, 8, 4, GX_TF_I8, 1, [](int, int, int) -> u8 { return 128; });
	small(black, 8, 4, GX_TF_I8, 1, [](int, int, int) -> u8 { return 0; }); small(clear_, 4, 4, GX_TF_IA8, 2, [](int, int, int) -> u8 { return 0; });
	small(rugTex, 256, 4, GX_TF_I8, 1, [](int x, int, int) -> u8 { return x > 64 && x < 191 ? 255 : 0; });
	small(rampTex, 256, 4, GX_TF_I8, 1, [](int x, int, int) -> u8 { return x; });
	readMaterials(); noiseTex = texFind("fx/stain"); rimTex = texFind("fx/rim"); broadTex = texFind("fx/broad");
}
static int stride(const Mesh &m) { return m.two ? 28 : 24; }
/* When MEM2 is full the models of the pack that nobody has asked for lately go, the longest unused first. Their numbers stay good: get() reads them again. */
enum { LATELY = 120 };
bool meshHard;      /* behind the dark screen of a new arena: everything that is not needed for this very picture may go */
static bool makeRoom() {
#ifdef LL_NOROOM
	return false;
#endif
	bool any = false; if (meshHard) { GX_DrawDone(); any = nTrash > 0; for (int i = 0; i < nTrash; i++) mem2Free(trash[i]); nTrash = 0; }
	for (int k = 0; k < 8; k++) {
		int b = -1; for (int i = 1; i < MODELS; i++) { const Mesh &m = meshes[i]; if (m.used && m.name && !m.gone && !m.refs && pictures - m.seen > (meshHard ? 0 : LATELY) && (b < 0 || m.seen < meshes[b].seen)) b = i; }
		if (b < 0) break;
		Mesh &m = meshes[b]; mem2Free(m.corners); mem2Free(m.block); mem2Free(m.awayBlock); m.corners = m.block = m.awayBlock = NULL; m.away = NULL; m.v = NULL; m.i = NULL; m.part = NULL; m.gone = any = true;
	}
	/* then the pictures on models nobody has seen lately: they stayed for ever, and after a long evening they filled everything */
	for (int k = 0, went = 0; k < nMat && went < 4; k++) {
		Material &m = mats[k]; if (!m.t || strncmp(m.tex, "tex/", 4)) continue;
		u32 last = 0; for (int i = 0; i < nMat; i++) if (!strcmp(mats[i].tex, m.tex) && mats[i].seen > last) last = mats[i].seen; if (pictures - last <= (meshHard ? 0 : LATELY)) continue;
		char f[48]; snprintf(f, sizeof f, "%s.tex", m.tex); for (int i = 0; i < nMat; i++) if (&mats[i] != &m && !strcmp(mats[i].tex, m.tex)) { mats[i].t = NULL; mats[i].ready = false; }
		m.t = NULL; m.ready = false; assetDrop(f); any = true; went++;
	}
	return any;
}
static int place_() {
	if (!begun) meshInit();
	for (int k = 0; k < MODELS; k++) { int i = freeAt + k; if (i >= MODELS) i -= MODELS - 1; if (!meshes[i].used) { freeAt = i + 1 < MODELS ? i + 1 : 1; memset(&meshes[i], 0, sizeof(Mesh)); meshes[i].lists = -1; return i; } }
	static int told; if (!told++) SYS_Report("LL no room for more models\n");
	return -1;
}
static void measure(Mesh &m) {
	m.lo = v3(1e9f, 1e9f, 1e9f); m.hi = -m.lo; int st = stride(m);
	for (int i = 0; i < m.nv; i++) { V3 p = *(V3 *)(m.v + i * st); m.lo = v3(fminf(m.lo.x, p.x), fminf(m.lo.y, p.y), fminf(m.lo.z, p.z)); m.hi = v3(fmaxf(m.hi.x, p.x), fmaxf(m.hi.y, p.y), fmaxf(m.hi.z, p.z)); }
	m.mid = (m.lo + m.hi) * .5f; float r = 0; for (int i = 0; i < m.nv; i++) { V3 d = *(V3 *)(m.v + i * st) - m.mid; r = fmaxf(r, dot(d, d)); } m.rad = sqrtf(r);
}
/* one list for the chip: per corner the number of the corner for place, normal, colour (twice, for both light channels) and picture */
static u32 listSize(u32 count, bool two) { return (((count + 65531) / 65532) * 3 + count * (two ? 12 : 10) + 31) & ~31; }
static u32 writeList(u8 *d, const u16 *i, u32 count, bool two) {
	u8 *s = d; int k = two ? 6 : 5;
	while (count) {
		u32 n = count > 65532 ? 65532 : count; *d++ = GX_TRIANGLES | GX_VTXFMT3; *d++ = n >> 8; *d++ = n; count -= n;
		for (; n; n--, i++) { u8 a = *i >> 8, b = *i; for (int q = 0; q < k; q++) { *d++ = a; *d++ = b; } }
	}
	while ((d - s) & 31) *d++ = 0;
	return d - s;
}
/* a new model with its own corners and lists; NULL when there is no room */
static bool fill(Mesh &m, const u8 *v, int nv, bool two, const u16 *idx, u32 ni, const GeoPart *part, const s8 *slot, int np) {
	m.two = two; m.nv = nv; m.ni = ni; m.np = np; u32 st = stride(m), size = (np * sizeof(Part) + 31) & ~31, at = size; size += (ni * 2 + 31) & ~31; u32 lists = size;
	for (int k = 0; k < np; k++) size += listSize(part[k].count, two);
	m.corners = mem2New(nv * st); m.block = mem2New(size); if (!m.corners || !m.block) { mem2Free(m.corners); mem2Free(m.block); m.corners = m.block = NULL; return false; }
	m.v = (u8 *)m.corners; memcpy(m.v, v, nv * st); m.part = (Part *)m.block; m.i = (u16 *)((u8 *)m.block + at); memcpy(m.i, idx, ni * 2);
	for (int k = 0; k < np; k++) {
		u8 *l = (u8 *)m.block + lists; u32 n = part[k].count ? writeList(l, m.i + part[k].first, part[k].count, two) : 0;
		m.part[k] = {part[k].mat, slot[k], part[k].in, part[k].first, part[k].count, l, n}; lists += n;
	}
	DCFlushRange(m.v, nv * st); DCFlushRange(m.block, size); measure(m); m.used = true; return true;
}
/* idx as the chip reads it (big endian numbers from the pack are put right by the caller) */
static void fillAway(Mesh &m, const u32 *count, const u16 *idx, u32 ni) {
	u32 head = (m.np * sizeof(Far) + 31) & ~31, size = head + ((ni * 2 + 31) & ~31), lists = size; for (int k = 0; k < m.np; k++) size += listSize(count[k], m.two);
	u8 *b = (u8 *)mem2New(size); if (!b) return;      /* then the fine one is drawn */
	m.awayBlock = b; m.away = (Far *)b; m.awayI = (u16 *)(b + head); memcpy(m.awayI, idx, ni * 2); u32 at = 0;
	for (int k = 0; k < m.np; k++) { u32 n = count[k] ? writeList(b + lists, m.awayI + at, count[k], m.two) : 0; m.away[k] = {at, count[k], b + lists, n}; lists += n; at += count[k]; }
	DCFlushRange(b, size);
}
static u32 rd32(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static u32 rd16(const u8 *p) { return p[0] << 8 | p[1]; }
static bool load(Mesh &m, const char *file) {
	u32 size; const u8 *d = assetData(file, size); if (!d) return false;
	int nv = rd16(d + 4), np = rd16(d + 6); u32 ni = rd32(d + 8); bool two = rd32(d + 12) & 1; int st = two ? 28 : 24, all = np;
	if (size < 40 || memcmp(d, "LLM2", 4) || 40 + np * 32 + nv * st + ni * 2 > size) { SYS_Report("LL broken model: %s\n", file); assetDrop(file); return false; }
	if (np > GEO_PARTS) np = GEO_PARTS;
	GeoPart part[GEO_PARTS]; s8 slot[GEO_PARTS]; const u8 *q = d + 40;
	for (int k = 0; k < np; k++, q += 32) {
		char n[25]; memcpy(n, q, 24); n[24] = 0; char *dot_ = strrchr(n, '.'); int s = -1; static const char *const slots[TINTS] = {"skin", "cloth", "trim", "hair", "metal"};
		if (dot_) { for (int i = 0; i < TINTS; i++) if (!strcmp(dot_ + 1, slots[i])) s = i; if (s >= 0) *dot_ = 0; }
		if (char *c = strchr(n, ':')) *c = 0;
		int mt = material(n); part[k] = {(s16)mt, mats[mt].in, rd32(q + 24), rd32(q + 28)}; slot[k] = s; ready(mats[mt]);
		if (part[k].first + part[k].count > ni) part[k].count = 0;
	}
	q = d + 40 + all * 32;
#ifndef GEKKO   /* the PC of tools/host reads numbers the other way round */
	u8 *z = (u8 *)q; auto turn = [](u8 *p, int n) { for (int i = 0; i < n / 2; i++) { u8 t = p[i]; p[i] = p[n - 1 - i]; p[n - 1 - i] = t; } };
	for (int i = 0; i < nv; i++) { u8 *p = z + i * st; turn(p, 4); turn(p + 4, 4); turn(p + 8, 4); for (int k = 20; k < st; k += 2) turn(p + k, 2); }
	for (u32 i = 0; i < ni; i++) turn(z + nv * st + i * 2, 2);
#endif
	const u16 *idx = (const u16 *)(q + nv * st); for (u32 i = 0; i < ni; i++) if (idx[i] >= nv) { SYS_Report("LL broken model: %s\n", file); assetDrop(file); return false; }
	bool ok = fill(m, q, nv, two, idx, ni, part, slot, np); assetDrop(file); if (!ok) return false;
	char far[96]; snprintf(far, sizeof far, "far/%s", file); if (!assetHas(far) || !(d = assetData(far, size))) return true;
	u32 count[GEO_PARTS], sum = 0; bool good = size >= 8u + 8 * all && !memcmp(d, "LLFR", 4) && rd32(d + 4) == (u32)all;
	if (good) for (int k = 0; k < np; k++) { count[k] = rd32(d + 12 + 8 * k); good = good && rd32(d + 8 + 8 * k) == sum; sum += count[k]; }
	if (good && 8 + 8 * all + sum * 2 <= size) { u16 *n = (u16 *)malloc(sum * 2 + 2); if (n) { const u8 *z = d + 8 + 8 * all; for (u32 i = 0; i < sum; i++) { n[i] = rd16(z + i * 2); if (n[i] >= nv) good = false; } if (good) fillAway(m, count, n, sum); free(n); } }
	if (!good) SYS_Report("LL broken model: %s\n", far); assetDrop(far); return true;
}
MeshId meshFind(const char *name) {
	if (!begun) meshInit();
	static MeshId hash[1024]; u32 h = 5381; for (const char *s = name; *s; s++) h = h * 33 ^ (u8)*s; h &= 1023;
	if (hash[h] > 0 && meshes[hash[h]].used && meshes[hash[h]].name && !strcmp(meshes[hash[h]].name, name)) return hash[h];
	for (int i = 1; i < MODELS; i++) if (meshes[i].used && meshes[i].name && !strcmp(meshes[i].name, name)) return hash[h] = i;
	char file[96]; snprintf(file, sizeof file, "%s.mesh", name);
	int i = assetHas(file) ? place_() : -1; if (i < 0) { u32 n; if (!assetHas(file)) assetData(file, n); return -1; }
	if (!load(meshes[i], file)) { meshes[i].used = false; return -1; }
	meshes[i].name = strdup(name); meshes[i].seen = pictures; return hash[h] = i;
}
static Mesh *get(MeshId id) {
	if (id <= 0 || id >= MODELS || !meshes[id].used) return NULL;
	Mesh &m = meshes[id]; m.seen = pictures; if (!m.gone) return &m;
	char file[96]; snprintf(file, sizeof file, "%s.mesh", m.name); if (!load(m, file)) { m.used = true; return NULL; }
	m.gone = false; return &m;
}
static void release(int i) { /* the last user of the lists gives them back */
	Mesh &m = meshes[i]; int o = m.lists; later(m.corners); m.corners = NULL;
	if (o >= 0) { m.used = false; Mesh &p = meshes[o]; if (--p.refs == 0 && !p.corners && !p.name) release(o); return; }
	if (m.refs > 0) return;
	later(m.block); m.block = NULL; later(m.awayBlock); m.awayBlock = NULL; m.away = NULL; free(m.name); m.name = NULL; m.used = false;
}
void meshFree(MeshId id) { Mesh *m = get(id); if (m && !m->name && m->corners) release(id); }
void meshDrop(const char *start) {
	int n = strlen(start); GX_DrawDone();
	for (int i = 1; i < MODELS; i++) if (meshes[i].used && meshes[i].name && !strncmp(meshes[i].name, start, n)) { if (meshes[i].refs > 0) continue; release(i); }
	for (int i = 1; i < nMat; i++) if (!strncmp(mats[i].tex, start, n) || !strncmp(mats[i].cap, start, n)) mats[i].ready = false;
	for (int i = 0; i < nTrash; i++) mem2Free(trash[i]);
	nTrash = 0;
	assetDrop(start);
}
void meshEach(MeshId id, void (*f)(V3, V3, V3, void *), void *user) {
	Mesh *m = get(id); if (!m) return;
	const int size = m->two ? 28 : 24; auto at = [&](u32 k) { return ((const Corner *)(m->v + m->i[k] * size))->p; };
	for (int q = 0; q < m->np; q++) if (!(mats[m->part[q].mat].flags & MF_ADD)) for (u32 k = m->part[q].first; k + 2 < m->part[q].first + m->part[q].count && k + 2 < m->ni; k += 3) f(at(k), at(k + 1), at(k + 2), user);
}
void meshBounds(MeshId id, V3 &lo, V3 &hi) { Mesh *m = get(id); lo = m ? m->lo : v3(0, 0, 0); hi = m ? m->hi : v3(0, 0, 0); }
void meshStats(int &used, int &own, int &tris) { used = own = tris = 0; for (int i = 1; i < MODELS; i++) if (meshes[i].used) { used++; own += !meshes[i].name; tris += meshes[i].lists < 0 ? meshes[i].ni / 3 : 0; } }
/* a copy has corners of its own and uses the lists of the first one */
MeshId meshCopy(MeshId id, V3 o, V3 s) {
	Mesh *a = get(id); if (!a) return -1;
	int i = place_(); if (i < 0) return -1;
	Mesh &m = meshes[i]; int st = stride(*a), root = a->lists >= 0 ? a->lists : id; m = *a; m.name = NULL; m.refs = 0; m.block = NULL; m.awayBlock = NULL; m.lists = root;
	if (!(m.corners = mem2New(m.nv * st))) { m.used = false; return -1; }
	m.v = (u8 *)m.corners; m.used = true; meshes[root].refs++;
	bool same = s.x == s.y && s.y == s.z, mirror = s.x * s.y * s.z < 0; (void)mirror; memcpy(m.v, a->v, m.nv * st);
	for (int k = 0; k < m.nv; k++) {
		Corner &v = *(Corner *)(m.v + k * st); v.p = v3((v.p.x - o.x) * s.x, (v.p.y - o.y) * s.y, (v.p.z - o.z) * s.z);
		if (!same) { V3 n = norm(v3(v.n[0] / s.x, v.n[1] / s.y, v.n[2] / s.z)); v.n[0] = (s8)(n.x * 64); v.n[1] = (s8)(n.y * 64); v.n[2] = (s8)(n.z * 64); }
	}
	DCFlushRange(m.v, m.nv * st); measure(m); return i;
}
static Geo geoOf(Mesh &m) { Geo g = {}; g.v = (Corner *)m.v; g.i = m.i; g.nv = m.nv; g.ni = m.ni; g.np = m.np; for (int k = 0; k < m.np; k++) g.part[k] = {(s16)(m.part[k].mat | (m.part[k].slot + 1) << 12), m.part[k].in, m.part[k].first, m.part[k].count}; return g; }
static MeshId fromGeo(Geo &g) { /* the slot travels in the upper bits of the material */
	if (!g.ni) return -1;
	int i = place_(); if (i < 0) return -1;
	s8 slot[GEO_PARTS]; for (int k = 0; k < g.np; k++) { slot[k] = (s8)((g.part[k].mat >> 12) - 1); g.part[k].mat &= 0xfff; ready(mats[g.part[k].mat]); }
	return fill(meshes[i], (u8 *)g.v, g.nv, false, g.i, g.ni, g.part, slot, g.np) ? i : -1;
}
MeshId meshSolid(const Poly *const *p, int n, V3 org) {
	if (!begun) meshInit();
	static Corner v[BODY_P * POLY_F * FACE_V]; static u16 idx[BODY_P * POLY_F * FACE_V * 3]; Geo g = {}; g.v = v; g.i = idx;
	for (Mat kind : {M_FLESH, M_STEEL, M_WOOD, M_BONE}) {
		u32 first = g.ni;
		for (int k = 0; k < n; k++) if (p[k]->mat == kind) for (int f = 0; f < p[k]->nf; f++) {
			const Face &a = p[k]->f[f]; int base = g.nv; s8 q[3] = {(s8)(a.nrm.x * 64), (s8)(a.nrm.y * 64), (s8)(a.nrm.z * 64)};
			for (int i = 0; i < a.n; i++) v[g.nv++] = {a.v[i] + org, {q[0], q[1], q[2]}, 0, {a.col.r, a.col.g, a.col.b, 255}, 0, 0};
			for (int i = 2; i < a.n; i++) { idx[g.ni++] = base; idx[g.ni++] = base + i - 1; idx[g.ni++] = base + i; }
		}
		if (g.ni == (int)first) continue;
		static s16 mat[4]; if (!mat[1]) { mat[M_STEEL] = material("solid_steel"); mat[M_WOOD] = material("solid_wood"); mat[M_BONE] = material("solid_bone"); }
		g.part[g.np++] = {mat[kind], mats[mat[kind]].in, first, g.ni - first};
	}
	return fromGeo(g);
}
MeshId meshMake(const char *name, const Corner *v, int nv, const u16 *idx, int ni) {
	if (!begun) meshInit();
	const int mt = material(name); Geo g = {}; g.v = (Corner *)v; g.i = (u16 *)idx; g.nv = nv; g.ni = ni; g.np = 1; g.part[0] = {(s16)mt, mats[mt].in, 0, (u32)ni}; return fromGeo(g);
}
Corner *meshCorners(MeshId id, int &nv) { Mesh *m = get(id); if (!m || m->name || m->two) return NULL; nv = m->nv; return (Corner *)m->v; }
void meshTouched(MeshId id) { if (Mesh *m = get(id)) { DCFlushRange(m->v, m->nv * stride(*m)); measure(*m); } }
/* corners without the second picture coordinates */
static Corner *slim(Mesh &m, Corner *work, int cap) { if (!m.two) return (Corner *)m.v; if (m.nv > cap) return NULL; for (int i = 0; i < m.nv; i++) memcpy((void *)&work[i], m.v + i * 28, 24); return work; }
void meshCut(MeshId id, V3 p, V3 n, Bone bone, MeshId &front, MeshId &back) {
	front = back = -1; Mesh *m = get(id); if (!m) return;
	float side = dot(m->mid - p, n), l = sqrtf(dot(n, n)); if (!(l > 1e-6f) || fabsf(side) > m->rad * l) { (side >= 0 ? front : back) = meshCopy(id, v3(0, 0, 0), v3(1, 1, 1)); return; }
	static Corner work[4096]; Geo g = geoOf(*m), f, b; g.v = slim(*m, work, 4096); s16 lid[INSIDES]; for (int i = 0; i < INSIDES; i++) lid[i] = lidMat[i];
	if (!g.v || !geoCut(g, p, n, bone, lid, f, b)) { static int told; if (told++ < 5) SYS_Report("LL cut refused: %d corners\n", m->nv); (side >= 0 ? front : back) = meshCopy(id, v3(0, 0, 0), v3(1, 1, 1)); return; }
	if (!f.ni || !b.ni) { (f.ni ? front : back) = meshCopy(id, v3(0, 0, 0), v3(1, 1, 1)); return; }
	front = fromGeo(f); back = fromGeo(b);
}
MeshId meshJoin(const MeshId *q, int n) {
	int nv = 0, ni = 0; for (int k = 0; k < n; k++) if (Mesh *m = get(q[k])) { nv += m->nv; ni += m->ni; }
	if (!ni || nv > 65000) return -1;
	Corner *v = (Corner *)malloc(nv * sizeof(Corner)); u16 *idx = (u16 *)malloc(ni * 2); Geo g = {}; g.v = v; g.i = idx; MeshId r = -1;
	if (v && idx) {
		int base = 0; static int from[64]; for (int k = 0; k < n && k < 64; k++) if (Mesh *m = get(q[k])) { from[k] = base; int st = stride(*m); for (int i = 0; i < m->nv; i++) memcpy((void *)&v[base + i], m->v + i * st, 24); base += m->nv; }
		g.nv = nv; static bool done[64][GEO_PARTS]; memset(done, 0, sizeof done);
		for (int a = 0; a < n && a < 64; a++) if (Mesh *m = get(q[a])) for (int k = 0; k < m->np; k++) if (!done[a][k] && g.np < GEO_PARTS) { /* the same material of all of them becomes one part */
			GeoPart &z = g.part[g.np++]; z = {(s16)(m->part[k].mat | (m->part[k].slot + 1) << 12), m->part[k].in, (u32)g.ni, 0};
			for (int b = a; b < n && b < 64; b++) if (Mesh *o = get(q[b])) for (int j = 0; j < o->np; j++) if (!done[b][j] && o->part[j].mat == m->part[k].mat && o->part[j].slot == m->part[k].slot) { done[b][j] = true; for (u32 i = 0; i < o->part[j].count; i++) idx[g.ni++] = o->i[o->part[j].first + i] + from[b]; }
			z.count = g.ni - z.first;
		}
		r = fromGeo(g); bool away = r >= 0; for (int a = 0; a < n && a < 64; a++) if (Mesh *m = get(q[a])) away = away && m->away;
		if (away) { /* the coarse ones in the same order */
			u32 count[GEO_PARTS] = {}, at = 0; memset(done, 0, sizeof done); int z = 0;
			for (int a = 0; a < n && a < 64; a++) if (Mesh *m = get(q[a])) for (int k = 0; k < m->np; k++) if (!done[a][k] && z < g.np) {
				for (int b = a; b < n && b < 64; b++) if (Mesh *o = get(q[b])) for (int j = 0; j < o->np; j++) if (!done[b][j] && o->part[j].mat == m->part[k].mat && o->part[j].slot == m->part[k].slot) { done[b][j] = true; for (u32 i = 0; i < o->away[j].count; i++) { idx[at++] = o->awayI[o->away[j].first + i] + from[b]; count[z]++; } }
				z++;
			}
			fillAway(meshes[r], count, idx, at);
		}
	}
	free(v); free(idx); return r;
}
void meshStain(MeshId &id, V3 p, float r, float k) {
	Mesh *m = get(id); if (!m) return;
	V3 d = p - m->mid; if (dot(d, d) > (m->rad + r) * (m->rad + r)) return;
	if (m->name) { MeshId c = meshCopy(id, v3(0, 0, 0), v3(1, 1, 1)); if (c < 0) return; id = c; m = &meshes[c]; }
	int st = stride(*m); bool any = false;
	for (int i = 0; i < m->nv; i++) { Corner &v = *(Corner *)(m->v + i * st); V3 e = v.p - p; float q = dot(e, e); if (q > r * r) continue; q = 255 * (1 - k * (1 - sqrtf(q) / r)); if (q < v.c[3]) { v.c[3] = (u8)fmaxf(0, q); any = true; } }
	if (any) DCFlushRange(m->v, m->nv * st);
}

/* ------------------------------------------------------------------ light */
V3 lightRim = {.34f, .28f, .24f}, shadowCol = {.42f, .36f, .46f};
struct Lamp { V3 p, col; float r; bool people; }; static Lamp lamps[24]; static int nLamp;
void lightAdd(V3 p, float r, V3 col, bool people) { if (nLamp < 24 && r > .01f) lamps[nLamp++] = {p, col, r, people}; }
void lightsClear() { nLamp = 0; }
static u8 byte(float f) { return (u8)(int)clampf(f * 255 + .5f, 0, 255); }
static GXColor colour(V3 c) { return {byte(c.x), byte(c.y), byte(c.z), 255}; }
typedef float M34[3][4];
static M34 view;
static void viewNow() {
	V3 b = cross(camRight, camUp); const V3 k[3] = {camRight, camUp, b};
	for (int i = 0; i < 3; i++) { view[i][0] = k[i].x; view[i][1] = k[i].y; view[i][2] = k[i].z; view[i][3] = -dot(k[i], camPos); }
}
static V3 seen(V3 p) { return v3(view[0][0] * p.x + view[0][1] * p.y + view[0][2] * p.z + view[0][3], view[1][0] * p.x + view[1][1] * p.y + view[1][2] * p.z + view[1][3], view[2][0] * p.x + view[2][1] * p.y + view[2][2] * p.z + view[2][3]); }
static V3 seenDir(V3 p) { return v3(view[0][0] * p.x + view[0][1] * p.y + view[0][2] * p.z, view[1][0] * p.x + view[1][1] * p.y + view[1][2] * p.z, view[2][0] * p.x + view[2][1] * p.y + view[2][2] * p.z); }
/* Lights are loaded at half their strength and doubled at the end, so that there is room above white paper in the sun.
 * 0 sun, 1 sky from above, 2 from behind (stands out from the wall), 4 to 7 lamps */
static void lampLoad(int n, V3 at, V3 col, float r) {
	GXLightObj o; memset(&o, 0, sizeof o); GX_InitLightPos(&o, at.x, at.y, at.z); GX_InitLightDir(&o, 0, 0, 1); GX_InitLightColor(&o, colour(col * .5f));
	if (r > 0) GX_InitLightAttn(&o, 1, 0, 0, 1, 0, 14 / (r * r)); else GX_InitLightAttn(&o, 1, 0, 0, 1, 0, 0);
	GX_LoadLightObj(&o, 1 << n);
}
static int lampMask, lampWorld;
static int roundNow = -1;
static void lightsLoad() {
	lampLoad(0, seenDir(lightDir) * 5e4f, lightSun, 0); lampLoad(1, seenDir(v3(0, 1, 0)) * 5e4f, lightSky * .72f, 0);
	V3 f = -cross(camRight, camUp); f.y = 0; f = norm(f); lampLoad(2, seenDir(norm(f * .9f + v3(0, .55f, 0))) * 5e4f, lightRim * .9f, 0);
	/* the strongest four, as seen from the middle of what the camera looks at */
	V3 mid = camPos - cross(camRight, camUp) * 2.5f; bool used[24] = {}; lampMask = lampWorld = 0;
	for (int k = 0; k < 4; k++) {
		int best = -1; float top = .004f; for (int i = 0; i < nLamp; i++) if (!used[i]) { V3 d = lamps[i].p - mid; float s = (lamps[i].col.x + lamps[i].col.y + lamps[i].col.z) / (1 + 14 * dot(d, d) / (lamps[i].r * lamps[i].r)); if (s > top) { top = s; best = i; } }
		if (best < 0) break;
		used[best] = true; lampLoad(4 + k, seen(lamps[best].p), lamps[best].col, lamps[best].r); lampMask |= GX_LIGHT4 << k; if (!lamps[best].people) lampWorld |= GX_LIGHT4 << k;
	}
}

/* ------------------------------------------------------------------ setting up the chip */
enum Look_ { L_NONE, L_LIT, L_WORLD, L_EMIT, L_CAST, L_CHEAP, L_MARK };
static Look_ now; static GXTexObj *mapNow[8]; static u32 blendNow; static int cullNow; static u32 konstNow[4]; static int matNow; static float fineNow;
static GXTexObj *shadowTex = &clear_, *lightmap;
void sceneLightmap(GXTexObj *t) { lightmap = t; }
static void map(int n, GXTexObj *t) { if (mapNow[n] != t) { mapNow[n] = t; PROF(profMaps++); GX_LoadTexObj(t, GX_TEXMAP0 + n); } }
static void konst(int n, GXColor c) { u32 k = (u32)c.r << 24 | c.g << 16 | c.b << 8 | c.a; if (konstNow[n] != k) { konstNow[n] = k; GX_SetTevKColor(GX_KCOLOR0 + n, c); } }
static void order(int st, int tc, int tm, int ras) { GX_SetTevOrder(st, tc, tm, ras); }
static void cc(int st, int a, int b, int c, int d, int reg = GX_TEVPREV, int scale = GX_CS_SCALE_1, int op = GX_TEV_ADD, int bias = GX_TB_ZERO) { GX_SetTevColorIn(st, a, b, c, d); GX_SetTevColorOp(st, op, bias, scale, GX_TRUE, reg); }
static void ca(int st, int a, int b, int c, int d, int reg = GX_TEVPREV, int scale = GX_CS_SCALE_1, int op = GX_TEV_ADD, int bias = GX_TB_ZERO) { GX_SetTevAlphaIn(st, a, b, c, d); GX_SetTevAlphaOp(st, op, bias, scale, GX_TRUE, reg); }
static void keepC(int st) { cc(st, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV); }
static void keepA(int st) { ca(st, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV); }
enum { TM_CAP = GX_TEXMTX0, TM_SHADOW = GX_TEXMTX1, TM_HIGH = GX_TEXMTX2, TM_STAIN = GX_TEXMTX3, TM_UV = GX_TEXMTX4, TM_FINE = GX_TEXMTX5, TM_BROAD = GX_TEXMTX6 };
static void corners(bool two) {
	GX_ClearVtxDesc(); GX_SetVtxDesc(GX_VA_POS, GX_INDEX16); GX_SetVtxDesc(GX_VA_NRM, GX_INDEX16); GX_SetVtxDesc(GX_VA_CLR0, GX_INDEX16); GX_SetVtxDesc(GX_VA_CLR1, GX_INDEX16); GX_SetVtxDesc(GX_VA_TEX0, GX_INDEX16);
	if (two) GX_SetVtxDesc(GX_VA_TEX1, GX_INDEX16);
	GX_SetVtxAttrFmt(GX_VTXFMT3, GX_VA_POS, GX_POS_XYZ, GX_F32, 0); GX_SetVtxAttrFmt(GX_VTXFMT3, GX_VA_NRM, GX_NRM_XYZ, GX_S8, 0); GX_SetVtxAttrFmt(GX_VTXFMT3, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
	GX_SetVtxAttrFmt(GX_VTXFMT3, GX_VA_CLR1, GX_CLR_RGBA, GX_RGBA8, 0); GX_SetVtxAttrFmt(GX_VTXFMT3, GX_VA_TEX0, GX_TEX_ST, GX_S16, 10); GX_SetVtxAttrFmt(GX_VTXFMT3, GX_VA_TEX1, GX_TEX_ST, GX_S16, 10);
}
static int twoNow = -1;
static void swaps() { GX_SetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA); GX_SetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_RED); }
/* How much of the sun is taken away here. The shadow picture holds (height of the lowest thing in the sun's way x how much of it is there, how much is there):
 * what lies below that height is in the shadow. Three steps from `st` on; the result is left in the alpha of PREV, four times. */
static void shadowSteps(int st, int coord, int high) {
	order(st, high, GX_TEXMAP3, GX_COLORNULL); keepC(st); ca(st, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
	order(st + 1, coord, GX_TEXMAP2, GX_COLORNULL); keepC(st + 1); ca(st + 1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
	order(st + 2, coord, GX_TEXMAP2, GX_COLORNULL); GX_SetTevSwapMode(st + 2, GX_TEV_SWAP0, GX_TEV_SWAP1); keepC(st + 2); ca(st + 2, GX_CA_APREV, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, GX_TEVPREV, GX_CS_SCALE_4, GX_TEV_SUB);
}
static void look(Look_ l, bool two) {
	if ((int)two != twoNow) { twoNow = two; corners(two); }
	if (l == now) return;
	now = l; matNow = -1;
	for (int i = 0; i < 16; i++) { GX_SetTevDirect(i); GX_SetTevSwapMode(i, GX_TEV_SWAP0, GX_TEV_SWAP0); }
	GX_SetNumChans(l == L_CAST ? 0 : 2); GX_SetChanAmbColor(GX_COLOR1A1, {0, 0, 0, 0});
	GX_SetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE); GX_SetChanCtrl(GX_ALPHA1, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
	if (l == L_CAST) { /* height and presence */
		GX_SetNumTexGens(1); GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_POS, TM_HIGH); GX_SetNumTevStages(1);
		GX_SetTevColor(GX_TEVREG0, {0, 255, 0, 255}); konst(0, {255, 0, 0, 255}); GX_SetTevKColorSel(0, GX_TEV_KCSEL_K0);
		order(0, GX_TEXCOORD0, GX_TEXMAP3, GX_COLORNULL); cc(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0); ca(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA); map(3, &rampTex); return;
	}
	swaps(); GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, TM_UV);
	if (l == L_EMIT) {
		GX_SetChanCtrl(GX_COLOR0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE); GX_SetChanCtrl(GX_COLOR1, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
		GX_SetNumTexGens(1); GX_SetNumTevStages(2); GX_SetTevKColorSel(0, GX_TEV_KCSEL_K0); GX_SetTevKAlphaSel(0, GX_TEV_KASEL_K2_A);
		order(0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); cc(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO); ca(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
		GX_SetTevKColorSel(1, GX_TEV_KCSEL_K0); GX_SetTevKAlphaSel(1, GX_TEV_KASEL_K2_A); order(1, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL);
		cc(1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO); ca(1, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO); return;
	}
	if (l == L_CHEAP) {
		GX_SetChanAmbColor(GX_COLOR0A0, colour((lightLow + lightSky * .28f) * .5f)); GX_SetNumChans(1);
		GX_SetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0 | GX_LIGHT1 | lampMask, GX_DF_CLAMP, GX_AF_SPOT);
		GX_SetNumTexGens(1); GX_SetNumTevStages(2); GX_SetTevKColorSel(1, GX_TEV_KCSEL_K0);
		order(0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); cc(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO); ca(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
		order(1, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL); cc(1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO, GX_TEVPREV, GX_CS_SCALE_2); keepA(1); return;
	}
	map(2, shadowTex); map(3, &rampTex);
	if (l == L_WORLD) { /* light is in the colours already; a shadow and the lamps come on top */
		GX_SetChanCtrl(GX_COLOR0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE); GX_SetChanCtrl(GX_COLOR1, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, lampWorld, GX_DF_CLAMP, GX_AF_SPOT);
		GX_SetNumTexGens(5); GX_SetTexCoordGen(GX_TEXCOORD4, GX_TG_MTX2x4, GX_TG_POS, TM_BROAD); GX_SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY); GX_SetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_POS, TM_SHADOW); GX_SetTexCoordGen(GX_TEXCOORD3, GX_TG_MTX2x4, GX_TG_POS, TM_HIGH);
		GX_SetNumTevStages(11); shadowSteps(0, GX_TEXCOORD2, GX_TEXCOORD3);
		order(3, GX_TEXCOORD0, GX_TEXMAP0, GX_COLORNULL); cc(3, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, GX_TEVREG0); ca(3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, GX_TEVPREV, GX_CS_SCALE_4);
		order(4, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); GX_SetTevKColorSel(4, GX_TEV_KCSEL_K1); cc(4, GX_CC_ONE, GX_CC_KONST, GX_CC_APREV, GX_CC_ZERO); ca(4, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
		order(5, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); cc(5, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASC, GX_CC_ZERO); keepA(5);
		order(6, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR1A1); cc(6, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, GX_TEVREG1, GX_CS_SCALE_2); keepA(6);
		order(7, GX_TEXCOORD1, GX_TEXMAP1, GX_COLORNULL); cc(7, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, GX_TEVPREV); keepA(7);
		order(8, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL); cc(8, GX_CC_C1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_CPREV, GX_TEVPREV); keepA(8);     /* the lamps fill up what is missing: plain adding would turn sunlit sand green */
		order(9, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL); GX_SetTevKAlphaSel(9, GX_TEV_KASEL_K2_A); cc(9, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C0, GX_CC_ZERO); ca(9, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO);
		order(10, GX_TEXCOORD4, GX_TEXMAP4, GX_COLORNULL); cc(10, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, GX_TEVPREV, GX_CS_SCALE_2); keepA(10);      /* worn and clean places, metres wide: the pictures repeat, this hides it */
		konst(1, colour(shadowCol)); return;
	}
	/* people and things: see the numbers of the konst colours in part() */
	roundNow = -1;
	GX_SetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT1 | GX_LIGHT2 | lampMask, GX_DF_CLAMP, GX_AF_SPOT); GX_SetChanCtrl(GX_COLOR1, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_SPOT);
	GX_SetNumTexGens(6); GX_SetTexCoordGen(GX_TEXCOORD5, GX_TG_MTX2x4, GX_TG_TEX0, TM_FINE); GX_SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_NRM, TM_CAP); GX_SetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_POS, TM_SHADOW); GX_SetTexCoordGen(GX_TEXCOORD3, GX_TG_MTX2x4, GX_TG_POS, TM_HIGH); GX_SetTexCoordGen(GX_TEXCOORD4, GX_TG_MTX2x4, GX_TG_POS, TM_STAIN);
	map(4, noiseTex ? noiseTex : &black); map(5, rimTex ? rimTex : &clear_); GX_SetNumTevStages(16);
	int s = 0;
	/* paint: picture x tint -> C0; its alpha -> A1 */
	order(s, GX_TEXCOORD0, GX_TEXMAP0, GX_COLORNULL); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K0); cc(s, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO, GX_TEVREG0); ca(s, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, GX_TEVREG1); s++;
	order(s, GX_TEXCOORD5, GX_TEXMAP6, GX_COLORNULL); cc(s, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO, GX_TEVREG0, GX_CS_SCALE_2); keepA(s); s++;      /* weave, grain, scratches: half grey changes nothing */
	shadowSteps(s, GX_TEXCOORD2, GX_TEXCOORD3); s += 3;
	/* blood -> A0: (cloudy picture - 1 + blood) x 4, and what the corners say */
	order(s, GX_TEXCOORD4, GX_TEXMAP4, GX_COLORNULL); GX_SetTevKAlphaSel(s, GX_TEV_KASEL_K0_A); keepC(s); ca(s, GX_CA_KONST, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, GX_TEVREG0, GX_CS_SCALE_4, GX_TEV_SUB); s++;
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); GX_SetTevKAlphaSel(s, GX_TEV_KASEL_K3_A); keepC(s); ca(s, GX_CA_KONST, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_TEVREG0); s++;
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K2); GX_SetTevKAlphaSel(s, GX_TEV_KASEL_1_8); cc(s, GX_CC_C0, GX_CC_KONST, GX_CC_A0, GX_CC_ZERO, GX_TEVREG0); ca(s, GX_CA_KONST, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, GX_TEVPREV, GX_CS_SCALE_4, GX_TEV_SUB); s++;
	/* sun without its shadow, the rest of the light, times the paint */
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR1A1); cc(s, GX_CC_RASC, GX_CC_ZERO, GX_CC_APREV, GX_CC_ZERO); keepA(s); s++;
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0); cc(s, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, GX_TEVREG2); ca(s, GX_CA_ZERO, GX_CA_A1, GX_CA_RASA, GX_CA_ZERO); s++;
	GX_SetTevColorIn(s - 1, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC); GX_SetTevColorOp(s - 1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL); cc(s, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C0, GX_CC_ZERO, GX_TEVPREV, GX_CS_SCALE_2); keepA(s); s++;
	/* what the surface mirrors: a picture chosen by the normal, once as a factor and once as light on top */
	order(s, GX_TEXCOORD1, GX_TEXMAP1, GX_COLORNULL); cc(s, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, GX_TEVPREV, GX_CS_SCALE_2); keepA(s); s++;
	order(s, GX_TEXCOORD1, GX_TEXMAP1, GX_COLORNULL); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K3); cc(s, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV); keepA(s); s++;
	/* light on the edges; shine of wet blood */
	order(s, GX_TEXCOORD1, GX_TEXMAP5, GX_COLORNULL); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K1); cc(s, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV); keepA(s); s++;
	order(s, GX_TEXCOORD1, GX_TEXMAP5, GX_COLORNULL); GX_SetTevKAlphaSel(s, GX_TEV_KASEL_K2_A); cc(s, GX_CC_ZERO, GX_CC_TEXA, GX_CC_A0, GX_CC_CPREV); ca(s, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO); s++;
	order(s, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL); GX_SetTevKColorSel(s, GX_TEV_KCSEL_K1_A); cc(s, GX_CC_CPREV, GX_CC_ONE, GX_CC_KONST, GX_CC_ZERO); keepA(s); s++;
}
static bool backdrop, mirrored; static float mirrorK, rugW;                                                     /* the sky: no depth */
static void blend(int kind) { /* 0 solid, 1 with holes, 2 see-through, 3 light */
	if ((int)blendNow == kind) return;
	blendNow = kind; gfxBlend(kind == 2 ? B_ALPHA : kind == 3 ? B_ADD : B_NONE, kind < 2 && !backdrop, !backdrop);
	if (kind == 1) { GX_SetAlphaCompare(GX_GEQUAL, 110, GX_AOP_AND, GX_ALWAYS, 0); GX_SetZCompLoc(GX_FALSE); } else GX_SetZCompLoc(GX_TRUE);
}
/* the chip calls front what goes round like a clock, models go the other way */
static void sides(bool two) { int k = two ? GX_CULL_NONE : mirrored ? GX_CULL_BACK : GX_CULL_FRONT; if (cullNow != k) { cullNow = k; GX_SetCullMode(k); } }
static void forget() { fineNow = 0; now = L_NONE; twoNow = -1; blendNow = ~0u; cullNow = -1; matNow = -1; memset(mapNow, 0, sizeof mapNow); memset(konstNow, 0x5a, sizeof konstNow); }

/* ------------------------------------------------------------------ the list of a scene */
enum { NO_CAST = MD_NOSHADOW | MD_BAKED | MD_SKY };
struct Item { MeshId m; s16 flags; Xf x; V3 s; Paint c; float d; };
enum { ITEMS = 700 };
static Item *items; static int nItem; static bool collecting;
static struct { V3 right, up, dir, mid; float half; bool on; } sun;        /* what the shadow picture covers */
static const float HIGH = 1 / 2.56f;                                        /* heights in the shadow picture: 0 .. 2.56 m */
static void turnOf(const Item &t, M34 m) {
	M3 r = mat3(t.x.q); const V3 c[3] = {r.x * t.s.x, r.y * t.s.y, r.z * t.s.z};
	for (int i = 0; i < 3; i++) { m[0][i] = c[i].x; m[1][i] = c[i].y; m[2][i] = c[i].z; } m[0][3] = t.x.p.x; m[1][3] = t.x.p.y; m[2][3] = t.x.p.z;
}
static void mul(const M34 a, const M34 b, M34 o) { for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) o[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j] + (j == 3 ? a[i][3] : 0); }
static void arrays(const Mesh &m) {
	int st = stride(m); GX_SetArray(GX_VA_POS, m.v, st); GX_SetArray(GX_VA_NRM, m.v + 12, st); GX_SetArray(GX_VA_CLR0, m.v + 16, st); GX_SetArray(GX_VA_CLR1, m.v + 16, st); GX_SetArray(GX_VA_TEX0, m.v + 20, st);
	if (m.two) GX_SetArray(GX_VA_TEX1, m.v + 24, st);
}
static V3 middle(const Item &t, const Mesh &m, float &r) { r = m.rad * fmaxf(t.s.x, fmaxf(t.s.y, t.s.z)); return t.x.p + rot(t.x.q, v3(m.mid.x * t.s.x, m.mid.y * t.s.y, m.mid.z * t.s.z)); }
static bool fogBlack;
/* What light there is from all around. Fighters get at least so much, and greyer, that they can be read in every arena; furniture belongs to the walls */
static void surround(bool still) {
	if (roundNow == still) return;
	roundNow = still; V3 a = lightLow + lightSky * .28f;
	if (!still) { float l = fmaxf(.05f, (a.x * .3f + a.y * .55f + a.z * .15f)), want = fmaxf(l * 1.08f, .43f); a = a * (.6f * want / l) + v3(1.04f, 1, .96f) * (.4f * want); }
	GX_SetChanAmbColor(GX_COLOR0A0, colour(a * .5f));
}
static bool coarse;      /* what is drawn now is only a reflection */
static float awayFrom = 6.5f;      /* metres from the eye, from there on the coarse triangles are enough */
static int ease;
void sceneEase(int n) { ease = n; awayFrom = n > 1 ? 3 : n ? 4.5f : 6.5f; }
static void drawItem(const Item &t, bool glassy) {
	Mesh *m = get(t.m); if (!m) return;
	bool away = m->away && coarse; if (m->away && !coarse && !(t.flags & (MD_STILL | MD_BAKED))) { const V3 d = t.x.p + rot(t.x.q, m->mid) - camPos; away = dot(d, d) > awayFrom * awayFrom; }
	M34 w, mv; bool set = false; const Paint &c = t.c; bool gone = c.ghost > .003f, baked = t.flags & MD_BAKED;
	for (int k = 0; k < m->np; k++) {
		const Part &p = m->part[k]; Material &mt = mats[p.mat]; bool clear = (mt.flags & (MF_ALPHA | MF_ADD)) || gone; if (clear != glassy || !p.bytes) continue;
		if (!set) { /* where it stands */
			set = true; turnOf(t, w); mul(view, w, mv); GX_LoadPosMtxImm(mv, GX_PNMTX0); arrays(*m);
			M3 r = mat3(t.x.q); M34 n = {}; for (int i = 0; i < 3; i++) { n[i][0] = view[i][0] * r.x.x + view[i][1] * r.x.y + view[i][2] * r.x.z; n[i][1] = view[i][0] * r.y.x + view[i][1] * r.y.y + view[i][2] * r.y.z; n[i][2] = view[i][0] * r.z.x + view[i][1] * r.z.y + view[i][2] * r.z.z; }
			GX_LoadNrmMtxImm(n, GX_PNMTX0);
			M34 a = {}; for (int j = 0; j < 3; j++) { a[0][j] = n[0][j] * .485f; a[1][j] = -n[1][j] * .485f; } a[0][3] = a[1][3] = .5f; GX_LoadTexMtxImm(a, TM_CAP, GX_MTX2x4);
			for (int j = 0; j < 4; j++) { a[0][j] = w[1][j] * HIGH; a[1][j] = 0; } a[1][3] = .5f; GX_LoadTexMtxImm(a, TM_HIGH, GX_MTX2x4);
			float s = sun.on ? .5f / sun.half : 0; for (int j = 0; j < 4; j++) { a[0][j] = (sun.right.x * w[0][j] + sun.right.y * w[1][j] + sun.right.z * w[2][j]) * s; a[1][j] = -(sun.up.x * w[0][j] + sun.up.y * w[1][j] + sun.up.z * w[2][j]) * s; }
			a[0][3] += .5f - dot(sun.right, sun.mid) * s; a[1][3] += .5f + dot(sun.up, sun.mid) * s; GX_LoadTexMtxImm(a, TM_SHADOW, GX_MTX2x4);
			if (baked) { M34 b = {{.110f, .047f, .031f, 0}, {-.029f, .083f, .113f, 0}, {0, 0, 0, 0}}; GX_LoadTexMtxImm(b, TM_BROAD, GX_MTX2x4); }
		}
		Look_ l = mt.flags & (MF_EMIT | MF_ADD) ? L_EMIT : baked ? L_WORLD : t.flags & MD_CHEAP ? L_CHEAP : L_LIT; look(l, m->two);
		if (!mt.ready) ready(mt); else mt.seen = pictures;
		if (bool black = mt.flags & MF_ADD; black != fogBlack) { fogBlack = black; gfxFogBlack(black); }      /* light in the fog gets weaker, not the colour of the fog */
		if (l == L_LIT) surround(t.flags & MD_STILL);
		map(0, mt.t ? mt.t : &white); sides(mt.flags & (MF_TWO | MF_ADD)); const bool glass = mirrorK > 0 && t.flags & MD_FLOOR; if (glass) { gfxBlend(B_ALPHA, true, true); GX_SetZCompLoc(GX_TRUE); blendNow = ~0u; } else blend(mt.flags & MF_ADD ? 3 : clear ? 2 : mt.flags & MF_CUT ? 1 : 0);
		if (matNow != p.mat) { matNow = p.mat; static u8 rolls = 2; if ((mt.flags & MF_SCROLL) || rolls) { rolls = mt.flags & MF_SCROLL ? 2 : 0; float t0 = (gettime() / (TB_TIMER_CLOCK / 10) % 100000000) * 1e-4f; M34 a = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}}; if (rolls) { a[0][3] = fmodf(mt.su * t0, 1); a[1][3] = fmodf(mt.sv * t0, 1); } GX_LoadTexMtxImm(a, TM_UV, GX_MTX2x4); } }
		GXColor tint = {255, 255, 255, 255}; if (p.slot >= 0) { const Col &q = c.tint[(int)p.slot]; tint = {q.r, q.g, q.b, 255}; }
		tint.a = byte(1 - c.blood); u8 solid = byte((1 - c.ghost) * (glass ? 1 - mirrorK : 1));
		if (l == L_LIT) {
			map(6, mt.d ? mt.d : &grey); if (mt.d && fineNow != mt.ds) { fineNow = mt.ds; M34 a = {{fineNow, 0, 0, 0}, {0, fineNow, 0, 0}, {0, 0, 0, 0}}; GX_LoadTexMtxImm(a, TM_FINE, GX_MTX2x4); }
			map(1, mt.c ? mt.c : &grey); bool shiny = mt.flags & MF_SHINY; float lum = (lightSun.y + lightSky.y + lightLow.y) * .6f;
			V3 rim = lightRim * (mt.in == IN_OVER ? 0 : 1) + v3(1.6f, .55f, .1f) * c.burn + v3(c.edge.r, c.edge.g, c.edge.b) * (c.edge.a * (1.8f / 65025));
			if (shiny) { tint.r = tint.r * 184 >> 8; tint.g = tint.g * 184 >> 8; tint.b = tint.b * 186 >> 8; }      /* metal is darker than its picture: what it mirrors makes it bright */
			konst(0, tint); { GXColor q = colour(rim); q.a = byte(c.flash); konst(1, q); } konst(2, {98, 3, 7, solid}); u8 up = shiny && mt.c ? byte(.28f * lum) : 0; konst(3, {up, up, up, (u8)(mt.flags & (MF_ALPHA | MF_CUT) ? 0 : 255)});
		} else { map(1, l == L_WORLD && m->two && lightmap ? lightmap : &white); if (l == L_WORLD) map(4, broadTex && !backdrop ? broadTex : &grey); konst(0, tint); konst(2, {255, 255, 255, solid}); if (l == L_WORLD) konst(1, colour(shadowCol)); }
		if (glass && rugW > 0) { /* a carpet stays dull */
			M34 b = {{.25f / rugW, 0, 0, .5f}, {0, 0, 0, .5f}, {0, 0, 0, 0}}; GX_LoadTexMtxImm(b, TM_FINE, GX_MTX2x4); GX_SetNumTexGens(6); GX_SetTexCoordGen(GX_TEXCOORD5, GX_TG_MTX2x4, GX_TG_POS, TM_FINE); map(5, &rugTex);
			GX_SetNumTevStages(12); order(11, GX_TEXCOORD5, GX_TEXMAP5, GX_COLORNULL); keepC(11); ca(11, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV); now = L_NONE; fineNow = 0;
		}
		if (away) { if (m->away[k].bytes) { PROF((profLists++, profCorners += m->away[k].count)); GX_CallDispList(m->away[k].list, m->away[k].bytes); } }
		else { PROF((profLists++, profCorners += p.count)); GX_CallDispList(p.list, p.bytes); }
	}
}
static void backToPlain() { fogBlack = false; roundNow = -1; GX_SetZCompLoc(GX_TRUE); GX_SetCullMode(GX_CULL_NONE); gfxPlain(); gfxBlend(B_NONE, true); gfxFogAgain(); viewNow(); GX_LoadPosMtxImm(view, GX_PNMTX0); }
static void stainMatrix() { M34 a = {{2.3f, .6f, 1.7f, .1f}, {.5f, 2.6f, -1.4f, .3f}, {0, 0, 0, 0}}; GX_LoadTexMtxImm(a, TM_STAIN, GX_MTX2x4); }
void meshDrawScaled(MeshId id, const Xf &x, V3 s, const Paint &c, int flags) {
	Mesh *m = get(id); if (!m) return;
	if (collecting) { if (nItem < ITEMS) items[nItem++] = {id, (s16)flags, x, s, c, 0}; return; }
	Item t = {id, (s16)flags, x, s, c, 0}; float r; V3 mid = middle(t, *m, r); if (!inView(mid, r)) return;
	bool was = sun.on; sun.on = false; GXTexObj *st = shadowTex; shadowTex = &clear_;
	forget(); viewNow(); lightsLoad(); stainMatrix(); if (flags & MD_NOFOG) gfxFog(0, 0, {0, 0, 0, 0}, false);
	drawItem(t, false); drawItem(t, true); backToPlain(); sun.on = was; shadowTex = st;
}
void meshDraw(MeshId id, const Xf &x, const Paint &c, int flags) { meshDrawScaled(id, x, v3(1, 1, 1), c, flags); }

/* ------------------------------------------------------------------ the shadow picture */
static const int SHADOW = 512, SOFT = 512;
static u8 *shadowA, *shadowB; static GXTexObj texA, texB;
void sceneBegin() {
	if (!begun) meshInit();
	pictures++;
	if (!items) { items = (Item *)mem2New(ITEMS * sizeof(Item)); if (!items) return; }
	for (int i = 0; i < nTrash; i++) mem2Free(trash[i]);                     /* the last picture is finished */
	nTrash = 0; nItem = 0; collecting = true; shadowTex = &clear_; sun.on = false;
}
void sceneShadows() {
	collecting = false;
	/* the light looks at everybody who throws a shadow */
	V3 d = norm(lightDir); sun.dir = d; sun.right = norm(cross(v3(0, 1, 0), d)); sun.up = cross(d, sun.right);
	float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; int n = 0;
	for (int i = 0; i < nItem; i++) {
		Item &t = items[i]; if (t.flags & (NO_CAST | MD_STILL)) continue;
		Mesh *m = get(t.m); if (!m) continue;
		float r; V3 p = middle(t, *m, r); float x = dot(p, sun.right), y = dot(p, sun.up); if (p.y < -3 || fabsf(p.x) > 30 || fabsf(p.z) > 30) continue;
		x0 = fminf(x0, x - r); x1 = fmaxf(x1, x + r); y0 = fminf(y0, y - r); y1 = fmaxf(y1, y + r); n++;
	}
	if (!n || lightSun.x + lightSun.y + lightSun.z < .05f) return;
	float need = fmaxf(x1 - x0, y1 - y0) * .5f + .25f; static float half = 4; half = need > half ? need : fmaxf(need, half - .05f); half = clampf(half, 2.5f, 9);
	if (!shadowA) { shadowA = (u8 *)mem2New(SOFT * SOFT * 2); shadowB = (u8 *)mem2New(SOFT * SOFT * 2); if (!shadowA || !shadowB) return; DCFlushRange(shadowA, SOFT * SOFT * 2); DCFlushRange(shadowB, SOFT * SOFT * 2); GX_InitTexObj(&texA, shadowA, SOFT, SOFT, GX_TF_IA8, GX_CLAMP, GX_CLAMP, GX_FALSE); GX_InitTexObj(&texB, shadowB, SOFT, SOFT, GX_TF_IA8, GX_CLAMP, GX_CLAMP, GX_FALSE); GX_InitTexObjLOD(&texA, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1); GX_InitTexObjLOD(&texB, GX_LINEAR, GX_LINEAR, 0, 0, 0, GX_FALSE, GX_FALSE, GX_ANISO_1); }
	/* whole steps of the picture, or the edges would swim */
	float step = half * 2 / SOFT, cx = floorf((x0 + x1) * .5f / step) * step, cy = floorf((y0 + y1) * .5f / step) * step; sun.mid = sun.right * cx + sun.up * cy; sun.half = half; sun.on = true;
	M34 save; memcpy(save, view, sizeof save); V3 eye = sun.mid + d * 30; const V3 k[3] = {sun.right, sun.up, d};
	for (int i = 0; i < 3; i++) { view[i][0] = k[i].x; view[i][1] = k[i].y; view[i][2] = k[i].z; view[i][3] = -dot(k[i], eye); }
	Mtx44 pr; guOrtho(pr, half, -half, -half, half, 1, 60); GX_LoadProjectionMtx(pr, GX_ORTHOGRAPHIC); GX_SetViewport(0, 0, SHADOW, SHADOW, 0, 1); GX_SetScissor(0, 0, SHADOW, SHADOW);
	gfxFog(0, 0, {0, 0, 0, 0}, false); GX_SetCullMode(GX_CULL_NONE); gfxPlain(); gfxBlend(B_NONE, false, false);
	{ M34 id = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, -2}}; GX_LoadPosMtxImm(id, GX_PNMTX0); float h = half * 1.1f; quad(v3(-h, -h, 0), v3(h, -h, 0), v3(h, h, 0), v3(-h, h, 0), {0, 0, 0, 0}); }     /* nothing there yet */
	GX_SetScissor(2, 2, SHADOW - 4, SHADOW - 4);                             /* the rim stays empty: it goes on for ever */
	gfxFog(0, 0, {0, 0, 0, 0}, false); forget(); gfxBlend(B_NONE, true); GX_SetCullMode(GX_CULL_NONE);
	for (int i = 0; i < nItem; i++) {
		Item &t = items[i]; if (t.flags & NO_CAST) continue;
		Mesh *m = get(t.m); if (!m || t.c.ghost > .6f) continue;
		if (const V3 far = t.x.p - camPos; t.x.p.y < .2f && !(t.flags & MD_STILL) && dot(far, far) > 36) continue;      /* what lies on the ground far away */
		if (t.flags & MD_STILL) { float r; V3 p = middle(t, *m, r) - sun.mid; if (fabsf(dot(p, sun.right)) > half + r || fabsf(dot(p, sun.up)) > half + r) continue; }
		look(L_CAST, m->two); M34 w, mv; turnOf(t, w); mul(view, w, mv); GX_LoadPosMtxImm(mv, GX_PNMTX0); arrays(*m); M34 a = {}; for (int j = 0; j < 4; j++) a[0][j] = w[1][j] * HIGH; a[1][3] = .5f; GX_LoadTexMtxImm(a, TM_HIGH, GX_MTX2x4);
		for (int k = 0; k < m->np; k++) if (m->part[k].bytes && !(mats[m->part[k].mat].flags & (MF_ALPHA | MF_ADD))) { if (m->away) { if (m->away[k].bytes) { PROF((profLists++, profCorners += m->away[k].count)); GX_CallDispList(m->away[k].list, m->away[k].bytes); } } else { PROF((profLists++, profCorners += m->part[k].count)); GX_CallDispList(m->part[k].list, m->part[k].bytes); } }
	}
	memcpy(view, save, sizeof save);
	GX_SetScissor(0, 0, SHADOW, SHADOW); GX_SetCopyFilter(GX_FALSE, NULL, GX_FALSE, NULL);
	GX_SetCopyClear({0, 0, 0, 0}, 0xffffff); GX_SetTexCopySrc(0, 0, SHADOW, SHADOW); GX_SetTexCopyDst(SOFT, SOFT, GX_CTF_RG8, SOFT < SHADOW); GX_CopyTex(shadowA, GX_TRUE); GX_PixModeSync(); GX_InvalidateTexAll();
	/* once more over itself for a soft edge */
	gfxPlain(); guOrtho(pr, 0, SOFT, 0, SOFT, 0, 10); GX_LoadProjectionMtx(pr, GX_ORTHOGRAPHIC); GX_SetViewport(0, 0, SOFT, SOFT, 0, 1); GX_SetScissor(0, 0, SOFT, SOFT); M34 id = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, -1}}; GX_LoadPosMtxImm(id, GX_PNMTX0);
	GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT); GX_SetNumTexGens(4); GX_SetNumTevStages(4); swaps(); GX_LoadTexObj(&texA, GX_TEXMAP0); gfxBlend(B_NONE, false, false);
	GX_SetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_ALPHA, GX_CH_BLUE, GX_CH_ALPHA);
	for (int i = 0; i < 4; i++) {
		static const float o[4][2] = {{-1, -.35f}, {.35f, -1}, {1, .35f}, {-.35f, 1}}; float q = 1.5f / SOFT; M34 a = {{1, 0, 0, o[i][0] * q}, {0, 1, 0, o[i][1] * q}, {0, 0, 0, 0}}; GX_LoadTexMtxImm(a, GX_TEXMTX0 + i * 3, GX_MTX2x4);
		GX_SetTexCoordGen(GX_TEXCOORD0 + i, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0 + i * 3); order(i, GX_TEXCOORD0 + i, GX_TEXMAP0, GX_COLORNULL); GX_SetTevSwapMode(i, GX_TEV_SWAP0, GX_TEV_SWAP2); GX_SetTevKColorSel(i, GX_TEV_KCSEL_1_4); cc(i, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, i ? GX_CC_CPREV : GX_CC_ZERO); keepA(i);
	}
	GX_Begin(GX_QUADS, GX_VTXFMT1, 4);
	for (int k = 0; k < 4; k++) { float u = k == 1 || k == 2, v = k > 1; GX_Position3f32(u * SOFT, v * SOFT, 0); GX_Color1u32(0xffffffff); GX_TexCoord2f32(u, v); }
	GX_End(); gfxClearColour();
	GX_SetTexCopySrc(0, 0, SOFT, SOFT); GX_SetTexCopyDst(SOFT, SOFT, GX_CTF_RG8, GX_FALSE); GX_CopyTex(shadowB, GX_TRUE); GX_PixModeSync(); GX_InvalidateTexAll();
	for (int i = 0; i < 4; i++) GX_SetTevSwapMode(i, GX_TEV_SWAP0, GX_TEV_SWAP0);
	shadowTex = &texB; gfxAgain();
}
void sceneMarks(GXTexObj *t) {
	forget(); GX_ClearVtxDesc(); GX_SetVtxDesc(GX_VA_POS, GX_DIRECT); GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT); GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT); GX_LoadPosMtxImm(view, GX_PNMTX0);
	M34 a = {}; a[0][1] = HIGH; a[1][3] = .5f; GX_LoadTexMtxImm(a, TM_HIGH, GX_MTX2x4); float s = sun.on ? .5f / sun.half : 0;
	a[0][0] = sun.right.x * s; a[0][1] = sun.right.y * s; a[0][2] = sun.right.z * s; a[1][0] = -sun.up.x * s; a[1][1] = -sun.up.y * s; a[1][2] = -sun.up.z * s; a[0][3] = .5f - dot(sun.right, sun.mid) * s; a[1][3] = .5f + dot(sun.up, sun.mid) * s; GX_LoadTexMtxImm(a, TM_SHADOW, GX_MTX2x4);
	swaps(); for (int i = 0; i < 7; i++) { GX_SetTevDirect(i); GX_SetTevSwapMode(i, GX_TEV_SWAP0, GX_TEV_SWAP0); }
	GX_SetNumChans(1); GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE); GX_SetNumTexGens(3); GX_SetNumTevStages(6);
	GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY); GX_SetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_POS, TM_SHADOW); GX_SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_POS, TM_HIGH);
	map(0, t); map(2, shadowTex); map(3, &rampTex); shadowSteps(0, GX_TEXCOORD2, GX_TEXCOORD1); konst(1, colour(shadowCol));
	order(3, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL); keepC(3); ca(3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, GX_TEVPREV, GX_CS_SCALE_4);
	order(4, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); GX_SetTevKColorSel(4, GX_TEV_KCSEL_K1); cc(4, GX_CC_ONE, GX_CC_KONST, GX_CC_APREV, GX_CC_ZERO); ca(4, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
	order(5, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); cc(5, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASC, GX_CC_ZERO); keepA(5);
	gfxBlend(B_ALPHA, false); GX_SetCullMode(GX_CULL_NONE); now = L_MARK;
}
void sceneDraw(int side) {
	viewNow(); lightsLoad(); forget(); stainMatrix(); int hide = side ? MD_NOT1 : MD_NOT0; static s16 far_[ITEMS]; int n = 0;
	for (int i = 0; i < nItem; i++) if (items[i].flags & MD_SKY) { /* smaller and round the eye: the same picture, but in front of the far end */
		Item t = items[i]; const float k = .45f; t.x.p = lerp(camPos, t.x.p, k); t.s = t.s * k; gfxFog(0, 0, {0, 0, 0, 0}, false);
		backdrop = true; drawItem(t, false); drawItem(t, true); backdrop = false; blendNow = ~0u; gfxFogAgain();
	}
	if (mirrorK > 0) { /* a polished floor: everything once more, upside down below it; then the depth is wiped and the floor laid over it like glass */
		mirrored = coarse = true; for (int i = 0; i < 3; i++) view[i][1] = -view[i][1]; lightsLoad(); forget();
		for (int i = 0; i < nItem; i++) {
			const Item &t = items[i]; if (t.flags & (MD_ONLYSHADOW | MD_SKY | MD_CHEAP | MD_FLOOR)) continue;
			const bool thing = !(t.flags & (MD_STILL | MD_BAKED)); if (thing && ease) continue; Mesh *m = get(t.m); if (!m) continue;
			float r; V3 p = middle(t, *m, r); if (thing && p.y < .2f) continue;      /* what lies on the floor covers its own reflection */
			p.y = -p.y; if (inView(p, r)) drawItem(t, false);
		}
		mirrored = coarse = false; viewNow(); lightsLoad(); backToPlain();
		GX_SetColorUpdate(GX_FALSE); GX_SetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE); gfxFog(0, 0, {0, 0, 0, 0}, false);
		{ M34 id = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}}; GX_LoadPosMtxImm(id, GX_PNMTX0); const float z = -86, h = 300; quad(v3(-h, -h, z), v3(h, -h, z), v3(h, h, z), v3(-h, h, z), {0, 0, 0, 255}); GX_LoadPosMtxImm(view, GX_PNMTX0); }
		GX_SetColorUpdate(GX_TRUE); gfxBlend(B_NONE, true); gfxFogAgain(); lightsLoad(); forget(); stainMatrix();
	}
	for (int i = 0; i < nItem; i++) {
		Item &t = items[i]; t.d = -1; if (t.flags & (MD_ONLYSHADOW | MD_SKY | hide)) continue;
		Mesh *m = get(t.m); if (!m) continue;
		float r; V3 p = middle(t, *m, r); if (!inView(p, r)) continue;
		bool clear = t.c.ghost > .003f; for (int k = 0; k < m->np && !clear; k++) clear = mats[m->part[k].mat].flags & (MF_ALPHA | MF_ADD);
		drawItem(t, false); if (clear && n < ITEMS) { p -= camPos; t.d = dot(p, p); far_[n++] = i; }
	}
	fxShadeMarks(); forget();
	for (int i = 1; i < n; i++) for (int j = i; j && items[far_[j]].d > items[far_[j - 1]].d; j--) { s16 q = far_[j]; far_[j] = far_[j - 1]; far_[j - 1] = q; }     /* far ones first */
	for (int i = 0; i < n; i++) drawItem(items[far_[i]], true);
	backToPlain();
}
void sceneMirror(float k, float rug) { static float fade = 1; fade = clampf(fade + (ease > 1 ? -.02f : .02f), 0, 1); mirrorK = k * fade; rugW = rug; }
void sceneEnd() { collecting = false; nItem = 0; sun.on = false; shadowTex = &clear_; }
