/* Cutting a closed solid by a plane. Corners exactly on the plane count as the front side, so every triangle that is cut
 * has exactly two cut edges, and the cut edges of a closed solid always join up to closed rings. The rings are filled with
 * triangles (rings inside rings are holes, all shapes allowed), then painted: a dark edge, flesh, bone. */
#include "meshcut.h"
#include "assets.h"
#include <string.h>
#include <math.h>
enum { MAXV = 6000, MAXI = 18000, MAXC = 1500, MAXRING = 96, HASH = 8192 };
static Corner *outV[2]; static u16 *outI[2];                              /* in MEM2, made at the first cut */
static float dist[MAXV]; static u16 weld[MAXV]; static s16 moved[2][MAXV];
static s16 head[HASH], chain[MAXV > MAXI ? MAXV : MAXI];
struct Mid { u16 a, b; s16 next; V3 p; float t; }; static Mid mid[MAXC]; static int nMid;      /* where an edge is cut; a, b: welded corners, a < b */
struct Split { u16 a, b; s16 next, at[2]; }; static Split split[MAXC * 2]; static int nSplit;   /* the new corner of a real edge, on both sides */
struct Seg { u16 a, b; s16 next; u8 in, done; }; static Seg seg[MAXC * 2]; static int nSeg;     /* oriented as the edge of a lid that looks along n */
struct P2 { float x, y; };
static P2 flat[MAXC * 2];
struct Ring { int at, n; float area; s16 inside; u8 in, depth, tiny; }; static Ring ring[MAXRING]; static int nRing;
static u16 ringP[MAXC * 2];
struct Out { Geo *g; bool full; };
static Out out[2];

static int corner(int s, const Corner &v) { Geo &g = *out[s].g; if (g.nv >= MAXV) { out[s].full = true; return 0; } g.v[g.nv] = v; return g.nv++; }
static void face(int s, int a, int b, int c) { Geo &g = *out[s].g; if (g.ni + 3 > MAXI) { out[s].full = true; return; } g.i[g.ni++] = a; g.i[g.ni++] = b; g.i[g.ni++] = c; }
static void partBegin(int s, s16 mat, u8 in) { Geo &g = *out[s].g; if (g.np >= GEO_PARTS) { out[s].full = true; return; } g.part[g.np] = {mat, in, (u32)g.ni, 0}; }
static void partEnd(int s) { Geo &g = *out[s].g; if (g.np >= GEO_PARTS) return; GeoPart &p = g.part[g.np]; p.count = g.ni - p.first; if (p.count) g.np++; }
static u32 hashOf(u32 a, u32 b) { return (a * 2654435761u ^ b * 40503u * 977u) >> 7 & (HASH - 1); }
static int midOf(u16 i, u16 j, const Corner *v) {
	u16 a = weld[i], b = weld[j]; if (a > b) { u16 t = a; a = b; b = t; }
	u32 h = hashOf(a, b); for (int k = head[h]; k >= 0; k = mid[k].next) if (mid[k].a == a && mid[k].b == b) return k;
	if (nMid >= MAXC) return -1;
	float t = clampf(dist[a] / (dist[a] - dist[b]), 0, 1); V3 A = v[a].p, B = v[b].p;
	mid[nMid] = {a, b, head[h], v3(A.x + (B.x - A.x) * t, A.y + (B.y - A.y) * t, A.z + (B.z - A.z) * t), t}; return head[h] = nMid++;
}
static s16 splitHead[1024];
static int splitOf(int s, u16 i, u16 j, int m, const Corner *v, bool stain) {
	u16 a = i, b = j; if (a > b) { a = j; b = i; }
	u32 h = hashOf(a, b) & 1023; int k = splitHead[h]; for (; k >= 0; k = split[k].next) if (split[k].a == a && split[k].b == b) break;
	if (k < 0) { if (nSplit >= MAXC * 2) { out[s].full = true; return 0; } k = nSplit++; split[k] = {a, b, splitHead[h], {-1, -1}}; splitHead[h] = k; }
	if (split[k].at[s] >= 0) return split[k].at[s];
	const Corner &A = v[a], &B = v[b]; float t = weld[a] == mid[m].a ? mid[m].t : 1 - mid[m].t; Corner x; x.p = mid[m].p; x.pad = 0;
	for (int q = 0; q < 3; q++) x.n[q] = (s8)lrintf(A.n[q] + (B.n[q] - A.n[q]) * t);
	for (int q = 0; q < 4; q++) x.c[q] = (u8)lrintf(A.c[q] + (B.c[q] - A.c[q]) * t);
	if (stain) x.c[3] = 0;
	x.u = (s16)lrintf(A.u + (B.u - A.u) * t); x.v = (s16)lrintf(A.v + (B.v - A.v) * t);
	return split[k].at[s] = corner(s, x);
}

