/* A duel after an open fight: do the blades still hurt? after.sh. The open fight ends after k frames, so that every turn of the order of fighters comes up. */
#include "../../source/fight.h"
#include "../../source/mind.h"
#include "../../source/items.h"
#include "../../source/input.h"
#include "../../source/sound.h"
#include "../../source/menu.h"
#include <stdio.h>
#include <stdlib.h>
bool simTalk; Pad pads[4]; float halfW = 320; bool wide; void inputRumble(int, float) {} void inputRecentre(int) {} void play(Snd, float, float) {}
void rect(float, float, float, float, Col) {} void text(Font, float, float, float, Col, int, const char *, ...) {} void fitText(Font, float, float, float, float, Col, int, const char *) {}
Col shade(Col c, V3) { return c; } void tri(V3, V3, V3, Col) {} void quad(V3, V3, V3, V3, Col) {} void quad4(V3, Col, V3, Col, V3, Col, V3, Col) {} void box(const Xf &, V3, V3, Col) {}
V3 lightDir, camPos, camRight, camUp; bool inView(V3, float) { return true; } extern int autoKind; extern float autoSkill;
#include "../../source/hud.h"
#include "../../source/ui.h"
void modeArena(const char *) {} void hudBanner(const char *, const char *, Col, float) {} void hudInfo(int, const char *, const char *) {} void uiKeys(const char *, float) {}
int main() {
	autoKind = 1; int bad = 0;
	for (int k = 0; k < 9; k++) {
		for (int s = 0; s < 2; s++) { Kit q = {}; q.weapon = W_SWORD; q.build = 1; game.side[s].kit = q; }
		openFight(0, k & 1 ? 1 : -1); for (int i = 0; i < 100 + k; i++) fightStep(1 / 60.f);
		fightClear(); fightVersus(0, 1); int hits = 0; u32 seen = eventN; float t = 0;
		for (; t < 60 && !hits; t += 1 / 60.f) { fightStep(1 / 60.f); while (const Event *e = eventNext(seen)) hits += e->type == E_HIT; }
		printf("open fight of %d frames, then a duel: %s\n", 100 + k, hits ? "ok" : "NO HIT IN A MINUTE"); bad += !hits;
	}
	return bad;
}
