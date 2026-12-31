/* Arenas from the pack: reading their description, walls for the rules, drawing them with crowd, torches and sky. */
#include "arena.h"
#include "assets.h"
#include "fx.h"
#include "place.h"
#include "post.h"
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Arena arena; int arenaMood; Col arenaFog = {120, 90, 80, 255}; float fogNear = 14, fogFar = 60;
static MeshId land[8], sky; static int grounds, floorOf; static float polish;   /* floorOf: which of the land is the floor (bits); polish: how much it mirrors */ static GXTexObj *lightmap;
struct Seat { V3 p; float yaw, bright, phase; u8 kind; bool stand; Col skin, cloth, trim; }; enum { SEATS = 420 };
static Seat *seats; static MeshId people_[6]; static struct { V3 p, col; float r; } blaze[12]; static int nBlaze;      /* blaze: strong fires, for the people near them */
static void slabsFind();

/* ------------------------------------------------------------------ reading */
static int words(char *line, char *w[], int most) { int n = 0; char *save; for (char *q = strtok_r(line, " \t\r", &save); q && n < most; q = strtok_r(NULL, " \t\r", &save)) w[n++] = q; return n; }
static float roll(u32 &s) { s = s * 1664525u + 1013904223u; return (s >> 8 & 0xffff) / 65536.f; }
static void people(V3 a, V3 b, int n, float bright, u32 &seed, bool stand) {
	static const Col skin[4] = {{238, 190, 154, 255}, {204, 146, 108, 255}, {150, 100, 74, 255}, {246, 208, 178, 255}};
	static const Col cloth[10] = {{176, 58, 48, 255}, {204, 148, 62, 255}, {76, 110, 150, 255}, {110, 130, 74, 255}, {212, 190, 150, 255}, {128, 82, 118, 255}, {92, 70, 58, 255}, {66, 128, 128, 255}, {196, 96, 54, 255}, {150, 150, 160, 255}};
	static const Col hair[5] = {{70, 46, 34, 255}, {40, 32, 32, 255}, {150, 96, 52, 255}, {196, 160, 96, 255}, {150, 146, 144, 255}};
	for (int i = 0; i < n && arena.seats < SEATS; i++) {
		float t = (i + .5f + (roll(seed) - .5f) * .35f) / n; Seat &s = seats[arena.seats++]; s.p = lerp(a, b, t); s.p.y -= .02f;
		s.yaw = atan2f(-s.p.x, -s.p.z) + (roll(seed) - .5f) * .5f; s.bright = bright * (.86f + .28f * roll(seed)); s.phase = roll(seed) * 6.283f; s.kind = (int)(roll(seed) * 5.99f); s.stand = stand;
		auto dye = [&](Col c) { return Col{(u8)fminf(255, c.r * s.bright), (u8)fminf(255, c.g * s.bright), (u8)fminf(255, c.b * s.bright), 255}; };
		s.skin = dye(skin[(int)(roll(seed) * 3.99f)]); s.cloth = dye(cloth[(int)(roll(seed) * 9.99f)]); s.trim = dye(roll(seed) < .5f ? hair[(int)(roll(seed) * 4.99f)] : cloth[(int)(roll(seed) * 9.99f)]);
	}
}
/* the parts of the arena itself. Should one of them find no place it is asked for again while people fight: better late than a wall that is not there */
static char landName[8][48], skyName[48], lightName[48];
static MeshId part(const char *n) { mem2High = true; const MeshId m = meshFind(n); mem2High = false; return m; }
static void partsAgain() {
	static int wait, rest_ = 20; bool lacks = (sky < 0 && *skyName) || (!lightmap && *lightName); for (int i = 0; i < grounds; i++) lacks |= land[i] < 0; if (!lacks) { rest_ = 20; return; } if (++wait < rest_) return;
	wait = 0; if (rest_ < 600) rest_ *= 2; meshHard = true; for (int i = 0; i < grounds; i++) if (land[i] < 0) land[i] = part(landName[i]); if (sky < 0 && *skyName) sky = part(skyName); if (!lightmap && *lightName) { mem2High = true; lightmap = texFind(lightName); mem2High = false; }
	meshHard = false; SYS_Report("LL arena %s: read a missing part again\n", arena.name);
}
bool arenaLoad(const char *name) {
	char f[48]; snprintf(f, sizeof f, "arena/%s.txt", name); if (!assetHas(f)) { SYS_Report("LL no arena %s\n", name); return false; }
	if (!seats && !(seats = (Seat *)mem2New(SEATS * sizeof(Seat)))) return false;
	meshInit(); if (arena.name[0]) { meshDrop("arena/"); meshDrop("sky/"); }
	memset(&arena, 0, sizeof arena); memset(&ground, 0, sizeof ground); hazardN = 0; ground.margin = .6f; snprintf(arena.name, sizeof arena.name, "%s", name); grounds = nBlaze = floorOf = 0; *skyName = *lightName = 0; meshHard = true; polish = 0; sky = -1; lightmap = NULL;
	const u32 was = mem2Left(); const char *s = assetText(f); const float D = M_PI / 180; int air = -1; float airK = 1; V3 sunC = {.8f, .7f, .5f}, above = {.4f, .4f, .5f}, below = {.3f, .28f, .3f}, dir = {.4f, .8f, .4f}; u32 seed = 7; postGrade("", 0);
	while (*s) {
		char line[200], *w[14]; int n = 0; while (*s && *s != '\n') { if (n < 199) line[n++] = *s; s++; } if (*s) s++; line[n] = 0;
		if (line[0] == '#') continue;
		if (!strncmp(line, "title ", 6)) { snprintf(arena.title, sizeof arena.title, "%s", line + 6); continue; }
		int k = words(line, w, 14); if (!k) continue;
		float v[14] = {}; for (int i = 1; i < k; i++) v[i - 1] = strtof(w[i], NULL);
		#define IS(q) (!strcmp(w[0], q) && k > 1)
		#define ROOM(list, count) (count < (int)(sizeof(list) / sizeof(list[0])))
		if (IS("mesh")) { if (grounds < 8) { snprintf(landName[grounds], sizeof landName[0], "%s", w[1]); if ((land[grounds] = part(w[1])) < 0) SYS_Report("LL arena %s: %s is MISSING\n", name, w[1]); if (strstr(w[1], "_floor")) { floorOf |= 1 << grounds; polish = strstr(w[1], "throne") ? .30f : strstr(w[1], "crypt") ? .22f : strstr(w[1], "forge") ? .12f : 0; } grounds++; } }
		else if (IS("lightmap")) { mem2High = true; lightmap = texFind(w[1]); mem2High = false; snprintf(lightName, sizeof lightName, "%s", w[1]); if (!lightmap) SYS_Report("LL arena %s: %s is MISSING\n", name, w[1]); }
		else if (IS("sky")) { sky = part(w[1]); snprintf(skyName, sizeof skyName, "%s", w[1]); if (sky < 0) SYS_Report("LL arena %s: %s is MISSING\n", name, w[1]); }
		else if (IS("sun")) { dir = v3(v[0], v[1], v[2]); sunC = v3(v[3], v[4], v[5]); }
		else if (IS("above")) above = v3(v[0], v[1], v[2]);
		else if (IS("below")) below = v3(v[0], v[1], v[2]);
		else if (IS("fog")) { fogNear = v[0]; fogFar = v[1]; arenaFog = {(u8)clampf(v[2] * 255, 0, 255), (u8)clampf(v[3] * 255, 0, 255), (u8)clampf(v[4] * 255, 0, 255), 255}; }
		else if (IS("grade")) postGrade(w[1], k > 2 ? v[1] : 1);
		else if (IS("air")) { static const struct { const char *name; int kind; } a[] = {{"snow", P_SNOW}, {"ember", P_EMBER}, {"embers", P_EMBER}, {"leaf", P_LEAF}, {"leaves", P_LEAF}, {"mote", P_MOTE}, {"dust", P_MOTE}, {"mist", P_HAZE}, {"fireflies", P_FLY}}; for (auto &q : a) if (!strcmp(q.name, w[1])) air = q.kind; if (k > 2) airK = v[1]; }
		else if (IS("sound")) snprintf(arena.sound, sizeof arena.sound, "%s", w[1]);
		else if (IS("bound") && ROOM(ground.bound, ground.bounds)) { bool c = !strcmp(w[1], "circle"); ground.bound[ground.bounds++] = {c, v[1], v[2], v[3], v[3], v[4]}; }
		else if (IS("wall") && ROOM(ground.wall, ground.walls)) ground.wall[ground.walls++] = {v[0], v[1], v[2], v[3], k > 5 ? v[4] : 2};
		else if (IS("block") && ROOM(ground.block, ground.blocks)) ground.block[ground.blocks++] = {v[0], v[1], v[2], k > 4 ? v[3] : 3};
		else if (IS("spawn") && ROOM(ground.spawn, ground.spawns)) ground.spawn[ground.spawns++] = {!strcmp(w[1], "enemy"), v[1], v[2], v[3] * D + (float)M_PI};
		else if (IS("gate") && ROOM(ground.gate, ground.gates)) ground.gate[ground.gates++] = {v3(v[0], v[1], v[2]), v[3] * D + (float)M_PI};
		else if (IS("room") && ROOM(arena.room, arena.rooms)) arena.room[arena.rooms++] = {v[0], v[1], v[2], v[3]};
		else if (IS("door") && ROOM(arena.door, arena.doors)) arena.door[arena.doors++] = {v3(v[0], 0, v[1]), v[2] * D, v[3]};
		else if (IS("torch") && ROOM(arena.torch, arena.torches)) arena.torch[arena.torches++] = {v3(v[0], v[1], v[2]), k > 4 ? v[3] : 1};
		else if (IS("hazard") && hazardN < 12) { int kind = !strcmp(w[1], "spikes") ? HZ_SPIKES : !strcmp(w[1], "fire") ? HZ_FIRE : !strcmp(w[1], "pit") ? HZ_PIT : HZ_BLADE; float hx = k > 4 ? v[3] * .5f : .5f; hazards[hazardN] = {(u8)kind, v3(v[1], 0, v[2]), hx, k > 5 ? v[4] * .5f : hx, v[5] * D, hazardN * 1.7f}; hazardN++; }
		else if (IS("crowd")) people(v3(v[0], v[1], v[2]), v3(v[3], v[4], v[5]), (int)v[6], k > 8 ? v[7] : 1, seed, v[8] > 0);
		else if (IS("light") && nBlaze < 12) blaze[nBlaze++] = {v3(v[0], v[1], v[2]), v3(v[3], v[4], v[5]), v[6] > 0 ? v[6] : 4};
		else if (IS("view") && ROOM(arena.view, arena.views)) { ArenaView &q = arena.view[arena.views++]; snprintf(q.name, sizeof q.name, "%s", w[1]); q.eye = v3(v[1], v[2], v[3]); q.at = v3(v[4], v[5], v[6]); q.fov = v[7] > 10 ? v[7] : 50; }
		else if (IS("prop") && ROOM(arena.prop, arena.props)) {
			ArenaProp &p = arena.prop[arena.props]; p.mesh = meshFind(w[1]); if (p.mesh < 0) { SYS_Report("LL arena %s: %s is MISSING\n", name, w[1]); continue; }
			const char *b = strrchr(w[1], '/'); snprintf(p.name, sizeof p.name, "%s", b ? b + 1 : w[1]); p.x = {rotY(v[4] * D), v3(v[1], v[2], v[3])}; p.scale = v[5] > 0 ? v[5] : 1; p.gone = false;
			p.kind = k < 8 ? PROP_FREE : !strcmp(w[7], "solid") ? PROP_SOLID : !strcmp(w[7], "break") ? PROP_BREAK : !strcmp(w[7], "loose") ? PROP_LOOSE : PROP_FREE; arena.props++;
			if (p.kind == PROP_SOLID || p.kind == PROP_BREAK) { /* what stands in the way: long things become walls, others round blocks */
				V3 lo, hi; meshBounds(p.mesh, lo, hi); lo *= p.scale; hi *= p.scale; float x = (hi.x - lo.x) * .5f, z = (hi.z - lo.z) * .5f; V3 m = p.x.p + rot(p.x.q, v3((lo.x + hi.x) * .5f, 0, (lo.z + hi.z) * .5f));
				if (hi.y + p.x.p.y < .25f || lo.y + p.x.p.y > 2) continue;
				if (fmaxf(x, z) > 2.2f * fminf(x, z)) { V3 a = rot(p.x.q, x > z ? v3(x, 0, 0) : v3(0, 0, z)); if (ROOM(ground.wall, ground.walls)) ground.wall[ground.walls++] = {m.x - a.x, m.z - a.z, m.x + a.x, m.z + a.z, hi.y}; }
				else if (ROOM(ground.block, ground.blocks)) ground.block[ground.blocks++] = {m.x, m.z, (x + z) * .5f, hi.y};
			}
		}
	}
	assetDrop(f); if (!ground.bounds) placePlain(); placeReady();
	lightDir = norm(dir); lightSun = sunC; lightSky = above - below; lightLow = below;
	/* what is left of the light on the ground where the sun does not reach */
	auto rest = [&](float a, float s) { return clampf(a / fmaxf(a + s * lightDir.y, .05f), .25f, .9f); }; shadowCol = v3(rest(above.x, sunC.x), rest(above.y, sunC.y) * .84f, rest(above.z, sunC.z) * .94f);
	for (int i = 0; i < 6 && arena.seats; i++) { char p[24]; snprintf(p, sizeof p, "prop/spectator_%d", i); people_[i] = meshFind(p); }
	slabsFind(); meshHard = false; fxClear(); bool hot = false; for (int i = 0; i < hazardN; i++) hot |= hazards[i].kind == HZ_FIRE;
	if (air < 0) { air = hot ? P_EMBER : P_MOTE; airK = hot ? .5f : .7f; } fxAir(air, (int)(airK * (air == P_SNOW ? 260 : air == P_LEAF || air == P_FLY ? 45 : air == P_HAZE ? 50 : 80)));
	int a, b, t; meshStats(a, b, t);
	SYS_Report("LL arena %s: %d walls %d blocks %d props %d torches %d seats, %d models, needs %d KB, %u KB left in MEM2\n", name, ground.walls, ground.blocks, arena.props, arena.torches, arena.seats, a, (int)(was - mem2Left()) / 1024, (unsigned)mem2Left() / 1024); return true;
}
const char *arenaNext(int &i) {
	static char s[32]; const char *n; while ((n = assetNext("arena/", i))) { int l = strlen(n); if (l > 10 && !strcmp(n + l - 4, ".txt")) { snprintf(s, sizeof s, "%.*s", l - 10, n + 6); return s; } }
	return NULL;
}
void arenaInit() {
#ifdef LL_PLACE   /* test: this one of all arenas */
	int k = 0; const char *a = NULL; for (int i = 0; i <= LL_PLACE; i++) a = arenaNext(k); if (a && arenaLoad(a)) return;
#endif
	if (!arenaLoad("colosseum")) { int i = 0; if (const char *n = arenaNext(i)) arenaLoad(n); }
}
const ArenaView *arenaView(const char *name) { for (int i = 0; i < arena.views; i++) if (!strcmp(arena.view[i].name, name)) return &arena.view[i]; return NULL; }