/* ---- filling rings */
static float cross2(P2 a, P2 b, P2 c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }
static bool same(P2 a, P2 b) { return a.x == b.x && a.y == b.y; }
static bool within(const Ring &r, P2 p) {
	bool in = false;
	for (int i = 0, j = r.n - 1; i < r.n; j = i++) { P2 a = flat[ringP[r.at + i]], b = flat[ringP[r.at + j]]; if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) in = !in; }
	return in;
}
static u16 poly[MAXC * 3]; static int nPoly; static u16 fill[MAXC * 9]; static int nFill;
/* the hole gets a way out: a seam from its rightmost corner to one it can see */
static void bridge(const Ring &h) {
	if (nPoly + h.n + 2 > MAXC * 3) return;
	int m = 0; for (int i = 1; i < h.n; i++) if (flat[ringP[h.at + i]].x > flat[ringP[h.at + m]].x) m = i;
	P2 M = flat[ringP[h.at + m]]; float best = 1e30f; int to = -1; P2 I = M;
	for (int i = 0; i < nPoly; i++) {
		P2 a = flat[poly[i]], b = flat[poly[(i + 1) % nPoly]]; if ((a.y > M.y) == (b.y > M.y) && a.y != M.y && b.y != M.y) continue;
		float x = fabsf(a.y - b.y) < 1e-12f ? fmaxf(a.x, b.x) : a.x + (b.x - a.x) * (M.y - a.y) / (b.y - a.y);
		if (x >= M.x && x < best) { best = x; I = {x, M.y}; to = a.x > b.x ? i : (i + 1) % nPoly; }
	}
	if (to < 0) { /* it is not inside after all: the nearest corner will do */
		for (int i = 0; i < nPoly; i++) { P2 a = flat[poly[i]]; float d = (a.x - M.x) * (a.x - M.x) + (a.y - M.y) * (a.y - M.y); if (d < best) { best = d; to = i; } }
	} else { /* another corner may stand in the way: take the one closest to the line */
		P2 P = flat[poly[to]]; float tan0 = 1e30f; int was = to;
		for (int i = 0; i < nPoly; i++) {
			P2 a = flat[poly[i]]; if (i == was || a.x < M.x) continue;
			P2 A = M, B = I, C = P; if (cross2(A, B, C) < 0) { B = P; C = I; }
			if (cross2(A, B, a) < 0 || cross2(B, C, a) < 0 || cross2(C, A, a) < 0) continue;
			float k = fabsf(a.y - M.y) / fmaxf(a.x - M.x, 1e-9f); if (k < tan0) { tan0 = k; to = i; }
		}
	}
	int add = h.n + 2; memmove(poly + to + 1 + add, poly + to + 1, (nPoly - to - 1) * sizeof poly[0]);
	for (int i = 0; i <= h.n; i++) poly[to + 1 + i] = ringP[h.at + (m + i) % h.n];
	poly[to + 1 + h.n + 1] = poly[to]; nPoly += add;
}
static void ears() {
	nFill = 0; int n = nPoly, at = 0, tried = 0;
	auto put = [&](int a, int b, int c) { if (nFill + 3 <= MAXC * 9) { fill[nFill++] = poly[a]; fill[nFill++] = poly[b]; fill[nFill++] = poly[c]; } };
	while (n > 3) {
		int i = at % n, a = (i + n - 1) % n, c = (i + 1) % n; P2 A = flat[poly[a]], B = flat[poly[i]], C = flat[poly[c]]; float k = cross2(A, B, C);
		bool ear = k > 0 || same(A, B) || same(B, C);
		if (k > 0) for (int j = 0; ear && j < n; j++) {
			if (j == a || j == i || j == c) continue;
			P2 q = flat[poly[j]]; if (same(q, A) || same(q, B) || same(q, C)) continue;
			if (cross2(A, B, q) >= 0 && cross2(B, C, q) >= 0 && cross2(C, A, q) >= 0) ear = false;
		}
		if (!ear && tried > n) { /* a knot (cut through something that goes through itself): take the flattest corner and go on */
			float best = 1e30f; for (int j = 0; j < n; j++) { float z = cross2(flat[poly[(j + n - 1) % n]], flat[poly[j]], flat[poly[(j + 1) % n]]); if (z < -1e-9f) z = 1 - z; if (z < best) { best = z; i = j; } }
			a = (i + n - 1) % n; c = (i + 1) % n; ear = true;
		}
		if (!ear) { at = i + 1; tried++; continue; }
		put(a, i, c); memmove(poly + i, poly + i + 1, (n - i - 1) * sizeof poly[0]); n--; tried = 0; at = i;
	}
	if (n == 3) put(0, 1, 2);
	nPoly = 0;
}

