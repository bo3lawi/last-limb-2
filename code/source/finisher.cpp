/* Finishers, see finisher.h: when the sign appears, which swing it asks for, and the short executions that follow. An execution is a list of keys for the
 * blade of the one who does it and a few lines for the other one; the keys are written for a sword and a man of 1.80 m, aim() makes them fit. */
#include "rules.h"
#include "heart.h"
#include "finisher.h"
#include "fx.h"

/* name, seconds, moment of the blow, room between them (0: worked out from the weapon), style */
const FinishType finishTypes[FINISHERS] = {
	{"Whirlwind", 1.30f, .72f, 0, 70}, {"In two halves", 1.20f, .50f, 0, 70}, {"Split", 1.35f, .60f, 0, 90}, {"Skewered", 1.50f, .42f, 0, 70},
	{"Harmless", 1.50f, .40f, 0, 80}, {"The headsman", 1.45f, .78f, 0, 70}, {"Reaped", 1.50f, .42f, 0, 70}, {"Nailed down", 1.40f, .55f, 0, 60},
	{"Grape", 1.25f, .55f, 0, 60}, {"Hammered in", 1.40f, .56f, 0, 70}, {"Home run", 1.20f, .50f, 0, 80}, {"Over the shoulder", 1.60f, .36f, 0, 90},
	{"That was his", 1.55f, .85f, 0, 90}, {"This way please", 1.45f, .62f, .72f, 90}, {"Scissors", 1.25f, .56f, 0, 80}, {"Snap", 1.25f, .60f, .50f, 70}, {"Ice breaker", 1.15f, .50f, 0, 70},
	{"Criss cross", 1.45f, .42f, 0, 90}, {"Uncorked", 1.40f, .46f, 0, 80}, {"Slapped silly", 1.55f, 1.02f, 0, 100},
};
Finisher finishers[2]; FinishRules finishRules;
static float marked[MAXF];                                 /* his guard was broken or his blow parried a moment ago */
static u32 seen;
void finishReset() {
	for (auto &f : finishers) { f = Finisher(); f.offer = f.on = false; f.victim = f.kind = -1; f.done = 0; f.rest = 0; for (int &k : f.last) k = -1; }
	for (float &m : marked) m = 0;
	finishRules = FinishRules(); seen = eventN;
}

/* ------------------------------------------------------------------ the keys */
/* seconds; blade: to the left, up, turned (degrees); hand: pushed forward, higher (metres); body: turned (degrees), further away (metres), chest forward (radians).
 * Written for a cut to the left; for one to the right everything is mirrored */
struct Key { float t, yaw, pitch, roll, push, high, turn, back, lean; };
static const Key kSpin[] = {{0, -70, 5, 90, 0, .10f, 0, .25f, 0}, {.24f, -100, 0, 90, 0, .15f, -55, .20f, .1f}, {.72f, 0, 3, 90, .05f, .26f, 360, 0, .05f}, {.86f, 95, 0, 90, 0, .20f, 385, .05f, 0}, {1.30f, 60, -25, 60, 0, 0, 360, .15f, 0}};
static const Key kAcross[] = {{0, -80, 10, 90, 0, 0, 0, .2f, 0}, {.28f, -125, 15, 90, 0, 0, -35, .25f, 0}, {.50f, 0, -12, 90, .06f, -.02f, 25, 0, .15f}, {.64f, 110, -10, 90, 0, -.05f, 55, .05f, .2f}, {1.20f, 70, -30, 70, 0, 0, 0, .15f, 0}};
static const Key kSplit[] = {{0, 0, 60, 0, 0, .10f, 0, .2f, 0}, {.36f, 4, 128, 0, 0, .25f, 0, .25f, -.2f}, {.60f, 0, -5, 0, .05f, 0, 0, 0, .25f}, {.70f, 0, -64, 0, 0, -.25f, 0, 0, .5f}, {.95f, 0, -64, 0, 0, -.25f, 0, 0, .5f}, {1.35f, 0, -10, 0, 0, 0, 0, .25f, 0}};
static const Key kRun[] = {{0, -5, 0, 0, -.05f, 0, 0, .35f, 0}, {.25f, -8, 0, 0, -.22f, -.02f, -20, .40f, -.05f}, {.42f, 0, 0, 0, .16f, 0, 10, 0, .2f}, {.82f, 0, 4, 0, .14f, .02f, 10, 0, .15f}, {.95f, 0, 3, 0, .02f, 0, 0, .04f, -.1f}, {1.08f, 0, 5, 0, -.18f, 0, -10, .3f, -.1f}, {1.50f, -20, 35, 0, 0, 0, 0, .4f, 0}};
static const Key kArms[] = {{0, 25, -50, 0, 0, 0, 0, .2f, 0}, {.22f, 25, -75, 0, 0, -.1f, 15, .2f, .15f}, {.40f, 20, 10, 0, .05f, 0, 15, 0, 0}, {.50f, 18, 88, 0, 0, .2f, 10, .02f, -.15f}, {.62f, -18, 105, 0, 0, .25f, -10, .02f, -.1f}, {.76f, -18, 5, 0, .05f, 0, -15, 0, .15f}, {.86f, -20, -60, 0, 0, -.2f, -15, 0, .3f}, {1.10f, -30, -20, 0, 0, 0, 0, .05f, -.1f}, {1.50f, -20, 25, 0, 0, 0, 0, .3f, 0}};
static const Key kKneel[] = {{0, -10, 50, 0, 0, 0, 0, .2f, 0}, {.42f, -4, 122, 0, 0, .28f, 0, .1f, -.25f}, {.60f, -4, 126, 0, 0, .3f, 0, .1f, -.28f}, {.78f, 0, -14, 0, .05f, -.12f, 0, 0, .35f}, {.87f, 0, -60, 0, 0, -.35f, 0, 0, .5f}, {1.05f, 0, -60, 0, 0, -.35f, 0, 0, .5f}, {1.45f, -20, 20, 0, 0, 0, 0, .25f, 0}};
static const Key kLegs[] = {{0, -80, -20, 90, 0, -.1f, 0, .2f, .1f}, {.25f, -118, -18, 90, 0, -.15f, -30, .25f, .25f}, {.42f, 0, -42, 90, .05f, -.35f, 20, 0, .5f}, {.54f, 100, -35, 90, 0, -.3f, 45, .05f, .4f}, {.80f, 5, 118, 0, 0, .25f, 0, -.05f, -.2f}, {.92f, 0, 122, 0, 0, .28f, 0, -.05f, -.25f}, {1.05f, 0, -52, 0, 0, -.3f, 0, 0, .5f}, {1.20f, 0, -55, 0, 0, -.3f, 0, 0, .5f}, {1.50f, -15, 15, 0, 0, 0, 0, .2f, 0}};
static const Key kStomp[] = {{0, 0, 60, 0, 0, 0, 0, .1f, 0}, {.34f, 0, 124, 0, 0, .25f, 0, .1f, -.2f}, {.55f, 0, -55, 0, .05f, -.3f, 0, 0, .55f}, {.80f, 0, -55, 0, .05f, -.3f, 0, 0, .55f}, {1.25f, -15, 15, 0, 0, 0, 0, .2f, 0}};
static const Key kSkull[] = {{0, 0, 60, 0, 0, .05f, 0, .2f, 0}, {.36f, 0, 124, 0, 0, .28f, 0, .2f, -.2f}, {.56f, 0, 8, 0, .05f, .15f, 0, 0, .2f}, {.66f, 0, -25, 0, .03f, 0, 0, 0, .3f}, {.95f, 0, -25, 0, .03f, 0, 0, 0, .25f}, {1.40f, -20, 25, 0, 0, 0, 0, .3f, 0}};
static const Key kFly[] = {{0, -30, -20, -20, 0, 0, 0, .2f, .1f}, {.30f, -55, -95, -20, 0, -.15f, -35, .2f, .3f}, {.50f, -4, 15, 0, .05f, .15f, 15, 0, 0}, {.62f, 10, 112, 0, 0, .3f, 25, 0, -.28f}, {.85f, 12, 118, 0, 0, .3f, 20, .05f, -.2f}, {1.20f, -10, 25, 0, 0, 0, 0, .2f, 0}};
static const Key kLift[] = {{0, 0, -5, 0, -.10f, -.05f, 0, .35f, 0}, {.20f, 0, -8, 0, -.22f, -.1f, -20, .4f, .1f}, {.36f, 0, 0, 0, .12f, -.1f, 10, 0, .25f}, {.55f, 0, 6, 0, .10f, -.05f, 0, 0, .2f}, {.92f, 0, 80, 0, -.05f, .15f, 0, .1f, -.15f}, {1.06f, 0, 132, 0, 0, .25f, 0, .1f, -.3f}, {1.60f, -10, 30, 0, 0, 0, 0, .1f, 0}};
static const Key kPin[] = {{0, 0, -30, 0, 0, .2f, 0, .1f, 0}, {.34f, 0, -76, 0, 0, .3f, 0, 0, -.1f}, {.55f, 0, -76, 0, 0, 0, 0, 0, .5f}, {.92f, 0, -76, 0, 0, 0, 0, 0, .5f}, {1.10f, 0, -70, 0, 0, .3f, 0, .1f, .1f}, {1.40f, -15, 10, 0, 0, 0, 0, .3f, 0}};
static const Key kOwn[] = {{0, -60, -40, 0, 0, -.2f, 0, .2f, 0}, {.30f, -70, -50, 0, 0, -.25f, 20, 0, .1f}, {.85f, -75, -50, 0, -.05f, -.25f, 25, 0, .25f}, {1.10f, -70, -45, 0, 0, -.2f, 10, .1f, 0}, {1.55f, -20, 20, 0, 0, 0, 0, .3f, 0}};
static const Key kHazard[] = {{0, -60, -40, 0, 0, -.2f, 0, .1f, 0}, {.25f, -70, -50, 0, 0, -.2f, 0, 0, .1f}, {.45f, -75, -45, 0, 0, -.2f, 0, 0, -.15f}, {.62f, -60, -40, 0, .1f, -.1f, 0, 0, .3f}, {.80f, -60, -30, 0, .1f, -.1f, 0, 0, .25f}, {1.45f, -20, 25, 0, 0, 0, 0, .2f, 0}};
static const Key kScissors[] = {{0, -20, 20, 90, 0, .1f, 0, .2f, 0}, {.32f, -52, 5, 90, 0, .22f, 0, .1f, -.05f}, {.44f, -46, 3, 90, .08f, .24f, 0, 0, 0}, {.56f, 24, 3, 90, .06f, .24f, 0, 0, .1f}, {.68f, 62, 0, 90, 0, .2f, 0, 0, .1f}, {1.25f, -10, 25, 40, 0, 0, 0, .2f, 0}};
static const Key kNeck[] = {{0, 0, 10, 0, 0, .1f, 0, .1f, 0}, {.30f, -10, 25, 0, 0, .25f, 0, 0, .05f}, {.50f, -10, 25, 0, 0, .25f, -12, 0, .05f}, {.60f, 10, 25, 0, 0, .25f, 25, 0, .05f}, {.80f, 10, 20, 0, 0, .2f, 25, .05f, 0}, {1.25f, 0, 10, 0, 0, 0, 0, .2f, 0}};
static const Key kCross[] = {{0, -40, 35, 45, 0, .05f, 0, .2f, 0}, {.24f, -72, 62, 45, 0, .2f, -28, .22f, -.05f}, {.42f, 0, -4, 45, .06f, 0, 10, 0, .2f}, {.56f, 62, -52, 45, 0, -.2f, 35, .02f, .3f}, {.66f, 74, 40, -45, 0, .15f, 34, .1f, .05f}, {.80f, 0, -4, -45, .06f, 0, -10, 0, .2f}, {.94f, -62, -52, -45, 0, -.2f, -35, .02f, .3f}, {1.45f, -20, 15, 0, 0, 0, 0, .25f, 0}};
static const Key kCork[] = {{0, -10, -30, 0, 0, 0, 0, .2f, .1f}, {.30f, 0, -88, 0, 0, -.2f, -12, .2f, .35f}, {.46f, 0, 22, 0, .06f, .2f, 0, 0, 0}, {.60f, 0, 112, 0, 0, .3f, 8, .02f, -.28f}, {.90f, 0, 116, 0, 0, .3f, 6, .05f, -.2f}, {1.40f, -15, 20, 0, 0, 0, 0, .25f, 0}};
static const Key kSlaps[] = {{0, -50, 10, 60, 0, .1f, 0, .1f, 0}, {.18f, -85, 12, 70, 0, .15f, -25, .1f, 0}, {.30f, 0, 10, 80, .04f, .16f, 5, 0, .08f}, {.41f, 80, 12, 100, 0, .15f, 28, .04f, 0}, {.52f, 0, 10, 100, .04f, .16f, -5, 0, .08f}, {.63f, -85, 12, 80, 0, .15f, -28, .04f, 0}, {.74f, 0, 10, 80, .04f, .16f, 5, 0, .1f}, {.88f, 30, -80, 20, 0, -.2f, 25, .12f, .3f}, {1.02f, 0, 18, 0, .05f, .15f, 0, 0, 0}, {1.16f, -10, 112, 0, 0, .3f, -15, 0, -.25f}, {1.55f, -10, 25, 0, 0, 0, 0, .2f, 0}};
#define K_(k) {k, sizeof k / sizeof *k}
static const struct { const Key *k; int n; } scripts[FINISHERS] = {K_(kSpin), K_(kAcross), K_(kSplit), K_(kRun), K_(kArms), K_(kKneel), K_(kLegs), K_(kPin), K_(kStomp), K_(kSkull), K_(kFly), K_(kLift), K_(kOwn), K_(kHazard), K_(kScissors), K_(kNeck), K_(kAcross), K_(kCross), K_(kCork), K_(kSlaps)};
#undef K_
/* One flowing line through all keys: it slows down only where the movement turns round, and never shoots past a key (monotone cubic) */
static Key keyAt(int kind, float t, float) {
	const Key *k = scripts[kind].k; const int n = scripts[kind].n; int i = 0; while (i < n - 2 && t >= k[i + 1].t) i++;
	const float h = k[i + 1].t - k[i].t, x = clampf((t - k[i].t) / h, 0, 1), x2 = x * x, x3 = x2 * x; Key r; float *o = &r.t;
	for (int f = 0; f < 9; f++) {
		auto v = [&](int j) { return (&k[j].t)[f]; }; auto rise = [&](int j) { return (v(j + 1) - v(j)) / (k[j + 1].t - k[j].t); };
		auto slope = [&](int j) { if (j <= 0 || j >= n - 1) return 0.f; const float a = rise(j - 1), b = rise(j); return a * b <= 0 ? 0.f : 2 * a * b / (a + b); };
		o[f] = v(i) * (2 * x3 - 3 * x2 + 1) + v(i + 1) * (3 * x2 - 2 * x3) + h * (slope(i) * (x3 - 2 * x2 + x) + slope(i + 1) * (x3 - x2));
	}
	return r;
}