/* ------------------------------------------------------------------ walls as they really are, for blood and things that stick */
struct Slab { V3 a, u, v, n; };                                            /* corner, two sides, direction */
enum { SLABS = 24000, CELLS = 32, ENTRIES = 60000 };
static Slab *slab; static u16 *entry, *cell; static int slabs, entries; static float gx, gz, gs;
static void slabAdd(V3 a, V3 b, V3 c, void *user) {
	const ArenaProp *p = (const ArenaProp *)user; if (p) for (V3 *q : {&a, &b, &c}) *q = p->x.p + rot(p->x.q, *q * p->scale);
	V3 n = cross(b - a, c - a); float l = len(n); if (l < (arena.rooms ? .03f : .004f) || fabsf(n.y) > .7f * l || slabs >= SLABS) return;
	const float x0 = fminf(a.x, fminf(b.x, c.x)), x1 = fmaxf(a.x, fmaxf(b.x, c.x)), z0 = fminf(a.z, fminf(b.z, c.z)), z1 = fmaxf(a.z, fmaxf(b.z, c.z));
	if (fminf(a.y, fminf(b.y, c.y)) > 4.2f || x1 < gx || z1 < gz || x0 > gx + gs * CELLS || z0 > gz + gs * CELLS) return;
	slab[slabs++] = {a, b - a, c - a, n * (1 / l)};
}
static void slabRange(const Slab &s, int &x0, int &x1, int &z0, int &z1) {
	V3 b = s.a + s.u, c = s.a + s.v; auto at = [](float v, float from) { return (int)clampf((v - from) / gs, 0, CELLS - 1); };
	x0 = at(fminf(s.a.x, fminf(b.x, c.x)), gx); x1 = at(fmaxf(s.a.x, fmaxf(b.x, c.x)), gx); z0 = at(fminf(s.a.z, fminf(b.z, c.z)), gz); z1 = at(fmaxf(s.a.z, fmaxf(b.z, c.z)), gz);
}
static void slabsFind() {
	slabs = entries = 0; if (!slab) { slab = (Slab *)mem2New(SLABS * sizeof(Slab)); entry = (u16 *)mem2New(ENTRIES * 2); cell = (u16 *)mem2New((CELLS * CELLS + 1) * 2); } if (!slab || !entry || !cell) return;
	float x0 = 99, x1 = -99, z0 = 99, z1 = -99; for (int i = 0; i < ground.bounds; i++) { const PlaceBound &b = ground.bound[i];
		x0 = fminf(x0, b.round ? b.x - b.r : fminf(b.x, b.x1)); x1 = fmaxf(x1, b.round ? b.x + b.r : fmaxf(b.x, b.x1)); z0 = fminf(z0, b.round ? b.z - b.r : fminf(b.z, b.z1)); z1 = fmaxf(z1, b.round ? b.z + b.r : fmaxf(b.z, b.z1)); }
	gs = (fmaxf(x1 - x0, z1 - z0) + 5) / CELLS; gx = (x0 + x1) * .5f - gs * CELLS / 2; gz = (z0 + z1) * .5f - gs * CELLS / 2;
	for (int i = 0; i < grounds; i++) meshEach(land[i], slabAdd, NULL);
	for (int i = 0; i < arena.props; i++) if (arena.prop[i].kind <= PROP_SOLID) meshEach(arena.prop[i].mesh, slabAdd, &arena.prop[i]);
	/* which of them touch each square: first how many, then their numbers */
	int a, b, c, d; memset(cell, 0, (CELLS * CELLS + 1) * 2);
	for (int i = 0; i < slabs; i++) { slabRange(slab[i], a, b, c, d); for (int z = c; z <= d; z++) for (int x = a; x <= b; x++) if (entries < ENTRIES) { cell[z * CELLS + x]++; entries++; } }
	int sum = 0; for (int i = 0; i <= CELLS * CELLS; i++) { sum += cell[i]; cell[i] = sum; }
	if (slabs >= SLABS || entries >= ENTRIES) SYS_Report("LL arena: too many wall triangles\n"); SYS_Report("LL arena walls: %d triangles in %d places\n", slabs, entries);
	int left = entries; for (int i = 0; i < slabs; i++) { slabRange(slab[i], a, b, c, d); for (int z = c; z <= d; z++) for (int x = a; x <= b; x++) if (left > 0) { left--; entry[--cell[z * CELLS + x]] = i; } }
}
bool fxWall(V3 a, V3 b, V3 &at, V3 &n) {
	if (!entries) return false;
	const V3 d = b - a; float best = 2; const int x0 = (int)clampf((fminf(a.x, b.x) - gx) / gs, 0, CELLS - 1), x1 = (int)clampf((fmaxf(a.x, b.x) - gx) / gs, 0, CELLS - 1), z0 = (int)clampf((fminf(a.z, b.z) - gz) / gs, 0, CELLS - 1), z1 = (int)clampf((fmaxf(a.z, b.z) - gz) / gs, 0, CELLS - 1);
	for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) for (int k = cell[z * CELLS + x]; k < cell[z * CELLS + x + 1]; k++) {
		const Slab &s = slab[entry[k]]; float vn = dot(d, s.n); if (vn > -1e-6f && vn < 1e-6f) continue;
		float t = dot(s.a - a, s.n) / vn; if (t < 0 || t > 1 || t >= best) continue;
		V3 q = a + d * t - s.a; float uu = dot(s.u, s.u), uv = dot(s.u, s.v), vv = dot(s.v, s.v), qu = dot(q, s.u), qv = dot(q, s.v), det = uu * vv - uv * uv; if (det < 1e-10f) continue;
		float e = (vv * qu - uv * qv) / det, f = (uu * qv - uv * qu) / det; if (e < -.001f || f < -.001f || e + f > 1.001f) continue;
		best = t; n = vn < 0 ? s.n : s.n * -1; at = a + d * t;
	}
	return best <= 1;
}

