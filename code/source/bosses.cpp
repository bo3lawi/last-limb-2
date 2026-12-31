/* The six bosses, see bosses.h. Each is a Foe with a brain of its own; what they share (phases, health, speech) is at the top. */
#include "rules.h"
#include "bosses.h"
#include "dress.h"
#include "encounter.h"
#include "fx.h"

BossNow boss = {-1, {-1, -1}, 0, 0, {0, 0}, 0, false};
static const Foe *cast_[2]; static float waiting, hardness = 1; static int playerN = 1; static const char *said; static float saidT; static bool came;
static const V3 UP = {0, 1, 0}, STILL = {0, 0, 0};

/* ------------------------------------------------------------------ what they share */
static void speak(const Fighter &f, const char *s, float t = 2.6f, int v = V_TAUNT) { shout(f, s, t, v); said = s; saidT = t; }
template <int N> static void sayOne(const Fighter &f, const char *const (&l)[N], float t = 2.3f) { static int last; int i = rand() % N; if (i == last) i = (i + 1) % N; last = i; speak(f, l[i], t); }
/* head, trunk and legs hold until he is allowed to die; k: how much an arm takes, times that of a man */
static void hardy(Fighter &f, bool mortal, float arms) {
	static const float man[BONES] = {13, 12, 7, 7, 7, 5.5f, 5.5f, 9.5f, 9.5f, 7.5f, 7.5f, 99, 99};
	for (int i = 0; i < HELMET; i++) if (has(f.c, i)) { Body &b = bodies[f.c.body[i]]; const bool arm = i >= UARM_L && i <= FARM_R; b.tough = arm ? man[i] * arms : mortal && i <= HEAD ? man[i] * 1.6f : 1e6f; if (!mortal && !arm) b.dmg = 0; }
}
static const Boss &now() { return bosses[boss.id < 0 ? 0 : boss.id]; }
static float markOf(int phase) { return phase < now().phases - 1 ? now().mark[phase] : 0; }
/* the next phase begins: he shakes everybody off and cannot be hurt for a moment */
static void nextPhase(Fighter &f, Mind &m, const char *line) {
	boss.phase++; m.phase = boss.phase; f.blood = fmaxf(f.blood, markOf(boss.phase - 1)); f.stamina = 1; f.safe = 1.3f; f.stagger = 0; clearStatus(f); m.st = M_GUARD; m.stuck = false; m.list = NULL; m.now = -1; m.cool = 1.2f; m.taunt = 1.2f; m.token = false;
	event(E_PHASE, f.id, -1, f.pos + UP * 1.3f, 0, boss.phase); speak(f, line, 3, V_EFFORT_BIG); slowMotion(.35f, .5f); play(S_BOOM, 1, .8f); fx(P_RING, 1, f.pos + UP * .04f, STILL, 0, 3); fx(P_DUST, 16, f.pos + UP * .1f, UP * .5f, 3, 1.6f); fxLight(f.pos + UP * 1.2f, 7, v3(1.6f, .9f, .5f), .6f);
	for (auto &o : fighters) if (o.state == ALIVE && hostile(o, f) && flat(o.pos - f.pos) < 2.6f) { V3 d = o.pos - f.pos; d.y = 0; pushBack(o, norm(d) * 6); stagger(o, .4f); jolt(o, 1.2f); }
}
/* for every boss, once a frame: true: his phase is used up */
static bool worn(Fighter &f) { const float k = markOf(boss.phase); if (boss.phase >= now().phases - 1 || f.blood > k) return false; f.blood = fmaxf(k, .001f); return true; }
/* deaths he does not accept: only in the last phase with the last blood gone */
static bool notYet(Fighter &f, int, int) { if (boss.id < 0 || boss.phase >= now().phases - 1) return false; f.blood = markOf(boss.phase); return true; }
static void armourCosts(Fighter &f, const Mind &m, float k) { if (m.news & NW_ARMOR) { f.blood = fmaxf(.01f, f.blood - k); stagger(f, .5f); } }
/* strikes at once whatever he has: the usual end of a brain */
static void fightOn(Fighter &A, Fighter &D, Mind &m, Wish &w, float ideal) {
	const float dist = mindDist(A, D); mindTurn(A, D, m); mindKeep(A, D, m, w, ideal); if (dist > ideal + 1.2f) { w.iy = 1; w.run = .7f; }
	if (m.taunt > 0) { w.f = norm(v3(.3f, 1, .1f)); w.iy = w.ix = 0; return; }
	if (m.cool <= 0 && A.stamina > .12f && A.armed) if (const Attack *a = mindChoose(A, D, m, dist)) mindStrike(A, D, m, *a);
}
/* the ground breaks open in a line before him, and in a ring round him; k: how much it hurts. In the story with its soft bosses it stays small */
static void quakeRoad(Fighter &A, V3 to, int n, float k = 1) { V3 at = A.hand + rot(A.q, v3(0, 0, -weapons[A.weapon].z1)); at.y = 0; to.y = 0; to = norm(to); for (int i = 0; i < n; i++) omen(OM_QUAKE, at + to * (.7f + 1.05f * i), .55f, .38f + .13f * i, A.id, k); play(S_BOOM, .8f, .8f); for (auto &f : fighters) if (f.player) jolt(f, .6f); }
static void quakeRing(Fighter &A, float r, int n, float wait, float k = 1) { for (int i = 0; i < n; i++) { const float a = (i + .5f) * 6.283f / n; omen(OM_QUAKE, A.pos + v3(sinf(a), 0, cosf(a)) * r, .62f, wait, A.id, k); } play(S_BOOM, .7f, .7f); }
/* helpers come while there is room; at most so many beside him */
static int helpers() { int n = 0; for (auto &f : fighters) n += f.state == ALIVE && f.team == TEAM_ENEMY && f.type != cast_[0] && f.type != cast_[1]; return n; }
static void help(int foe, float delay = 0) { spawn(*foeKeep(foeHard(foes[foe], hardness)), delay); }
void whisk(Fighter &A, V3 to) { /* he is somewhere else in the same moment */
	V3 d = to - A.pos; d.y = 0; A.pos += d; for (V3 *p : {&A.hand, &A.pHand, &A.off.hand, &A.off.pHand, &A.ball, &A.pTip}) *p += d; A.c.pos = A.pos; A.push = v3(0, 0, 0); A.vel = v3(0, 0, 0); trailN[A.id] = 0;
}

/* ------------------------------------------------------------------ 1. The Headsman: the axe that sticks */
/* name, path, wind, swing, rest, reach, near, power, step, chance, flags, next, aim, land */
static void collar(Fighter &A, Fighter &D, Mind &) { foeHit(A, D, .09f, 5, true, "THROWN LIKE A SACK"); }
static const Attack head1[] = {
	{"Chop", SW_OVER, 1.55f, .9f, 1.35f, 2.7f, 0, 1.45f, .5f, 1.5f, AT_BREAK | AT_STICK | AT_ARMORED | AT_PLAIN | AT_CHARGED | AT_KNOCK}, {"Reap", SW_RIGHT, 1.25f, 1.05f, 1.2f, 2.5f, 0, 1, .4f, .8f, AT_KNOCK | AT_ARMORED | AT_PLAIN},
	{"Backhand", SW_LEFT, 1.15f, 1.05f, 1.2f, 2.5f, 0, 1, .4f, .8f, AT_ARMORED | AT_PLAIN}, {"Boot", SW_KICK, .9f, 1, .8f, 1.6f, 0, 1, 0, .6f}, {"Collar", SW_TOUCH, 1.1f, 1, 1.6f, 2.6f, 0, 1, 0, .5f, AT_PLAIN | AT_ARMORED, -1, -1, collar}};
static const Attack head2[] = {
	{"Chop", SW_OVER, 1.2f, .9f, 1.2f, 2.7f, 0, 1.45f, .5f, 1, AT_BREAK | AT_STICK | AT_ARMORED | AT_PLAIN | AT_CHARGED | AT_KNOCK}, {"Reap", SW_RIGHT, 1.0f, 1, .15f, 2.5f, 0, .9f, .4f, 1, AT_ARMORED | AT_PLAIN, 2}, {"and chop", SW_OVER, 1.1f, .9f, 1.35f, 2.9f, 0, 1.2f, .8f, 0, AT_BREAK | AT_STICK | AT_ARMORED | AT_PLAIN | AT_KNOCK},
	{"Leap", SW_LEAP, 1.1f, 1, 1.3f, 5, 2.6f, 1.4f, 0, 1, AT_BREAK | AT_STICK | AT_ARMORED | AT_PLAIN | AT_KNOCK}, {"Whirl", SW_SPIN, 1.2f, 1, 1.7f, 2.3f, 0, 1, 0, .7f, AT_KNOCK | AT_ARMORED | AT_PLAIN}, {"Boot", SW_KICK, .8f, 1, .8f, 1.6f, 0, 1, 0, .5f}, {"Collar", SW_TOUCH, .95f, 1, 1.5f, 2.6f, 0, 1, 0, .5f, AT_PLAIN | AT_ARMORED, -1, -1, collar}};