/* ------------------------------------------------------------------ what can be done to him */
static bool lies(const Fighter &V) { return V.fallen > 0; }
static bool edged(int w) { return weapons[w].kind == K_EDGE || w == W_RAPIER; }
static bool blunt(int w) { return weapons[w].kind == K_BLUNT && w != W_FIST && w != W_BOW; }
static bool pushes(int w) { return weapons[w].stab >= .6f && weapons[w].kind != K_BLUNT; }
static bool rooted(const Fighter &V) { return V.mods.flags & MF_STEADY || V.c.size > 1.2f; }          /* too heavy to be lifted or thrown */
/* a trap he can be thrown into: its number, which swing asks for it */
static int trapFor(const Fighter &A, const Fighter &V, int &way) {
	int best = -1; float least = 3.1f;
	for (int i = 0; i < hazardN; i++) {
		const Hazard &h = hazards[i]; V3 d = h.at - V.pos; d.y = 0; float l = len(d) - fminf(h.x, h.z) * .6f; if (l > least || placeHazard(V.pos, 0) == i || !placeSee(V.pos + v3(0, 1, 0), h.at + v3(0, 1, 0))) continue;
		float ahead = dot(norm(d), facing(A)), right = dot(norm(d), rightOf(A)); if (ahead < -.55f) continue;          /* behind the player: no */
		least = l; best = i; way = fabsf(right) > .55f ? right > 0 ? FW_RIGHT : FW_LEFT : FW_STAB;
	}
	return best;
}
static bool can(const Fighter &A, const Fighter &V, int k) {
	const int w = A.weapon; const Weapon &W = weapons[w]; const bool flat = lies(V), bare = w == W_FIST || w == W_BOW, long_ = W.twoHanded && W.z1 > 1.25f; int way;
	if (V.mods.flags & MF_NOFINISH || !has(V.c, CHEST) || !has(V.c, HEAD)) return false;
	const bool knees = V.legs < 2 || V.begging > 0;
	switch (k) {
	case FK_SPIN: return !flat && !knees && edged(w) && W.z1 > .45f && w != W_RAPIER;
	case FK_ACROSS: return !flat && !knees && edged(w) && W.z1 > .6f && w != W_RAPIER;
	case FK_SPLIT: return !flat && !knees && edged(w) && (W.power > 1.1f || w == W_SWORD);
	case FK_RUN: return !flat && !knees && pushes(w);
	case FK_ARMS: return !flat && !knees && edged(w) && W.z1 > .45f && V.arms == 2 && has(V.c, FARM_L) && has(V.c, FARM_R) && !long_;
	case FK_KNEEL: return !flat && edged(w) && W.z1 > .45f && w != W_RAPIER;
	case FK_LEGS: return !flat && V.legs == 2 && V.begging <= 0 && edged(w) && W.z1 > .6f && w != W_RAPIER;
	case FK_PIN: return flat && pushes(w);
	case FK_STOMP: return flat && (blunt(w) || bare || (edged(w) && W.stab < .6f));
	case FK_SKULL: return !flat && blunt(w);
	case FK_FLY: return !flat && !knees && blunt(w) && !rooted(V);
	case FK_LIFT: return !flat && !knees && long_ && W.stab >= .7f && !rooted(V);
	case FK_OWN: return !flat && !knees && V.arms == 2 && !W.twoHanded && A.arms == 2 && V.armed && (weapons[V.weapon].kind != K_BLUNT) && !(weapons[V.weapon].flags & WF_LOOSE) && weapons[V.weapon].z1 < 1.2f && weapons[V.weapon].z1 > .35f && !(A.two && W.dual);
	case FK_HAZARD: return !flat && !knees && !rooted(V) && A.arms > 0 && trapFor(A, V, way) >= 0;
	case FK_SCISSORS: return !flat && !knees && A.two && W.dual;
	case FK_NECK: return !flat && bare && A.arms == 2 && !(V.c.size > 1.2f);
	case FK_SHATTER: return !flat && !bare && V.status[ST_SLOW] > .5f;
	case FK_CROSS: return !flat && !knees && edged(w) && W.z1 > .6f && w != W_RAPIER && !long_;
	case FK_CORK: return !flat && !knees && edged(w) && W.z1 > .45f && w != W_RAPIER;
	case FK_SLAPS: return !flat && !knees && !rooted(V) && (w == W_FISH || w == W_CLUB || w == W_TORCH || w == W_FIST);
	}
	return false;
}
static int wayOf(const Fighter &A, const Fighter &V, int k) {
	const int side = rnd() < .5f ? FW_LEFT : FW_RIGHT; int way = side;
	switch (k) {
	case FK_SPLIT: case FK_KNEEL: case FK_PIN: case FK_STOMP: case FK_SKULL: return FW_DOWN;
	case FK_RUN: case FK_SCISSORS: return FW_STAB;
	case FK_ARMS: case FK_FLY: case FK_LIFT: case FK_CORK: return FW_UP;
	case FK_HAZARD: trapFor(A, V, way); return way;
	}
	return side;
}
/* the new ones first, those that need something special before the everyday ones */
static int choose(const Finisher &f, const Fighter &A, const Fighter &V) {
	if (finishRules.only >= 0) return can(A, V, finishRules.only) ? finishRules.only : -1;
	static const float often[FINISHERS] = {1.1f, 1.1f, 1.0f, 1.0f, 1.0f, .3f, .8f, 1, 1, 1, 1, 1.6f, .7f, 3.5f, 1.6f, 1, 6, 1.1f, 1.1f, .8f};
	int best = -1; float most = 0;
	for (int k = 0; k < FINISHERS; k++) {
		if (!can(A, V, k)) continue;
		float v = often[k] * (.35f + rnd()); if (k == FK_SLAPS && A.weapon == W_FISH) v *= 9; if (k == FK_KNEEL && V.begging > 0) v *= 6;
		for (int i = 0; i < 3; i++) if (f.last[i] == k) v *= .12f + .12f * i;
		if (v > most) { most = v; best = k; }
	}
	return best;
}
/* broken enough for the sign? */
static bool broken(const Fighter &V) {
	if (game.versus) return V.player && V.state == ALIVE && V.safe <= 0 && V.busy <= 0 && V.dodge <= 0 && V.rising <= .4f && (V.blood < .30f || V.arms + V.legs < 3) && (V.fallen > .35f || V.stagger > .3f || V.stun > .25f || (marked[V.id] > 0 && V.blood < .22f));
	if (V.state != ALIVE || V.player || V.safe > 0 || V.busy > 0 || V.dodge > 0 || V.rising > .4f || V.mods.flags & MF_NOFINISH) return false;
	const bool boss = V.type && V.type->flags & FB_BOSS, weak = V.type && V.type->cost <= 1 && !boss;
	if (boss && V.blood > .2f) return false;
	const bool sore = V.blood < .72f || V.arms + V.legs < 4;
	if (heartKneels(V.id)) return false;                      /* no sign asks for him: that is your own decision */
	if (V.begging > 0) return V.begging < 6.4f;
	if (V.fallen > .35f) return sore || (weak && V.blood < .97f);
	if (V.status[ST_SLOW] > 1 && sore) return true;
	if (V.status[ST_STUN] > .3f && sore) return true;
	if (marked[V.id] > 0 && V.stagger > .25f) return sore || weak;
	return V.stagger > .7f && (V.blood < .45f || V.arms + V.legs < 4);
}

