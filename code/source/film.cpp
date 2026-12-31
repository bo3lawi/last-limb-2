/* Test pictures of moves (tools/rig/film.py): -DLL_FILM=<scene>,<scene>... plays one scene after the other, each 140 pictures long, without slow motion, seen
 * from the side. Scenes 0 to 16: the finishers of finisher.h. 40 to 45: a head comes off, seen from near and slowed down at the blow (the opening of the trailer). From 20 on: how people take blows. Needs -DLL_AUTO=8 (it takes the place of the brawl). */
#ifdef LL_FILM
#include "intro.h"
#include "rules.h"
#include "finisher.h"
#include "style.h"
#include "mode.h"
static const int scenes[] = {LL_FILM}; static const int SCENES = sizeof scenes / sizeof *scenes;
static int frame, scene; static Foe doll; static V3 mid;
#ifndef LL_FILM_WEAPON
#define LL_FILM_WEAPON -1
#endif
static void still(Fighter &, Fighter *, Mind &m, Wish &w, float) { m.cool = 9; w.f = norm(v3(.5f, .7f, -.5f)); w.e = v3(0, 1, 0); w.rate = .2f; }
static int weaponOf(int k) {
	static const u8 w[FINISHERS] = {W_SWORD, W_GREAT, W_AXE, W_SWORD, W_SWORD, W_SWORD, W_SCYTHE, W_SWORD, W_MACE, W_HAMMER, W_CLUB, W_HALBERD, W_SWORD, W_SWORD, W_DUAL, W_FIST, W_SWORD, W_SWORD, W_SWORD, W_FISH};
	return LL_FILM_WEAPON >= 0 ? LL_FILM_WEAPON : k < FINISHERS ? w[k] : W_SWORD;
}
/* the opening of the trailer: who loses his head, from where it is seen (round the middle between the two: to the side, up, towards the player), how wide */
static const struct { int foe; bool right; V3 eye, at; float fov; const char *arena; } beheading[] = {
	{FOE_PEASANT, false, {1.15f, 1.62f, .75f}, {.06f, 1.66f, -.62f}, 40, "snow"}, {FOE_PEASANT, true, {-1.15f, 1.62f, .75f}, {-.06f, 1.66f, -.62f}, 40, "snow"},
	{FOE_CUTTHROAT, true, {-1.6f, 1.45f, -.2f}, {0, 1.72f, -.60f}, 44, "yard"}, {FOE_PEASANT, false, {1.6f, 1.45f, -.2f}, {0, 1.72f, -.60f}, 44, "colosseum"},
	{FOE_THIEF, false, {1.2f, 1.40f, .55f}, {0, 1.75f, -.62f}, 46, "forest"}, {FOE_SERGEANT, true, {-1.2f, 1.40f, .55f}, {0, 1.75f, -.62f}, 46, "snow"}};
static void setScene(int k) {
	if (k >= 40) modeArena(beheading[k - 40].arena);
	game.side[1].kit.weapon = weaponOf(k); hazardN = 0; if (k == FK_HAZARD) { hazards[0] = {HZ_SPIKES, v3(2.2f, 0, -1.2f), .8f, .8f, 0, 0}; hazardN = 1; }
	introNone(); openFight(0); me.pos = v3(0, 0, .4f); me.yaw = 0; doll = foes[k >= 40 ? beheading[k - 40].foe : k % 2 ? FOE_SWORDSMAN : FOE_PEASANT]; doll.brain = still; doll.mercy = 0; doll.flags = 0; doll.health = 5; Spawn s; s.type = &doll; s.placed = true; s.at = v3(0, 0, -1.1f); s.yaw = M_PI; spawn(s); mid = v3(0, 0, -.4f);
}
static void filmStart(int, int) { frame = 0; scene = -1; crowdRules.gifts = crowdRules.tomatoes = false; }
static bool filmStep(float, const Nav &) {
	const int each = scenes[0] >= 40 ? 220 : 140, s = frame / each, t = frame % each; frame++; if (s >= SCENES) return true;
	const int k = scenes[s]; if (s != scene) { scene = s; setScene(k); }
	game.slow = 1; game.slowT = game.hitstop = 0; me.safe = fmaxf(me.safe, .1f); int v = -1; for (auto &f : fighters) if (!f.player && f.state == ALIVE) v = f.id;
	if (k < FINISHERS) {
		if (t == 8 && v >= 0) { Fighter &V = fighters[v]; if (k == FK_PIN || k == FK_STOMP) { V.safe = 0; knockDown(V, v3(0, 1, -1.2f), 3, 1); } if (k == FK_KNEEL) V.begging = 5; if (k == FK_SHATTER) { V.safe = 0; addStatus(V, ST_SLOW, 5, 1); } }
		if (t == 40 && v >= 0) { fighters[v].safe = 0; if (!finishOffer(1, v, k)) SYS_Report("LL film: %d not possible\n", k); else finishNow(1); }
	}
	if (k >= 40) {
		if (t == 25 && v >= 0) { fighters[v].safe = 0; if (!finishOffer(1, v, FK_SPIN)) SYS_Report("LL film: %d not possible\n", k); else { finishers[1].way = beheading[k - 40].right ? FW_RIGHT : FW_LEFT; finishNow(1); } }
		const Finisher &f = finishers[1]; if (f.on && f.t > f.hit - .05f && f.t < f.hit + .5f) game.slow = .3f;
	}
	return true;
}
bool filmCamera(V3 &eye, V3 &at, float &fov) {
	const int k = scene >= 0 && scene < SCENES ? scenes[scene] : 0; if (k >= 40) { const auto &b = beheading[k - 40]; eye = mid + b.eye; at = mid + b.at; fov = b.fov; return true; }
	at = mid + v3(0, k == FK_LIFT || k == FK_FLY ? 1.2f : .85f, 0); eye = at + v3(k == FK_HAZARD ? -3.2f : 3.3f, .75f, 1.5f); fov = 40; return true;
}
extern const Mode film; const Mode film = {"Film", filmStart, filmStep, NULL, NULL, NULL, NULL, false};
#endif