static void headEach(Fighter &A, Mind &m, float dt) {
	static const char *const talk[] = {"NEXT!", "Keep your chin up.", "Hold still. It is quicker.", "I charge by the head.", "Any last words? No? Good."}; static const char *const stuck_[] = {"Come... out!", "Not again!", "Who put this ground here?"};
	hardy(A, boss.phase == 1 && A.blood < .10f, 3.5f); if (worn(A)) { nextPhase(A, m, "NOW I AM CROSS! HEADS! I WANT HEADS!"); m.mem[1] = 1; return; }
	boss.open = m.stuck; A.mods.health = A.type->health * (m.stuck || A.weapon == W_FIST ? .58f : 1);
	if (m.stuck && m.mem[3] == 0) { m.mem[3] = 1; if (hardness > .55f) { quakeRoad(A, facing(A), boss.phase ? 6 : 4); if (boss.phase) quakeRing(A, 2.3f, 8, .75f); } speak(A, stuck_[rand() % 3], 1.6f, V_EFFORT); } if (!m.stuck) m.mem[3] = 0;
	/* a kick while he pulls: he lets go of it. Whoever is quicker takes it */
	if (m.stuck && m.news & NW_KICKED && A.weapon == W_AXE) { m.stuck = false; A.mods.flags &= ~MF_KEEP; disarm(A, facing(A) * 1.2f + v3(0, 1.5f, 0), A.lastBy); A.mods.flags |= MF_KEEP; stagger(A, 1.4f); speak(A, "MY AXE!", 2, V_HIT); m.list = NULL; m.mem[4] = 1; }
	if (m.mem[4] > 0 && A.weapon != W_FIST) { m.mem[4] = 0; speak(A, "There you are, my sweet."); }
	if ((m.mem[0] -= dt) <= 0) { m.mem[0] = 8 + 4 * rnd(); if (!m.stuck && game.clock > 3) sayOne(A, talk); }
	if (boss.phase == 1 && (m.mem[1] -= dt) <= 0) { m.mem[1] = 22; if (helpers() < 1) { for (int i = 0; i < 1 + playerN; i++) help(FOE_PEASANT, .5f + i); speak(A, "BRING ME THE NEXT ONES!"); } }
}
static void brainHead(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {
	if (A.weapon == W_AXE) { const Attack *l = boss.phase ? head2 : head1; if (m.st == M_GUARD && m.list != l) { m.list = l; m.n = boss.phase ? 7 : 5; } }
	if (mindCommon(A, D, m, w, dt)) return;
	fightOn(A, *D, m, w, 1.95f);
}

/* ------------------------------------------------------------------ 2. The Twins of Marrow: one leads, the other one waits at your side */
static const Attack twin1[] = {
	{"One", SW_RIGHT, .95f, 1, .08f, 0, 0, .75f, .3f, 1, AT_PLAIN, 1}, {"two", SW_LEFT, .42f, .95f, .08f, 0, 0, .75f, .3f, 0, AT_PLAIN, 2}, {"three", SW_OVER, .7f, 1, 1.5f, 0, 0, 1.1f, .4f, 0, AT_PLAIN}, {"Stab", SW_THRUST, .9f, 1, 1, 0, 0, 1, .5f, .7f}, {"Low", SW_LOW, .9f, 1, 1, 0, 0, .9f, .3f, .6f}, {"Whirl", SW_SPIN, 1, .95f, 1.6f, 1.8f, 0, 1, 0, .5f, AT_PLAIN}, {"Boot", SW_KICK, .7f, 1, .6f, 1.35f, 0, 1, 0, .5f}};
static const Attack pounce[] = {{"Pounce", SW_LEAP, 1.1f, 1, 1.3f, 5.2f, 0, .92f, 0, 1, AT_KNOCK | AT_PLAIN}};
static void ringOfKnives(Fighter &A, Fighter &D, Mind &) {
	V3 to = D.pos - A.pos; to.y = 0; to = norm(to); const V3 from = A.pos + v3(0, 1.2f * A.c.size, 0); for (int i = 0; i < 9; i++) { const V3 d = rot(rotY((i - 4) * .30f), to); itemThrow(A, W_KNIFE, from + d * .4f, d * 11.5f + UP * .9f, weapons[W_KNIFE].fly * A.might, -1); }
	event(E_THROW, A.id, -1, from, 12, W_KNIFE, to); play(S_WHOOSH, 1, 1.5f); speak(A, "CATCH ALL OF THEM!", 1.6f, V_SCREAM);
}
static const Attack twin2[] = { /* the last one */
	{"One", SW_RIGHT, .8f, 1, .06f, 0, 0, .8f, .4f, 1, AT_PLAIN, 1}, {"two", SW_LEFT, .36f, .95f, .06f, 0, 0, .8f, .4f, 0, AT_PLAIN, 2}, {"three", SW_RIGHT, .36f, .95f, .06f, 0, 0, .8f, .4f, 0, AT_PLAIN, 3}, {"four", SW_LEFT, .36f, .95f, .06f, 0, 0, .8f, .4f, 0, AT_PLAIN, 4}, {"five", SW_SPIN, .7f, .9f, 3.4f, 2.5f, 0, 1.2f, 0, 0, AT_KNOCK | AT_PLAIN},
	{"Pounce", SW_LEAP, .85f, 1, 1.3f, 5.2f, 2.2f, 1.2f, 0, 1.2f, AT_KNOCK | AT_PLAIN}, {"Stab", SW_THRUST, .7f, 1, .8f, 0, 0, 1.1f, .6f, .6f}, {"Ring of knives", SW_CALL, .95f, 1, 1.0f, 9, 1.8f, 1, 0, 1.1f, AT_PLAIN | AT_ARMORED, -1, -1, ringOfKnives}};
static int lead; static float swapT, bothT;
static Fighter *sibling(const Fighter &A) { for (int i = 0; i < 2; i++) if (boss.slot[i] >= 0 && boss.slot[i] != A.id && alive(boss.slot[i])) return &fighters[boss.slot[i]]; return NULL; }
static bool isIva(const Fighter &A) { return A.type == cast_[1]; }
static void twinEach(Fighter &A, Mind &m, float dt) {
	static const char *const talk[] = {"One heart.", "Four blades.", "Look at me. Not at her.", "We share everything. Even you.", "Left half or right half?"};
	Fighter *S = sibling(A); const bool last = !S && came && boss.t > 2.5f; hardy(A, A.blood < .15f, 2.6f);
	if (last && !m.phase) { /* now he has nobody left */
		m.phase = 1; boss.phase = 1; A.blood = fminf(1, A.blood + .25f); A.stamina = 1; A.mods.fx = FX_LEECH; A.mods.flags |= MF_FEARLESS; A.mods.swing = 1.12f; A.mods.speed = 1.2f; A.safe = 1.2f; A.stagger = 0; m.list = NULL; m.st = M_GUARD; m.taunt = 1.4f; m.cool = 1.4f; clearStatus(A);
		event(E_PHASE, A.id, -1, A.pos + UP * 1.3f, 0, 1); speak(A, isIva(A) ? "IVO! ... I will wear your ribs!" : "IVA! ... I will wear your ribs!", 3.2f, V_SCREAM); slowMotion(.35f, .6f); fxLight(A.pos + UP * 1.2f, 7, v3(2, .2f, .3f), .8f);
	}
	if (m.phase) { fxStream(P_LEECH, 24, dt, A.pos + UP * 1.2f, UP * .5f, .5f, 1.2f); boss.open = m.st == M_RECOVER && m.dur > 1; }
	if (A.id == (S && lead != A.id ? S->id : A.id) && (m.mem[0] -= dt) <= 0) { m.mem[0] = 9 + 4 * rnd(); if (boss.t > 4 && !m.phase) sayOne(A, talk); }
}
static void brainTwin(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	Fighter *S = sibling(A); if (m.list == pounce && m.st == M_GUARD) m.list = NULL;
	if (m.phase) { if (m.st == M_GUARD && m.list != twin2) { m.list = twin2; m.n = 8; } if (mindCommon(A, Dp, m, w, dt)) return; fightOn(A, *Dp, m, w, 1.5f); return; }
	if (m.st == M_GUARD && m.list != twin1) { m.list = twin1; m.n = 7; }
	if (S && lead != A.id && lead != S->id) { lead = A.id; swapT = 8; bothT = 12; }
	if (lead == A.id) { swapT -= dt; bothT -= dt; if (S && (swapT <= 0 || (m.news & NW_LIMB) || (m.news & NW_HURT && rnd() < .25f && swapT < 6)) && S->fallen <= 0) { lead = S->id; swapT = 7 + 4 * rnd(); speak(A, isIva(A) ? "Yours, brother!" : "Yours, sister!", 1.5f, V_EFFORT); } }
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; const float dist = mindDist(A, D);
	/* both at once */
	if (S && lead == A.id && bothT <= 0 && dist < 5 && dist > 1.5f && minds[S->id].st == M_GUARD && S->fallen <= 0 && S->stagger <= 0) { bothT = 13 + 4 * rnd(); speak(A, "NOW!", 1.4f, V_EFFORT_BIG); for (Fighter *f : {&A, S}) { Mind &o = minds[f->id]; o.token = true; o.list = pounce; o.n = 1; mindStrike(*f, D, o, pounce[0]); o.dur = f == &A ? .95f : 1.25f; } return; }
	if (lead == A.id || !S) { fightOn(A, D, m, w, 1.45f); return; }
	/* he waits where you have to turn your head, throws, and jumps in when the other one is in trouble */
	const bool trouble = S->stagger > .4f || S->fallen > 0 || minds[S->id].news & NW_LIMB; m.mem[1] -= dt;
	if (trouble && m.mem[1] <= 0 && dist < 5 && dist > 1) { m.mem[1] = 6; m.token = true; m.list = pounce; m.n = 1; speak(A, isIva(A) ? "Hands off my brother!" : "Hands off my sister!", 1.6f, V_EFFORT_BIG); mindStrike(A, D, m, pounce[0]); return; }
	const V3 side = rightOf(D) * (dot(A.pos - D.pos, rightOf(D)) > 0 ? 1.f : -1.f), p = placeClamp(D.pos + norm(side + facing(D) * .55f) * 3.1f, .5f); mindWalk(A, m, w, p, 1.15f); w.run = flat(p - A.pos) > 1.5f; w.f = norm(v3(.4f, .5f, -.6f));
	if (A.knives < 3) A.knives = 3;
	if (m.cool <= 0 && dist > 1.9f && dist < 6 && m.mem[2] <= 0) { static const Attack knife[] = {{"Knife", SW_THROW, 1.15f, 1, 1, 10, 0, 1, 0, 1, AT_PLAIN}}; m.mem[2] = 3.2f + 2 * rnd(); m.list = knife; m.n = 1; m.token = true; mindStrike(A, D, m, knife[0]); } else m.mem[2] -= dt;
}

/* ------------------------------------------------------------------ 3. Black Knight Morcant: goes on without what you cut off */
static const Attack mor1[] = { /* sword and shield */
	{"Right", SW_RIGHT, 1, 1, 1, 0, 0, 1, .2f, 1}, {"Left", SW_LEFT, 1, 1, 1, 0, 0, 1, .2f, 1}, {"Bash", SW_BASH, .75f, 1, .2f, 1.6f, 0, 1, 0, .9f, AT_PLAIN, 3}, {"and cut", SW_RIGHT, .55f, 1, 1.4f, 0, 0, 1.1f, .4f, 0}, {"Point", SW_THRUST, .9f, 1, 1.1f, 0, 0, 1.1f, .6f, .6f}, {"High", SW_OVER, 1.2f, 1, 1.3f, 0, 0, 1.25f, .3f, .5f, AT_KNOCK}};
static const Attack mor2[] = { /* everything heavy */
	{"Mow", SW_RIGHT, 1.05f, 1, .25f, 0, 0, 1, .4f, 1, AT_PLAIN | AT_ARMORED, 1}, {"and back", SW_LEFT, .75f, 1, 1.5f, 0, 0, 1.05f, .5f, 0, AT_ARMORED}, {"Down", SW_OVER, 1.4f, 1, 1.1f, 0, 0, 1.35f, .4f, .8f, AT_BREAK | AT_KNOCK | AT_ARMORED | AT_PLAIN | AT_STICK}, {"Reap", SW_LOW, 1.05f, 1, 1.2f, 0, 0, 1, .3f, .6f, AT_KNOCK}, {"Boot", SW_KICK, .75f, 1, .2f, 1.4f, 0, 1, 0, .7f, AT_PLAIN, 0}, {"Whirl", SW_SPIN, 1.2f, 1, 1.7f, 2, 0, 1, 0, .4f, AT_PLAIN | AT_KNOCK}};
static const Attack mor3[] = { /* one arm */
	{"Cut", SW_RIGHT, .8f, 1, .12f, 0, 0, .95f, .4f, 1, AT_PLAIN, 1}, {"cut", SW_LEFT, .45f, 1, .12f, 0, 0, .95f, .4f, 0, AT_PLAIN, 2}, {"stab", SW_THRUST, .6f, 1, 1.6f, 0, 0, 1.2f, .7f, 0, AT_PLAIN}, {"Boot", SW_KICK, .65f, 1, .2f, 1.4f, 0, 1, 0, .8f, AT_PLAIN, 0}, {"Leap", SW_LEAP, .9f, 1, 1.3f, 4.6f, 2.4f, 1.2f, 0, .8f, AT_KNOCK | AT_PLAIN}};
static void headbutt(Fighter &A, Fighter &D, Mind &) { static const char *const l[] = {"Ha! Helmets are free!", "Did you like that?", "Thick skull. Family trait."}; foeHit(A, D, .11f, 3.5f, rnd() < .5f, "HEADBUTT"); if (rnd() < .5f) sayOne(A, l, 1.6f); }
static void rush_(Fighter &A, Fighter &D, Mind &) { foeHit(A, D, .10f, 5, true, "RUN OVER BY A TORSO"); }
static const Attack mor4[] = { /* none */
	{"Headbutt", SW_TOUCH, .8f, 1, 1.5f, 2.2f, 0, 1, 0, 1.2f, AT_PLAIN, -1, -1, headbutt}, {"Boot", SW_KICK, .7f, 1, .25f, 1.45f, 0, 1, 0, 1, AT_PLAIN, 2}, {"and again", SW_KICK, .9f, 1, 1, 1.9f, 0, 1, 0, 0, AT_PLAIN}, {"Ram", SW_TOUCH, 1.15f, 1, 2.1f, 3.8f, 1.8f, 1, 0, 1, AT_PLAIN | AT_ARMORED, -1, -1, rush_}};
static void morEach(Fighter &A, Mind &m, float dt) {
	static const char *const talk0[] = {"Nobody passes.", "This is my bridge. I polished it.", "Is that your best side?", "You dented it. I will send a bill."}, *const talk1[] = {"Let us try something else.", "I have more of these than friends.", "Stand there. Yes. There."},
		*const talk2[] = {"One is plenty.", "Now it is almost fair.", "You did that on purpose."}, *const talk3[] = {"Kneel, so I can kick you!", "Pick them up. I am not finished!", "I still have a head. And a temper!", "Come here and lose!", "Coward! Fight me like half a man!"};
	const int p = boss.phase; hardy(A, p == 3 && A.blood < .08f, p >= 2 ? 1e5f : 1e5f); armourCosts(A, m, .022f); A.mods.flags |= MF_BLOODLESS;
	if (worn(A)) switch (p) {
	case 0: nextPhase(A, m, "Enough. Now the big ones."); if (A.hasShield) dropShield(A); giveWeapon(A, W_GREAT); m.mem[1] = 13; break;
	case 1: nextPhase(A, m, "That? I have another one."); cutOff(A, has(A.c, UARM_L) ? UARM_L : UARM_R, A.lastBy, rightOf(A) * -1); if (A.weapon != W_SWORD) giveWeapon(A, W_SWORD); break;
	case 2: nextPhase(A, m, "Arms only make a man lazy!"); { V3 h = A.hand; int k = itemNew(A.weapon == W_FIST ? W_SWORD : A.weapon, h, A.q, v3(0, 2, 0), v3(3, 1, 4)); (void)k; } A.weapon = W_FIST; A.held = -1; for (int b : {UARM_L, UARM_R}) if (has(A.c, b)) cutOff(A, b, A.lastBy, rightOf(A)); A.armed = false; A.mods.speed = 1.25f; break;
	}
	if (p == 1 && (m.mem[1] -= dt) <= 0 && m.st == M_GUARD && A.fallen <= 0) { static const u8 next[] = {W_GREAT, W_FLAIL, W_HALBERD, W_HAMMER}; int k = (int)m.mem[2] % 3 + 1; m.mem[2] = k; m.mem[1] = 12; giveWeapon(A, next[k]); m.taunt = .7f; playAt(S_DRAW, A.pos); sayOne(A, talk1); }
	if ((m.mem[0] -= dt) <= 0) { m.mem[0] = p == 3 ? 4.5f + 2 * rnd() : 9 + 4 * rnd(); if (boss.t > 4) { if (p == 0) sayOne(A, talk0); else if (p == 2) sayOne(A, talk2); else if (p == 3) sayOne(A, talk3); } }
	if (m.stuck && m.mem[4] == 0) { m.mem[4] = 1; if (hardness > .55f) { quakeRoad(A, facing(A) + rightOf(A) * .5f, 4, .9f); quakeRoad(A, facing(A) - rightOf(A) * .5f, 4, .9f); } } if (!m.stuck) m.mem[4] = 0;
	if (p >= 2 && rnd() < 4 * dt) bleed(A.pos + v3(rnd2() * .2f, 1.4f * A.c.size, 0), v3(rnd2(), .5f, rnd2()), 2, 1.2f, .5f);
	boss.open = m.stuck || (m.st == M_RECOVER && m.dur > 1.2f) || A.stagger > .5f;
}
static void brainMor(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	static const struct { const Attack *l; int n; } way[4] = {{mor1, 6}, {mor2, 6}, {mor3, 5}, {mor4, 4}}; const int p = boss.phase & 3; if (m.st == M_GUARD && m.list != way[p].l) { m.list = way[p].l; m.n = way[p].n; }
	if (p == 3) { /* no hands: neither guard nor weapon */
		if (mindBusy(A, Dp, m, w, dt)) return; if (!Dp || Dp->state != ALIVE) { mindTaunt(A, m); return; }
		Fighter &D = *Dp; mindTurn(A, D, m); mindKeep(A, D, m, w, 1.7f); w.ix *= 2; if (mindDist(A, D) > 3) w.run = 1; if (m.taunt > 0) { w.iy = 0; return; } if (m.cool <= 0) if (const Attack *a = mindChoose(A, D, m, mindDist(A, D))) { A.stamina = fmaxf(A.stamina, .4f); mindStrike(A, D, m, *a); }
		return;
	}
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; if (m.news & NW_GUARDED && m.mem[3] <= 0 && mindDist(A, D) < 1.9f && rnd() < .7f && p != 1) { m.token = true; m.mem[3] = 3; mindStrike(A, D, m, m.list[rand() & 1]); m.dur *= .65f; return; }     /* the answer to a blocked blow */
	m.mem[3] -= dt; if (p == 0 && mindReact(A, D, m, w, dt)) return;
	fightOn(A, D, m, w, weapons[A.weapon].ideal);
}

/* ------------------------------------------------------------------ 4. The Jester: smoke, knives, false friends */
static void smoke(V3 p, float k) { fx(P_SMOKE, (int)(26 * k), p + UP * .7f, UP * .4f, 1.1f, 2.2f); fx(P_DUST, 10, p + UP * .2f, UP * .3f, 1.3f, 1.5f); static const Col c = {200, 120, 230, 255}; fx(P_EMBER, 18, p + UP, UP * .8f, 1.5f, 1.3f, &c); fxLight(p + UP, 4, v3(1, .4f, 1.4f), .35f); playAt(S_DASH, p, 1, .7f); }
static void knives(Fighter &A, Fighter &D, int n, float wide) {
	V3 to = D.pos - A.pos; to.y = 0; V3 s = cross(UP, norm(to)), from = A.pos + v3(0, 1.45f * A.c.size, 0) + norm(to) * .4f;
	for (int i = 0; i < n; i++) { float o = n > 1 ? (i - (n - 1) * .5f) * wide : 0; itemThrow(A, W_KNIFE, from + s * (o * .15f), aimThrow(from, D.pos + s * o + v3(0, 1.2f, 0), D.vel * .5f, 12.5f, 9.8f), weapons[W_KNIFE].fly * A.might, -1); }
	event(E_THROW, A.id, -1, from, 12, W_KNIFE, norm(to)); play(S_WHOOSH, .9f, 1.4f);
}
static void fan3(Fighter &A, Fighter &D, Mind &) { knives(A, D, 3, 1.0f); }
static void fan5(Fighter &A, Fighter &D, Mind &) { knives(A, D, 5, .9f); }
static void juggle(Fighter &A, Fighter &D, Mind &) { V3 from = A.pos + v3(0, 1.9f, 0); for (int i = 0; i < 3; i++) { V3 to = D.pos + v3(rnd2() * 1.6f, 0, rnd2() * 1.6f) + D.vel * (.3f * i); int k = itemThrow(A, W_BOMB, from + v3(rnd2() * .2f, .1f * i, 0), aimThrow(from, to, STILL, 6 + 1.2f * i, 9.8f), weapons[W_BOMB].fly, -1); if (k >= 0) items[k].fuse = 1.5f + .35f * i; } event(E_THROW, A.id, -1, from, 8, W_BOMB); }
static void vanish(Fighter &A, Fighter &D, Mind &m);
static const Attack jest[] = {
	{"Three knives", SW_CALL, .85f, 1, .8f, 9, 1.7f, 1, 0, 1.3f, AT_PLAIN, -1, -1, fan3}, {"Bomb", SW_THROW, 1.1f, 1, .9f, 8, 2.6f, 1, 0, .8f, AT_PLAIN}, {"Vanish", SW_CALL, .5f, 1, .3f, 2.4f, 0, 1, 0, 1.2f, AT_PLAIN | AT_ARMORED, -1, -1, vanish}, {"Tickle", SW_THRUST, .8f, 1, 1, 1.6f, 0, 1.1f, .5f, .8f}, {"Boot", SW_KICK, .6f, 1, .7f, 1.35f, 0, 1, 0, .8f},
	{"Five knives", SW_CALL, 1.05f, 1, .9f, 9, 1.7f, 1, 0, 0, AT_PLAIN, -1, -1, fan5}, {"Juggling", SW_CALL, 1.35f, 1, 1.4f, 9, 2.4f, 1, 0, 0, AT_PLAIN, -1, -1, juggle}, {"Dart", SW_THRUST, .7f, .9f, .1f, 3, 0, .9f, 1.7f, 0, AT_PLAIN, 3}};
static Attack jestNow[8]; static Foe falseOne; static float jokeT;
static void falseEach(Fighter &A, Mind &m, float dt) { if (m.news & (NW_HURT | NW_KICKED | NW_THROWN) || !bossAlive() || (m.mem[4] += dt) > 14) { m.mem[4] = -99; smoke(A.pos, .7f); A.safe = 0; for (int i = 0; i < BONES; i++) if (has(A.c, i)) bodies[A.c.body[i]].hold = 0; A.knives = 0; A.weapon = W_FIST; kill(A, 0, -1, K_BY_OTHER); voice(1.2f, V_LAUGH, A.pos, A.id, TH_JESTER); } }
static void vanish(Fighter &A, Fighter &D, Mind &m) {
	V3 best = A.pos; float b0 = -99; const bool behind = boss.phase > 0 && rnd() < .35f;
	for (int k = 0; k < 16; k++) { float a = rnd() * 6.283f, r = placeR * (.25f + .7f * rnd()); V3 p = placeClamp(placeMid + v3(sinf(a) * r, 0, cosf(a) * r), .5f); if (placeHazard(p, .5f) >= 0) continue; float d = flat(p - D.pos), v = -fabsf(d - (behind ? 2.8f : 4.6f)) - (behind ? -1.2f : .8f) * aside(D, p) - (flat(p - A.pos) < 2 ? 2 : 0); if (v > b0) { b0 = v; best = p; } }
	const V3 was = A.pos; smoke(was, 1); whisk(A, best); smoke(best, 1); A.safe = .35f; m.cool = behind ? .35f : .8f; m.mem[5] = 0; if (behind) event(E_WARN, A.id, D.id, A.pos, 1, SW_THRUST);
	if (boss.phase > 0 && helpers() < 2 && jokeT <= 0) { /* and suddenly there are three of him */
		jokeT = 11; for (int i = 0; i < 2; i++) { V3 p = best; for (int k = 0; k < 10; k++) { float a = rnd() * 6.283f; p = placeClamp(D.pos + v3(sinf(a), 0, cosf(a)) * (3.8f + rnd()), .5f); if (flat(p - best) > 2 && placeHazard(p, .5f) < 0) break; } Spawn s; s.type = &falseOne; s.placed = true; s.at = p; s.yaw = atan2f(-(D.pos.x - p.x), -(D.pos.z - p.z)); spawn(s); smoke(p, .8f); } speak(A, "Which one is funny?", 2.2f, V_LAUGH);
	}
}
static void jestEach(Fighter &A, Mind &m, float dt) {
	static const char *const talk[] = {"Knock knock!", "I do weddings, too!", "Catch it and you may keep it!", "Your face! Do it again!", "Is this thing sharp? Oh. It is."};
	hardy(A, boss.phase == 2 && A.blood < .2f, 2.2f); if (jokeT > 0) jokeT -= dt; if (A.knives < 2) { A.kit.off = W_BOMB; A.knives = 2; }
	if (worn(A)) nextPhase(A, m, boss.phase == 0 ? "Wait, wait! I know a better one!" : "NOBODY LEAVES BEFORE THE END!");
	/* his own joke comes back: that hurts most */
	if (m.news & NW_THROWN) { A.blood = fmaxf(.004f, A.blood - .035f); knockDown(A, facing(A) * -2.5f, 1.4f, A.lastBy); speak(A, rnd() < .5f ? "That was MY joke!" : "Ow! No stealing!", 1.8f, V_HIT); m.mem[5] = 0; }
	if ((m.mem[0] -= dt) <= 0) { m.mem[0] = 7 + 4 * rnd(); if (boss.t > 3) sayOne(A, talk, 1.9f); }
	static const Col gold = {255, 220, 110, 255}; if (rnd() < 9 * dt) fx(P_GOLD, 1, A.pos + v3(rnd2() * .15f, 1.85f * A.c.size, rnd2() * .15f), UP * .2f, .2f, .9f, &gold);       /* bells: only the real one has them */
	boss.open = A.fallen > 0 || A.stagger > .4f;
}
static void brainJest(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	const bool real = A.type == cast_[0]; if (real) { for (int i = 0; i < 8; i++) jestNow[i] = jest[i]; if (boss.phase > 0) { jestNow[5].chance = .9f; jestNow[7].chance = .8f; } if (boss.phase > 1) { jestNow[6].chance = 1.2f; jestNow[0].chance = .5f; for (auto &a : jestNow) a.wind *= .85f; } }
	if (m.st == M_GUARD && m.list != jestNow) { m.list = jestNow; m.n = real ? 8 : 2; }
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; const float dist = mindDist(A, D); mindTurn(A, D, m); V3 d = D.pos - A.pos; d.y = 0; bool wall; placeClamp(A.pos - norm(d) * .6f, .4f, &wall);
	w.iy = dist < 3.4f ? -.9f : dist > 5.8f ? .8f : 0; w.ix = m.turn * (.5f + .4f * sinf(game.clock * 2)); if (wall && w.iy < 0) { w.iy = 0; w.ix = m.turn; w.run = 1; } if (rnd() < .008f) m.turn = -m.turn;
	if (dist < 2.2f) m.mem[5] += dt; if (real && m.mem[5] > (boss.phase ? 1.4f : 2.1f) && A.stagger <= 0) { m.mem[5] = 0; mindStrike(A, D, m, jestNow[2]); return; }     /* too near for too long */
	if ((m.mem[1] -= dt) <= 0) { m.mem[1] = 1.6f + 2 * rnd(); if (dodge(A, rightOf(A) * m.turn - facing(A) * .25f)) { m.turn = -m.turn; A.c.wobv[PELVIS] += v3(0, 0, m.turn * 18); return; } }
	if (m.taunt > 0) { w.ix = w.iy = 0; w.f = norm(v3(.3f, 1, .1f)); return; }
	if (m.cool <= 0 && (real || dist > 2)) if (const Attack *a = mindChoose(A, D, m, dist)) { if (a->path == SW_THROW) { A.kit.off = W_BOMB; if (A.knives < 1) A.knives = 1; } mindStrike(A, D, m, *a); }
}

/* ------------------------------------------------------------------ 5. The Bone King: down he goes, but only the skull counts */
static void raise_(Fighter &A, Fighter &D, Mind &m) {
	static const char *const l[] = {"RISE!", "Up, you lazy bones!", "The dead work for free!"}; sayOne(A, l, 1.8f); const int want = 1 + playerN + (boss.phase > 1);
	for (int i = helpers(); i < want; i++) { Foe f = foeHard(foes[i == 2 && boss.phase > 1 ? FOE_BONEARCHER : FOE_SKELETON], hardness); f.refuse = NULL; f.each = [](Fighter &f, Mind &m, float) { if (m.mem[5] == 0) { m.mem[5] = 1; fallApart(f, v3(0, 0, 0), 1.2f + .5f * rnd()); } }; f.health *= .8f;
		V3 p = A.pos; for (int k = 0; k < 10; k++) { float a = rnd() * 6.283f, r = 2.2f + 2 * rnd(); p = placeClamp(A.pos + v3(sinf(a) * r, 0, cosf(a) * r), .5f); if (flat(p - D.pos) > 1.8f && placeHazard(p, .5f) < 0) break; } Spawn s; s.type = foeKeep(f); s.placed = true; s.at = p; s.yaw = atan2f(-(D.pos.x - p.x), -(D.pos.z - p.z)); s.delay = .15f * i; spawn(s); fx(P_BONE, 14, p, UP * 3, 1.2f, 2); fx(P_DUST, 8, p + UP * .1f, UP * .5f, 1, 1.4f); }
	m.mem[1] = 16;
}
static void boneRoad(Fighter &A, Fighter &D, Mind &) { V3 to = D.pos - A.pos; to.y = 0; to = norm(to); for (int i = 0; i < 5; i++) omen(OM_BONES, A.pos + to * (1.4f + 1.15f * i), .62f, .55f + .16f * i, A.id, .9f); play(S_BOOM, .6f, 1.3f); }
static void boneRing(Fighter &A, Fighter &D, Mind &) { for (int i = 0; i < 6; i++) { float a = i * 1.047f + .3f; omen(OM_BONES, D.pos + v3(sinf(a), 0, cosf(a)) * 1.7f, .6f, .85f, A.id, .9f); } omen(OM_BONES, D.pos, .8f, 1.6f, A.id, 1); play(S_BOOM, .6f, 1.3f); }
static const Attack king_[] = {
	{"Reap", SW_LOW, 1.05f, 1, 1.2f, 0, 0, 1, .3f, 1, AT_KNOCK | AT_ARMORED}, {"Mow", SW_RIGHT, 1.1f, 1, .25f, 0, 0, 1, .4f, 1.1f, AT_ARMORED | AT_PLAIN, 2}, {"and back", SW_LEFT, .75f, 1, 1.4f, 0, 0, 1.05f, .4f, 0, AT_ARMORED}, {"Harvest", SW_OVER, 1.4f, 1, 1.1f, 0, 0, 1.3f, .4f, .7f, AT_BREAK | AT_STICK | AT_KNOCK | AT_ARMORED | AT_PLAIN},
	{"Bone road", SW_CALL, 1.15f, 1, 1.1f, 8, 2, 1, 0, 1, AT_PLAIN | AT_ARMORED, -1, -1, boneRoad}, {"Raise", SW_CALL, 1.3f, 1, .9f, 12, 0, 1, 0, 0, AT_PLAIN | AT_ARMORED, -1, -1, raise_}, {"Ring", SW_CALL, 1.1f, 1, 1.3f, 8, 1.6f, 1, 0, 0, AT_PLAIN | AT_ARMORED, -1, -1, boneRing}, {"Whirl", SW_SPIN, 1.15f, 1, 1.6f, 2.1f, 0, 1.1f, 0, .5f, AT_PLAIN | AT_KNOCK | AT_ARMORED}};
static Attack kingNow[8];
static bool kingSkull(Fighter &f, int by, int how) {
	Mind &m = minds[f.id]; if (boss.id < 0) return false;
	if (!isApart(f)) { f.blood = fmaxf(f.blood, markOf(boss.phase)); if (f.blood <= 0) f.blood = .001f; m.mem[6] = 1; return true; }        /* what would kill a man only throws his bones about */
	if (boss.phase >= now().phases - 1) return false;                                                                             /* the last time */
	(void)by; (void)how; boss.phase++; m.phase = boss.phase; f.blood = markOf(boss.phase - 1); m.mem[7] = 0; event(E_PHASE, f.id, -1, f.pos + UP, 0, boss.phase); m.mem[2] = 0; speak(f, boss.phase == 1 ? "MY FACE! You will regret that!" : "I HAVE DIED BETTER THAN THIS!", 3, V_SCREAM); slowMotion(.35f, .5f); fxLight(f.pos + UP * .5f, 6, v3(.8f, .4f, 1.8f), .8f); return true;
}
static void kingEach(Fighter &A, Mind &m, float dt) {
	static const char *const talk[] = {"I was king when this was a lake.", "You will look good on my wall. In my wall.", "Three hundred years. And now you.", "Bend the knee. Or lose it."}; const int last = now().phases - 1;
	A.mods.flags &= ~MF_SECOND_LIFE; hardy(A, false, 1e5f);
	/* a skull on the ground is thin: two good blows of any weapon break it */
	if (isApart(A)) { if (!m.mem[3]) { m.mem[3] = A.mods.health; A.mods.health *= .4f; } } else if (m.mem[3]) { A.mods.health = m.mem[3]; m.mem[3] = 0; }
	/* nor does it hide in a corner; and who was sent to the ground three times for nothing gives up at any blow */
	if (isApart(A) && has(A.c, HEAD)) { Body &h = bodies[A.c.body[HEAD]]; const V3 in = placeClamp(h.pos, .7f); if (flat(in - h.pos) > .02f) { h.pos.x = lerpf(h.pos.x, in.x, .2f); h.pos.z = lerpf(h.pos.z, in.z, .2f); } }
	if (isApart(A) && m.mem[2] >= 3 && m.news & NW_HURT) { m.mem[2] = 0; if (!kingSkull(A, 1, 0)) { kill(A, 0, A.lastBy, K_BY_OTHER); return; } }
	if (!isApart(A)) {
		if (m.mem[7] == 1) A.safe = fmaxf(A.safe, .25f);      /* he is getting up: with no more blood than before he would fall apart again at once, for ever */
		if (m.mem[7] == 1 && A.rising <= 0 && A.fallen <= 0) { m.mem[7] = m.mem[6] = 0; A.blood = fminf(1, A.blood + .06f); speak(A, "You had your chance.", 2); }      /* nobody found the skull */
		const float k = markOf(boss.phase); if (m.mem[7] != 1 && (A.blood <= k + .002f || m.mem[6])) { m.mem[6] = 0; m.mem[7] = 1; m.mem[2]++; A.blood = fmaxf(k, .002f); if (A.blood > k + .05f) A.blood = k + .002f; const float t = boss.phase == last ? 4.6f : 5.2f; fallApart(A, facing(A) * -1.5f, t); A.fallen = t; speak(A, boss.phase ? "Leave... my head... alone!" : "Bones... to me...", 2.6f, V_CHOKE); for (auto &p : fighters) if (p.player) say(p, "SMASH THE SKULL", SAY_GOOD); }
	} else if (has(A.c, HEAD)) { /* the skull shines so that it is found */
		Body &h = bodies[A.c.body[HEAD]]; h.tough = 1e6f; static const Col c = {190, 130, 255, 255}; fxStream(P_EMBER, 40, dt, h.pos + UP * .05f, UP * 1.1f, .25f, 1.7f, &c); if (rnd() < 5 * dt) fx(P_RING, 1, v3(h.pos.x, .03f, h.pos.z), STILL, 0, .9f, &c); if (rnd() < 8 * dt) fxLight(h.pos + UP * .2f, 2.4f, v3(.8f, .4f, 1.8f), .3f);
	}
	boss.open = isApart(A) || m.stuck; if (m.mem[1] > 0) m.mem[1] -= dt;
	if ((m.mem[0] -= dt) <= 0) { m.mem[0] = 10 + 4 * rnd(); if (boss.t > 4 && !isApart(A)) sayOne(A, talk); }
}
static void brainKing(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	for (int i = 0; i < 8; i++) kingNow[i] = king_[i]; if (boss.phase > 0) kingNow[6].chance = .9f; if (boss.phase > 1) for (auto &a : kingNow) a.wind *= .84f; kingNow[5].chance = m.mem[1] <= 0 && helpers() < 1 ? 5 : 0;
	if (m.st == M_GUARD && m.list != kingNow) { m.list = kingNow; m.n = 8; }
	if (mindCommon(A, Dp, m, w, dt)) return;
	fightOn(A, *Dp, m, w, 1.7f);
}

/* ------------------------------------------------------------------ 6. The Mad King */
static int sent;
static void decree(Fighter &A, Fighter &, Mind &m) {
	static const char *const l[] = {"GUARDS! EARN YOUR SOUP!", "Do something! All of you!", "I DECREE THAT YOU DIE!"}; sayOne(A, l, 2); playAt(S_HORN, A.pos, .8f, .9f); m.mem[1] = 24;
	for (auto &o : fighters) if (o.state == ALIVE && !o.player && o.id != A.id && o.team == A.team) { minds[o.id].sinceToken += 6; minds[o.id].cool = 0; o.stamina = 1; }
	if (helpers() < 1) { if (boss.phase == 0) { help(sent++ & 1 ? FOE_LANCER : FOE_WARDEN, .3f); if (playerN > 1) help(sent++ & 1 ? FOE_LANCER : FOE_WARDEN, .8f); } else { help(FOE_FOOL, .3f); if (playerN > 1 || hardness > 1.1f) help(FOE_FOOL, .8f); } }
}
static const Attack mad1[] = { /* with manners */
	{"Right", SW_RIGHT, 1, 1, 1, 0, 0, 1, .2f, 1}, {"Left", SW_LEFT, 1, 1, 1, 0, 0, 1, .2f, 1}, {"One", SW_LEFT, .95f, 1, .12f, 0, 0, .85f, .3f, .9f, AT_PLAIN, 3}, {"two", SW_RIGHT, .5f, 1, .12f, 0, 0, .85f, .3f, 0, AT_PLAIN, 4}, {"three", SW_OVER, .8f, 1, 1.6f, 0, 0, 1.3f, .4f, 0, AT_KNOCK}, {"Point", SW_THRUST, .9f, 1, 1.1f, 0, 0, 1.1f, .8f, .7f}, {"Decree", SW_CALL, 1.1f, 1, .8f, 12, 0, 1, 0, 0, AT_PLAIN | AT_ARMORED, -1, -1, decree}};
static const Attack mad2[] = { /* without */
	{"Mow", SW_RIGHT, 1.05f, 1, .25f, 0, 0, 1, .4f, 1, AT_PLAIN | AT_ARMORED, 1}, {"and back", SW_LEFT, .75f, 1, 1.5f, 0, 0, 1.05f, .5f, 0, AT_ARMORED}, {"Down", SW_OVER, 1.4f, 1, 1.1f, 0, 0, 1.35f, .4f, .9f, AT_BREAK | AT_KNOCK | AT_ARMORED | AT_PLAIN | AT_STICK}, {"Reap", SW_LOW, 1.05f, 1, 1.2f, 0, 0, 1, .3f, .7f, AT_KNOCK}, {"Leap", SW_LEAP, 1.05f, 1, 1.4f, 5, 2.6f, 1.25f, 0, .9f, AT_KNOCK | AT_PLAIN | AT_ARMORED}, {"Whirl", SW_SPIN, 1.2f, 1, 1.7f, 2, 0, 1, 0, .6f, AT_PLAIN | AT_KNOCK}, {"Decree", SW_CALL, 1.1f, 1, .8f, 12, 0, 1, 0, 0, AT_PLAIN | AT_ARMORED, -1, -1, decree}};
/* he orders the sky to kill: swords come down round the player, the last one where he stands then */
static void swordRain(Fighter &A, Fighter &D, Mind &) {
	static const char *const l[] = {"THE SKY IS MINE TOO!", "RAIN! I ORDERED RAIN!", "EVERY SWORD I EVER OWNED!"}; sayOne(A, l, 2); playAt(S_HORN, A.pos, .9f, .7f);
	for (int i = 0; i < 10; i++) { const float a = i * 2.4f + rnd(), r = i ? .7f + 2.6f * rnd() : 0; omen(OM_SWORD, placeClamp(D.pos + D.vel * .4f + v3(sinf(a) * r, 0, cosf(a) * r), .3f), .55f, .85f + .17f * i, A.id, .9f); }
}
static const Attack mad3[] = { /* a naked man with two swords */
	{"One", SW_RIGHT, .8f, 1, .06f, 0, 0, .8f, .5f, 1, AT_PLAIN, 1}, {"two", SW_LEFT, .36f, .95f, .06f, 0, 0, .8f, .4f, 0, AT_PLAIN, 2}, {"three", SW_RIGHT, .36f, .95f, .06f, 0, 0, .8f, .4f, 0, AT_PLAIN, 3}, {"four", SW_LOW, .4f, .95f, .06f, 0, 0, .8f, .4f, 0, AT_PLAIN, 4}, {"five", SW_SPIN, .7f, .9f, 3.6f, 2.6f, 0, 1.2f, 0, 0, AT_KNOCK | AT_PLAIN},
	{"Leap", SW_LEAP, .8f, 1, 1.2f, 5.2f, 2.2f, 1.25f, 0, 1.2f, AT_KNOCK | AT_PLAIN}, {"Point", SW_THRUST, .7f, 1, .9f, 0, 0, 1.1f, .8f, .7f}, {"Rain of swords", SW_CALL, 1.0f, 1, 1.1f, 12, 1.4f, 1, 0, 1.3f, AT_PLAIN | AT_ARMORED, -1, -1, swordRain}};
static void madEach(Fighter &A, Mind &m, float dt) {
	static const char *const talk0[] = {"Who let you in? Who are you all?", "The throne is mine. The chair, too.", "You bleed on my carpet.", "I counted your fingers. Too many."}, *const talk1[] = {"NO! THE OTHER ONE!", "Too light! Bring me another!", "They say I am mad. They SAID."}, *const talk2[] = {"I AM THE KING! WHERE IS MY CROWN?", "Can you hear them clapping?", "No armour! No lies!"};
	const int p = boss.phase; hardy(A, p == 2 && A.blood < .07f, 1e5f); armourCosts(A, m, .016f);
	static const s8 pieces[] = {HEAD, CHEST, UARM_L, UARM_R, FARM_L, FARM_R, THIGH_L, THIGH_R, SHIN_L, SHIN_R};
	if (worn(A)) {
		if (p == 0) { nextPhase(A, m, "BRING ME THE HAMMER!"); if (A.hasShield) dropShield(A); giveWeapon(A, W_HAMMER); m.mem[2] = 0; m.mem[3] = 13; m.mem[1] = 6; }
		else { nextPhase(A, m, "TOO HEAVY! EVERYTHING IS TOO HEAVY!"); m.mem[4] = 2.4f; m.mem[5] = 0; A.safe = 2.6f; A.mods.flags |= MF_FEARLESS; }
	}
	if (m.mem[4] > 0) { /* cuts himself out of it, piece by piece */
		m.mem[4] -= dt; m.taunt = fmaxf(m.taunt, .1f); m.cool = fmaxf(m.cool, .5f); int k = (int)((2.4f - m.mem[4]) / .22f); while (m.mem[5] <= k && m.mem[5] < 10) { int b = pieces[(int)m.mem[5]++]; if (has(A.c, b) && (b == HEAD ? has(A.c, HELMET) : A.armor[b] > 0)) { takeArmor(A, b, v3(rnd2() * 4, 3, rnd2() * 4), A.id); A.c.wobv[CHEST] += v3(rnd2() * 5, rnd2() * 5, 0); } }
		if (m.mem[4] <= 0) { giveWeapon(A, W_DUAL); A.mods.speed = 1.25f; A.mods.swing = 1.08f; speak(A, "THERE! NOW I CAN DANCE!", 2.4f, V_LAUGH); fxLight(A.pos + UP, 7, v3(2, 1, .4f), .6f); }
	}
	if (p == 1 && (m.mem[3] -= dt) <= 0 && m.st == M_GUARD && A.fallen <= 0) { static const u8 arms[] = {W_HAMMER, W_HALBERD, W_FLAIL, W_AXE, W_SCYTHE, W_GREAT}; int k = ((int)m.mem[2] + 1) % 6; m.mem[2] = k; m.mem[3] = 11; dropWeapon(A, rightOf(A) * 3 + UP * 2); giveWeapon(A, arms[k]); m.taunt = .8f; playAt(S_DRAW, A.pos); sayOne(A, talk1); }
	if ((m.mem[0] -= dt) <= 0) { m.mem[0] = 8 + 4 * rnd(); if (boss.t > 4) { if (p == 0) sayOne(A, talk0); else if (p == 2) sayOne(A, talk2); } }
	if (m.mem[1] > 0) m.mem[1] -= dt;
	if (m.stuck && m.mem[8] == 0) { m.mem[8] = 1; if (hardness > .55f) quakeRing(A, 1.9f, 7, .6f); } if (!m.stuck) m.mem[8] = 0;
	if (p == 2) fxStream(P_LEECH, 12, dt, A.pos + UP * 1.2f, UP * .4f, .5f, 1); boss.open = m.stuck || (m.st == M_RECOVER && m.dur > 1.2f) || A.stagger > .5f;
	if (p == 2 && m.st == M_RECOVER && m.dur > 1.4f && m.t < dt * 1.5f) speak(A, "Air... I am the king of... air...", 1.8f, V_BREATH);
}
static Attack madNow[8];
static void brainMad(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	static const struct { const Attack *l; int n; } way[3] = {{mad1, 7}, {mad2, 7}, {mad3, 8}}; const int p = boss.phase % 3; for (int i = 0; i < way[p].n; i++) madNow[i] = way[p].l[i]; if (p < 2) madNow[6].chance = m.mem[1] <= 0 && helpers() < 1 ? 4 : 0;
	if (m.st == M_GUARD && m.list != madNow) { m.list = madNow; m.n = way[p].n; }
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; if (m.mem[4] > 0) { w.f = norm(v3(sinf(game.clock * 17), .3f, -.4f)); w.ix = w.iy = 0; return; }
	if (p == 0 && m.news & NW_GUARDED && m.mem[6] <= 0 && mindDist(A, D) < 1.8f) { m.token = true; m.mem[6] = 3; mindStrike(A, D, m, madNow[rand() & 1]); m.dur *= .65f; return; } m.mem[6] -= dt;
	if (p == 0 && helpers() > 0 && mindDist(A, D) > 1.6f && m.mem[7] > 0) { /* let the servants work: he looks on from a few steps away, with remarks */
		m.mem[7] -= dt; mindTurn(A, D, m); const float dist = mindDist(A, D); w.iy = dist < 3.2f ? -.8f : dist > 4.4f ? .7f : 0; w.ix = m.turn * .35f; if (m.taunt <= 0 && rnd() < .3f * dt) m.taunt = 1.2f; if (m.taunt > 0) { w.f = norm(v3(.3f, 1, .1f)); w.ix = 0; } return;
	}
	if (m.mem[7] <= 0 && (m.mem[7] -= dt) < -6) m.mem[7] = 7;      /* .. but he cannot stand it for long */
	fightOn(A, D, m, w, weapons[A.weapon].ideal);
}

/* ------------------------------------------------------------------ who they are */
static Col hex(u32 c) { return {(u8)(c >> 16), (u8)(c >> 8), (u8)c, 255}; }
enum { W_HEAD_, W_IVO, W_IVA, W_MOR, W_JEST, W_KING, W_MAD, WHO_N };
static Foe person(int i) {
	Foe f; f.kit = {}; f.flags = FB_BOSS; f.look = {hex(0xd8a07a), hex(0x3a3034), hex(0x302a2e), hex(0x2c2422), hex(0xc8a860), false, false, false}; f.look.hair = f.look.beard = 0; f.cost = 20;
	auto wear = [&](u8 helm, u8 chest, u8 shoulders, u8 arms, u8 legs) { u8 a[ARMORS] = {helm, chest, shoulders, arms, legs}; for (int k = 0; k < ARMORS; k++) f.kit.armor[k] = a[k]; };
	auto be = [&](const char *n, const char *h, int w, int build, float health, float speed, float wind, float skill, float might, int points, int tribe, float pitch, int throat) { f.name = n; f.hint = h; f.kit.weapon = w; f.kit.build = build; f.tough = 3; f.health = health; f.speed = speed; f.wind = wind; f.skill = skill; f.might = might; f.points = points; f.tribe = tribe; f.pitch = pitch; f.throat = throat + 1; };
	switch (i) {
	case W_HEAD_: be("The Headsman", "When the axe sticks in the ground it is your turn", W_AXE, 2, 11.0f, .84f, .96f, .30f, .56f, 300, TR_NONE, .80f, TH_BRUTE); f.look.set = SET_BRUTE; f.look.head = HEAD_BRUTE; f.look.helm = HELM_EXECUTIONER; f.look.size = 1.42f; f.look.skin = hex(0xc8906e); f.look.cloth = hex(0x4a2a24); f.look.trousers = hex(0x2c2628); f.look.trim = hex(0x4a443c); wear(AR_LEATHER, 0, 0, 0, 0); f.mods.flags = MF_STEADY | MF_KEEP; f.mods.steady = .4f; f.mods.push = 1.7f; f.brain = brainHead; f.each = headEach; break;
	case W_IVO: case W_IVA: be(i == W_IVO ? "Ivo Marrow" : "Iva Marrow", "Hurt the one who leads. The other one comes flying", W_DUAL, i == W_IVO ? 1 : 0, 2.5f, 1.05f, .88f, .56f, .39f, 200, TR_NONE, i == W_IVO ? .95f : 1.22f, TH_MAN); f.look.set = i == W_IVO ? SET_MAN : SET_WOMAN; f.look.head = i == W_IVO ? 4 : 6; f.look.hair = i == W_IVO ? 4 : 3; f.look.hairC = hex(0xe8e0d4); f.look.skin = hex(0xf0d4c4); f.look.cloth = hex(i == W_IVO ? 0x8a1c24 : 0xe0d8cc); f.look.trousers = hex(0x26222a); f.look.trim = hex(i == W_IVO ? 0xe0d8cc : 0x8a1c24); wear(0, AR_LEATHER, AR_LEATHER, AR_LEATHER, 0); f.kit.off = W_KNIFE; f.kit.offN = 6; f.flags |= FB_DODGE | FB_KICK | FB_THROW; f.mods.steady = .7f; f.brain = brainTwin; f.each = twinEach; break;
	case W_MOR: be("Black Knight Morcant", "Steel first, then the man. Then the rest of the man", W_SWORD, 2, 9.0f, 1.0f, .72f, .72f, .72f, 500, TR_NONE, .84f, TH_MAN); f.look.size = 1.12f; f.look.metal = hex(0x4a4a54); f.look.cloth = hex(0x3a1212); f.look.trim = hex(0x1c1a1e); f.look.wear = WEAR_DARK; f.look.helm = HELM_GREAT; f.look.head = 2; f.look.beard = 3; f.look.hair = 1; f.look.hairC = hex(0x241c1a); f.kit.shield = f.look.shield = true; f.look.shieldKind = SHIELD_KITE; wear(AR_PLATE, AR_PLATE, AR_PLATE, AR_PLATE, AR_PLATE); f.flags |= FB_KICK | FB_BASH; f.mods.flags = MF_KEEP | MF_STEADY; f.mods.steady = .6f; f.mods.tough = .55f; f.brain = brainMor; f.each = morEach; f.refuse = notYet; break;
	case W_JEST: be("The Jester", "Strike his knives and bombs back at him", W_DAGGER, 0, 13.0f, 1.2f, .84f, .60f, .58f, 500, TR_NONE, 1.1f, TH_JESTER); f.look.head = 0; f.look.helm = HELM_JESTER; f.look.skin = hex(0xf4e8e0); f.look.cloth = hex(0x8a1f6a); f.look.trousers = hex(0xd0a020); f.look.trim = hex(0x1f6a5a); f.look.boots = hex(0x8a1f6a); wear(AR_LEATHER, 0, 0, 0, 0); f.kit.off = W_BOMB; f.kit.offN = 3; f.flags |= FB_DODGE | FB_KICK | FB_THROW; f.mods.flags = MF_KEEP; f.mods.steady = .9f; f.brain = brainJest; f.each = jestEach; f.refuse = notYet; break;
	case W_KING: be("The Bone King", "When he falls apart, smash the skull", W_SCYTHE, 2, 1.75f, .82f, .90f, .40f, .66f, 600, TR_NONE, .80f, TH_SKELETON); f.look.set = SET_SKELETON; f.look.head = HEAD_SKULL; f.look.skin = f.look.trousers = f.look.boots = hex(0xd8c8a8); f.look.cloth = hex(0x3a1a4a); f.look.trim = hex(0xc8a040); f.look.helm = HELM_CROWN; f.look.size = 1.34f; wear(AR_GOLD, 0, AR_BONE, AR_BONE, AR_BONE); f.mods.flags = MF_BLOODLESS | MF_UNDEAD | MF_NOPOISON | MF_STEADY | MF_KEEP; f.mods.steady = .45f; f.mods.push = 1.5f; f.brain = brainKing; f.each = kingEach; f.refuse = kingSkull; break;
	case W_MAD: be("The Mad King", "Let him tire himself out, then punish him", W_SWORD, 1, 4.2f, 1.02f, .88f, .64f, .355f, 1000, TR_NONE, .9f, TH_KING); f.look.size = 1.14f; f.look.head = 1; f.look.hair = 5; f.look.beard = 4; f.look.hairC = hex(0xe4dccc); f.look.skin = hex(0xe8c0a4); f.look.cloth = hex(0x5a1f6a); f.look.trousers = hex(0x4a1c30); f.look.trim = hex(0xe8dcc0); f.look.helm = HELM_CROWN; f.kit.fx = FX_HOLY; wear(AR_GOLD, AR_GOLD, AR_GOLD, AR_GOLD, AR_GOLD); f.flags |= FB_KICK; f.mods.flags = MF_KEEP | MF_STEADY; f.mods.steady = .6f; f.mods.tough = .5f; f.brain = brainMad; f.each = madEach; f.refuse = notYet; break;
	}
	return f;
}
static const Foe who_[WHO_N] = {person(0), person(1), person(2), person(3), person(4), person(5), person(6)};
const Boss bosses[BOSSES] = {
	{"The Headsman", "He has never needed a second blow", SAY_HEADSMAN, "pit", {&who_[W_HEAD_], NULL}, 1, "When the axe sticks in the ground it is your turn", "Next! Ah. A fresh neck.", "One blow. As advertised.", "Now I know... how it feels...", 2, {.5f}, 300},
	{"The Twins of Marrow", "One heart, four blades", SAY_TWINS, "forest", {&who_[W_IVO], &who_[W_IVA]}, 2, "Hurt the one who leads. The other one comes flying", "We share everything. Even you.", "Your half or mine?", "One heart... no blades...", 2, {.5f}, 400},
	{"Black Knight Morcant", "Nobody passes", SAY_MORCANT, "bridge", {&who_[W_MOR], NULL}, 1, "Steel first, then the man. Then the rest of the man", "Nobody passes. I had it carved in the bridge.", "Told you. Bridge closed.", "Fine. Let us call it a draw.", 4, {.70f, .42f, .16f}, 500},
	{"The Jester", "He laughs last", SAY_JESTER, "colosseum", {&who_[W_JEST], NULL}, 1, "Strike his knives and bombs back at him", "Knock knock! Who's there? NOBODY, SOON!", "And that was only the warm-up!", "You're... a great... audience...", 3, {.66f, .33f}, 500},
	{"The Bone King", "Dead for three hundred years, and still in charge", SAY_BONE_KING, "crypt", {&who_[W_KING], NULL}, 1, "When he falls apart, smash the skull", "WHO WALKS ON MY GRAVE?", "Another one for the collection.", "At last... some peace...", 3, {.68f, .36f}, 600},
	{"The Mad King", "Ruler of everything he can reach", SAY_MAD_KING, "throne", {&who_[W_MAD], NULL}, 1, "Let him tire himself out, then punish him", "Another assassin? It is not even Tuesday!", "LONG LIVE ME!", "Somebody... feed... the swans...", 3, {.66f, .33f}, 1000}};

/* ------------------------------------------------------------------ the fight */
void bossStart(int id, float hard, int players, float delay) {
	if (id < 0 || id >= BOSSES) return;
	const Boss &b = bosses[id]; boss = {id, {-1, -1}, 0, 1, {1, 1}, 0, false}; hardness = hard; playerN = players; waiting = delay; came = false; said = NULL; saidT = 0; lead = -1; swapT = 8; bothT = 12; jokeT = 0; cast_[0] = cast_[1] = NULL;
	for (int i = 0; i < b.foes; i++) { Foe f = foeHard(*b.foe[i], hard); if (players > 1) f.health *= 1.7f; cast_[i] = foeKeep(f); spawn(*cast_[i], delay + i * .5f); }
	if (id == BOSS_JESTER) { falseOne = *b.foe[0]; falseOne.name = "The Jester?"; falseOne.health = .2f; falseOne.each = falseEach; falseOne.refuse = NULL; falseOne.points = 0; falseOne.flags &= ~FB_BOSS; falseOne.flags |= FB_THROW; }
	sent = 0; if (id == BOSS_MADKING) { help(FOE_WARDEN, delay + 1.6f); sent = 1; if (players > 1) { help(FOE_LANCER, delay + 2.0f); sent = 2; } }
}
void bossStep(float dt) {
	if (boss.id < 0) return;
	const Boss &b = bosses[boss.id]; boss.t += dt; if (waiting > 0) waiting -= dt; if (saidT > 0) saidT -= dt;
	int here = 0, live = 0; float sum = 0;
	for (int i = 0; i < b.foes; i++) {
		if (boss.slot[i] < 0) for (auto &f : fighters) if (f.state != DOWN && f.type == cast_[i]) { boss.slot[i] = f.id; if (!came) { came = true; boss.t = 0; speak(f, b.hello, 3.2f); minds[f.id].cool = 1.6f; minds[f.id].mem[7] = boss.id == BOSS_MADKING ? 9 : 0; } }
		const int n = boss.slot[i]; here += n >= 0; const bool on = n >= 0 && fighters[n].type == cast_[i] && fighters[n].state == ALIVE; boss.part[i] = n < 0 ? 1 : on ? clampf(fighters[n].blood, 0, 1) : 0; live += on; sum += boss.part[i];
	}
	const bool was = boss.health > 0; boss.health = sum / b.foes; if (here == b.foes && !live) boss.health = 0;
	if (was && boss.health <= 0) { /* it is over: his last words, and nobody fights for a dead man */
		boss.open = false; said = b.lose; saidT = 4; game.excite = 1; omensClear(); slowMotion(.22f, 1.1f);
		for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY) { if (f.c.set == SET_SKELETON || f.type == &falseOne) kill(f, .2f + rnd() * .6f, -1, K_BY_OTHER); else { minds[f.id].fear = 1; minds[f.id].fled = 0; mindFlee(f, minds[f.id], 4); } } arenaDrop();
	}
	if (game.state == R_LOST && live && said != b.win) { said = b.win; saidT = 4; for (int i = 0; i < b.foes; i++) if (alive(boss.slot[i])) { shout(fighters[boss.slot[i]], b.win, 4, V_LAUGH); break; } }
}
bool bossAlive() { return boss.id >= 0 && boss.health > 0; }
void bossLeave() { boss.id = -1; saidT = 0; }
const char *bossSpeaks(float &t) { t = saidT; return saidT > 0 ? said : NULL; }
