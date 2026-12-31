/* Runs a recording of a real remote through the game's own tracking.
 * g++ -O2 -Isource tools/replay.cpp source/track.cpp source/calib.cpp -o /tmp/replay && /tmp/replay file.rec */
#include "calib.h"
#include <stdio.h>
#include <string.h>
#include <vector>
#include <algorithm>
static unsigned be(const u8 *p, int n) { unsigned v = 0; while (n--) v = v << 8 | *p++; return v; }
static float med(std::vector<float> v, float q) { if (v.empty()) return 0; std::sort(v.begin(), v.end()); return v[(size_t)((v.size() - 1) * q)]; }
struct Rep { double t; V3 g, a; bool f[3]; int step; };
int main(int argc, char **argv) {
	static u8 d[1 << 20]; FILE *fp = fopen(argv[1], "rb"); if (!fp) return 1; size_t len_ = fread(d, 1, sizeof d, fp); fclose(fp); (void)len_;
	int n = be(d + 4, 4); std::vector<Rep> R; unsigned t0 = be(d + 64, 4);
	for (int i = 0; i < n; i++) { const u8 *p = d + 64 + i * 20; auto s = [&](int k) { return (short)be(p + 4 + k * 2, 2); }; int fl = p[16];
		R.push_back({(be(p, 4) - t0) * 1e-6 + 1, v3(s(0), s(1), s(2)) * .001f, v3(s(3), s(4), s(5)) * (1 / 4000.f), {(fl & 2) != 0, (fl & 8) != 0, (fl & 4) != 0}, p[17]}); }
	float m[9], r[3]; const char *names[3] = {"usual scale", "calibrated", "built-in values for copies"};
	for (int pass = 0; pass < 3; pass++) {
		static Track T; T.init(); static CalSample S[8][8000]; CalTurn C[8]; memset(C, 0, sizeof C);
		if (pass == 1) T.calibrated3(m, r);
		if (pass == 2) { T.copyRemote(); memcpy(m, T.mat, sizeof m); memcpy(r, T.ratio, sizeof r); }
		int step = 0; std::vector<float> level; V3 b0 = {0, 0, 0}; bool moved = false;
		for (auto &x : R) {
			if (x.step != step) {
				if (step >= 1 && step <= 7) C[step] = {S[step], T.recN, b0, T.restMean};
				step = x.step; T.rec = S[step]; T.recMax = 8000; T.recN = 0; b0 = T.restMean; moved = false;
			}
			T.sample(x.t, &x.g, x.f, false, x.a);
			if (step && len(T.w) > 1) moved = true;
			float l = len(x.a); /* how far gravity is from where the tracked angle expects it, while turning */
			if (step && moved && len(T.w) > .7f && len(T.w) < 5 && l > .85f && l < 1.15f) level.push_back(acosf(clampf(rot(T.q, x.a * (1 / l)).y, -1, 1)) * 57.3f);
		}
		if (step >= 1) C[step] = {S[step], T.recN, b0, T.restMean};
		printf("%s: gravity off while turning: median %.1f, worst 10%% %.1f deg; pace %.2f ms, bunch gap %.1f ms\n", names[pass], med(level, .5f), med(level, .9f), T.per * 1000, T.burst * 1000);
		std::vector<CalTurn> c; for (int k = 1; k <= 6; k++) if (C[k].n) c.push_back(C[k]);
		if (!pass) {
			float fit = calSolve(c.data(), c.size(), m, r);
			printf("fit %.2f deg, matrix", fit); for (float x : m) printf(" %.4ff,", x); printf(" fast %.4ff, %.4ff, %.4ff\n", r[0], r[1], r[2]);
		}
		for (auto &t : c) printf("  turn ends %.1f deg away\n", len(qlog(calReplay(t, m, r))) * 57.3f);
	}
}
