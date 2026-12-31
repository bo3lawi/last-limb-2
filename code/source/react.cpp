/* Events of the fight become things to see. The rules already ask for blood, sparks and dust where a blow lands; here comes what is special about a moment. */
#include "react.h"
#include "camera.h"
#include "dress.h"
#include "fight.h"
#include "fx.h"
#include "place.h"
#include "post.h"
#include "weapons.h"
#include <initializer_list>
struct Feel { float hurt, blur, flash, grey; Col c; };
static Feel feel[2]; static u32 seen; static bool known;
static float wet[MAXF];           /* a blade that has cut drips for so many seconds */
static const V3 UP = {0, 1, 0}, STILL = {0, 0, 0};
static int side(int who) { return who >= 0 && who < 2 && fighters[who].player ? who : -1; }
static Outfit *skin(int who) {
	if (who < 0 || who >= MAXF) return NULL;
	for (int b : {CHEST, PELVIS, HEAD}) if (int n = fighters[who].c.body[b]; n >= 0 && bodies[n].used) return bodies[n].paint > 0 ? &outfit(bodies[n].paint) : NULL;
	return NULL;
}
static V3 middle(const Fighter &f) { int n = f.c.body[CHEST]; return n >= 0 && bodies[n].used ? bodies[n].pos : f.pos + v3(0, 1.1f, 0); }
static void blink(int s, Col c, float k) { if (s >= 0 && k >= feel[s].flash) { feel[s].flash = k; feel[s].c = c; } }
static void blurry(int s, float k) { if (s >= 0) feel[s].blur = fmaxf(feel[s].blur, k); }
static void star(V3 p, float size, float light, V3 col = {.95f, .5f, .2f}) { fx(P_STAR, 1, p, STILL, 0, size); fx(P_GLOW, 1, p, STILL, 0, size * .8f); if (light > 0) fxLight(p, light, col, .22f); }