/* ---- the lids */
static V3 N, U, W, O;                                            /* the plane: direction, two sides, a point */
static const Col lidCol[INSIDES] = {{186, 40, 40, 255}, {170, 48, 44, 255}, {150, 154, 164, 255}, {212, 170, 114, 255}, {222, 186, 100, 255}, {236, 224, 196, 255}, {156, 150, 146, 255},
	{232, 52, 48, 255}, {250, 160, 44, 255}, {255, 246, 214, 255}, {226, 240, 160, 255}, {255, 168, 44, 255}, {255, 226, 120, 255}, {255, 255, 255, 255}};
/* fruit: the rind and its width, what lies in the middle and how many seeds */
static const struct { Col rind, core, seed; float w, hole; int seeds; } fruit[] = {{{206, 240, 160, 255}, {240, 80, 70, 255}, {44, 20, 20, 255}, .020f, 0, 11}, {{255, 200, 90, 255}, {196, 96, 20, 255}, {255, 240, 190, 255}, .030f, .5f, 9},
	{{255, 214, 170, 255}, {236, 214, 160, 255}, {90, 50, 30, 255}, .010f, .26f, 4}, {{120, 170, 60, 255}, {250, 252, 210, 255}, {0, 0, 0, 0}, .022f, .4f, 0}, {{255, 244, 214, 255}, {255, 240, 200, 255}, {0, 0, 0, 0}, .014f, .10f, -9}, {{216, 80, 40, 255}, {255, 226, 120, 255}, {214, 164, 60, 255}, .008f, 0, 7}};