/* the camera keeps clear of what is seen, not of where people can walk: over a railing or into the last row there is room */
static float sight(V3 a, V3 b, float room) { V3 at, n; const float l = len(b - a); return l > .01f && fxWall(a, b + (b - a) * (room / l), at, n) ? clampf((len(at - a) - room) / l, 0, 1) : 1; }
static const float BEYOND = 1.1f;
float arenaRoom(V3 from, V3 to) {
	const V3 d = to - from, s = norm(v3(-d.z, 0, d.x)) * .16f; V3 q = placeClamp(to, 0); q.y = to.y; float k = 1, over = len(q - to), all = len(v3(d.x, 0, d.z)); if (all < .05f) return 1;
	if (over > BEYOND) k = clampf(1 - (over - BEYOND) / all, 0, 1);
	const V3 head = v3(from.x, clampf(from.y > .7f ? from.y : 1.35f, .7f, fminf(1.6f, fmaxf(.7f, to.y))), from.z), high = v3(from.x, to.y, from.z);
	k = fminf(k, sight(high, to, .26f)); k = fminf(k, sight(head, lerp(high, to, k), .20f)); for (int i = -1; i <= 1; i += 2) k = fminf(k, k * sight(high + s * i, lerp(high, to, k) + s * i, .12f)); return k;
}
V3 arenaEye(V3 from, V3 to) {
	if (entries) { V3 a = from; a.y = to.y; return lerp(a, to, arenaRoom(from, to)); }
	V3 p = placeClamp(to, .22f), n; p.y = from.y = to.y; float t; return placeHit(from, p, t, n) ? lerp(from, p, fmaxf(0, t - .08f)) : p;
}