/* ------------------------------------------------------------------ the sign */
static bool ready(const Fighter &A) { return A.player && upright(A) && A.busy <= 0 && A.stun <= 0 && A.stagger < .4f && A.legs == 2 && A.arms > 0 && A.armed && A.held < 0 && A.grab <= 0; }
static float farthest(const Fighter &A) { return fmaxf(weapons[A.weapon].z1, .5f) + 1.45f; }
static bool taken(int slot, int victim) { const Finisher &o = finishers[1 - slot]; return (o.on || o.offer) && o.victim == victim; }
bool finishOffer(int slot, int victim, int kind) {
	if (slot < 0 || slot > 1 || !alive(slot) || !alive(victim) || taken(slot, victim)) return false;
	Finisher &f = finishers[slot]; Fighter &A = fighters[slot], &V = fighters[victim]; if (f.on || !ready(A)) return false;
	int k = kind >= 0 ? can(A, V, kind) ? kind : -1 : choose(f, A, V); if (k < 0) return false;
	f.offer = true; f.victim = victim; f.kind = k; f.way = wayOf(A, V, k); f.all = f.left = finishRules.seconds; f.match = f.swung = f.fight = 0; if (game.versus) say(V, "SHAKE FREE! QUICK!", SAY_BAD);
	event(E_SIGN, slot, victim, V.pos + v3(0, 1.2f, 0), f.left, f.way); return true;
}
static void cancel(Finisher &f, float rest) { f.offer = false; f.victim = -1; f.match = f.swung = 0; f.rest = rest; }
static const V3 ways[FW_WAYS] = {{-1, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, -1}};
static void begin(int slot);
/* two players: the one who is about to die swings his weapon wildly and tears himself loose; true: he is free */
static bool struggle(Finisher &f, Fighter &A, Fighter &V, float dt) {
	const float s = human(V) ? len(V.w) : 0; f.fight = clampf(f.fight + (s > 3.2f ? dt : -.4f * dt), 0, 9);
	if (human(V) ? f.fight < .60f : rnd() > dt * .35f) return false;
	V.stagger = V.stun = 0; V.fallen = fminf(V.fallen, .1f); V.safe = .7f; V.stamina = fmaxf(V.stamina, .4f); pushBack(A, norm(A.pos - V.pos) * 4.5f); stagger(A, .35f); jolt(A, .8f); play(S_CLANG, .8f, .8f); say(V, "FREE!", SAY_GOOD); say(A, "GOT AWAY", SAY_BAD); return true;
}
/* how well the tip goes the way that was asked for */
static float agrees(const Fighter &A, int way, V3 vel) {
	V3 v = rot(rotY(-A.yaw), vel); v.z = way == FW_STAB ? v.z : 0; float l = len(v); return l > .5f ? dot(v, ways[way]) / l : 0;
}
static void watch(int slot, float dt) {
	Finisher &f = finishers[slot]; Fighter &A = fighters[slot], &V = fighters[f.victim];
	V3 n = V.pos - A.pos; n.y = 0; const float d = len(n);
	if (V.state != ALIVE || V.busy > 0 || !ready(A) || d > farthest(A) + .5f || !can(A, V, f.kind) || (f.left -= dt) <= 0) { cancel(f, f.left <= 0 ? game.versus ? 5 : finishRules.rest : .4f); return; }
	if (game.versus && struggle(f, A, V, dt)) { cancel(f, 5); return; }
	/* he stays broken as long as the sign says so */
	if (V.fallen > 0) V.fallen = fmaxf(V.fallen, f.left + .15f); else if (V.begging <= 0) V.stagger = fmaxf(V.stagger, f.left + .1f);
	V3 c = has(V.c, CHEST) ? bodies[V.c.body[CHEST]].pos : V.pos + v3(0, 1.2f, 0); f.at = c + v3(0, V.fallen > 0 ? .45f : .05f, 0) + norm(A.pos - V.pos) * .35f;
	const V3 b = rot(A.q, v3(0, 0, -1)); V3 w = A.w - b * dot(A.w, b); const float s = len(w), k = agrees(A, f.way, cross(w, b)); bool wild = A.rush > .75f;
	if (f.way == FW_STAB) { f.match = A.jab ? 1 : clampf(A.pThrust * 4, 0, .8f); if (A.jab && !wild && dot(norm(n), b) > .55f && d < farthest(A)) { begin(slot); return; } }
	else {
		if (s > 4.5f && k > .66f && !wild) f.swung += s * dt; else f.swung = fmaxf(0, f.swung - 3 * dt);
		f.match = clampf(f.swung / .75f, 0, 1); if (f.swung > .75f && d < farthest(A)) begin(slot);
	}
}
/* the blade got there before the swing was long enough: the same thing */
bool finishBlow(Fighter &A, Fighter &V, V3 vel, bool stab) {
	if (!A.player || A.id > 1) return false;
	Finisher &f = finishers[A.id]; if (!f.offer || f.victim != V.id || A.rush > .75f || A.offhand) return false;
	if (f.way == FW_STAB ? !stab : stab || agrees(A, f.way, vel) < .62f || len(vel) < 3) return false;
	begin(A.id); return true;
}