static Corner lidVtx(int s, V3 p, Col c) {
	Corner x; V3 n = s ? N : -N; x.p = p; x.pad = 0; x.n[0] = (s8)lrintf(n.x * 64); x.n[1] = (s8)lrintf(n.y * 64); x.n[2] = (s8)lrintf(n.z * 64);
	x.c[0] = c.r; x.c[1] = c.g; x.c[2] = c.b; x.c[3] = 255; V3 d = p - O;
	x.u = (s16)clampf(dot(d, U) * 6 * 1024, -32000, 32000); x.v = (s16)clampf(dot(d, W) * 6 * 1024, -32000, 32000); return x;
}
static void lidTri(int s, int a, int b, int c) { if (s) face(s, a, b, c); else face(s, a, c, b); }
static void lids(const s16 lid[INSIDES], const Bone &bone) {
	for (int k = 0; k < INSIDES - 1; k++) for (int s = 0; s < 2; s++) {
		bool any = false; for (int r = 0; r < nRing; r++) any |= ring[r].in == k; if (!any) continue;
		partBegin(s, lid[k], k);
		for (int r = 0; r < nRing; r++) {
			Ring &R = ring[r]; if (R.in != k || (R.inside >= 0 && !R.tiny)) continue;
			nPoly = 0; for (int i = 0; i < R.n; i++) poly[nPoly++] = ringP[R.at + i];
			if (!R.tiny) { /* its holes, from right to left */
				bool used[MAXRING] = {};
				for (;;) { int best = -1; float far_ = -1e30f; for (int h = 0; h < nRing; h++) if (ring[h].inside == r && !used[h] && !ring[h].tiny) { float x = -1e30f; for (int i = 0; i < ring[h].n; i++) x = fmaxf(x, flat[ringP[ring[h].at + i]].x); if (x > far_) { far_ = x; best = h; } }
					if (best < 0) break;
					used[best] = true; bridge(ring[best]); }
			}
			ears(); int base = out[s].g->nv; static s16 to[MAXC * 2]; memset(to, -1, nMid * sizeof to[0]);
			for (int i = 0; i < nFill; i++) if (to[fill[i]] < 0) to[fill[i]] = corner(s, lidVtx(s, mid[fill[i]].p, lidCol[k]));
			(void)base; for (int i = 0; i < nFill; i += 3) lidTri(s, to[fill[i]], to[fill[i + 1]], to[fill[i + 2]]);
		}
		partEnd(s);
	}
	/* what is painted on top: flesh inside of cloth, dark edges, the bone */
	int bed = -1; P2 bp = {dot(bone.p - O, U), dot(bone.p - O, W)};
	if (bone.r > 0) for (int r = 0; r < nRing; r++) if (ring[r].in <= IN_CLOTH && ring[r].area > 0 && !ring[r].tiny && within(ring[r], bp) && (bed < 0 || ring[r].depth > ring[bed].depth)) bed = r;
	if (bone.r > 0 && bed < 0) for (int r = 0; r < nRing; r++) if (ring[r].in <= IN_CLOTH && !ring[r].tiny && ring[r].area > bone.r * bone.r * 4.5f && (bed < 0 || ring[r].area > ring[bed].area)) { /* near the end of the limb: in the middle of what is there */
		P2 c = {0, 0}; for (int i = 0; i < ring[r].n; i++) { c.x += flat[ringP[ring[r].at + i]].x; c.y += flat[ringP[ring[r].at + i]].y; } c.x /= ring[r].n; c.y /= ring[r].n; if (within(ring[r], c)) { bed = r; bp = c; }
	}
	for (int s = 0; s < 2; s++) {
		V3 up = (s ? N : -N) * .0006f; partBegin(s, lid[IN_OVER], IN_OVER);
		for (int r = 0; r < nRing; r++) {
			Ring &R = ring[r]; const bool pulp = R.in >= IN_MELON; if (R.tiny || R.area <= 0 || (R.in > IN_CLOTH && !pulp)) continue;
			P2 mid2 = {0, 0}; for (int i = 0; i < R.n; i++) { mid2.x += flat[ringP[R.at + i]].x; mid2.y += flat[ringP[R.at + i]].y; } mid2.x /= R.n; mid2.y /= R.n;
			V3 lift = up * (float)(R.depth * 2 + 1);
			if (R.depth) { /* this lid lies in the same plane as the one round it, so it is painted again a little higher */
				nPoly = 0; for (int i = 0; i < R.n; i++) poly[nPoly++] = ringP[R.at + i];
				ears(); static s16 to[MAXC * 2]; memset(to, -1, nMid * sizeof to[0]);
				for (int i = 0; i < nFill; i++) if (to[fill[i]] < 0) to[fill[i]] = corner(s, lidVtx(s, mid[fill[i]].p + lift - up * .5f, lidCol[R.in]));
				for (int i = 0; i < nFill; i += 3) lidTri(s, to[fill[i]], to[fill[i + 1]], to[fill[i + 2]]);
			}
			float w = fminf(pulp ? fruit[R.in - IN_MELON].w : .010f, sqrtf(R.area) * .16f); const Col rim = pulp ? fruit[R.in - IN_MELON].rind : Col{92, 12, 18, 255}, in = pulp ? rim : lidCol[R.in]; int first = -1, a0 = 0, a1 = 0, n = 0;
			for (int i = 0; i < R.n; i++) { /* a dark band along the edge, the corners are moved inwards */
				P2 a = flat[ringP[R.at + (i + R.n - 1) % R.n]], b = flat[ringP[R.at + i]], c = flat[ringP[R.at + (i + 1) % R.n]]; if (same(a, b)) continue;
				float ux = b.x - a.x, uy = b.y - a.y, vx = c.x - b.x, vy = c.y - b.y, lu = sqrtf(ux * ux + uy * uy), lv = sqrtf(vx * vx + vy * vy); if (lu < 1e-7f) continue;
				if (lv < 1e-7f) { vx = ux; vy = uy; lv = lu; }
				float nx = -uy / lu - vy / lv, ny = ux / lu + vx / lv, l = sqrtf(nx * nx + ny * ny); if (l < 1e-3f) { nx = mid2.x - b.x; ny = mid2.y - b.y; l = sqrtf(nx * nx + ny * ny) + 1e-9f; }
				float far_ = sqrtf((mid2.x - b.x) * (mid2.x - b.x) + (mid2.y - b.y) * (mid2.y - b.y)), k = fminf(w, far_ * .5f) / l;
				V3 p = mid[ringP[R.at + i]].p + lift, q = p + (U * nx + W * ny) * k; int c0 = corner(s, lidVtx(s, p, rim)), c1 = corner(s, lidVtx(s, q, in));
				if (first < 0) first = c0; else { lidTri(s, a0, c0, c1); lidTri(s, a0, c1, a1); }
				a0 = c0; a1 = c1; n++;
			}
			if (n > 2) { lidTri(s, a0, first, first + 1); lidTri(s, a0, first + 1, a1); }
			if (pulp && sqrtf(R.area) > .06f) { /* the core and a ring of seeds; seeds < 0: the walls of an orange */
				const auto &F = fruit[R.in - IN_MELON]; float rr = sqrtf(R.area / (float)M_PI); V3 m = O + U * mid2.x + W * mid2.y + lift + up;
				if (F.hole > 0) { int c0 = corner(s, lidVtx(s, m, F.core)), at = out[s].g->nv; for (int i = 0; i < 9; i++) { float a = i * .69813f, q = rr * F.hole * (1 + .13f * sinf(i * 4.1f)); corner(s, lidVtx(s, m + U * (cosf(a) * q) + W * (sinf(a) * q), F.core)); }
					for (int i = 0; i < 9; i++) lidTri(s, c0, at + i, at + (i + 1) % 9); }
				for (int i = 0; i < abs(F.seeds); i++) { float a = i * 6.2832f / abs(F.seeds) + .3f; V3 d = U * cosf(a) + W * sinf(a), e = U * -sinf(a) + W * cosf(a), c = m + up + d * (rr * (F.seeds < 0 ? .5f : .60f + .13f * (i % 2))); float l = F.seeds < 0 ? rr * .36f : fminf(.017f, rr * .13f), b = F.seeds < 0 ? .0028f : l * .5f; Col k = F.seeds < 0 ? F.rind : F.seed;
					int v0 = corner(s, lidVtx(s, c - d * l, k)), v1 = corner(s, lidVtx(s, c + e * b, k)), v2 = corner(s, lidVtx(s, c + d * l, k)), v3_ = corner(s, lidVtx(s, c - e * b, k)); lidTri(s, v0, v3_, v2); lidTri(s, v0, v2, v1); }
			}
			if (r == bed) for (int k = 0; k < 2; k++) { /* bone, and what is in it */
				float rr = bone.r * (k ? .48f : 1); rr = fminf(rr, sqrtf(R.area) * (k ? .16f : .34f)); Col c = k ? Col{150, 52, 44, 255} : Col{240, 228, 200, 255}, e = k ? Col{116, 30, 30, 255} : Col{214, 190, 156, 255}; V3 m = O + U * bp.x + W * bp.y + lift + up * (float)(k + 1);
				int c0 = corner(s, lidVtx(s, m, c)), at = out[s].g->nv; for (int i = 0; i < 9; i++) { float a = i * .69813f, q = rr * (1 + .10f * sinf(i * 4.1f)); corner(s, lidVtx(s, m + U * (cosf(a) * q) + W * (sinf(a) * q), e)); }
				for (int i = 0; i < 9; i++) lidTri(s, c0, at + i, at + (i + 1) % 9);
			}
		}
		partEnd(s);
	}
}

