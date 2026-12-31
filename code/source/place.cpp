/* Bounds, walls, blocks and hazards of an arena, see place.h */
#include "place.h"
#include "body.h"
#include "fx.h"
#include <gccore.h>
#include <string.h>
Hazard hazards[12]; int hazardN; Place ground; float placeR; V3 placeMid, placeHeart;
static float clock_;
static bool ready_ = (placePlain(), true);

void placePlain(float r) {
	memset(&ground, 0, sizeof ground); hazardN = 0; ground.bound[ground.bounds++] = {true, 0, 0, r + .3f, 0, 0}; ground.margin = .5f;
	ground.gate[ground.gates++] = {v3(0, 0, -r), (float)M_PI}; ground.gate[ground.gates++] = {v3(0, 0, r), 0};
	ground.spawn[ground.spawns++] = {false, 0, 1.8f, 0}; ground.spawn[ground.spawns++] = {false, 1.1f, 1.8f, 0};
	placeReady(); placeR = r;
}
void placeReady() {
	float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
	for (int i = 0; i < ground.bounds; i++) {
		PlaceBound &b = ground.bound[i]; if (!b.round) { if (b.x > b.x1) { float t = b.x; b.x = b.x1; b.x1 = t; } if (b.z > b.z1) { float t = b.z; b.z = b.z1; b.z1 = t; } }
		x0 = fminf(x0, b.round ? b.x - b.r : b.x); x1 = fmaxf(x1, b.round ? b.x + b.r : b.x1); z0 = fminf(z0, b.round ? b.z - b.r : b.z); z1 = fmaxf(z1, b.round ? b.z + b.r : b.z1);
	}
	if (!ground.bounds) { placePlain(); return; }
	/* rooms, necks and dead ends of the long levels: two pieces must overlap by a metre, or nobody with shoulders gets from one into the other */
	auto area = [](const PlaceBound &b) { return (b.x1 - b.x) * (b.z1 - b.z); };
	if (ground.bounds > 8) for (int i = 0; i < ground.bounds; i++) for (int k = 0; k < ground.bounds; k++) {
		PlaceBound &a = ground.bound[i]; const PlaceBound &b = ground.bound[k]; if (i == k || a.round || b.round || area(a) > area(b)) continue;
		const float w = fminf(a.x1, b.x1) - fmaxf(a.x, b.x), d = fminf(a.z1, b.z1) - fmaxf(a.z, b.z); if (w <= 0 || d <= 0) continue;
		if (w < 1 && d >= w) { if (a.x < b.x) a.x1 += 1 - w; else a.x -= 1 - w; } else if (d < 1) { if (a.z < b.z) a.z1 += 1 - d; else a.z -= 1 - d; }
	}
	placeHeart = v3(0, 0, 0); placeMid = v3((x0 + x1) * .5f, 0, (z0 + z1) * .5f); placeR = fminf(x1 - x0, z1 - z0) * .5f - .3f;
}
/* the nearest point inside the bounds, r away from their edge; false: p is one already */
static bool inside(V3 &p, float r) {
	V3 best = p; float b0 = 1e9f;
	for (int i = 0; i < ground.bounds; i++) {
		const PlaceBound &b = ground.bound[i]; V3 q = p;
		if (b.round) { float x = p.x - b.x, z = p.z - b.z, d = sqrtf(x * x + z * z), most = fmaxf(b.r - r, .01f); if (d <= most) return false; q.x = b.x + x * most / d; q.z = b.z + z * most / d; }
		else { q.x = clampf(p.x, b.x + r, fmaxf(b.x + r, b.x1 - r)); q.z = clampf(p.z, b.z + r, fmaxf(b.z + r, b.z1 - r)); if (q.x == p.x && q.z == p.z) return false; }
		float d = (q.x - p.x) * (q.x - p.x) + (q.z - p.z) * (q.z - p.z); if (d < b0) { b0 = d; best = q; }
	}
	p = best; return true;
}
/* out of walls and blocks that reach higher than p */
static bool aside(V3 &p, float r, V3 *n = NULL) {
	bool any = false;
	auto from = [&](float x, float z, float most) { float dx = p.x - x, dz = p.z - z, d = dx * dx + dz * dz; if (d >= most * most) return; d = sqrtf(d); if (d < 1e-4f) { dx = 1; dz = 0; d = 1; } p.x = x + dx * most / d; p.z = z + dz * most / d; any = true; if (n) *n = v3(dx / d, 0, dz / d); };
	for (int i = 0; i < ground.blocks; i++) { const PlaceBlock &b = ground.block[i]; if (p.y < b.h) from(b.x, b.z, b.r + r); }
	for (int i = 0; i < ground.walls; i++) {
		const PlaceWall &w = ground.wall[i]; if (p.y >= w.h) continue;
		float ex = w.x1 - w.x0, ez = w.z1 - w.z0, t = clampf(((p.x - w.x0) * ex + (p.z - w.z0) * ez) / fmaxf(ex * ex + ez * ez, 1e-6f), 0, 1); from(w.x0 + ex * t, w.z0 + ez * t, r);
	}
	return any;
}
V3 placeClamp(V3 p, float r, bool *wall) {
	bool any = inside(p, r);
	if (ground.blocks || ground.walls) for (int k = 0; k < 3; k++) { V3 q = v3(p.x, 0, p.z); if (!aside(q, r)) break; p.x = q.x; p.z = q.z; any = true; if (!inside(p, r)) continue; }
	if (wall) *wall = any;
	return p;
}
bool placeIn(V3 p) { return !inside(p, -ground.margin); }
int placeHazard(V3 p, float r) {
	for (int i = 0; i < hazardN; i++) {
		const Hazard &h = hazards[i]; float c = cosf(h.yaw), s = sinf(h.yaw), x = p.x - h.at.x, z = p.z - h.at.z, u = x * c - z * s, v = x * s + z * c;
		if (h.kind == HZ_BLADE) u -= sinf(clock_ * 2.2f + h.phase) * h.x, u = fabsf(u) < .25f ? 0 : 99;
		if (fabsf(u) < h.x + r && fabsf(v) < h.z + r) return i;
	}
	return -1;
}
/* across walls and blocks, seen from above; t: where */
static bool across(V3 a, V3 b, float &t, V3 &n) {
	bool any = false; float dx = b.x - a.x, dz = b.z - a.z; auto low = [&](float u, float h) { return a.y + (b.y - a.y) * u < h; };
	for (int i = 0; i < ground.blocks; i++) {
		const PlaceBlock &k = ground.block[i]; float x = a.x - k.x, z = a.z - k.z, A = dx * dx + dz * dz, B = x * dx + z * dz, C = x * x + z * z - k.r * k.r, D = B * B - A * C;
		if (A < 1e-9f || D < 0 || C < 0) continue;
		float u = (-B - sqrtf(D)) / A; if (u < 0 || u > 1 || u >= t || !low(u, k.h)) continue;
		t = u; n = norm(v3(x + dx * u, 0, z + dz * u)); any = true;
	}
	for (int i = 0; i < ground.walls; i++) {
		const PlaceWall &w = ground.wall[i]; float ex = w.x1 - w.x0, ez = w.z1 - w.z0, den = dx * ez - dz * ex; if (fabsf(den) < 1e-9f) continue;
		float u = ((w.x0 - a.x) * ez - (w.z0 - a.z) * ex) / den, v = ((w.x0 - a.x) * dz - (w.z0 - a.z) * dx) / den; if (u < 0 || u > 1 || v < 0 || v > 1 || u >= t || !low(u, w.h)) continue;
		t = u; n = norm(v3(ez, 0, -ex)); if (n.x * dx + n.z * dz > 0) n = n * -1; any = true;
	}
	return any;
}
bool placeHit(V3 a, V3 b, float &t, V3 &n) {
	t = 1.0001f; bool any = across(a, b, t, n);
	if (V3 at, m; b.y < 4.5f && fxWall(a, b, at, m)) { V3 d = b - a; float u = dot(at - a, d) / fmaxf(dot(d, d), 1e-9f); if (u < t) { t = u; n = m; any = true; } }      /* the walls as they are seen (arena.cpp) */
	if (b.y < .02f && a.y >= .02f) { float u = clampf((a.y - .02f) / fmaxf(a.y - b.y, 1e-4f), 0, 1); if (u < t) { t = u; n = v3(0, 1, 0); return true; } }
	if (!any && b.y < 3.2f) { V3 q = b; if (inside(q, -ground.margin)) { t = 0; n = norm(v3(q.x - b.x, 0, q.z - b.z)); return true; } }
	return any;
}
bool placeFace(V3 a, V3 b, float &t, V3 &n) {
	t = 1.0001f; bool any = false; const float dx = b.x - a.x, dz = b.z - a.z;
	for (int i = 0; i < ground.walls; i++) {
		const PlaceWall &w = ground.wall[i]; float ex = w.x1 - w.x0, ez = w.z1 - w.z0, den = dx * ez - dz * ex; if (fabsf(den) < 1e-9f) continue;
		float u = ((w.x0 - a.x) * ez - (w.z0 - a.z) * ex) / den, v = ((w.x0 - a.x) * dz - (w.z0 - a.z) * dx) / den; if (u < 0 || u > 1 || v < 0 || v > 1 || u >= t || a.y + (b.y - a.y) * u >= w.h) continue;
		t = u; n = norm(v3(ez, 0, -ex)); if (n.x * dx + n.z * dz > 0) n = n * -1; any = true;
	}
	if (V3 at, m; b.y < 4.5f && fxWall(a, b, at, m) && fabsf(m.y) < .6f) {      /* what is seen; pillars are in it too, but those are round */
		bool round = false; for (int i = 0; i < ground.blocks && !round; i++) { const PlaceBlock &k = ground.block[i]; const float x = at.x - k.x, z = at.z - k.z; round = x * x + z * z < (k.r + .12f) * (k.r + .12f); }
		const V3 d = b - a; const float u = dot(at - a, d) / fmaxf(dot(d, d), 1e-9f); if (!round && u < t) { t = u; n = m; any = true; }
	}
	if (!any && b.y < 3.2f) { V3 q = b; if (inside(q, -ground.margin)) { t = 1; n = norm(v3(q.x - b.x, 0, q.z - b.z)); const float in = len(v3(q.x - b.x, 0, q.z - b.z)), way = -(dx * n.x + dz * n.z); if (way > 1e-4f) t = clampf(1 - in / way, 0, 1); any = true; } }
	return any;
}
bool placeSee(V3 a, V3 b) { float t = 1; V3 n; a.y = b.y = 1.2f; return !across(a, b, t, n); }
V3 placeSteer(V3 p, V3 dir, float r, float side) {
	const bool in = placeHazard(p, .1f) >= 0; if (in || (!hazardN && !ground.blocks && !ground.walls)) return dir;
	static const float turn[] = {0, .6f, -.6f, 1.2f, -1.2f, 1.9f, -1.9f}; float l = len(dir); if (l < .01f) return dir;
	for (float a : turn) {
		float c = cosf(a * side), s = sinf(a * side); V3 d = v3(dir.x * c + dir.z * s, 0, dir.z * c - dir.x * s), q = p + d * (.7f / l); bool wall; placeClamp(q, r * .9f, &wall);
		if (!wall && placeHazard(q, .25f) < 0) return d;
	}
	return placeHazard(p + dir * (.7f / l), .25f) >= 0 ? v3(0, 0, 0) : dir;
}
V3 placeWay(V3 a, V3 b) {
	const int n = ground.bounds; if (n < 2) return b;
	auto box = [](int i, float &x0, float &z0, float &x1, float &z1) { const PlaceBound &q = ground.bound[i]; if (q.round) { x0 = q.x - q.r * .7f; x1 = q.x + q.r * .7f; z0 = q.z - q.r * .7f; z1 = q.z + q.r * .7f; } else { x0 = q.x; z0 = q.z; x1 = q.x1; z1 = q.z1; } };
	u32 from = 0, to = 0; float x0, z0, x1, z1; for (int i = 0; i < n; i++) { box(i, x0, z0, x1, z1); if (a.x >= x0 && a.x <= x1 && a.z >= z0 && a.z <= z1) from |= 1u << i; if (b.x >= x0 && b.x <= x1 && b.z >= z0 && b.z <= z1) to |= 1u << i; }
	if (from & to || !from || !to) return b;
	/* backwards from where he wants to go, piece by piece, until one of those he stands in is reached */
	s8 next[32]; memset(next, -1, sizeof next); u8 row[32]; int head = 0, tail = 0; u32 seen = to; for (int i = 0; i < n; i++) if (to >> i & 1) row[tail++] = i;
	while (head < tail) {
		const int i = row[head++]; float X0, Z0, X1, Z1; box(i, X0, Z0, X1, Z1);
		for (int k = 0; k < n; k++) { if (seen >> k & 1) continue; box(k, x0, z0, x1, z1); const float l = fmaxf(x0, X0), r = fminf(x1, X1), u = fmaxf(z0, Z0), v = fminf(z1, Z1); if (r - l < .5f || v - u < .5f) continue;
			seen |= 1u << k; next[k] = i; row[tail++] = k; if (from >> k & 1) { const float m = fminf(.5f, fminf(r - l, v - u) * .5f); return v3(clampf(a.x, l + m, r - m), 0, clampf(a.z, u + m, v - m)); } }
	}
	return b;
}
int placeGates() { return ground.gates; }
V3 placeGate(int i, float &yaw) { const PlaceGate &g = ground.gate[i >= 0 && i < ground.gates ? i : 0]; yaw = g.yaw; return g.p; }
V3 placeStart(int slot, float &yaw) {
	int first = -1, n = slot == 1 ? 0 : 1; for (int i = 0; i < ground.spawns; i++) if (!ground.spawn[i].enemy) { const PlaceSpawn &s = ground.spawn[i]; if (first < 0) first = i; if (!n--) { yaw = s.yaw; return v3(s.x, 0, s.z); } }
	V3 p = placeMid; yaw = 0; if (first >= 0) { p = v3(ground.spawn[first].x, 0, ground.spawn[first].z); yaw = ground.spawn[first].yaw; }
	return slot == 1 ? p : placeClamp(p + v3(cosf(yaw), 0, -sinf(yaw)) * 1.1f, .4f);
}
void placeStep(float dt) { clock_ += dt; }
bool bodyFloor(V3 p) {
	for (int i = 0; i < hazardN; i++) if (hazards[i].kind == HZ_PIT) { const Hazard &h = hazards[i]; float c = cosf(h.yaw), s = sinf(h.yaw), x = p.x - h.at.x, z = p.z - h.at.z; if (fabsf(x * c - z * s) < h.x && fabsf(x * s + z * c) < h.z) return false; }
	return true;
}
/* the walls for loose bodies */
bool bodyWalls(Body &b) {
	V3 q = b.pos, n = v3(0, 0, 0);
	if (inside(q, -ground.margin)) n = norm(v3(q.x - b.pos.x, 0, q.z - b.pos.z));
	if (b.pos.y > -.1f && (ground.blocks || ground.walls)) { V3 k; if (aside(q, .10f, &k)) n = k; }
	if (n.x || n.z) { float vn = dot(b.v, n); if (vn < 0) b.v -= n * (vn * 1.4f); b.pos.x = q.x; b.pos.z = q.z; }
	return b.pos.y > -20;
}