/* ------------------------------------------------------------------ the execution */
static V3 boneAt(const Fighter &V, int bone, V3 l) { /* a place of the unposed man, as it lies now */
	if (!has(V.c, bone)) return V.pos + l; const Body &b = bodies[V.c.body[bone]]; return toWorld(b, l * V.c.size - b.org);
}
static float middle(const Weapon &W) { return W.z0 + (W.z1 - W.z0) * .55f; }
static float roomOf(const Fighter &A, const Fighter &V, int k) {
	const Weapon &W = weapons[A.weapon]; if (finishTypes[k].dist > 0) return finishTypes[k].dist * (.5f + .5f * V.c.size);
	const float z = W.flags & WF_CHAIN ? CHAIN_AT + CHAIN : middle(W);
	switch (k) {
	case FK_RUN: return clampf(.62f + W.z1 - .30f, .75f, 1.95f);
	case FK_LIFT: return clampf(.62f + W.z1 - .35f, .9f, 1.9f);
	case FK_KNEEL: return .40f + z + .30f;
	case FK_LEGS: return .45f + z * .75f;
	case FK_STOMP: return .40f + z * .60f;
	case FK_PIN: return .42f + W.z1 * .22f;
	case FK_OWN: return clampf(.38f + weapons[V.weapon].z1 * .70f, .7f, 1.15f);
	}
	return clampf(.46f + z, .62f, 1.75f) + (V.c.size - 1) * .3f;
}
static void begin(int slot) {
	Finisher &f = finishers[slot]; Fighter &A = fighters[slot], &V = fighters[f.victim]; const FinishType &T = finishTypes[f.kind];
	f.offer = false; f.on = true; f.struck = false; f.t = 0; f.dur = T.dur; f.hit = T.hit; f.did = 0; f.match = 1; f.last[2] = f.last[1]; f.last[1] = f.last[0]; f.last[0] = f.kind;
	V3 center = lies(V) ? boneAt(V, f.kind == FK_STOMP ? HEAD : CHEST, v3(0, f.kind == FK_STOMP ? 1.62f : 1.25f, 0)) : V.pos; center.y = 0;
	V3 d = A.pos - center; d.y = 0; d = len(d) > .05f ? norm(d) : facing(A) * -1; const float room = roomOf(A, V, f.kind);
	f.from = A.pos; f.from2 = V.pos; f.to = placeClamp(center + d * room, .3f); f.yaw0 = A.yaw; f.yaw1 = atan2f(d.x, d.z); f.yawV0 = V.yaw; f.yawV1 = f.yaw1 + M_PI; f.q0 = A.q; f.h0 = A.hand - A.pos;
	f.side = f.way == FW_LEFT ? 1 : -1;
	/* near a wall there may be no room for the player: then the other one comes to him */
	V3 gap = center - f.to; gap.y = 0; if (!lies(V) && fabsf(len(gap) - room) > .1f) f.from2 = placeClamp(f.to - d * room, .3f);
	A.busy = V.busy = 1; A.safe = fmaxf(A.safe, .3f); V.safe = 0; A.stagger = 0; A.riposte = 0; A.charge = 0; A.charged = false; A.kick = A.bash = -1; A.dodge = 0; A.whooshed = false; A.push = v3(0, 0, 0); V.push = v3(0, 0, 0);
	Mind &m = minds[V.id]; m.st = M_STAGGER; m.t = 0; m.token = false; V.kick = V.bash = -1; acts[A.id].led = acts[V.id].led = true; V.dodge = 0; V.begging = V.begging > 0 ? 7 : 0;
	/* the others hold their breath */
	for (auto &o : fighters) if (o.state == ALIVE && o.id != V.id && hostile(o, A) && !o.player && flat(o.pos - A.pos) < 5) { minds[o.id].cool = fmaxf(minds[o.id].cool, .9f + rnd() * .5f); }
	event(E_FINISH, A.id, V.id, V.pos + v3(0, 1, 0), f.dur, f.kind); play(S_WHOOSH, .5f, .7f); buzz(A, .1f);
}
void finishNow(int slot) { if (finishers[slot].offer) begin(slot); }
/* once, when the time has come */
static bool at(Finisher &f, int n, float t) { if (f.t < t || f.did & 1u << n) return false; f.did |= 1u << n; return true; }
static void landed(Finisher &f, Fighter &A, Fighter &V, V3 p, bool last = true) {
	V.safe = 0; V.lastBy = A.id; V.hurtAgo = 0; const bool alone = !game.split; game.hitstop = alone ? .07f : .03f; slowMotion(alone ? .28f : .5f, alone ? .34f : .15f); jolt(A, 1.3f); buzz(A, .28f); game.excite = 1;
	if (!f.struck) { f.struck = true; event(E_FINISHED, A.id, V.id, p, 1, f.kind); } A.stained = fminf(1, A.stained + .4f); (void)last;
}
/* he is dead now, and stands until he is let go */
static void dead(Fighter &A, Fighter &V, int how) {
	if (V.state == ALIVE) { V.begging = 0; kill(V, 9, A.id, how); }
	if (V.state == DYING) V.timer = 9; else { acts[V.id] = Act(); V.busy = 0; }              /* a second life */
}
static void drop(Fighter &V, V3 v, V3 spin = v3(0, 0, 0)) {
	if (V.state != DYING) { V.busy = 0; acts[V.id].led = false; return; }
	Act &X = acts[V.id]; X.falls = true; X.fall = v; X.spin = spin; V.timer = 0; V.busy = 0;
}
static void gore(V3 p, V3 dir, int n, float force) { bleed(p, dir, n, force, .7f); spray(p, cross(dir, v3(0, 1, .1f)), dir, force); }
static bool fleshy(const Fighter &V) { return has(V.c, CHEST) && polys[bodies[V.c.body[CHEST]].poly[0]].mat == M_FLESH; }