bool geoCut(const Geo &g, V3 p, V3 n, const Bone &bone, const s16 lid[INSIDES], Geo &front, Geo &back) {
	for (int k = 0; k < 2; k++) if ((!outV[k] && !(outV[k] = (Corner *)mem2New(MAXV * sizeof(Corner)))) || (!outI[k] && !(outI[k] = (u16 *)mem2New(MAXI * 2)))) return false;
	front = back = Geo{}; front.v = outV[0]; front.i = outI[0]; back.v = outV[1]; back.i = outI[1]; out[0] = {&front, false}; out[1] = {&back, false};
	if (g.nv > MAXV || g.ni > MAXI) return false;
	float l = sqrtf(dot(n, n)); if (!(l > 1e-6f)) return false;
	N = n * (1 / l); O = p; U = norm(cross(N, fabsf(N.y) < .8f ? v3(0, 1, 0) : v3(1, 0, 0))); W = cross(N, U);
	/* corners at the same place are one */
	memset(head, -1, sizeof head); nMid = nSplit = nSeg = nRing = 0;
	for (int i = 0; i < g.nv; i++) {
		const u32 *q = (const u32 *)&g.v[i].p; V3 z = g.v[i].p; (void)q; u32 b[3]; z.x += 0.f; z.y += 0.f; z.z += 0.f; memcpy(b, &z, 12); for (u32 &w : b) if (w == 0x80000000u) w = 0;
		u32 h = (b[0] * 73856093u ^ b[1] * 19349663u ^ b[2] * 83492791u); h = (h ^ h >> 15) & (HASH - 1); int k = head[h];
		for (; k >= 0; k = chain[k]) if (g.v[k].p.x == z.x && g.v[k].p.y == z.y && g.v[k].p.z == z.z) break;
		if (k < 0) { chain[i] = head[h]; head[h] = i; k = i; dist[i] = dot(z - O, N); } else dist[i] = dist[k];
		weld[i] = k;
	}
	memset(head, -1, sizeof head); memset(splitHead, -1, sizeof splitHead); memset(moved, -1, sizeof moved);
	for (int k = 0; k < g.np; k++) {
		const GeoPart &q = g.part[k]; bool soft = q.in <= IN_CLOTH;
		partBegin(0, q.mat, q.in); partBegin(1, q.mat, q.in);
		auto keep = [&](int s, u16 i) -> int {
			if (moved[s][i] >= 0) return moved[s][i];
			Corner v = g.v[i]; float d = fabsf(dist[i]); if (soft && d < .07f) v.c[3] = (u8)fminf(v.c[3], d * (255 / .07f));     /* the blood of the wound */
			return moved[s][i] = corner(s, v);
		};
		for (u32 t = q.first; t + 2 < q.first + q.count; t += 3) {
			u16 a = g.i[t], b = g.i[t + 1], c = g.i[t + 2]; bool A = dist[a] >= 0, B = dist[b] >= 0, C = dist[c] >= 0;
			if (A == B && B == C) { int s = A ? 0 : 1; int x = keep(s, a), y = keep(s, b), z = keep(s, c); face(s, x, y, z); continue; }
			if (A == B) { u16 t2 = c; c = b; b = a; a = t2; } else if (A == C) { u16 t2 = a; a = b; b = c; c = t2; }      /* now a is alone */
			bool up = dist[a] >= 0; int s = up ? 0 : 1, o = 1 - s, m0 = midOf(a, b, g.v), m1 = midOf(a, c, g.v); if (m0 < 0 || m1 < 0) return false;
			int x = splitOf(s, a, b, m0, g.v, soft), y = splitOf(s, a, c, m1, g.v, soft), z = keep(s, a); face(s, z, x, y);
			int x2 = splitOf(o, a, b, m0, g.v, soft), y2 = splitOf(o, a, c, m1, g.v, soft), b2 = keep(o, b), c2 = keep(o, c); face(o, x2, b2, c2); face(o, x2, c2, y2);
			if (q.in == IN_OVER || weld[b] == weld[c]) continue;
			if (nSeg >= MAXC * 2) return false;
			seg[nSeg] = up ? Seg{(u16)m0, (u16)m1, -1, q.in, 0} : Seg{(u16)m1, (u16)m0, -1, q.in, 0}; nSeg++;
		}
		partEnd(0); partEnd(1);
		memset(splitHead, -1, sizeof splitHead);                                /* corners are not shared between materials */
	}
	if (out[0].full || out[1].full) return false;
	if (!front.ni || !back.ni) return true;                                      /* nothing was cut */
	/* the rings */
	static s16 from[MAXC]; memset(from, -1, sizeof from);
	for (int i = 0; i < nMid; i++) { V3 d = mid[i].p - O; flat[i] = {dot(d, U), dot(d, W)}; }
	for (int i = nSeg - 1; i >= 0; i--) { seg[i].next = from[seg[i].a]; from[seg[i].a] = i; }
	int np = 0;
	for (int i = 0; i < nSeg; i++) {
		if (seg[i].done || nRing >= MAXRING) continue;
		Ring &r = ring[nRing]; r = {np, 0, 0, -1, 0, 0, 0}; int votes[INSIDES] = {}, at = i, start = seg[i].a; float len2[INSIDES] = {};
		while (at >= 0 && np < MAXC * 2) {
			Seg &q = seg[at]; q.done = 1; ringP[np++] = q.a; r.n++; votes[q.in]++; P2 x = flat[q.a], y = flat[q.b]; len2[q.in] += sqrtf((x.x - y.x) * (x.x - y.x) + (x.y - y.y) * (x.y - y.y)) + 1e-7f;
			if (q.b == start) break;
			int k = from[q.b]; while (k >= 0 && seg[k].done) k = seg[k].next;
			if (k < 0) { if (np < MAXC * 2) { ringP[np++] = q.b; r.n++; } break; }   /* an open solid: closed with a straight line */
			at = k;
		}
		if (r.n < 3) { np = r.at; continue; }
		for (int k = 1; k < INSIDES; k++) if (len2[k] > len2[r.in]) r.in = k;
		for (int k = 0; k < r.n; k++) { P2 a = flat[ringP[r.at + k]], b = flat[ringP[r.at + (k + 1) % r.n]]; r.area += (a.x * b.y - a.y * b.x) * .5f; }
		r.tiny = fabsf(r.area) < 2e-7f; nRing++;
	}
	if (nRing >= MAXRING) return false;
	for (int i = 0; i < nRing; i++) { /* a hole belongs to the smallest ring round it */
		Ring &h = ring[i]; if (h.tiny) continue;
		P2 q = flat[ringP[h.at]];
		if (h.area < 0) { int best = -1; for (int k = 0; k < nRing; k++) if (k != i && ring[k].area > 0 && !ring[k].tiny && ring[k].area > -h.area * .98f && within(ring[k], q) && (best < 0 || ring[k].area < ring[best].area)) best = k; h.inside = best; if (best < 0) h.tiny = 1; }
		else for (int k = 0; k < nRing; k++) if (k != i && ring[k].area > h.area && !ring[k].tiny && within(ring[k], q)) h.depth++;
	}
	for (int i = 0; i < nRing; i++) if (ring[i].inside >= 0) ring[i].in = ring[ring[i].inside].in;
	lids(lid, bone);
	return !out[0].full && !out[1].full;
}
