/* Brawls on the PC: how far does a stand-in get, what kills him, what does he do? waves.sh <mode> <runs> [weapon] [foe, -1 all] [t: talk]
 * mode as in rules.h: 1 a mind that fights cleanly, 2 shakes, 3 stands still, 5 pokes, 10 a person (SKILL=0..1). WAVE=n ends a run there, COOP=1 two of them. */
#include "../../source/fight.h"
#include "../../source/mind.h"
#include "../../source/items.h"
#include "../../source/brawl.h"
#include "../../source/input.h"
#include "../../source/sound.h"
#include "../../source/menu.h"
#include "../../source/finisher.h"
#include "../../source/style.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
bool simTalk; Pad pads[4]; float halfW = 320; bool wide; void inputRumble(int, float) {} void inputRecentre(int) {} void play(Snd, float, float) {}
void rect(float, float, float, float, Col) {} void text(Font, float, float, float, Col, int, const char *, ...) {} void fitText(Font, float, float, float, float, Col, int, const char *) {}
Col shade(Col c, V3) { return c; } void tri(V3, V3, V3, Col) {} void quad(V3, V3, V3, V3, Col) {} void quad4(V3, Col, V3, Col, V3, Col, V3, Col) {} void box(const Xf &, V3, V3, Col) {}
V3 lightDir, camPos, camRight, camUp; bool inView(V3, float) { return true; } extern int autoKind; extern float autoSkill;
#include "../../source/hud.h"
#include "../../source/ui.h"
void modeArena(const char *) {} void hudBanner(const char *, const char *, Col, float) {} void hudInfo(int, const char *, const char *) {} void uiKeys(const char *, float) {}
int main(int n, char **v) {
	auto arg = [&](int i, int d) { return n > i ? atoi(v[i]) : d; }; autoKind = arg(1, 1); if (getenv("THEME")) brawlSet.theme = atoi(getenv("THEME")); /* as from the menu: -1 everybody */ int runs = arg(2, 20), weapon = arg(3, 0); brawlOnly = arg(4, -1); simTalk = n > 5; if (getenv("SKILL")) autoSkill = atof(getenv("SKILL")); srand(getenv("SEED") ? atoi(getenv("SEED")) : 5);
	int stop = getenv("WAVE") ? atoi(getenv("WAVE")) : 30, hist[32] = {}, seen = 0; bool coop = getenv("COOP"); float gave = 0, gift = 0, sum = 0, time = 0, swings = 0, kills = 0, most = 0; long count[E_USER + 1] = {}, byHow[16] = {}, mine[E_USER + 1] = {}, frames = 0, crowd = 0; float hurtBy[W_ALL] = {}, hits = 0, force = 0, behind = 0; int path[SWINGS] = {}; u32 ev = 0; float rankT[RANKS] = {}, favour = 0, raging = 0, score = 0; long kinds[FINISHERS] = {}, deed[DEEDS] = {}; clock_t c0 = clock();
	for (int r = 0; r < runs; r++) {
		for (int s = 0; s < 2; s++) { Kit k = {}; k.weapon = weapon; k.build = 1; k.helmet = true; game.side[s].kit = k; }
		brawl.start(0, coop ? 1 : -1); float t = 0, last = 1;
		for (; t < 900 && game.state == R_FIGHT && brawlWave() <= stop; t += 1 / 60.f) {
			fightStep(1 / 60.f); brawl.step(1 / 60.f, Nav{-1, 0, 0, false, false, false}); frames++; for (int i = 0; i < 1 + coop; i++) { rankT[styles[1 - i].rank]++; favour += styles[1 - i].favour / (1 + coop); raging += furies[1 - i].on; } int a = 0; for (auto &f : fighters) a += f.state == ALIVE; crowd += a; if (a > most) most = a;
			while (const Event *e = eventNext(ev)) { count[e->type]++; if (e->type == E_FINISH) kinds[e->n]++; if (e->type == E_DEED) deed[e->n]++; if (e->who == SLOT_RED) mine[e->type]++; if (e->type == E_SWING && e->who == SLOT_RED) swings++; if (e->type == E_HIT && e->who == SLOT_RED) { gave++; gift += e->power; } if (e->type == E_HIT && e->whom == SLOT_RED) { hits++; force += e->power; const Mind &m = minds[e->who < 0 ? 0 : e->who]; path[m.atk]++; behind += e->who >= 0 && dot(norm(fighters[e->who].pos - me.pos), v3(-sinf(me.yaw), 0, -cosf(me.yaw))) < .2f; } if (e->type == E_KILL) { if (e->whom != SLOT_RED) { byHow[e->n]++; kills++; } } }
			if (me.blood < last - .004f && me.lastBy >= 0) hurtBy[fighters[me.lastBy].weapon] += last - me.blood;
			last = me.blood;
		}
		score += styles[1].score; int w = brawlWave(); sum += w; time += t; hist[w < 31 ? w : 31]++; seen++;
	}
	printf("wave reached %.1f on average, %.0f s a run, %.1f kills a run, %.1f swings a kill, one kill every %.1f s, at most %.0f alive, %.1f on average\n  runs ending in wave:", sum / seen, time / seen, kills / seen, swings / fmaxf(kills, 1), time / fmaxf(kills, 1), most, crowd / (float)frames);
	for (int i = 0; i < 32; i++) if (hist[i]) printf(" %d:%d", i, hist[i]);
	static const char *how[] = {"head", "half", "impale", "crush", "limbs", "blood", "fire", "poison", "blast", "fall", "spikes", "other"}; printf("\n  kills:"); for (int i = 0; i < 12; i++) if (byHow[i]) printf(" %s %.0f%%", how[i], 100 * byHow[i] / kills);
	printf("\n  %.1f blows a swing land, with %.1f on average", gave / fmaxf(swings, 1), gift / fmaxf(gave, 1)); printf("\n  player hurt by:"); float all = 0; for (float h : hurtBy) all += h; for (int i = 0; i < W_ALL; i++) if (hurtBy[i] > all * .02f) printf(" %s %.0f%%", weapons[i].name, 100 * hurtBy[i] / all);
	printf("\n  player hit %.1f times a minute with %.1f, %.0f%% from the side or behind, paths:", hits * 60 / time, force / fmaxf(hits, 1), 100 * behind / fmaxf(hits, 1)); for (int i = 0; i < SWINGS; i++) if (path[i]) printf(" %d:%.0f%%", i, 100 * path[i] / hits);
	static const struct { int e; const char *s; } what[] = {{E_TELL, "tell"}, {E_WARN, "warn"}, {E_BLOCK, "block"}, {E_SHIELD, "shield"}, {E_PARRY, "parry"}, {E_GUARD, "guard broken"}, {E_ARMOR, "armour off"}, {E_LIMB, "limb"}, {E_HEAD, "head"}, {E_HALF, "half"}, {E_KNOCK, "knocked down"}, {E_KICK, "kick"}, {E_BASH, "bash"}, {E_DODGE, "dodge"}, {E_THROW, "throw"}, {E_THROWN, "thrown hits"}, {E_DEFLECT, "deflect"}, {E_PICK, "pick"}, {E_BOOM, "boom"}, {E_DISARM, "disarm"}, {E_BEG, "beg"}, {E_FLEE, "flee"}, {E_CHARGED, "charged"}, {E_TAUNT, "taunt"}, {E_SIGN, "sign"}, {E_FINISH, "finisher"}, {E_FURY, "fury"}, {E_GIFT, "gift"}, {E_GOOD, "good"}};
	printf("\n  a minute (all / player):"); for (auto &w : what) printf(" %s %.1f/%.1f", w.s, count[w.e] * 60 / time, mine[w.e] * 60 / time); printf("\n  rank D C B A S:"); for (float r : rankT) printf(" %.0f%%", 100 * r / (frames * (1 + coop))); printf(", favour %.2f, in fury %.0f%%, score a run %.0f\n  finishers:", favour / frames, 100 * raging / frames, score / seen); for (int i = 0; i < FINISHERS; i++) if (kinds[i]) printf(" %s %ld,", finishTypes[i].name, kinds[i]);
	printf("\n  deeds a run:"); for (int i = 0; i < DEEDS; i++) if (deed[i]) printf(" %s %.1f,", deeds[i].name, deed[i] / (float)seen);
	printf("\n  %.2f ms a frame\n", (clock() - c0) * 1000.f / CLOCKS_PER_SEC / frames);
}
