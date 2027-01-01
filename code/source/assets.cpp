/* The pack: finding, unpacking and keeping what the asset scripts made. */
#include "assets.h"
#include "inflate.h"
#include <malloc.h>
#include <string.h>
#include <stdio.h>
extern "C" const u8 assets_pak[];
/* The sounds are a pack of their own, together with the long levels of the story. It lies at the end of MEM2 (SND_AT in the Makefile) and sounds are played from there: no copy, and MEM1 has room.
 * In lastlimb.dol the loader puts it there. The Homebrew Channel takes nothing for MEM2 and no more than 20 MB, so on a real Wii the game reads sounds.pak from the card (savePack in save.cpp).
 * In the programs for the PC there is only the one pack with everything */
extern "C" __attribute__((weak)) const u8 assets_snd[], assets_snd_size[];     /* the second is a number, not a place */
static u32 rd32(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static u32 rd16(const u8 *p) { return p[0] << 8 | p[1]; }

/* ---- the pool in MEM2: blocks in a row, each knows its length and the one before; first fit, neighbours are joined when freed */
struct Block { u32 size, prev, used, pad[5]; };         /* size with this head, both in bytes */
static u8 *pool; static u32 poolSize, poolUsed;
static void poolInit() {
#ifdef GEKKO
	if ((u32)assets_snd > (u32)SYS_GetArena2Lo() && (u32)assets_snd < (u32)SYS_GetArena2Hi()) SYS_SetArena2Hi((void *)assets_snd);
	u32 lo = ((u32)SYS_GetArena2Lo() + 31) & ~31, hi = (u32)SYS_GetArena2Hi(), size = hi > lo ? hi - lo : 0;
	poolSize = (size > 36 * 1024 * 1024 ? 31 * 1024 * 1024 : size > 12 * 1024 * 1024 ? size - 6 * 1024 * 1024 : size / 2) & ~31;   /* the rest is for malloc and the radio */
	pool = (u8 *)lo; SYS_SetArena2Lo((void *)(lo + poolSize));
#else
	poolSize = 38 * 1024 * 1024; pool = (u8 *)memalign(32, poolSize);
#endif
#ifdef LL_DIRT     /* test: a real Wii does not begin with empty memory */
	memset(pool, 0xA5, poolSize); memset(SYS_GetArena1Lo(), 0xA5, (u32)SYS_GetArena1Hi() - (u32)SYS_GetArena1Lo()); memset(SYS_GetArena2Lo(), 0xA5, (u32)SYS_GetArena2Hi() - (u32)SYS_GetArena2Lo());
#ifdef LL_CARD
	memset((void *)assets_snd, 0xA5, (u32)assets_snd_size);
#endif
#endif
	Block *b = (Block *)pool; memset(b, 0, sizeof *b); b->size = poolSize;
}
static Block *after(Block *b) { u8 *n = (u8 *)b + b->size; return n < pool + poolSize ? (Block *)n : NULL; }
bool (*mem2Short)();
/* The upper end of the pool is kept for what belongs to one arena: when the next one comes there is one large piece again, and not a hundred small ones between pictures that stay.
 * Everything else goes there only when nothing below can be given back */
enum { KEEP = 6400 << 10 };
bool mem2High;
static void *takeHigh(u32 size) {
	Block *best = NULL; for (Block *b = (Block *)pool; b; b = after(b)) if (!b->used && b->size >= size) best = b;
	if (!best) return NULL;
	if (best->size >= size + sizeof(Block) + 32) {
		best->size -= size; Block *n = after(best); memset(n, 0, sizeof *n); n->size = size; n->prev = best->size; if (Block *m = after(n)) m->prev = size;
		best = n;
	}
	best->used = 0x4C4C4C4C; poolUsed += best->size; return best + 1;
}
static void *take(u32 size, bool anywhere = false) {
	size = ((size + 31) & ~31) + sizeof(Block); if (mem2High) return takeHigh(size);
	for (Block *b = (Block *)pool; b; b = after(b)) {
		if (b->used || b->size < size) continue;
		if (!anywhere && (u8 *)b + size > pool + poolSize - KEEP) break;
		if (b->size >= size + sizeof(Block) + 32) {
			Block *n = (Block *)((u8 *)b + size); memset(n, 0, sizeof *n); n->size = b->size - size; n->prev = size;
			if (Block *m = after(n)) m->prev = n->size;
			b->size = size;
		}
		b->used = 0x4C4C4C4C; poolUsed += b->size; return b + 1;
	}
	return NULL;
}
void *mem2New(u32 size) {
	if (!pool) assetsInit();
	do if (void *p = take(size)) return p; while (mem2Short && mem2Short());
	if (!mem2High) if (void *p = take(size, true)) return p;
	static int told; if (told++ < 5) SYS_Report("LL pool in MEM2 is full: %u bytes wanted, %u of %u used\n", (unsigned)size, (unsigned)poolUsed, (unsigned)poolSize);
	return NULL;
}
void mem2Free(void *p) {
	if (!p) return;
	Block *b = (Block *)p - 1; if (b->used != 0x4C4C4C4C) { SYS_Report("LL mem2Free: not a block\n"); return; }
	b->used = 0; poolUsed -= b->size;
	Block *n = after(b); if (n && !n->used) b->size += n->size;
	if (b->prev) { Block *q = (Block *)((u8 *)b - b->prev); if (!q->used) { q->size += b->size; b = q; } }
	if (Block *m = after(b)) m->prev = b->size;
}
u32 mem2Left() { return poolSize - poolUsed; }

/* ---- the index */
static u32 count, mainCount;                             /* of both packs, of the first one */
static const u8 *packOf(int i) { return i < (int)mainCount ? assets_pak : assets_snd; }
static const u8 *entry(int i) { return packOf(i) + 12 + (i < (int)mainCount ? i : i - mainCount) * 16; }
static const char *nameOf(int i) { return (const char *)packOf(i) + rd32(entry(i)); }
struct Kept { u8 *data; GXTexObj *tex; }; static Kept *kept;
void assetsInit() {
	if (kept) return;
	if (!pool) poolInit();
	if (memcmp(assets_pak, "LLPK", 4)) { SYS_Report("LL pack is broken\n"); kept = (Kept *)calloc(1, sizeof(Kept)); return; }
	count = mainCount = rd32(assets_pak + 4);
	kept = (Kept *)calloc(count + 1, sizeof(Kept));
	SYS_Report("LL pack: %u things, pool %u KB\n", (unsigned)mainCount, (unsigned)poolSize / 1024);
}
#ifdef GEKKO
u8 *assetsSpace(u32 &size) { size = (u32)assets_snd_size; return (u8 *)assets_snd; }
#endif
bool assetsSounds() {
	if (!kept) assetsInit();
	if (!assets_snd || count > mainCount) return true;
	if (memcmp(assets_snd, "LLPK", 4)) return false;
	const u32 n = rd32(assets_snd + 4); if (!n || n > 20000) return false;
	Kept *k = (Kept *)calloc(count + n + 1, sizeof(Kept)); if (!k) return false;
	memcpy(k, kept, count * sizeof(Kept)); free(kept); kept = k; count += n;
	SYS_Report("LL pack of the sounds: %u things\n", (unsigned)n); return true;
}
static int find(const char *name) {
	if (!kept) assetsInit();
	for (int k = 0; k < (count > mainCount ? 2 : 1); k++) {
		int a = k ? mainCount : 0, b = (int)(k ? count : mainCount) - 1;
		while (a <= b) { int m = (a + b) / 2, d = strcmp(name, nameOf(m)); if (!d) return m; if (d < 0) b = m - 1; else a = m + 1; }
	}
	return -1;
}
/* with or without its ending */
static int find(const char *name, const char *end) {
	int i = find(name); if (i >= 0) return i;
	char s[96]; snprintf(s, sizeof s, "%s%s", name, end); return find(s);
}
/* the names that were asked for in vain, so that each is reported only once */
static void missing(const char *name) {
	static u32 seen[128]; static int n; u32 h = 5381; for (const char *s = name; *s; s++) h = h * 33 ^ (u8)*s;
	for (int i = 0; i < n; i++) if (seen[i] == h) return;
	if (n < 128) { seen[n++] = h; SYS_Report("LL missing: %s\n", name); }
}
bool assetHas(const char *name) { return find(name) >= 0; }
static u8 *load(int i) {
	if (kept[i].data) return kept[i].data;
	const u8 *e = entry(i), *src = packOf(i) + rd32(e + 4); u32 packed = rd32(e + 8), raw = rd32(e + 12);
	if (i >= (int)mainCount && !strncmp(nameOf(i), "snd/", 4)) return (u8 *)src;           /* it is where it has to be */
	u8 *d = (u8 *)mem2New(raw + 1); if (!d) return NULL;
	if (packed == raw) memcpy(d, src, raw);
	else if (inflateRaw(src, packed, d, raw) != raw) { SYS_Report("LL broken: %s\n", nameOf(i)); mem2Free(d); return NULL; }
	d[raw] = 0; DCFlushRange(d, raw + 1); return kept[i].data = d;
}
const u8 *assetData(const char *name, u32 &size) {
	int i = find(name); size = 0; if (i < 0) { missing(name); return NULL; }
	const u8 *d = load(i); if (d) size = rd32(entry(i) + 12);
	return d;
}
const char *assetText(const char *name) { int i = find(name, ".txt"); const char *s = i < 0 ? NULL : (const char *)load(i); if (i < 0) missing(name); return s ? s : ""; }
GXTexObj *texFind(const char *name) {
	int i = find(name, ".tex"); if (i < 0) { missing(name); return NULL; }
	if (kept[i].tex) return kept[i].tex;
	const u8 *d = load(i); if (!d || memcmp(d, "LLTX", 4)) return NULL;
	GXTexObj *t = kept[i].tex = (GXTexObj *)calloc(1, sizeof(GXTexObj)); int levels = d[9], wrap = d[10] ? GX_REPEAT : GX_CLAMP;
	GX_InitTexObj(t, (void *)(d + 32), rd16(d + 4), rd16(d + 6), d[8], wrap, wrap, levels > 1 ? GX_TRUE : GX_FALSE);
	GX_InitTexObjLOD(t, levels > 1 ? GX_LIN_MIP_LIN : GX_LINEAR, GX_LINEAR, 0, levels - 1, -.25f, GX_FALSE, GX_TRUE, levels > 1 ? GX_ANISO_4 : GX_ANISO_1);
	return t;
}
const char *assetNext(const char *start, int &i) {
	if (!kept) assetsInit();
	int n = strlen(start);
	for (; i < (int)count; i++) if (!strncmp(nameOf(i), start, n)) return nameOf(i++);
	return NULL;
}
void assetDrop(const char *start) {
	int n = strlen(start); if (!kept) return;
	for (int i = 0; i < (int)count; i++) if (!strncmp(nameOf(i), start, n)) { mem2Free(kept[i].data); free(kept[i].tex); kept[i] = {NULL, NULL}; }
	GX_InvalidateTexAll();
}
