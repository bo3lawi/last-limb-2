/* Test pictures of moves (tools/rig/film.py): -DLL_FILM=<scene>,<scene>... plays one scene after the other, each 140 pictures long, without slow motion, seen
 * from the side. Scenes 0 to 16: the finishers of finisher.h. 40 to 45: a head comes off, seen from near and slowed down at the blow (the opening of the trailer). From 20 on: how people take blows. Needs -DLL_AUTO=8 (it takes the place of the brawl). */
#ifdef LL_FILM
#include "intro.h"
#include "rules.h"
#include "finisher.h"
#include "style.h"
#include "mode.h"
#include "bosses.h"
#include "place.h"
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
/* the second trailer, 60 and up: finisher, weapon, who dies, where, the camera round the middle between the two (to the side, up, towards the player), how wide, how slow at the blow */
static const struct { int kind, weapon, foe; const char *arena; V3 eye, at; float fov, slow; } shot[] = {
	{FK_ACROSS, W_KATANA, FOE_SWORDSMAN, "snow", {2.0f, .1f, .9f}, {0, .15f, -.2f}, 44, .35f}, {FK_LIFT, W_TRIDENT, FOE_CUTTHROAT, "colosseum", {3.0f, .1f, .6f}, {0, .75f, .2f}, 46, .5f},
	{FK_SKULL, W_STORM, FOE_SERGEANT, "bridge", {-1.9f, .5f, .7f}, {0, .45f, -.3f}, 46, .4f}, {FK_SLAPS, W_FISH, FOE_BLACKGUARD, "throne", {1.7f, .7f, .7f}, {0, .5f, -.3f}, 44, 1},
	{FK_SCISSORS, W_SICKLES, FOE_THIEF, "crypt", {-1.5f, .8f, .5f}, {0, .65f, -.4f}, 44, .4f}, {FK_FLY, W_PAN, FOE_DRUNK, "yard", {2.0f, .0f, .9f}, {0, .55f, -.6f}, 50, .6f},
	{FK_CORK, W_RAPIER, FOE_PEASANT, "forest", {-2.0f, .2f, .1f}, {0, .85f, -.35f}, 48, .4f}, {FK_SPLIT, W_FLAMBERGE, FOE_FATBRUTE, "forge", {-1.3f, .4f, 1.9f}, {0, .3f, -.6f}, 48, .4f},
	{FK_STOMP, W_ANCHOR, FOE_AXEMAN, "pit", {2.2f, .3f, -.6f}, {0, .1f, -.3f}, 48, .5f}, {FK_CROSS, W_THIRST, FOE_HALBERDIER, "throne", {-2.0f, .3f, .5f}, {0, .3f, -.4f}, 46, .4f},
	{FK_SHATTER, W_FROSTBRAND, FOE_AXEMAN, "snow", {1.8f, .3f, .8f}, {0, .2f, -.5f}, 46, .4f}, {FK_HAZARD, W_AXE, FOE_BERSERKER, "colosseum", {-1.6f, .8f, 2.2f}, {.9f, .2f, -.6f}, 50, 1},
	{FK_ARMS, W_SCIMITAR, FOE_TWINBLADE, "forest", {1.7f, .5f, .7f}, {0, .35f, -.3f}, 46, .5f}, {FK_OWN, W_SWORD, FOE_EXECUTIONER, "forge", {-2.1f, .4f, .4f}, {0, .35f, -.3f}, 46, .6f},
	{FK_RUN, W_KINGSWORD, FOE_SWORDSMAN, "throne", {2.0f, .1f, .6f}, {0, .3f, -.3f}, 44, .5f}, {FK_LEGS, W_SCYTHE, FOE_FORKMAN, "yard", {-2.3f, .1f, .5f}, {0, .1f, -.3f}, 46, .5f},
	/* fov 0: with the player's own camera */
	{FK_ACROSS, W_FLAMBERGE, FOE_SWORDSMAN, "colosseum", {}, {}, 0, .4f}, {FK_SKULL, W_STORM, FOE_BLACKGUARD, "throne", {}, {}, 0, .4f}, {FK_KNEEL, W_KATANA, FOE_CUTTHROAT, "snow", {}, {}, 0, .4f}, {FK_RUN, W_KINGSWORD, FOE_TWINBLADE, "forest", {}, {}, 0, .5f},
	{FK_SPIN, W_AXE, FOE_THIEF, "crypt", {}, {}, 0, .4f}};