/* the place the blow is meant for */
static V3 aim(const Finisher &f, const Fighter &A, const Fighter &V) {
	switch (f.kind) {
	case FK_SPIN: case FK_SCISSORS: case FK_CORK: return boneAt(V, HEAD, v3(0, 1.49f, 0));
	case FK_CROSS: return V.pos + v3(0, (f.t < .6f ? 1.28f : 1.0f) * V.c.size, 0);
	case FK_SLAPS: return boneAt(V, HEAD, v3(0, f.t < .86f ? 1.60f : 1.50f, .05f));
	case FK_KNEEL: return boneAt(V, HEAD, v3(0, 1.50f, 0));
	case FK_SKULL: return boneAt(V, HEAD, v3(0, 1.80f, 0));
	case FK_SPLIT: return boneAt(V, CHEST, v3(0, 1.55f, 0));
	case FK_FLY: return boneAt(V, HEAD, v3(0, 1.55f, .06f));
	case FK_STOMP: return boneAt(V, HEAD, v3(0, 1.66f, 0));
	case FK_PIN: return boneAt(V, CHEST, v3(0, 1.25f, 0));
	case FK_LEGS: return f.t < .7f ? V.pos + v3(0, .48f * V.c.size, 0) : boneAt(V, CHEST, v3(0, 1.3f, 0));
	case FK_ACROSS: return V.pos + v3(0, 1.10f * V.c.size, 0);
	case FK_ARMS: return f.t < .58f ? boneAt(V, UARM_R, v3(-.22f, 1.24f, 0)) : boneAt(V, UARM_L, v3(.22f, 1.24f, 0));
	}
	return V.pos + v3(0, 1.22f * V.c.size, 0);
}
static void playOne(int slot, float dt) {
	Finisher &f = finishers[slot]; Fighter &A = fighters[slot]; Fighter &V = fighters[f.victim]; Act &X = acts[A.id], &Y = acts[V.id]; const Weapon &W = weapons[A.weapon];
	f.t += dt; const bool there = V.busy > 0 && V.state != DOWN;      /* he is still part of it */
	const bool mirror = f.way == FW_RIGHT && f.kind != FK_HAZARD; const float m = mirror ? -1 : 1, in = clampf(f.t / .18f, 0, 1), come = in * in * (3 - 2 * in);
	Key k = keyAt(f.kind, f.t, f.hit); const float DEG = M_PI / 180;
	A.busy = .5f; A.safe = fmaxf(A.safe, .3f); if (there) { V.busy = .5f; if (V.state == ALIVE) V.safe = .3f; }
	/* where they stand */
	float turnTo = f.yaw1 - f.yaw0; while (turnTo > M_PI) turnTo -= 2 * M_PI; while (turnTo < -M_PI) turnTo += 2 * M_PI; A.yaw = f.yaw0 + turnTo * come;
	V3 back = rot(rotY(f.yaw1), v3(0, 0, 1)); const float low = lies(V) && W.z1 < .55f ? .42f : f.kind == FK_LEGS && f.t < .7f ? .16f : 0;
	V3 stand = f.to + back * k.back; if (f.t > f.dur * .6f) stand = placeClamp(stand, .3f); A.pos = lerp(f.from, stand, come); A.vel = v3(0, 0, 0); A.walk += dt * 4 * (1 - in);
	A.drop = lerpf(A.drop, low, fminf(1, 14 * dt)); X.lean = k.lean; X.turn = k.turn * m * DEG; X.knees = low > .3f ? .6f : 0;
	if (there && !lies(V)) {
		float t2 = f.yawV1 - f.yawV0; while (t2 > M_PI) t2 -= 2 * M_PI; while (t2 < -M_PI) t2 += 2 * M_PI; V.yaw = f.yawV0 + t2 * come; V3 want = f.from2; if (f.kind == FK_HAZARD) want = f.from2; V.pos = lerp(V.pos, want, come); V.vel = v3(0, 0, 0);
	} else if (there) V.fallen = fmaxf(V.fallen, .6f);
	/* the blade */
	A.pHand = A.hand; A.pQ = A.q; const Q Yq = rotY(A.yaw + X.turn), q = gripOf(A, Yq * (rotY(k.yaw * m * DEG) * rotX(k.pitch * DEG) * rotZ(k.roll * m * DEG))); V3 l = rot(conj(Yq) * q, v3(0, 0, -1));
	const float size = A.c.size; V3 h = v3(A.lefty ? -.10f : .10f, 1.27f, -.02f) * size + norm(v3(l.x * .85f, l.y * .75f - .1f, l.z * .55f - .75f)) * (A.reach + k.push); h.y += k.high - A.drop; h.y = fmaxf(h.y, .15f); V3 hand = A.pos + rot(Yq, h);
	const V3 F = rot(q, v3(0, 0, -1)), P = aim(f, A, V); const float zs = W.flags & WF_CHAIN ? CHAIN_AT + CHAIN * .8f : middle(W);
	if (f.kind == FK_PIN) { /* straight down; how far the point is above him comes from the keys */
		const float up = f.t < .34f ? clampf(f.t / .34f, 0, 1) * .42f : f.t < .55f ? .42f * (1 - powf((f.t - .34f) / .21f, 2)) : f.t < .92f ? 0 : clampf((f.t - .92f) / .2f, 0, 1) * .5f;
		if (f.t < 1.12f) { V3 c = P; c.y = fmaxf(c.y, .1f); hand = lerp(hand, c - F * (W.z1 - .10f - up), clampf(f.t / .25f, 0, 1) * (1 - clampf((f.t - 1.0f) / .12f, 0, 1))); }
	} else if (there || f.t < f.hit + .1f) { /* near the moment of the blow the blade finds its mark */
		static const float second[FINISHERS] = {0, 0, 0, 0, .76f, 0, 1.05f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, .80f}; float b = fmaxf(0, 1 - fabsf(f.t - f.hit) / .16f); if (second[f.kind] > 0) b = fmaxf(b, 1 - fabsf(f.t - second[f.kind]) / .16f);
		if (f.kind == FK_SLAPS) for (float s : {.30f, .52f, .74f}) b = fmaxf(b, 1 - fabsf(f.t - s) / .11f);
		if (f.kind == FK_RUN || f.kind == FK_LIFT) b = f.t < f.hit ? b : 0;
		if (f.kind != FK_OWN && f.kind != FK_HAZARD && f.kind != FK_NECK && b > 0) { V3 e = P - (hand + F * zs); if (f.kind == FK_RUN || f.kind == FK_LIFT) e -= F * dot(e, F); if (f.kind == FK_SPLIT) e.y = 0; float n = len(e); if (n > .45f) e *= .45f / n; hand += e * (b * b * (3 - 2 * b)); }
	}
	const float blend = f.t < .16f ? come : 1; A.q = nlerp(f.q0, q, blend); A.hand = lerp(A.pos + f.h0, hand, blend); A.w = qlog(A.q * conj(A.pQ)) * (1 / fmaxf(dt, .002f));
	if (W.flags & WF_CHAIN) chainStep(A, fmaxf(dt, .001f));
	if (A.two) { /* the left one does the same from the other side, or hangs back */
		const float s = f.kind == FK_SCISSORS ? 1 : 0; Blade &o = A.off; o.pHand = o.hand; o.pQ = o.q;
		Q g = Yq * (s > 0 ? rotY(-k.yaw * DEG) * rotX((k.pitch + 6) * DEG) * rotZ(-k.roll * DEG) : rotY(40 * DEG) * rotX(-35 * DEG)); V3 oh = s > 0 ? v3(-h.x, h.y - .03f, h.z) : v3(-.34f, 1.0f - A.drop, -.15f);
		if (s > 0) { V3 off = hand - (A.pos + rot(Yq, h)); o.hand = lerp(o.hand, A.pos + rot(Yq, oh) + off, blend); } else o.hand = lerp(o.hand, A.pos + rot(Yq, oh), fminf(1, 12 * dt));
		o.q = nlerp(o.q, g, s > 0 ? blend : fminf(1, 12 * dt));
	}
	trailAdd(A, dt);
	if (there && !V.lefty && V.arms > 0 && f.kind != FK_OWN) { /* his arms hang */
		V3 to = V.pos + rot(rotY(V.yaw), v3(.30f, V.begging > 0 ? 1.40f : .92f, V.begging > 0 ? -.30f : -.16f) * V.c.size) - v3(0, V.drop, 0) + Y.shift; V.pHand = V.hand; V.hand = lerp(V.hand, to, fminf(1, 7 * dt)); V.pQ = V.q; V.q = nlerp(V.q, rotY(V.yaw) * rotX(-1.1f), fminf(1, 6 * dt));
	}
	const V3 R = rightOf(A), Fw = facing(A), up = v3(0, 1, 0), cutDir = R * (f.way == FW_LEFT ? -1.f : 1.f); const bool wet = fleshy(V);
	if (there && !lies(V) && f.t < f.hit) { Y.lean = lerpf(Y.lean, V.begging > 0 ? .1f : -.10f, fminf(1, 8 * dt)); V.stagger = .35f; }

	switch (f.kind) {
	case FK_SPIN: case FK_SCISSORS:
		if (at(f, 0, f.hit)) {
			landed(f, A, V, P); cutAt(V, HEAD, A.id, P, norm(up + cutDir * (f.kind == FK_SPIN ? .18f : 0) - Fw * .06f), (f.kind == FK_SPIN ? cutDir : up) * 7 + up * 2); dead(A, V, K_BY_HEAD);
			for (int i = 0; i < 3; i++) if (wet) bleed(P, up + v3(rnd2(), 0, rnd2()) * .3f, 14, 3.2f, .35f);
		}
		if (f.struck && there) { /* the trunk stands for a moment, then its knees give way */
			if (wet && rnd() < dt * 40) bleed(boneAt(V, CHEST, v3(0, 1.48f, 0)), v3(rnd2() * .2f, 1, rnd2() * .2f), 5, 2.6f, .2f);
			float u = clampf((f.t - f.hit - .12f) / .22f, 0, 1); Y.knees = u; V.drop = .44f * V.c.size * u; V.stagger = 0; if (at(f, 1, f.dur - .14f)) drop(V, facing(V) * .9f);
		}
		break;
	case FK_ACROSS:
		if (at(f, 0, f.hit)) {
			landed(f, A, V, P); if (!cutAt(V, CHEST, A.id, P, norm(up + cutDir * .22f), cutDir * 8 + up * 2)) cutAt(V, PELVIS, A.id, P - up * .12f, norm(up + cutDir * .2f), cutDir * 8 + up * 2);
			dead(A, V, K_BY_HALF); if (wet) { gore(P, cutDir, 26, 3.6f); bleed(P, up, 12, 2.4f, .5f); }
		}
		if (f.struck && there) { float u = clampf((f.t - f.hit - .18f) / .25f, 0, 1); Y.knees = u; V.drop = .44f * V.c.size * u; V.stagger = 0; if (at(f, 1, f.hit + .48f)) drop(V, cutDir * .7f - Fw * .3f); }
		break;
	case FK_SPLIT:
		if (at(f, 0, f.hit)) {
			landed(f, A, V, P); V3 n = norm(R + up * .03f), p = V.pos + R * .035f; if (has(V.c, HELMET)) takeArmor(V, HEAD, Fw * 2 + R * 2, A.id);
			sever(V.c, V.c.body[HEAD], v3(p.x, boneAt(V, HEAD, v3(0, 1.6f, 0)).y, p.z), n, Fw * 2 + R * 5);
			cutAt(V, CHEST, A.id, v3(p.x, 1.2f, p.z), n, Fw * 1.5f + R * 5); if (has(V.c, PELVIS)) sever(V.c, V.c.body[PELVIS], v3(p.x, .95f, p.z), n, Fw + R * 4); countLimbs(V);
			dead(A, V, K_BY_HALF); if (wet) for (int i = 0; i < 4; i++) gore(V.pos + up * (.8f + i * .25f), (i & 1 ? R : R * -1.f) + up * .4f, 12, 2.8f);
			drop(V, R * -1.5f - Fw * .4f, Fw * 1.4f);
		}
		break;
	case FK_RUN:
		if (at(f, 0, f.hit)) { landed(f, A, V, P); play(S_SPLAT, 1, .9f); dead(A, V, K_BY_IMPALE); event(E_IMPALE, A.id, V.id, P, 9, CHEST, Fw); if (wet) { bleed(P + Fw * .2f, Fw, 26, 3.4f, .35f); bleed(P, Fw * -1, 8, 1.4f, .4f); } }
		if (f.struck && there) { /* hangs on the blade, looks down at it */
			Y.lean = lerpf(Y.lean, .42f, fminf(1, 12 * dt)); Y.nod = lerpf(Y.nod, .5f, fminf(1, 8 * dt)); V.stagger = 0; Y.handL = A.hand + F * (len(P - A.hand) - .14f); Y.holdL = fminf(1, Y.holdL + 7 * dt); V.hand = lerp(V.hand, Y.handL + R * .06f, fminf(1, 10 * dt)); Y.shift = up * (.03f * sinf(f.t * 20) * clampf(1 - (f.t - f.hit) * 2, 0, 1));
			if (A.legs == 2 && at(f, 1, .80f)) { A.kick = 0; A.kicked = true; }
			if (at(f, 2, .95f)) { play(S_BONK, 1, .7f); jolt(A, .7f); buzz(A, .15f); event(E_KICK, A.id, V.id, P, 1, 0, Fw); if (wet) bleed(P, Fw * -1, 14, 2.2f, .5f); drop(V, Fw * 4.8f + up * 1.6f, R * -1.8f); }
		}
		break;
	case FK_ARMS:
		if (at(f, 0, f.hit)) { landed(f, A, V, P); cutAt(V, has(V.c, UARM_R) ? UARM_R : FARM_R, A.id, P, norm(up * .4f + R * -1), up * 6 + R * -3); if (V.state == ALIVE) V.stagger = .3f; Y.twist = -.7f; if (wet) bleed(P, R * -1 + up, 16, 2.6f, .5f); play(S_GASP, .5f, 1.1f); }
		if (f.struck && there) { Y.twist = lerpf(Y.twist, f.t < .76f ? -.5f : 0, fminf(1, 5 * dt)); Y.lean = lerpf(Y.lean, .05f, fminf(1, 6 * dt)); if (wet && rnd() < dt * 30) bleed(boneAt(V, CHEST, v3(-.2f, 1.38f, 0)), R * -1 + up * .4f, 4, 2, .3f); }
		if (there && at(f, 1, .76f)) { landed(f, A, V, P); Y.twist = .8f; cutAt(V, has(V.c, UARM_L) ? UARM_L : FARM_L, A.id, P, norm(up * .4f + R), up * -3 + R * 4); dead(A, V, K_BY_LIMBS); if (wet) bleed(P, R + up, 16, 2.6f, .5f); }
		if (there && f.t > .8f) { Y.nod = lerpf(Y.nod, .35f, fminf(1, 7 * dt)); if (at(f, 2, .96f)) { A.kick = 0; A.kicked = true; } if (at(f, 3, 1.10f)) { play(S_BONK, 1, .7f); jolt(A, .7f); buzz(A, .15f); event(E_KICK, A.id, V.id, P, 1, 0, Fw); drop(V, Fw * 4.4f + up * 1.4f, R * -1.5f); } }
		break;
	case FK_KNEEL: {
		float u = clampf((f.t - .10f) / .28f, 0, 1); if (there) { Y.knees = u; V.drop = lerpf(V.drop, .44f * V.c.size, fminf(1, 12 * dt)); Y.lean = u * 1.0f; Y.nod = u * .3f; V.stagger = 0; }
		if (at(f, 0, f.hit)) { landed(f, A, V, P); V3 n = has(V.c, HEAD) ? rot(bodies[V.c.body[HEAD]].q, up) : up; cutAt(V, HEAD, A.id, P, n, up * -3 - Fw * 2); dead(A, V, K_BY_HEAD); if (wet) bleed(P, Fw * -1 + up * .3f, 30, 2.8f, .35f); }
		if (f.struck && there && at(f, 1, f.hit + .32f)) drop(V, Fw * -.6f);
		break; }
	case FK_LEGS:
		if (at(f, 0, f.hit)) {
			landed(f, A, V, P); const float y = .46f * V.c.size; for (int b : {SHIN_L, SHIN_R}) { V3 p = boneAt(V, b, v3(b == SHIN_L ? .1f : -.1f, .42f, 0)); if (has(V.c, b)) sever(V.c, V.c.body[b], v3(p.x, y, p.z), norm(up + cutDir * .1f), cutDir * 6 + up); if (wet) bleed(p, cutDir, 12, 2.4f, .4f); }
			countLimbs(V); event(E_LIMB, A.id, V.id, P, 0, SHIN_L); game.limbs += 2; game.hitstop = .04f; tumble(V.c, Fw * 1.6f - cutDir * .8f + up * 1.2f); V.fallen = 1.5f;
		}
		if (there && at(f, 1, 1.05f)) { V3 p = aim(f, A, V); landed(f, A, V, p); dead(A, V, K_BY_CRUSH); play(S_SPLAT, 1, .8f); play(S_BONK, .8f, .6f); if (wet) bleed(p, up, 26, 2.8f, .7f); dust(v3(p.x, .05f, p.z), 6, 1); for (int b : V.c.body) if (b >= 0 && bodies[b].used && bodies[b].bone <= HEAD) bodies[b].v += up * 1.2f; }
		if (there && f.struck && f.t > 1.2f && V.state == DYING) drop(V, v3(0, 0, 0));
		break;
	case FK_PIN:
		if (at(f, 0, f.hit)) { landed(f, A, V, P); play(S_SPLAT, 1, .9f); play(S_BONK, .5f, 1.6f); dead(A, V, K_BY_IMPALE); event(E_IMPALE, A.id, V.id, P, 9, CHEST, up * -1); if (wet) bleed(P, up, 24, 2.6f, .45f); for (int b : V.c.body) if (b >= 0 && bodies[b].used && bodies[b].bone > CHEST) { bodies[b].asleep = false; bodies[b].v += up * (1.2f + rnd()); bodies[b].w += v3(rnd2(), rnd2(), rnd2()) * 4; } }
		if (there && f.struck && f.t < .92f && has(V.c, CHEST)) { Body &b = bodies[V.c.body[CHEST]]; b.v = b.v * .2f; b.w = b.w * .3f; }                /* it holds him there */
		if (there && at(f, 1, .97f)) { play(S_SPLAT, .6f, 1.3f); if (wet) bleed(P, up, 12, 2, .4f); if (V.state == DYING) drop(V, v3(0, 0, 0)); }
		break;
	case FK_STOMP:
		if (at(f, 0, f.hit)) {
			landed(f, A, V, P); play(S_THUD, 1, .7f); play(S_SPLAT, 1, .7f); play(S_BOOM, .7f); if (has(V.c, HELMET)) takeArmor(V, HEAD, R * 3 + up * 3, A.id);
			if (has(V.c, HEAD)) { V3 n = rot(bodies[V.c.body[HEAD]].q, up); sever(V.c, V.c.body[HEAD], boneAt(V, HEAD, v3(0, 1.64f, 0)), n, R * 4 + up * 3); } event(E_HEAD, A.id, V.id, P, 0, HEAD); if (A.player) game.heads++;
			tell(A, V, "SKULL CRUSHED", ""); dead(A, V, K_BY_CRUSH); if (wet) { bleed(P, up, 34, 3.2f, .9f); gore(P, R, 10, 2.6f); gore(P, R * -1, 10, 2.6f); } else chips(P, up, 22, {230, 220, 194, 255}); dust(v3(P.x, .05f, P.z), 8, 1.4f);
		}
		if (there && f.struck && at(f, 1, f.hit + .2f)) drop(V, v3(0, 0, 0));
		break;
	case FK_SKULL:
		if (at(f, 0, f.hit)) {
			landed(f, A, V, P); play(S_THUD, 1, .8f); play(S_BOOM, .7f); if (has(V.c, HELMET)) { sparks(P, 14); takeArmor(V, HEAD, R * 2 + up * 2, A.id); } event(E_HEAD, A.id, V.id, P, 0, HEAD); if (A.player) game.heads++;
			tell(A, V, "SKULL CRUSHED", ""); dead(A, V, K_BY_CRUSH); if (wet) bleed(P, up, 30, 3, .9f); else chips(P, up, 22, {230, 220, 194, 255});
		}
		if (f.struck && there) { float u = clampf((f.t - f.hit) / .11f, 0, 1); Y.knees = u; V.drop = .46f * V.c.size * u; V.stagger = 0; Y.nod = .5f * u; Y.lean = lerpf(Y.lean, .25f, fminf(1, 8 * dt)); dust(V.pos + up * .04f, u < 1 ? 3 : 0, 1); if (at(f, 1, f.hit + .50f)) drop(V, facing(V) * 1.3f); }
		break;
	case FK_FLY:
		if (at(f, 0, f.hit)) {
			landed(f, A, V, P); play(S_THUD, 1, .9f); play(S_BONK, 1, .7f); if (has(V.c, HELMET)) takeArmor(V, HEAD, up * 6 + Fw * 2, A.id); event(E_BONE, A.id, V.id, P, 9, HEAD, up); tell(A, V, "HOME RUN", "");
			dead(A, V, K_BY_CRUSH); if (wet) bleed(P, up + Fw * .5f, 20, 3, .5f); drop(V, Fw * 4.6f + up * 6.2f, R * 5.5f);
		}
		break;
	case FK_LIFT: {
		if (at(f, 0, f.hit)) { landed(f, A, V, P); play(S_SPLAT, 1, .9f); dead(A, V, K_BY_IMPALE); event(E_IMPALE, A.id, V.id, P, 9, CHEST, Fw); if (wet) bleed(P + Fw * .2f, Fw, 20, 3, .35f); }
		if (f.struck && there) { /* he goes where the point goes */
			const float a = k.pitch * DEG; V3 on = A.hand + F * (W.z1 - .22f), belly = v3(0, 1.10f * V.c.size, 0); Y.root = rotX(clampf(a, 0, 1.75f)); V3 hip = v3(0, .95f * V.c.size, 0), arm = rot(rotY(V.yaw + M_PI) * Y.root, belly - hip); Y.shift = on - (V.pos - v3(0, V.drop, 0) + hip + arm);
			Y.nod = .4f; V.stagger = 0; V.hand = on + v3(rnd2(), -.2f, rnd2()) * .05f + R * .1f; if (wet && rnd() < dt * 40) bleed(on, up * -1, 4, 1, .6f);
			if (at(f, 1, 1.04f)) { V.pos = placeClamp(V.pos + v3(Y.shift.x, 0, Y.shift.z), .2f); drop(V, Fw * -4.4f + up * 1.6f, R * 3); play(S_WHOOSH, .9f, .7f); jolt(A, .6f); }
		}
		break; }
	case FK_OWN: {
		const Weapon &O = weapons[V.weapon]; const V3 belly = V.pos + v3(0, 1.10f * V.c.size, 0);
		if (there && !f.struck) { /* his hand is taken, turned round, and pushed home */
			float u = clampf((f.t - .30f) / .38f, 0, 1); u = u * u * (3 - 2 * u); float in2 = clampf((f.t - .70f) / .15f, 0, 1); V3 own = facing(V); V3 h0 = V.pos + v3(0, 1.15f, 0) * V.c.size + own * .45f, dir0 = norm(own * .5f + up * .8f), dir1 = norm(own * -1 - up * .10f);
			V3 mid = norm(lerp(dir0, dir1, u) + R * (sinf(u * M_PI) * .9f)); V3 h1 = belly - dir1 * (O.z1 + .16f - .42f * in2);
			V.pHand = V.hand; V.pQ = V.q; V.hand = lerp(V.hand, lerp(h0, h1, u), fminf(1, 16 * dt)); V.q = nlerp(V.q, lookQ(mid, R), fminf(1, 20 * dt)); if (u >= 1) V.hand = h1;
			Y.lean = -.12f + .2f * u; Y.holdL = fminf(1, Y.holdL + 5 * dt); Y.handL = V.hand - rot(V.q, v3(0, 0, -1)) * .09f;
		}
		X.handL = there && !f.struck ? V.hand : A.pos + rot(Yq, v3(-.25f, 1.05f, -.45f)); X.holdL = clampf(f.t / .25f, 0, 1) * (1 - clampf((f.t - 1.0f) / .2f, 0, 1));
		if (at(f, 0, f.hit)) {
			landed(f, A, V, belly); play(S_SPLAT, 1, .9f); event(E_IMPALE, A.id, V.id, belly, 9, CHEST, Fw); if (wet) { bleed(belly + Fw * .2f, Fw, 22, 3, .35f); bleed(belly, Fw * -1, 8, 1.4f, .4f); }
			const int w = V.weapon; const u8 fx = V.kit.fx; const V3 hd = V.hand; const Q hq = V.q; V.weapon = W_FIST; V.two = false; dead(A, V, K_BY_IMPALE); if (has(V.c, CHEST)) itemStuck(w, fx, V.c.body[CHEST], hd, hq); else giveWeapon(V, w, fx);
		}
		if (f.struck && there) { Y.nod = lerpf(Y.nod, .5f, fminf(1, 8 * dt)); Y.lean = lerpf(Y.lean, .3f, fminf(1, 8 * dt)); V.stagger = 0; V.pos += facing(V) * (-.5f * dt); Y.holdL = 0; float u = clampf((f.t - 1.10f) / .2f, 0, 1); Y.knees = u; V.drop = .44f * V.c.size * u; if (at(f, 1, 1.42f)) drop(V, facing(V) * -.8f, R * -1); }
		break; }
	case FK_HAZARD: {
		int way, h = -1; if (!f.struck) { h = trapFor(A, V, way); f.trap = h; } else h = f.trap;
		if (h < 0 || h >= hazardN) { if (!f.struck) { f.kind = blunt(A.weapon) ? FK_SKULL : FK_RUN; f.t = 0; f.did = 0; f.hit = finishTypes[f.kind].hit; f.dur = finishTypes[f.kind].dur; } break; }
		const Hazard &H = hazards[h]; V3 to = H.at - V.pos; to.y = 0;
		X.handL = boneAt(V, CHEST, v3(-.08f, 1.35f, .14f)); X.holdL = clampf(f.t / .2f, 0, 1) * (1 - clampf((f.t - f.hit) / .12f, 0, 1));
		if (there && !f.struck) { /* a swing back, then off he goes */ float u = f.t < .45f ? clampf((f.t - .2f) / .25f, 0, 1) : 1 - clampf((f.t - .45f) / .17f, 0, 1) * 2; Y.shift = norm(to) * (-.22f * u); Y.lean = -.1f; X.twist = (dot(norm(to), R) > 0 ? 1 : -1) * .5f * u; }
		if (at(f, 0, f.hit)) {
			landed(f, A, V, V.pos + up); play(S_BONK, .8f, .7f); play(S_WHOOSH, 1, .7f); const float T = .52f; Y = Act(); Y.led = true; V.pos += v3(0, 0, 0); V3 v = to * (1 / T) + up * (4.9f * T); tumble(V.c, v); for (int b : V.c.body) if (b >= 0 && bodies[b].used) bodies[b].v = v + cross(cross(up, norm(to)) * 2.5f, bodies[b].pos - V.pos - up); V.fallen = 2; V.lastBy = A.id; tell(A, V, "THIS WAY PLEASE", "");
		}
		if (f.struck && there && V.state == ALIVE) {
			V.fallen = fmaxf(V.fallen, .5f); const float left = f.hit + .52f - f.t; if (left > .04f) for (int b : V.c.body) if (b >= 0 && bodies[b].used) { V3 &v = bodies[b].v; V3 w = to * (1 / left); v.x = lerpf(v.x, w.x, .5f); v.z = lerpf(v.z, w.z, .5f); }
			if (at(f, 1, f.hit + .52f)) {
				V.safe = 0; V.hurtAgo = 0; V.lastBy = A.id; if (H.kind == HZ_PIT) { V.pos = v3(H.at.x, 0, H.at.z); V.busy = 0; V.hazard = 0; acts[V.id].led = false; break; }      /* the rules of the arena do the rest */
				event(E_HAZARD, A.id, V.id, V.pos, 1, H.kind); jolt(A, .8f);
				if (H.kind == HZ_FIRE) { addStatus(V, ST_BURN, 3, A.id); fx(P_FIRE, 26, V.pos + up * .4f, up * 1.6f, 1.2f, 1.3f); dead(A, V, K_BY_FIRE); } else if (H.kind == HZ_BLADE) { cutOff(V, CHEST, A.id, R); dead(A, V, K_BY_HALF); } else { play(S_SPLAT, 1, .8f); if (wet) bleed(V.pos + up * .3f, up, 30, 2.8f, .6f); dead(A, V, K_BY_SPIKES); }
				game.excite = 1; play(S_CHEER, 1); drop(V, v3(0, 0, 0)); if (H.kind == HZ_SPIKES) for (int b : V.c.body) if (b >= 0 && bodies[b].used) bodies[b].v = bodies[b].v * .15f;
			}
		}
		break; }
	case FK_NECK: {
		const V3 head = boneAt(V, HEAD, v3(0, 1.62f, 0)); const float hold = clampf(f.t / .22f, 0, 1) * (1 - clampf((f.t - .72f) / .12f, 0, 1));
		if (there || f.t < .8f) { A.hand = lerp(A.hand, head + R * .11f - Fw * .04f, hold); X.handL = head - R * .11f - Fw * .04f; } X.holdL = hold;
		if (there) { if (!f.struck) Y.look = -m * .35f * clampf((f.t - .3f) / .2f, 0, 1); Y.lean = .12f * hold; }
		if (at(f, 0, f.hit)) { landed(f, A, V, head); play(S_THUD, 1, 1.7f); event(E_BONE, A.id, V.id, head, 8, HEAD, cutDir); Y.look = m * 1.7f; Y.roll = -m * .15f; tell(A, V, "SNAP", ""); dead(A, V, K_BY_CRUSH); }
		if (f.struck && there) { V.stagger = 0; Y.look = m * 1.7f; float u = clampf((f.t - f.hit - .12f) / .2f, 0, 1); Y.knees = u; V.drop = .44f * V.c.size * u; if (at(f, 1, f.hit + .34f)) drop(V, facing(V) * .5f); }
		break; }
	case FK_SHATTER:
		if (at(f, 0, f.hit)) {
			landed(f, A, V, P); play(S_CLANG, 1, 2.2f); play(S_THUD, 1, 1.8f); for (int i = 0; i < 5; i++) chips(V.pos + up * (.3f + .32f * i), cutDir + up * .5f, 14, {190, 226, 255, 255}); V.status[ST_SLOW] = 0; dead(A, V, K_BY_OTHER);
			if (V.state == DYING) { dropAll(V); shatter(V.c, cutDir * 6); drop(V, cutDir * 2); } tell(A, V, "SHATTERED", "");
		}
		break;
	case FK_CROSS:
		if (at(f, 0, f.hit)) { landed(f, A, V, P); const V3 n = norm(up + cutDir * .9f); if (!cutAt(V, CHEST, A.id, P, n, cutDir * 4 + up * 3)) cutAt(V, HEAD, A.id, boneAt(V, HEAD, v3(0, 1.5f, 0)), up, cutDir * 4 + up * 3); dead(A, V, K_BY_HALF); if (wet) { gore(P, cutDir, 20, 3); bleed(P, up, 12, 2.6f, .5f); } }
		if (there && f.struck && f.t < .8f) { V.stagger = 0; Y.lean = lerpf(Y.lean, -.08f, fminf(1, 6 * dt)); if (wet && rnd() < dt * 36) bleed(boneAt(V, CHEST, v3(0, 1.2f, 0)), up + cutDir * .3f, 4, 2, .4f); }
		if (there && at(f, 1, .80f)) { landed(f, A, V, P); const V3 n = norm(up - cutDir * .9f); if (has(V.c, PELVIS)) cutAt(V, PELVIS, A.id, V.pos + up * (.98f * V.c.size), n, cutDir * -4 + up * 2); play(S_SLICE); if (wet) gore(P, cutDir * -1, 22, 3); }
		if (there && f.struck && at(f, 2, 1.0f)) drop(V, Fw * 1.2f - cutDir * .6f);
		break;
	case FK_CORK:
		if (at(f, 0, f.hit)) { landed(f, A, V, P); cutAt(V, HEAD, A.id, P, norm(up - Fw * .15f), up * 9 + Fw * .8f); dead(A, V, K_BY_HEAD); play(S_BONK, .6f, 2); if (wet) for (int i = 0; i < 3; i++) bleed(P, up + v3(rnd2(), 0, rnd2()) * .15f, 14, 4.2f, .3f); }
		if (f.struck && there) { /* he looks for it with his hands, then he gives up */
			if (wet && rnd() < dt * 45) bleed(boneAt(V, CHEST, v3(0, 1.48f, 0)), v3(rnd2() * .15f, 1, rnd2() * .15f), 5, 3, .2f); V.stagger = 0; Y.handL = boneAt(V, CHEST, v3(.12f, 1.58f + .05f * sinf(f.t * 23), .10f)); Y.holdL = fminf(1, Y.holdL + 6 * dt);
			float u = clampf((f.t - f.hit - .50f) / .24f, 0, 1); Y.knees = u; V.drop = .44f * V.c.size * u; if (at(f, 1, f.dur - .12f)) drop(V, facing(V) * -.8f);
		}
		break;
	case FK_SLAPS:
		for (int i = 0; i < 3; i++) if (there && at(f, 1 + i, .30f + .22f * i)) { const V3 d = cutDir * (i & 1 ? -1.f : 1.f); play(S_SPLAT, .9f, 1.7f - .1f * i); play(S_BONK, .7f, 1.5f); jolt(A, .5f); buzz(A, .08f); Y.look = (i & 1 ? 1 : -1) * m * 1.1f; Y.roll = (i & 1 ? 1 : -1) * m * .25f; event(E_TOUCH, A.id, V.id, P, 4, A.weapon); if (wet) bleed(P, d + up * .3f, 5, 2.4f, .4f); if (i == 1 && has(V.c, HELMET)) takeArmor(V, HEAD, d * 5 + up * 3, A.id); game.hitstop = .025f; }
		if (there && !f.struck) { Y.look = lerpf(Y.look, 0, fminf(1, 6 * dt)); Y.roll = lerpf(Y.roll, 0, fminf(1, 6 * dt)); V.stagger = .35f; }
		if (at(f, 0, f.hit)) { landed(f, A, V, P); play(S_THUD, 1, .9f); play(S_BONK, 1, .7f); event(E_BONE, A.id, V.id, P, 9, HEAD, up); tell(A, V, "SLAPPED SILLY", "SLAPPED TO DEATH"); dead(A, V, K_BY_CRUSH); if (wet) bleed(P, up + Fw * .5f, 16, 3, .5f); drop(V, Fw * 5 + up * 6.5f, R * 8); }
		break;
	}
	if (f.t < f.dur) return;
	/* over: his own hand takes the blade back */
	X.led = false; if (acts[V.id].led && V.state != DOWN) { if (V.state == DYING) drop(V, v3(0, 0, 0)); acts[V.id].led = false; } if (V.busy > 0 && V.state != DOWN) V.busy = 0;
	A.busy = 0; A.safe = .55f; A.dull = fmaxf(A.dull, .22f); A.off.dull = fmaxf(A.off.dull, .22f); A.arc = A.rush = 0; A.whooshed = A.blocked = A.jab = false; A.w = v3(0, 0, 0); A.pHand = A.hand; A.pQ = A.q; A.stamina = fminf(1, A.stamina + .45f); heal(A, .10f);
	f.on = false; f.victim = -1; f.done++; f.rest = finishRules.rest;
}
void finishStep(float dt, float wdt) {
	for (float &m : marked) if (m > 0) m -= wdt;
	while (const Event *e = eventNext(seen)) if ((e->type == E_GUARD || e->type == E_PARRY) && e->whom >= 0) {
		/* E_GUARD: whom is broken; E_PARRY: who is open now */
		int n = e->type == E_GUARD ? e->whom : e->who; if (n >= 0) marked[n] = 1.3f;
	}
	const bool open = finishRules.on && (game.mode == G_OPEN || finishRules.everywhere || (game.versus && game.state == R_FIGHT)) && game.state != R_READY;
	for (int s = 0; s < 2; s++) {
		Finisher &f = finishers[s]; Fighter &A = fighters[s]; if (f.rest > 0) f.rest -= wdt;
		if (f.on) { playOne(s, wdt); continue; }
		if (!open || !A.player || A.state != ALIVE) { if (f.offer) cancel(f, .4f); continue; }
		if (f.offer) { watch(s, wdt); continue; }
		if (f.rest > 0 || !ready(A)) continue;
		int best = -1; float least = farthest(A) - .1f;
		for (auto &V : fighters) {
			if (V.id == A.id || !hostile(A, V) || !broken(V) || taken(s, V.id)) continue;
			float d = flat(V.pos - A.pos) - (V.id == A.target ? .8f : 0); if (d < least && aside(A, V.pos) < .7f) { least = d; best = V.id; }
		}
		if (best < 0 || !finishOffer(s, best)) continue;
		if (!game.split && crowdSize() < 8) slowMotion(.45f, .30f);
	}
}
