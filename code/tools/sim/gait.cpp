/* Walk and run seen from the side and from behind, as lines: gait.sh > file, gait.py file out.png. Eight moments of one full step for walking and running */
#include "../../source/fight.h"
#include "../../source/mind.h"
#include "../../source/gfx.h"
#include "../../source/input.h"
#include "../../source/rules.h"
#include <stdio.h>
#include <string.h>
bool simTalk; Pad pads[4]; float halfW = 320; bool wide; void inputRumble(int, float) {} void inputRecentre(int) {} void play(Snd, float, float) {}
void rect(float, float, float, float, Col) {} void text(Font, float, float, float, Col, int, const char *, ...) {} void fitText(Font, float, float, float, float, Col, int, const char *) {}
Col shade(Col c, V3) { return c; } void tri(V3, V3, V3, Col) {} void quad(V3, V3, V3, V3, Col) {} void quad4(V3, Col, V3, Col, V3, Col, V3, Col) {} void box(const Xf &, V3, V3, Col) {}
V3 lightDir, camPos, camRight, camUp; bool inView(V3, float) { return true; } 
extern int autoKind;
int main(int, char **) {
	autoKind = 0; Kit k = {}; k.weapon = W_SWORD; k.build = 1; game.side[1].kit = k; pads[0] = {}; pads[0].conn = pads[0].mp = pads[0].calibrated = true; pads[0].q = rotX(.5f); openFight(0); for (int i = 0; i < 60; i++) fightStep(1 / 60.f);
	Fighter &A = fighters[1];
	for (float y : {.0f, .45f, 1.f}) {
		pads[0].nunchuk = false; A.pos = v3(0, 0, 5); A.yaw = 0; float w0 = 0; int n = 0;
		for (int i = 0; i < 400 && n < 9; i++) {
			A.pos = v3(0, 0, 3); A.yaw = 0; walk(A, NULL, 0, y > .9f ? 1 : y, 1 / 60.f, y > .9f ? 1 : 0); moveWeapon(A, pads[0].q, v3(0, 0, 0), 0, 1 / 60.f); actStep(A, 1 / 60.f); pose(A, 1 / 60.f); game.clock += 1 / 60.f;
			if (i == 90) w0 = A.walk; if (i < 90) continue;
			if (y > 0 ? A.walk - w0 < n * M_PI / 4 : i < 90 + n * 8) continue;
			printf("F %.2f %d %d\n", y, n++, i); for (int b = 0; b < HELMET; b++) if (has(A.c, b)) { const Body &o = bodies[A.c.body[b]]; V3 a = o.pos + rot(o.q, v3((o.lo.x + o.hi.x) / 2, o.hi.y, 0)) - A.pos, c = o.pos + rot(o.q, v3((o.lo.x + o.hi.x) / 2, o.lo.y, 0)) - A.pos; printf("B %d %.3f %.3f %.3f %.3f %.3f %.3f\n", b, a.x, a.y, a.z, c.x, c.y, c.z); }
			printf("B 20 %.3f %.3f %.3f %.3f %.3f %.3f\n", A.hand.x, A.hand.y, A.hand.z - A.pos.z, 0.f + (A.hand + rot(A.q, v3(0, 0, -.9f))).x, (A.hand + rot(A.q, v3(0, 0, -.9f))).y, (A.hand + rot(A.q, v3(0, 0, -.9f))).z - A.pos.z);
		}
	}
}
