/* How pushes and swings of a remote come out as thrusts, with the filter of input.cpp. Made-up pushes, and the swings of a real recording, which must not look like pushes.
 * g++ -O2 -Itools/sim/stub -Isource tools/pushtest.cpp source/track.cpp -o /tmp/pushtest && /tmp/pushtest [file.rec] */
#include "input.h"
#include <stdio.h>
#include <string.h>
#include <vector>
static unsigned be(const u8 *p, int n) { unsigned v = 0; while (n--) v = v << 8 | *p++; return v; }
struct Rep { double t; V3 g, a; bool f[3]; int step; };
/* old: as it was until version 22 */
struct Out { float peak; int jabs, frames; };
static Out filter(const std::vector<Rep> &R, bool old, float bunch, int step0, bool copy) {
	Track T; T.init(); if (copy) T.copyRemote(); float tv = 0, th = 0, shown = 0, was = 0; double tp = 0; Out o = {0, 0, 0}; bool jab = false; size_t i = 0;
	double end = R.back().t;
	for (double now = R[0].t; now < end; now += 1 / 60.) {
		double got = bunch > 0 ? floor(now / bunch) * bunch : now;
		for (; i < R.size() && R[i].t <= got; i++) {
			const Rep &x = R[i]; T.sample(x.t, &x.g, x.f, false, x.a); float h = tp ? clampf(x.t - tp, 0, .05f) : 0; tp = x.t;
			float sp = len(T.w), f = -(x.a - T.off - rot(conj(T.q), v3(0, 1, 0))).z; if (old) { if (sp > 3.5f || fabsf(f) < .12f) f = 0; } else f = pushOf(f, sp);
			{ tv = (tv + f * PUSH_GAIN * 9.8f * h) * (1 - 4 * h); th = clampf((th + tv * h) * (1 - 4 * h), -.1f, .35f); }
		}
		was = shown; shown = shown + (th - shown) * fminf(1, 30 / 60.f); float v = (shown - was) * 60;
		if (i < R.size() && R[i].step >= step0) { o.frames++; o.peak = fmaxf(o.peak, v); if (v > (old ? 1.1f : JAB_AT) && !jab) { jab = true; o.jabs++; } if (v < .2f) jab = false; }
	}
	return o;
}
int main(int c, char **v) {
	/* a hand that goes T seconds forward, and a wrist that tips up or down meanwhile, as a real one does: the remote is pivoted 12 cm behind its sensor */
	int all[2] = {}, seen[2] = {}; const float P = M_PI;
	for (float wob : {0.f, 1.5f, 3.f, 4.5f, 6.f, 8.f}) for (float peak : {.8f, 1.2f, 1.6f, 2.2f, 3.2f}) {
		int n = 0, s0 = 0, s1 = 0; float p0 = 0, p1 = 0;
		for (float bunch : {0.f, .04f}) for (float T : {.25f, .35f, .45f}) for (float way : {-1.f, 1.f}) for (int kind : {0, 1}) {
			std::vector<Rep> R; double ang = 0;
			for (int i = 0; i < 400; i++) {
				double t = 1 + i * .006; float u = (t - 2.5) / T; bool on = u >= 0 && u < 1;
				float w = on ? way * wob * (kind ? sinf(P * u) : sinf(2 * P * u)) : 0, dw = on ? way * wob * (kind ? P * cosf(P * u) : 2 * P * cosf(2 * P * u)) / T : 0; ang += w * .006;
				float a = on ? peak * P / T * sinf(2 * P * u) / 9.8f : 0;      /* m/s: peak (1 - cos) / 2 */
				Q q = rotX(ang); V3 world = v3(0, 1, -a), l = rot(conj(q), world) + v3(0, dw * .12f, w * w * .12f) * (1 / 9.8f);
				R.push_back({t, v3(w, 0, 0), l, {0, 0, 0}, 0});
			}
			Out a = filter(R, true, bunch, 0, false), b = filter(R, false, bunch, 0, false); n++; s0 += a.jabs > 0; s1 += b.jabs > 0; p0 += a.peak; p1 += b.peak;
		}
		all[0] += n; seen[0] += s0; seen[1] += s1;
		printf("wrist turning at %.1f rad/s, hand at %.1f m/s: seen before %2d of %d (%.1f m/s), now %2d (%.1f m/s)\n", wob, peak, s0, n, p0 / n, s1, p1 / n);
	}
	printf("all: before %d %%, now %d %%\n", seen[0] * 100 / all[0], seen[1] * 100 / all[0]);
	if (c < 2) return 0;
	static u8 d[1 << 20]; FILE *fp = fopen(v[1], "rb"); if (!fp) return 1; size_t got = fread(d, 1, sizeof d, fp); fclose(fp); (void)got;
	int n = be(d + 4, 4); std::vector<Rep> R; unsigned t0 = be(d + 64, 4);
	for (int i = 0; i < n; i++) { const u8 *p = d + 64 + i * 20; auto s = [&](int k) { return (short)be(p + 4 + k * 2, 2); }; int fl = p[16]; R.push_back({(be(p, 4) - t0) * 1e-6 + 1, v3(s(0), s(1), s(2)) * .001f, v3(s(3), s(4), s(5)) * (1 / 4000.f), {(fl & 2) != 0, (fl & 8) != 0, (fl & 4) != 0}, p[17]}); }
	for (int step : {1, 4, 7}) for (bool old : {true, false}) { Out o = filter(R, old, .04f, step, true); printf("recording from step %d, %s: %d pushes seen in %.0f s, fastest %.1f m/s\n", step, old ? "was" : "now", o.jabs, o.frames / 60.f, o.peak); }
}
