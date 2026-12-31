/* How far does the shield wander from where it was meant to be, with a hand that also shakes, walks and gets pulled along by swings? Old way against new.
 * g++ -O2 -Itools/sim/stub -Isource tools/shieldtest.cpp -o /tmp/shieldtest && /tmp/shieldtest */
#include <string.h>
#include <stdio.h>
#include "shield.h"
int main() {
	struct { const char *name; float amp, hz, swing; } t[] = {{"calm hand", .04f, 3, 0}, {"walking about", .25f, 2, 0}, {"shaking a little", .5f, 5, 0}, {"swinging the sword", 1.1f, 1.6f, 14}, {"swinging hard", 2, 1.6f, 25}};
	printf("wandering, degrees (typical / most)      before          now     | time to get up\n");
	for (auto &c : t) {
		ShieldHand h; h.init(); h.refUp = 0; V3 old = v3(0, 1, 0); float so = 0, mo = 0, sn = 0, mn = 0; int n = 0; srand(3);
		for (float s = 0; s < 40; s += 1 / 60.f) {
			float ph = s * c.hz * 6.283f, burst = c.swing > 0 ? (sinf(s * 2.1f) > .3f) : 1; V3 a = v3(sinf(ph) * c.amp * burst + rnd2() * .02f, 1 + sinf(ph * 1.3f + 1) * c.amp * .5f * burst, cosf(ph * .9f) * c.amp * .8f * burst);
			h.step(a, c.swing * burst * fabsf(sinf(ph)), 1 / 60.f); old = lerp(old, a, 12 / 60.f); V3 o = norm(old);
			float eo = acosf(clampf(o.y, -1, 1)) * 57.3f, en = sqrtf(h.up * h.up + h.side * h.side) * 36; so += eo; sn += en; mo = fmaxf(mo, eo); mn = fmaxf(mn, en); n++;
		}
		h.init(); h.refUp = 0; float w = 0; for (; w < 3 && h.up < .9f; w += 1 / 60.f) { float x = fminf(.75f, w * 5); h.step(v3(0, cosf(x), -sinf(x)) + v3(rnd2(), rnd2(), rnd2()) * .05f, 0, 1 / 60.f); }
		printf("%-36s %5.1f / %5.1f  %5.1f / %5.1f  | %.2f s\n", c.name, so / n, mo, sn / n, mn, w);
	}
}
