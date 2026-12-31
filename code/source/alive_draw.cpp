/* The crows of alive.h: a body and two wings that fold on the ground. */
#include "alive.h"
#include "cleaner.h"
#include "fire.h"
#include "mesh.h"
void aliveSolid() {
	static MeshId broom = -2; if (broom == -2) broom = meshFind("item/broom"); Q bq; V3 bp; if (cleanerBroom(bq, bp) && broom >= 0) meshDraw(broom, {bq, bp});
	for (auto &b : blazes) if (b.t > 0) lightAdd(b.p + v3(0, .9f, 0), 4.5f * b.size, v3(1.0f, .55f, .20f) * (.85f + .12f * sinf(b.t * 17) * sinf(b.t * 9.3f)));
	static MeshId body = -1, wing[2]; bool any = false; for (auto &c : crows) any |= c.st != CR_AWAY; if (!any) return;
	if (body < 0) { body = meshFind("item/crow"); wing[0] = meshFind("item/crow_wing_l"); wing[1] = meshFind("item/crow_wing_r"); }
	for (auto &c : crows) if (c.st != CR_AWAY) {
		const bool sits = c.st == CR_EATS; const float beat = sinf(c.flap), k = 1.25f; const Q q = rotY(c.yaw) * rotX(sits ? .10f + .75f * c.peck : -.12f); meshDrawScaled(body, {q, c.p}, v3(k, k, k));
		for (int s = 0; s < 2; s++) { const float g = s ? -1 : 1; const Q w = sits ? q * rotZ(-g * 1.25f) * rotY(g * 1.48f) : q * rotZ(g * (.15f + .85f * beat)); meshDrawScaled(wing[s], {w, c.p + rot(q, v3(g * .030f, .100f, .010f) * k)}, sits ? v3(.75f * k, k, k) : v3(k, k, k)); }
	}
}
