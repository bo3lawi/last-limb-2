#pragma once
#include "vec.h"
#include <string.h>
/* Where the shield is, from a Nunchuk. It has no gyro: it only feels which way is down, and every jerk of the arm looks like a tilt.
 * So the tilt is a place to choose (high, low, left, right), it settles only while the hand is calm, and the middle is sticky. See tools/shieldtest.cpp */
struct ShieldHand {
	V3 f; float rest, up_, side_, calm;   /* smoothed pull, its usual size, tilt in rad, how long the hand has been calm */
	float refUp, refSide, up, side;       /* the middle, set with A; the result, -1..1 each */
	void init() { memset((void *)this, 0, sizeof *this); rest = 1; refUp = .2f; f = v3(0, 1, 0); }
	/* a: pull in g, axes of the game; swing: how fast the other hand turns, rad/s: a hard swing shakes the whole body */
	void step(V3 a, float swing, float dt) {
		float g = len(a); if (g < .05f) return;
		float off = fabsf(g - rest); if (off < .25f) rest = clampf(rest + (g - rest) * fminf(1, .5f * dt), .7f, 1.4f);
		bool ok = off < .14f && swing < 7;
		calm = ok ? calm + dt : 0;
		float k = !ok ? (off > .45f || swing > 7 ? .8f : 3) : calm < .10f ? 4 : 16;
		f = lerp(f, a, fminf(1, k * dt)); g = len(f); if (g < .3f) return;
		up_ = asinf(clampf(-f.z / g, -1, 1)); side_ = asinf(clampf(-f.x / g, -1, 1));
		auto place = [](float d) { const float dead = .10f, full = .62f; float m = fabsf(d); return m < dead ? 0 : (d > 0 ? 1.f : -1.f) * fminf(1, (m - dead) / (full - dead)); };   /* 6 degrees of peace, all the way at 36 */
		float u = place(up_ - refUp), s = place(side_ - refSide), most = 5.5f * dt;   /* an arm needs a moment too */
		up += clampf(u - up, -most, most); side += clampf(s - side, -most, most);
	}
	/* the way it is held now is the middle, unless it just hangs down */
	void centre() { if (up_ > -.7f && fabsf(side_) < .9f) { refUp = clampf(up_, -.35f, .8f); refSide = clampf(side_, -.5f, .5f); } }
};