/* 90 to 95: the six bosses in their own halls, 420 pictures each; the last 200 are worth taking */
static int bossId() { for (auto &f : fighters) if (!f.player && f.state == ALIVE && boss.id >= 0 && (f.id == boss.slot[0] || f.id == boss.slot[1])) return f.id; return -1; }
static V3 bossEye, bossAt;
/* 100 and up: fights through the player's own eyes (word ~: somebody swings), 420 pictures each, two weak enemies who come one after the other */
static const struct { int weapon, foe; const char *arena; } eyed[] = {{W_KATANA, FOE_CUTTHROAT, "snow"}, {W_FLAMBERGE, FOE_SWORDSMAN, "colosseum"}, {W_SICKLES, FOE_THIEF, "forest"}, {W_AXE, FOE_GHOUL, "crypt"}, {W_KINGSWORD, FOE_SPEARMAN, "throne"}, {W_FISH, FOE_DRUNK, "yard"}};
static void setScene(int k) {
	if (k >= 100) {
		const auto &e = eyed[k - 100]; modeArena(e.arena); game.side[1].kit.weapon = e.weapon; game.side[1].first = true; hazardN = 0; introNone(); openFight(0); me.pos = v3(0, 0, .4f); me.yaw = 0; doll = foes[e.foe]; doll.mercy = 0; doll.health = .5f;
		for (int i = 0; i < 3; i++) { Spawn s; s.type = &doll; s.placed = true; s.at = v3(i == 1 ? -1.3f : i == 2 ? 1.4f : 0, 0, i ? -3.4f - i : -1.2f); s.yaw = M_PI; spawn(s); } return;
	}
	if (k >= 90) { const Boss &b = bosses[k - 90]; modeArena(b.arena); game.side[1].kit.weapon = W_KINGSWORD; hazardN = 0; introNone(); openFight(0); bossStart(k - 90, 1, 1, 0); bossEye = bossAt = v3(0, 0, 0); return; }
	if (k >= 60) modeArena(shot[k - 60].arena); else if (k >= 40) modeArena(beheading[k - 40].arena);
	game.side[1].kit.weapon = k >= 60 ? shot[k - 60].weapon : weaponOf(k); hazardN = 0; if (k == FK_HAZARD || (k >= 60 && shot[k - 60].kind == FK_HAZARD)) { hazards[0] = {HZ_SPIKES, v3(2.2f, 0, -1.2f), .8f, .8f, 0, 0}; hazardN = 1; }
	introNone(); openFight(0); me.pos = v3(0, 0, .4f); me.yaw = 0; doll = foes[k >= 60 ? shot[k - 60].foe : k >= 40 ? beheading[k - 40].foe : k % 2 ? FOE_SWORDSMAN : FOE_PEASANT]; doll.brain = still; doll.mercy = 0; doll.flags = 0; doll.health = 5; Spawn s; s.type = &doll; s.placed = true; s.at = v3(0, 0, -1.1f); s.yaw = M_PI; spawn(s); mid = v3(0, 0, -.4f);
}
static void filmStart(int, int) { frame = 0; scene = -1; crowdRules.gifts = crowdRules.tomatoes = false; }
static bool filmStep(float, const Nav &) {
	const int each = scenes[0] >= 90 ? 420 : scenes[0] >= 40 && scenes[0] < 60 ? 220 : scenes[0] >= 60 ? 190 : 140, s = frame / each, t = frame % each; frame++; if (s >= SCENES) return true;
	const int k = scenes[s]; if (s != scene) { scene = s; setScene(k); }
	game.slow = 1; game.slowT = game.hitstop = 0; if (k < 100) me.safe = fmaxf(me.safe, .1f); int v = -1; for (auto &f : fighters) if (!f.player && f.state == ALIVE) v = f.id;
	if (k >= 100) { me.blood = fmaxf(me.blood, .8f); return true; }
	if (k >= 90) {
		bossStep(1 / 60.f); me.blood = fmaxf(me.blood, .7f); me.safe = 0; const int b = bossId();
		if (b >= 0) {
			Fighter &B = fighters[b]; if (t == 100) { me.pos = placeClamp(B.pos + facing(B) * 2.2f, .35f); const V3 d = B.pos - me.pos; me.yaw = atan2f(-d.x, -d.z); }
			const float a = (k & 1 ? -1 : 1) * (1.0f + (t - 220) * .0035f); const V3 m = B.pos + v3(0, 1.25f, 0), d = norm(me.pos - B.pos + v3(0, 0, .01f)), e = placeClamp(B.pos + rot(rotY(a), v3(d.x, 0, d.z)) * 2.7f, .3f) + v3(0, .75f, 0);
			const float q = t < 215 ? 1 : .06f; bossAt = bossAt + (m - bossAt) * q; bossEye = bossEye + (e - bossEye) * q;
		}
		return true;
	}
	const int fk = k >= 60 ? shot[k - 60].kind : k;
	if (fk < FINISHERS) {
		if (t == 8 && v >= 0) { Fighter &V = fighters[v]; if (fk == FK_PIN || fk == FK_STOMP) { V.safe = 0; knockDown(V, v3(0, 1, -1.2f), 3, 1); } if (fk == FK_KNEEL) V.begging = 5; if (fk == FK_SHATTER) { V.safe = 0; addStatus(V, ST_SLOW, 5, 1); } }
		if (t == 40 && v >= 0) { fighters[v].safe = 0; if (!finishOffer(1, v, fk)) SYS_Report("LL film: %d not possible\n", k); else finishNow(1); }
	}
	if (k >= 60) { const Finisher &f = finishers[1]; if (f.on && f.t > f.hit - .06f && f.t < f.hit + .3f) game.slow = shot[k - 60].slow; }
	else if (k >= 40) {
		if (t == 25 && v >= 0) { fighters[v].safe = 0; if (!finishOffer(1, v, FK_SPIN)) SYS_Report("LL film: %d not possible\n", k); else { finishers[1].way = beheading[k - 40].right ? FW_RIGHT : FW_LEFT; finishNow(1); } }
		const Finisher &f = finishers[1]; if (f.on && f.t > f.hit - .05f && f.t < f.hit + .5f) game.slow = .3f;
	}
	return true;
}
bool filmCamera(V3 &eye, V3 &at, float &fov) {
	const int k = scene >= 0 && scene < SCENES ? scenes[scene] : 0; if (k >= 100) return false; if (k >= 90) { eye = bossEye; at = bossAt; fov = 52; return true; } if (k >= 60) { const auto &b = shot[k - 60]; if (!b.fov) return false; eye = mid + v3(0, .9f, 0) + b.eye; at = mid + v3(0, .9f, 0) + b.at; fov = b.fov; return true; } if (k >= 40) { const auto &b = beheading[k - 40]; eye = mid + b.eye; at = mid + b.at; fov = b.fov; return true; }
	at = mid + v3(0, k == FK_LIFT || k == FK_FLY ? 1.2f : .85f, 0); eye = at + v3(k == FK_HAZARD ? -3.2f : 3.3f, .75f, 1.5f); fov = 40; return true;
}
extern const Mode film; const Mode film = {"Film", filmStart, filmStep, NULL, NULL, NULL, NULL, false};
#endif
