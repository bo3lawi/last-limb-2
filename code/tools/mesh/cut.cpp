/* Tests source/meshcut.cpp on the PC: thousands of random cuts through closed solids, and the pieces cut again.
 * Checks that every piece is closed (each edge is met by one going the other way) and that the volumes add up.
 * cut [seed] [cuts] [files.mesh ...] */
#include "../../source/meshcut.h"
#include <map>
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void *mem2New(unsigned size) { return malloc(size); }
struct Solid { std::vector<Corner> v; std::vector<u16> i; std::vector<GeoPart> p; std::string name; };
static std::mt19937 R; static float rf(float a, float b) { return a + (b - a) * (R() % 1000000) / 1e6f; }
static Geo geo(Solid &s) { Geo g = {}; g.v = s.v.data(); g.i = s.i.data(); g.nv = s.v.size(); g.ni = s.i.size(); g.np = s.p.size(); for (int k = 0; k < g.np; k++) g.part[k] = s.p[k]; return g; }
static Solid keep(const Geo &g, const std::string &n) { Solid s; s.v.assign(g.v, g.v + g.nv); s.i.assign(g.i, g.i + g.ni); s.p.assign(g.part, g.part + g.np); s.name = n; return s; }
static double volume(const Geo &g) { double q = 0; for (int k = 0; k < g.np; k++) if (g.part[k].in != IN_OVER) for (u32 t = g.part[k].first; t < g.part[k].first + g.part[k].count; t += 3) { V3 a = g.v[g.i[t]].p, b = g.v[g.i[t + 1]].p, c = g.v[g.i[t + 2]].p; q += ((double)a.x * ((double)b.y * c.z - (double)b.z * c.y) + (double)a.y * ((double)b.z * c.x - (double)b.x * c.z) + (double)a.z * ((double)b.x * c.y - (double)b.y * c.x)) / 6; } return q; }
struct K { float x, y, z; bool operator<(const K &o) const { return x != o.x ? x < o.x : y != o.y ? y < o.y : z < o.z; } };
static int open(const Geo &g) {
	std::map<std::pair<K, K>, int> e; auto k = [](V3 p) { return K{p.x + 0.f, p.y + 0.f, p.z + 0.f}; };
	for (int q = 0; q < g.np; q++) if (g.part[q].in != IN_OVER) for (u32 t = g.part[q].first; t < g.part[q].first + g.part[q].count; t += 3) for (int j = 0; j < 3; j++) {
		K a = k(g.v[g.i[t + j]].p), b = k(g.v[g.i[t + (j + 1) % 3]].p); if (!(a < b) && !(b < a)) continue;
		if (a < b) e[{a, b}]++; else e[{b, a}]--;
	}
	int n = 0; for (auto &x : e) n += x.second != 0; return n;
}
/* a lid that folds over itself would show: how much more area its triangles have than it covers */
static double folded(const Geo &g, V3 n) { double q = 0, w = 0; n = norm(n); for (int k = 0; k < g.np; k++) if (g.part[k].in != IN_OVER && g.part[k].mat >= 10) for (u32 t = g.part[k].first; t < g.part[k].first + g.part[k].count; t += 3) { V3 a = g.v[g.i[t]].p, b = g.v[g.i[t + 1]].p, c = g.v[g.i[t + 2]].p; double x = dot(cross(b - a, c - a), n) * .5; q += x; w += fabs(x); } return w - fabs(q); }
static u16 add(Solid &s, V3 p) { Corner v = {}; v.p = p; v.n[1] = 64; v.c[0] = v.c[1] = v.c[2] = v.c[3] = 255; s.v.push_back(v); return s.v.size() - 1; }
static void tri(Solid &s, int a, int b, int c) { s.i.push_back(a); s.i.push_back(b); s.i.push_back(c); }
/* a surface that closes in both directions: ball (caps), ring; rough: bumps */
static void ball(Solid &s, V3 c, V3 r, int n, int m, float rough, bool inside) {
	u32 f = s.i.size(); int b = s.v.size(); std::vector<float> k; for (int i = 0; i < (m + 1) * n; i++) k.push_back(1 + rf(-rough, rough));
	for (int j = 1; j < m; j++) for (int i = 0; i < n; i++) { float a = i * 2 * M_PI / n, e = j * M_PI / m, q = k[j * n + i]; add(s, c + v3(sinf(a) * sinf(e) * r.x * q, cosf(e) * r.y * q, cosf(a) * sinf(e) * r.z * q)); }
	int t = add(s, c + v3(0, r.y, 0)), u = add(s, c - v3(0, r.y, 0)); auto T = [&](int x, int y, int z) { inside ? tri(s, x, z, y) : tri(s, x, y, z); };
	for (int i = 0; i < n; i++) { int q = (i + 1) % n; T(t, b + i, b + q); T(u, b + (m - 2) * n + q, b + (m - 2) * n + i); for (int j = 0; j + 1 < m - 1; j++) { T(b + j * n + i, b + (j + 1) * n + i, b + (j + 1) * n + q); T(b + j * n + i, b + (j + 1) * n + q, b + j * n + q); } }
	s.p.push_back({1, IN_FLESH, f, (u32)s.i.size() - f});
}
static void ringS(Solid &s, V3 c, float R0, float r, int n, int m) {
	u32 f = s.i.size(); int b = s.v.size(); for (int i = 0; i < n; i++) for (int j = 0; j < m; j++) { float a = i * 2 * M_PI / n, e = j * 2 * M_PI / m, q = R0 + cosf(e) * r; add(s, c + v3(sinf(a) * q, sinf(e) * r, cosf(a) * q)); }
	for (int i = 0; i < n; i++) for (int j = 0; j < m; j++) { int x = b + i * m + j, y = b + (i + 1) % n * m + j, z = b + (i + 1) % n * m + (j + 1) % m, w = b + i * m + (j + 1) % m; tri(s, x, y, z); tri(s, x, z, w); }
	s.p.push_back({2, IN_CLOTH, f, (u32)s.i.size() - f});
}
static void starS(Solid &s, V3 c, float r, float h, int n) { /* a prism with points, seamed at whole coordinates so that cuts often go exactly through corners */
	u32 f = s.i.size(); int b = s.v.size(); for (int k = 0; k < 2; k++) for (int i = 0; i < n * 2; i++) { float a = i * M_PI / n, q = i & 1 ? r * .4f : r; add(s, c + v3(roundf(sinf(a) * q * 64) / 64, k ? h : 0, roundf(cosf(a) * q * 64) / 64)); }
	int l = add(s, c), t = add(s, c + v3(0, h, 0)), m = n * 2; for (int i = 0; i < m; i++) { int q = (i + 1) % m; tri(s, b + i, b + q, b + m + q); tri(s, b + i, b + m + q, b + m + i); tri(s, t, b + m + i, b + m + q); tri(s, l, b + q, b + i); }
	s.p.push_back({3, IN_STEEL, f, (u32)s.i.size() - f});
}
static u32 r32(const u8 *p) { return p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; } static u16 r16(const u8 *p) { return p[0] << 8 | p[1]; } static float rfl(const u8 *p) { u32 x = r32(p); float f; memcpy(&f, &x, 4); return f; }
static bool loadFile(Solid &s, const char *name) {
	FILE *f = fopen(name, "rb"); if (!f) return false; std::vector<u8> d(8 << 20); size_t n = fread(d.data(), 1, d.size(), f); fclose(f); if (n < 40 || memcmp(d.data(), "LLM2", 4)) return false;
	int nv = r16(&d[4]), np = r16(&d[6]), ni = r32(&d[8]), st = r32(&d[12]) & 1 ? 28 : 24; const u8 *q = &d[40]; s.name = name;
	for (int k = 0; k < np && k < GEO_PARTS; k++, q += 32) s.p.push_back({(s16)k, IN_FLESH, r32(q + 24), r32(q + 28)});
	for (int k = 0; k < nv; k++, q += st) { Corner v = {}; v.p = v3(rfl(q), rfl(q + 4), rfl(q + 8)); memcpy(v.n, q + 12, 3); memcpy(v.c, q + 16, 4); v.u = r16(q + 20); v.v = r16(q + 22); s.v.push_back(v); }
	for (int k = 0; k < ni; k++, q += 2) s.i.push_back(r16(q)); return true;
}
int main(int c, char **a) {
	int seed = c > 1 ? atoi(a[1]) : 1, cuts = c > 2 ? atoi(a[2]) : 4000; R.seed(seed); std::vector<Solid> files;
	for (int i = 3; i < c; i++) { Solid s; if (!loadFile(s, a[i])) { printf("cannot read %s\n", a[i]); continue; } int o = open(geo(s)); if (o) printf("%-60s is not closed: %d open edges\n", a[i], o); files.push_back(s); }
	s16 lid[INSIDES] = {10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23}; long done = 0, no = 0, openPieces = 0, big = 0, empty = 0; double worst = 0; double us = 0, top = 0, fold = 0; int folds = 0; int mostV = 0; std::map<std::string, int> bad;
	while (done < cuts) {
		std::vector<Solid> q; Solid s;
		if (files.size()) s = files[R() % files.size()];
		else { int k = R() % 6; float x = rf(.05f, .2f); s.name = "shape" + std::to_string(k);
			if (k == 0) ball(s, v3(0, 0, 0), v3(x, .3f, x), 6 + R() % 12, 4 + R() % 8, 0, false);
			if (k == 1) { ball(s, v3(0, 0, 0), v3(x, .2f, x), 10, 8, .2f, false); ball(s, v3(0, 0, 0), v3(x * .7f, .14f, x * .7f), 8, 6, 0, true); }   /* a hollow one */
			if (k == 2) ringS(s, v3(0, 0, 0), .2f, .06f, 14, 8);
			if (k == 3) starS(s, v3(0, 0, 0), .25f, .5f, 5);
			if (k == 4) { ball(s, v3(0, 0, 0), v3(.1f, .1f, .1f), 9, 7, 0, false); ball(s, v3(.05f, .1f, 0), v3(.08f, .2f, .08f), 8, 6, .1f, false); starS(s, v3(0, 0, 0), .15f, .2f, 4); }   /* through each other */
			if (k == 5) { ringS(s, v3(0, 0, 0), .2f, .05f, 12, 7); ringS(s, v3(.2f, 0, 0), .12f, .03f, 12, 6); ball(s, v3(0, 0, 0), v3(.3f, .1f, .3f), 12, 8, 0, false); } }
		int broken = open(geo(s)); q.push_back(s);
		for (int gen = 0; gen < 4 && q.size() && done < cuts; gen++) {
			Solid x = q[R() % q.size()]; q.clear(); Geo g = geo(x), f, b; V3 lo = v3(9, 9, 9), hi = -lo; for (auto &v : x.v) { lo = v3(fminf(lo.x, v.p.x), fminf(lo.y, v.p.y), fminf(lo.z, v.p.z)); hi = v3(fmaxf(hi.x, v.p.x), fmaxf(hi.y, v.p.y), fmaxf(hi.z, v.p.z)); }
			V3 p = v3(rf(lo.x, hi.x), rf(lo.y, hi.y), rf(lo.z, hi.z)), n = norm(v3(rf(-1, 1), rf(-1, 1), rf(-1, 1)));
			if (R() % 4 == 0) { p = x.v[R() % x.v.size()].p; int ax = R() % 3; n = v3(ax == 0, ax == 1, ax == 2); if (R() % 2) n = -n; }                    /* exactly through a corner, along an axis */
			Bone bone = {(lo + hi) * .5f, rf(-.01f, .03f)};
			auto t0 = std::chrono::steady_clock::now(); bool ok = geoCut(g, p, n, bone, lid, f, b); double u = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count(); us += u; top = std::max(top, u); done++;
			if (!ok) { big++; continue; }
			if (!f.ni || !b.ni) { no++; q.push_back(x); continue; }
			for (Geo *z : {&f, &b}) { mostV = std::max(mostV, z->nv); for (int i = 0; i < z->ni; i++) if (z->i[i] >= z->nv) { printf("index out of range\n"); return 1; } for (int i = 0; i < z->nv; i++) if (!(fabsf(z->v[i].p.x) < 99)) { printf("not a number\n"); return 1; } }
			double V = volume(g), e = fabs(volume(f) + volume(b) - V) / fmax(fabs(V), 1e-6); worst = std::max(worst, e); int o = open(f) + open(b);
			if ((o && !broken) || e > 1e-3) { openPieces += o > 0; bad[x.name]++; if (bad[x.name] == 1) printf("%s generation %d: %d open edges, volume %g, off by %g, plane %g %g %g / %g %g %g\n", x.name.c_str(), gen, o, V, e, p.x, p.y, p.z, n.x, n.y, n.z); }
			if (gen == 0) { double z = folded(f, n); if (z > 1e-6) { folds++; fold = std::max(fold, z); } }
			q.push_back(keep(f, x.name)); q.push_back(keep(b, x.name));
		}
	}
	int nb = 0; for (auto &x : bad) nb += x.second;
	printf("seed %d: %ld cuts, %ld missed, %ld refused, %d wrong, worst volume error %.2g, %.1f us each, at most %.0f us, at most %d corners, %d lids fold (%.2g m2)\n", seed, done, no, big, nb, worst, us / done, top, mostV, folds, fold); (void)empty; return nb ? 1 : 0;
}