/* ------------------------------------------------------------------ drawing */
void arenaDraw(float t, float excite) {
	partsAgain();
	const Xf here = {QID, {0, 0, 0}}; sceneLightmap(lightmap); sceneMirror(polish, strcmp(arena.name, "throne") ? 0 : 1.47f);
	if (sky >= 0) meshDraw(sky, here, PLAIN, MD_SKY);
	for (int i = 0; i < grounds; i++) if (land[i] >= 0) meshDraw(land[i], here, PLAIN, MD_BAKED | (floorOf & 1 << i ? MD_FLOOR : 0));
	for (int i = 0; i < arena.props; i++) if (!arena.prop[i].gone) { const ArenaProp &p = arena.prop[i]; meshDrawScaled(p.mesh, p.x, v3(p.scale, p.scale, p.scale), PLAIN, MD_STILL); }
	/* the crowd: nobody sits quite still, and when something happens they are on their feet */
	float up = clampf(excite, 0, 1);
	for (int i = 0; i < arena.seats; i++) {
		const Seat &s = seats[i]; float keen = clampf(up * 1.5f - .45f * (.5f + .5f * sinf(s.phase * 7)), 0, 1), w = t * (1.7f + 6.5f * keen) + s.phase * 3; int kind = keen > .35f || s.stand ? 3 + s.kind % 3 : s.kind % 3;
		if (people_[kind] < 0) continue;
		V3 p = s.p; p.y += keen * .12f * fabsf(sinf(w)); if (kind < 3) p.y += .43f;
		Paint c = PLAIN; c.tint[T_SKIN] = s.skin; c.tint[T_CLOTH] = s.cloth; c.tint[T_TRIM] = c.tint[T_HAIR] = s.trim;
		meshDraw(people_[kind], {rotY(s.yaw + .06f * sinf(w * .6f)) * rotZ((.03f + .06f * keen) * sinf(w)), p}, c, MD_NOSHADOW | MD_CHEAP);
	}
}
void arenaStep(float dt, float excite) {
	(void)excite; static float clock; clock += dt; for (int i = 0; i < nBlaze; i++) lightAdd(blaze[i].p, blaze[i].r, blaze[i].col * (.93f + .07f * sinf(clock * 9 + i)), true);
	for (int i = 0; i < arena.torches; i++) {
		const ArenaTorch &q = arena.torch[i]; float f = .82f + .18f * sinf(clock * 11 + i * 2.1f) * sinf(clock * 7.3f + i * 5) + .06f * rnd2();
		fxFlame(q.p, .16f * q.size, dt); lightAdd(q.p + v3(0, .2f, 0), 3.4f * q.size, v3(1.05f, .52f, .18f) * f);
	}
}