static void one(const Event &e) {
	const int a = side(e.who), d = side(e.whom); const V3 low = v3(e.at.x, .08f, e.at.z);
	switch (e.type) {
	case E_HIT: if (Outfit *o = skin(e.whom)) o->flash = fmaxf(o->flash, .26f); if (e.whom >= 0 && e.power > 1.5f && fighters[e.whom].c.set != SET_SKELETON) { const int w = fighters[e.whom].c.body[e.n]; for (int i = 0; i < (e.power > 6 ? 3 : 2); i++) fxRun(w, e.at + v3(.03f * (i - 1), 0, .03f * (1 - i)), .22f + .035f * fminf(e.power, 10)); if (e.who >= 0 && weapons[fighters[e.who].weapon].kind != K_BLUNT) wet[e.who] = fmaxf(wet[e.who], clampf(e.power * .5f, 1, 5)); }
		if (d >= 0) { feel[d].hurt = fmaxf(feel[d].hurt, clampf(.35f + e.power * .05f, 0, 1)); blink(d, {190, 20, 24, 255}, .16f); } break;
	case E_DENT: if (Outfit *o = skin(e.whom)) o->flash = fmaxf(o->flash, .16f); fx(P_STEEL, 3, e.at, UP, 1.2f); break;
	case E_BLOCK: if (e.power > 6) star(e.at, 1.0f, 3); break;
	case E_SHIELD: fx(P_WOOD, 4, e.at, UP, 1.4f, .8f); break;
	case E_SHIELD_OFF: fx(P_WOOD, 16, e.at, UP * 1.5f, 2.4f, 1.3f); fx(P_DUST, 4, e.at, STILL, .8f); break;
	case E_PARRY: star(e.at, 2.6f, 6); fx(P_GOLD, 12, e.at, UP * 1.5f, 2.2f); blink(d, {255, 236, 190, 255}, .22f); break;
	case E_CLASH: star(e.at, 2.2f, 6); fx(P_SPARK, 18, e.at, UP, 3.6f, 1.2f); break;
	case E_GUARD: star(e.at, 1.6f, 4, v3(1.5f, .5f, .3f)); fx(P_DUST, 5, e.at, STILL, 1); break;
	case E_ARMOR: fx(P_STEEL, 9, e.at, e.dir * 1.5f + UP, 1.8f, 1.2f); break;
	case E_BONE: fx(P_BONE, 4, e.at, UP * .8f, 1.3f, .7f); break;
	case E_IMPALE: fx(P_MIST, 6, e.at, e.dir, .5f); break;
	case E_LIMB: case E_HEAD: case E_HALF: blurry(a, .35f); break;
	case E_CRIT:
		star(e.at, 1.9f, 4); fx(P_SLASH, 1, e.at, norm(e.dir + v3(0, .2f, 0)) * 7, 0, 1.6f); if (e.n == C_FROZEN) { fx(P_ICE, 26, e.at, UP, 2.4f, 1.3f); fx(P_FROST, 8, e.at, STILL, 1); }
		if (e.n == C_CHARGED || e.n == C_BACK) { fx(P_GOLD, 14, e.at, UP, 2.4f); blurry(a, .3f); } break;
	case E_KILL:
		blurry(a, .55f); if (e.who >= 0 && a >= 0) feel[a].flash = fmaxf(feel[a].flash, .10f), feel[a].c = {255, 244, 226, 255};
		if (e.n == K_BY_FIRE) { fx(P_EMBER, 30, e.at, UP, 1.3f, 1.4f); fx(P_SMOKE, 6, e.at, UP * .6f, .5f, 1.4f); }
		if (e.n == K_BY_POISON) fx(P_POISON, 22, e.at, UP * .5f, 1.1f, 1.4f);
		if (e.n == K_BY_BLAST) { fx(P_MIST, 16, e.at, UP, 1.6f, 2); }
		break;
	case E_FALL: fx(P_DUST, 7, low, UP * .2f, 1.1f, 1.1f); break;
	case E_KNOCK: fx(P_DUST, 9, low, UP * .3f, 1.5f, 1.2f); break;
	case E_PERFECT: blink(a, {190, 214, 255, 255}, .26f); blurry(a, .5f); break;
	case E_KICK: case E_BASH: case E_SHOVE: if (e.whom >= 0) { star(e.at, 1.1f, 0); fx(P_DUST, 5, e.at, e.dir, .9f, .8f); } break;
	case E_CHARGED: if (e.who >= 0) { const Fighter &f = fighters[e.who]; V3 tip = f.hand + rot(f.q, v3(0, 0, -weapons[f.weapon].z1 * .9f)); star(tip, 1.5f, 3); fx(P_GOLD, 10, tip, UP * .4f, 1.1f); } break;
	case E_DISARM: star(e.at, 1.4f, 3); break;
	case E_THROWN: fx(P_DUST, 2, e.at, STILL, .6f); break;
	case E_STICK: fx(P_DUST, 3, e.at, STILL, .5f, .7f); fx(P_WOOD, 3, e.at, STILL, 1); break;
	case E_DEFLECT: case E_RETURN: star(e.at, 2, 4); blink(a, {255, 240, 210, 255}, .12f); break;
	case E_BREAK: fx(P_ICE, 8, e.at, UP, 1.8f, .8f); break;
	case E_BOOM:
		if (e.n == 1) { fx(P_RING, 1, v3(e.at.x, .03f, e.at.z), STILL, 0, 1.2f); fx(P_STONE, 12, low, UP * 2.2f, 1.6f); fxLight(low, 3, v3(.7f, .6f, .5f), .2f); }      /* a fist on the ground */
		else { fxBurst(e.at, clampf(e.power / 2.4f, .5f, 1.6f)); for (int s = 0; s < 2; s++) if (side(s) >= 0) blink(s, {255, 220, 170, 255}, .30f * clampf(1 - len(fighters[s].pos - e.at) / 9, 0, 1)); }
		break;
	case E_STATUS:
		if (e.n == ST_BURN) fx(P_FIRE, 10, e.at, UP, .8f, 1.2f); if (e.n == ST_SLOW) { fx(P_FROST, 8, e.at, STILL, .7f, 1.4f); fx(P_ICE, 8, e.at, UP, 1.3f); } if (e.n == ST_POISON) fx(P_POISON, 12, e.at, STILL, .8f); break;
	case E_HAZARD: if (e.n == HZ_FIRE) fx(P_FIRE, 14, e.at, UP, 1, 1.4f); else if (e.n == HZ_SPIKES) fx(P_MIST, 5, e.at, UP, .5f); if (d >= 0) feel[d].hurt = 1; break;
	case E_SECOND: { V3 p = e.who >= 0 ? middle(fighters[e.who]) : e.at; fx(P_HOLY, 50, p, UP * .6f, 1.4f, 1.5f); fx(P_RING, 1, v3(p.x, .03f, p.z), STILL, 0, 2); fxLight(p, 7, v3(1.8f, 1.4f, .6f), .8f); blink(a, {255, 236, 180, 255}, .5f); break; }
	default: break;
	}
}
void reactStep(float dt) {
	for (int i = 0; i < MAXF; i++) if (wet[i] > 0) {
		wet[i] -= dt; const Fighter &f = fighters[i]; if (!f.armed || !bloodLevel || f.state != ALIVE || rnd() > dt * (1 + wet[i] * 1.6f)) continue;
		fx(P_BLOOD, 1, f.hand + rot(f.q, v3(0, 0, -weapons[f.weapon].z1 * (.75f + .25f * rnd()))), v3(0, -.2f, 0), .04f, .7f);
	}
	if (!known) { known = true; seen = eventN; }
	while (const Event *e = eventNext(seen)) one(*e);
	dressStep(dt);
	for (auto &f : fighters) if (f.state != DOWN) {
		Outfit *o = skin(f.id); if (!o) continue; const V3 m = middle(f); auto rise = [&](float &v, float to) { v = fminf(to, v + dt * 5); if (v < 0) v = 0; };
		if (f.status[ST_BURN] > 0) {
			if (o->burn < 1) rise(o->burn, 1); int b = f.c.body[rand() % HELMET];
			fxFlame(m - v3(0, .1f, 0), .17f, dt); if (b >= 0 && bodies[b].used) fxStream(P_FIRE, 45, dt, bodies[b].pos, UP * .6f, .3f, .9f); lightAdd(m, 3.4f, v3(1.2f, .6f, .2f) * (.85f + .15f * sinf(fxClock * 23)));
		}
		if (f.status[ST_SLOW] > 0) { rise(o->ice, 1); fxStream(P_FROST, 9, dt, m + v3(0, -.3f, 0), UP * -.1f, .35f, 1.2f); fxStream(P_ICE, 3, dt, m, STILL, .6f, .7f); }
		if (f.status[ST_POISON] > 0) { rise(o->venom, 1); fxStream(P_POISON, 15, dt, m + v3(0, .2f, 0), STILL, .55f); }
		if (f.status[ST_STUN] > 0 || f.stun > .5f) { /* stars go round his head */
			int h = f.c.body[HEAD]; V3 at = h >= 0 && bodies[h].used ? bodies[h].pos + v3(0, .22f, 0) : m + v3(0, .6f, 0); static const Col gold = {255, 226, 130, 255};
			for (int i = 0; i < 3; i++) { float a = fxClock * 6 + i * 2.094f; fxStream(P_STAR, 40, dt, at + v3(cosf(a) * .19f, sinf(a * 2) * .02f, sinf(a) * .19f), STILL, 0, .26f, &gold); }
		}
		if (f.run > .7f) fxStream(P_DUST, 7, dt, v3(f.pos.x, .05f, f.pos.z), UP * .2f, .35f, .7f);
		if (f.charge > .3f) { V3 a = f.hand + rot(f.q, v3(0, 0, -weapons[f.weapon].z1 * (.4f + .55f * rnd()))); fxStream(P_GOLD, 22 * f.charge, dt, a, UP * .3f, .25f, .8f); lightAdd(a, 1.8f, v3(.9f, .7f, .35f) * f.charge); }
	}
	const float real = 1 / 60.f; for (auto &q : feel) { q.hurt = fmaxf(0, q.hurt - real * 1.8f); q.blur = fmaxf(0, q.blur - real * 1.9f); q.flash = fmaxf(0, q.flash - real * 1.8f); }
}
void reactPost(int s, bool dead, float blood) {
	PostFx &x = postFx[s]; Feel &q = feel[s];
	q.grey += ((dead ? .62f : 0) - q.grey) * (dead ? .03f : .2f);
	x.hurt = fmaxf(x.hurt, fmaxf(q.hurt * .62f, dead ? .4f : clampf((.42f - blood) * 1.9f, 0, .8f))); x.grey = fmaxf(x.grey, q.grey);
	x.blur = fmaxf(x.blur, q.blur * (cameraShot(s) ? .16f : game.slow < .7f ? .55f : .35f) + (game.slow < .5f ? .06f : 0));      /* people must stay clear, from the side even more */
	if (q.flash > x.flash) { x.flash = q.flash; x.flashC = q.c; }
}
