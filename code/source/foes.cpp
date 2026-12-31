/* The table of enemies, their own attacks and the brains of those who fight in a way of their own. A new kind needs only an entry
 * (here or in any other file: spawn() takes every Foe that stays where it is). What they do besides striking is in tricks.cpp. */
#include "rules.h"
#include "dress.h"
#include "fx.h"

/* an opponent of the first game: clothes, face and force go by the number of the fight */
Foe foeOf(const Knight &K, int level) {
	static const Col cloth[6] = {{96, 122, 62, 255}, {58, 92, 140, 255}, {196, 142, 52, 255}, {120, 74, 132, 255}, {74, 120, 122, 255}, {52, 46, 60, 255}};
	static const Col skin[4] = {{236, 184, 146, 255}, {198, 140, 102, 255}, {146, 96, 70, 255}, {244, 200, 168, 255}};
	static const Col hair[4] = {{84, 52, 36, 255}, {176, 122, 62, 255}, {52, 40, 40, 255}, {150, 74, 38, 255}};
	Foe f; f.name = K.name; f.hint = K.hint;
	f.look = {skin[level % 4], cloth[level % 6], {112, 92, 78, 255}, {78, 52, 42, 255}, {222, 202, 168, 255}, K.helmet, K.shield, K.plate};
	f.look.face = (level + 3) % 4; f.look.hairC = hair[(level + 1) % 4]; f.look.head = level % 8; f.look.hair = f.look.face == 1 ? 0 : 1 + level % 4; f.look.beard = f.look.face & 1 ? 1 + level % 3 : 0;
	f.kit = {(u8)K.weapon, 1, K.helmet, K.shield, K.plate}; f.tough = K.tough; f.speed = K.speed; f.wind = K.wind; f.skill = K.skill; f.might = .72f + .07f * fminf(level, 9);
	f.flags = FB_CLASSIC; f.brain = brainClassic; f.points = 20 + 10 * level; f.cost = 3;
	return f;
}
/* the same six in a crowd: they wait for their turn and know the new tricks */
static Foe crowd(int i, u32 flags) { Foe f = foeOf(knights[i], i); f.brain = NULL; f.flags = flags; f.tough *= .85f; f.might = .80f + .04f * i; f.cost = 2 + i / 2; f.health = .9f; f.tribe = i < 2 ? TR_VILLAGE : TR_ARENA; return f; }

/* ------------------------------------------------------------------ their attacks */
/* name, path, wind, swing, rest, reach, near, power, step, chance, flags, next, aim, land */
static const V3 UP = {0, 1, 0};
static const Foe &kindOf(const Fighter &A) { return *A.type; }
static bool talks(const Fighter &A, const char *s, int v = -1, float t = 1.6f) { if (minds[A.id].talk > 1.5f && v != -2) return false; shout(A, s, t, v); return true; }

static const Attack club[] = { /* wide, slow, honest */
	{"Wild right", SW_RIGHT, 1.15f, 1.05f, 1.3f, 0, 0, 1, .2f, 1}, {"Wild left", SW_LEFT, 1.15f, 1.05f, 1.3f, 0, 0, 1, .2f, .8f}, {"On the head", SW_OVER, 1.35f, 1, 1.6f, 0, 0, 1.2f, .3f, .45f, AT_PLAIN},
	{"Run", SW_RIGHT, .9f, 1, 1.5f, 4.0f, 2.4f, 1.1f, .8f, .6f, AT_PLAIN}, {"Knees", SW_LOW, 1.1f, 1, 1.3f, 0, 0, .9f, 0, .3f}};
static const Attack fork_[] = { /* keeps you at the end of it */
	{"Poke", SW_THRUST, 1, 1, .9f, 0, 0, .9f, .2f, 1, 0, -1, CHEST}, {"Leg", SW_THRUST, 1, 1, .9f, 0, 0, .8f, .2f, .5f, 0, -1, THIGH_L}, {"Poke", SW_THRUST, .9f, 1, .15f, 0, 0, .7f, .1f, .5f, AT_PLAIN, 3}, {"again", SW_THRUST, .45f, 1, .2f, 0, 0, .7f, .3f, 0, AT_PLAIN, 4}, {"and again", SW_THRUST, .45f, 1, 1.8f, 0, 0, .9f, .4f, 0, AT_PLAIN},
	{"Butt", SW_BASH, .6f, 1, 1, 1.2f, 0, 1, 0, 1.6f}, {"Boot", SW_KICK, .6f, 1, .9f, 1.3f, 0, 1, 0, 1}};
static const Attack pike[] = {
	{"Thrust", SW_THRUST, 1, 1, 1, 0, 0, 1, .2f, 1, 0, -1, CHEST}, {"High", SW_THRUST, 1, 1, 1, 0, 0, 1, .2f, .45f, 0, -1, HEAD}, {"Low", SW_THRUST, 1, 1, 1, 0, 0, .9f, .2f, .45f, 0, -1, THIGH_R}, {"Sweep", SW_LOW, 1.15f, 1, 1.2f, 0, 0, .9f, 0, .35f, AT_KNOCK},
	{"One", SW_THRUST, .9f, 1, .15f, 0, 0, .8f, .2f, .4f, AT_PLAIN, 5}, {"two", SW_THRUST, .5f, 1, 1.2f, 0, 0, 1, .45f, 0}, {"Charge", SW_THRUST, .8f, 1, 1.5f, 4.6f, 3, 1.3f, 1.1f, .5f, AT_PLAIN | AT_KNOCK}, {"Boot", SW_KICK, .65f, 1, .8f, 1.3f, 0, 1, 0, 1}, {"Butt", SW_BASH, .6f, 1, .8f, 1.25f, 0, 1, 0, .8f}};
static const Attack sword[] = {
	{"Right", SW_RIGHT, 1, 1, 1, 0, 0, 1, 0, 1}, {"Left", SW_LEFT, 1, 1, 1, 0, 0, 1, 0, 1}, {"Over", SW_OVER, 1.05f, 1, 1.1f, 0, 0, 1.1f, 0, .4f}, {"Low", SW_LOW, 1, 1, 1, 0, 0, 1, 0, .5f}, {"Thrust", SW_THRUST, .95f, 1, 1, 0, 0, 1, .3f, .4f},
	{"One", SW_RIGHT, 1, 1, .2f, 0, 0, .85f, 0, .5f, AT_PLAIN, 6}, {"two", SW_LEFT, .55f, .95f, 1.2f, 0, 0, 1, .4f, 0}, {"Low", SW_LOW, .9f, 1, .2f, 0, 0, .8f, 0, .3f, AT_PLAIN, 8}, {"then high", SW_LEFT, .6f, 1, 1.3f, 0, 0, 1.1f, .4f, 0, 0, -1, HEAD}, {"Boot", SW_KICK, .75f, 1, .8f, 1.35f, 0, 1, 0, .45f}};
static const Attack shieldwork[] = { /* the shield opens the door, the mace comes in */
	{"Bash", SW_BASH, .75f, 1, .25f, 1.6f, 0, 1, 0, 1.1f, AT_PLAIN, 1}, {"and strike", SW_RIGHT, .6f, 1, 1.3f, 0, 0, 1, .3f, 0}, {"Right", SW_RIGHT, 1.1f, 1, 1.1f, 0, 0, 1, 0, 1}, {"Over the rim", SW_OVER, 1.2f, 1, 1.3f, 0, 0, 1.1f, 0, .4f}, {"Left", SW_LEFT, 1.1f, 1, 1.1f, 0, 0, 1, 0, .6f}, {"Boot", SW_KICK, .8f, 1, .9f, 1.35f, 0, 1, 0, .3f}};
static const Attack flurry[] = { /* five light cuts, then he is out of breath */
	{"One", SW_RIGHT, .95f, 1, .08f, 0, 0, .7f, .2f, 1, AT_PLAIN, 1}, {"two", SW_LEFT, .38f, .9f, .08f, 0, 0, .7f, .3f, 0, AT_PLAIN, 2}, {"three", SW_RIGHT, .38f, .9f, .08f, 0, 0, .7f, .3f, 0, AT_PLAIN, 3}, {"four", SW_LEFT, .38f, .9f, .08f, 0, 0, .7f, .3f, 0, AT_PLAIN, 4}, {"five", SW_OVER, .6f, 1, 3.4f, 0, 0, 1.2f, .5f, 0, AT_PLAIN},
	{"Turn", SW_SPIN, .95f, .9f, 2.2f, 1.7f, 0, .9f, 0, .5f, AT_PLAIN}, {"Stab", SW_THRUST, .9f, 1, .9f, 0, 0, .9f, .3f, .4f}};
static const Attack fencer[] = {
	{"Lunge", SW_THRUST, .85f, .9f, 1.9f, 0, 0, 1.15f, 1.0f, 1, AT_PLAIN, -1, CHEST}, {"For the heart", SW_THRUST, 1.1f, .9f, 1.9f, 0, 0, 1.3f, 1.0f, .4f, AT_PLAIN, -1, HEAD}, {"Tick", SW_THRUST, .7f, 1, .12f, 0, 0, .5f, .2f, .6f, AT_PLAIN, 3}, {"tack", SW_THRUST, .5f, .9f, 1.8f, 0, 0, 1.1f, .9f, 0, AT_PLAIN}, {"Flick", SW_RIGHT, .8f, .9f, .9f, 0, 0, .8f, .1f, .35f}};
static const Attack hew[] = { /* the axe wants to go through you into the ground, and stays there if you are gone */
	{"Split", SW_OVER, 1.45f, .95f, .95f, 0, 0, 1.35f, .4f, 1, AT_PLAIN | AT_STICK}, {"Wide right", SW_RIGHT, 1.1f, 1, 1.1f, 0, 0, 1, .2f, 1}, {"Wide left", SW_LEFT, 1.1f, 1, 1.1f, 0, 0, 1, .2f, .8f}, {"Reap", SW_LOW, 1.1f, 1, 1.1f, 0, 0, 1, .2f, .5f}, {"Boot", SW_KICK, .75f, 1, .4f, 1.35f, 0, 1, 0, .5f, AT_PLAIN, 0}};
static void order(Fighter &A, Fighter &, Mind &) { /* the sergeant sends the others in */
	static const char *const w[] = {"ALL TOGETHER!", "ATTACK!", "NOW, YOU LAZY DOGS!"}; shout(A, w[rand() % 3], 1.8f); playAt(S_HORN, A.pos, .7f);
	for (auto &o : fighters) if (o.state == ALIVE && o.id != A.id && !hostile(A, o)) { minds[o.id].sinceToken += 6; minds[o.id].fear = 0; minds[o.id].flee = 0; o.stamina = 1; minds[o.id].cool = 0; }
}
static const Attack sergeant[] = {
	{"Order", SW_CALL, .9f, 1, .8f, 5.5f, 1.8f, 1, 0, .7f, AT_PLAIN, -1, -1, order}, {"Right", SW_RIGHT, 1, 1, 1, 0, 0, 1, 0, 1}, {"Left", SW_LEFT, 1, 1, 1, 0, 0, 1, 0, .8f}, {"Hammer down", SW_OVER, 1.25f, 1, 1.4f, 0, 0, 1.3f, .2f, .5f, AT_KNOCK}, {"One", SW_RIGHT, 1, 1, .2f, 0, 0, .9f, 0, .5f, AT_PLAIN, 5}, {"two", SW_LOW, .65f, 1, 1.3f, 0, 0, 1, .4f, 0}, {"Bash", SW_BASH, .7f, 1, .7f, 1.4f, 0, 1, 0, .6f}, {"Boot", SW_KICK, .75f, 1, .8f, 1.35f, 0, 1, 0, .5f}};
static const Attack pole[] = { /* wide as a barn door, helpless when you stand inside of it */
	{"Mow", SW_RIGHT, 1.1f, 1, .3f, 0, 0, 1, .2f, 1, AT_PLAIN, 1}, {"back", SW_LEFT, .75f, 1, 1.5f, 0, 0, 1.1f, .3f, 0}, {"Point", SW_THRUST, .95f, 1, 1, 0, 0, 1, .2f, .7f}, {"Hook the leg", SW_LOW, 1.1f, 1, 1.2f, 0, 0, .8f, 0, .5f, AT_KNOCK}, {"Chop", SW_OVER, 1.35f, 1, 1, 0, 0, 1.3f, .2f, .4f, AT_PLAIN | AT_STICK}, {"Butt", SW_BASH, .7f, 1, .9f, 1.3f, 0, 1, 0, 1.2f}};
static const Attack aimed[] = {{"Aimed", SW_SHOOT, 1.7f, 1, 1.4f, 16, 3, 1.55f, 0, 1, AT_PLAIN}, {"Three", SW_SHOOT, 1.1f, 1, .1f, 14, 3, .7f, 0, .7f, AT_PLAIN, 2}, {"of", SW_SHOOT, .32f, 1, .1f, 16, 0, .7f, 0, 0, AT_PLAIN, 3}, {"them", SW_SHOOT, .32f, 1, 1.8f, 16, 0, .7f, 0, 0, AT_PLAIN}, {"Boot", SW_KICK, .7f, 1, .8f, 1.35f, 0, 1, 0, 1}};
static const Attack fire[] = {{"Wave", SW_RIGHT, .9f, 1.05f, .25f, 0, 0, 1, .2f, 1, AT_PLAIN, 1}, {"and back", SW_LEFT, .6f, 1.05f, 1.2f, 0, 0, 1, .3f, 0}, {"Into the face", SW_THRUST, .9f, 1, 1, 0, 0, 1.6f, .4f, .7f, 0, -1, HEAD}, {"Turn", SW_SPIN, 1.1f, 1, 1.6f, 1.7f, 0, 1.2f, 0, .4f, AT_PLAIN}};
static const Attack fury[] = {
	{"Right", SW_RIGHT, .95f, 1, .12f, 0, 0, .9f, .4f, 1, AT_PLAIN, 1}, {"left", SW_LEFT, .55f, 1, .12f, 0, 0, .9f, .4f, 0, AT_PLAIN, 2}, {"down", SW_OVER, .75f, 1, 1.5f, 0, 0, 1.2f, .5f, 0, AT_PLAIN}, {"Leap", SW_LEAP, .8f, 1, 1.3f, 4.6f, 2.5f, 1.2f, 0, 1, AT_KNOCK | AT_PLAIN}, {"Low", SW_LOW, .95f, 1, 1.1f, 0, 0, 1, .4f, .5f}};
static const Attack sentence[] = { /* charged, red: no guard stops it. Everybody can see it coming a mile away */
	{"The sentence", SW_OVER, 1.95f, .85f, 1.1f, 0, 0, 1.7f, .7f, 1, AT_BREAK | AT_CHARGED | AT_KNOCK | AT_ARMORED | AT_PLAIN | AT_STICK}, {"Shoulder", SW_RIGHT, 1.1f, 1, 1.1f, 0, 0, 1, .2f, 1}, {"Other shoulder", SW_LEFT, 1.1f, 1, 1.1f, 0, 0, 1, .2f, .8f}, {"Neck", SW_RIGHT, 1.35f, .9f, 1.4f, 0, 0, 1.3f, .4f, .6f, AT_CHARGED | AT_PLAIN, -1, HEAD}, {"Boot", SW_KICK, .8f, 1, .4f, 1.35f, 0, 1, 0, .5f, AT_PLAIN, 0}};
static void ram(Fighter &A, Fighter &D, Mind &) { foeHit(A, D, .06f, 3.6f, true, "RUN DOWN BY THE SHIELD"); }
static const Attack gladius[] = {
	{"Bash", SW_BASH, .7f, 1, .15f, 1.5f, 0, 1, 0, 1, AT_PLAIN, 1}, {"stab", SW_THRUST, .5f, .9f, 1.2f, 0, 0, 1.1f, .4f, 0}, {"Stab", SW_THRUST, .85f, .95f, .9f, 0, 0, 1, .4f, 1}, {"Under the rim", SW_LOW, .95f, 1, 1, 0, 0, 1, .2f, .6f}, {"Cut", SW_RIGHT, 1, 1, 1, 0, 0, 1, 0, .6f}, {"Ram", SW_TOUCH, 1.0f, 1, 1.6f, 3.2f, 1.7f, 1, 0, .8f, AT_PLAIN | AT_ARMORED, -1, -1, ram}};
static const Attack grave[] = { /* slow, nothing stops it */
	{"Swathe", SW_RIGHT, 1.2f, 1.1f, .3f, 0, 0, 1, .4f, 1, AT_ARMORED | AT_PLAIN, 1}, {"and back", SW_LEFT, .9f, 1.1f, 1.4f, 0, 0, 1.1f, .5f, 0, AT_ARMORED}, {"Fall", SW_OVER, 1.5f, 1, 1.5f, 0, 0, 1.35f, .4f, .6f, AT_ARMORED | AT_KNOCK | AT_PLAIN}, {"Reach", SW_THRUST, 1.2f, 1, 1.2f, 0, 0, 1, .7f, .5f, AT_ARMORED}};
static const Attack black[] = {
	{"Right", SW_RIGHT, 1, 1, 1, 0, 0, 1, 0, 1}, {"Left", SW_LEFT, 1, 1, 1, 0, 0, 1, 0, 1}, {"One", SW_LEFT, .95f, 1, .12f, 0, 0, .85f, .2f, .8f, AT_PLAIN, 3}, {"two", SW_RIGHT, .5f, .95f, .12f, 0, 0, .85f, .3f, 0, AT_PLAIN, 4}, {"three", SW_OVER, .75f, 1, 1.4f, 0, 0, 1.3f, .4f, 0, AT_KNOCK}, {"Point", SW_THRUST, .9f, 1, 1, 0, 0, 1, .4f, .4f}, {"Boot", SW_KICK, .65f, 1, .2f, 1.35f, 0, 1, 0, .6f, AT_PLAIN, 0}};
static const Attack bones_[] = {{"Right", SW_RIGHT, 1.05f, 1, 1.1f, 0, 0, 1, .2f, 1}, {"Left", SW_LEFT, 1.05f, 1, 1.1f, 0, 0, 1, .2f, 1}, {"Leap", SW_LEAP, .9f, 1, 1.3f, 4.2f, 2.4f, 1, 0, .5f, AT_PLAIN}, {"Low", SW_LOW, 1, 1, 1, 0, 0, 1, 0, .5f}, {"Over", SW_OVER, 1.2f, 1, 1.2f, 0, 0, 1.1f, .2f, .3f}};
static const Attack foolery[] = {{"Slap", SW_RIGHT, .7f, 1, .5f, 0, 0, .8f, .2f, 1}, {"Tickle", SW_THRUST, .7f, 1, .9f, 0, 0, 1, .4f, .8f}, {"Whirl", SW_SPIN, .8f, .9f, 1.4f, 1.5f, 0, 1, 0, .6f, AT_PLAIN}, {"Kick up the back", SW_KICK, .6f, 1, .7f, 1.35f, 0, 1, 0, .8f}};

/* ------------------------------------------------------------------ their brains */
/* what all of them do in the end: keep to the distance of the weapon, wait, strike when it is their turn */
static void usual(Fighter &A, Fighter &D, Mind &m, Wish &w, float dt, float ideal = 0) {
	const float dist = mindDist(A, D); if (mindReact(A, D, m, w, dt)) return;
	if (!mindTurn(A, D, m)) { mindRing(A, D, m, w); return; }
	mindKeep(A, D, m, w, ideal > 0 ? ideal : weapons[A.weapon].ideal);
	if (m.cool <= 0 && A.stamina > .22f && A.armed) if (const Attack *a = mindChoose(A, D, m, dist)) mindStrike(A, D, m, *a);
}
/* keeps away: from how far; true while he has room to go back */
static void stayAway(Fighter &A, Fighter &D, Mind &m, Wish &w, float from, float to) {
	const float dist = mindDist(A, D); V3 d = D.pos - A.pos; d.y = 0; d = norm(d); bool wall; placeClamp(A.pos - d * .5f, .4f, &wall);
	w.iy = dist < from ? -1 : dist > to ? .8f : 0; w.ix = .35f * sinf(game.clock * .8f + A.id * 2); if (wall && dist < from) { w.iy = 0; w.ix = m.turn; w.run = 1; } if (rnd() < .004f) m.turn = -m.turn;
}
/* sways, waits when nobody waits and strikes when nobody does, and now and then falls over his own feet */
static void drunkEach(Fighter &A, Mind &m, float dt) {
	if (A.fallen > 0 || A.begging > 0) return;
	A.push += rightOf(A) * (sinf(game.clock * 2.1f + A.id) * 2.2f * dt) + facing(A) * (sinf(game.clock * 1.3f) * 1.4f * dt); A.c.wobv[CHEST] += v3(sinf(game.clock * 1.7f) * 3 * dt, 0, cosf(game.clock * 2.1f) * 5 * dt);
	if (m.st == M_RECOVER && !m.landed && m.t > .12f) { m.landed = true; if (rnd() < .28f) { talks(A, "Whoops...", V_CHOKE); knockDown(A, facing(A) * 1.4f, 1.3f); return; } }
	if ((m.mem[0] -= dt) < 0) { m.mem[0] = 3 + 4 * rnd(); if (m.st == M_GUARD) { if (rnd() < .5f && A.blood < .95f) { heal(A, .15f); m.taunt = 1.1f; playAt(S_DRINK, A.pos); talks(A, "Cheers!", -2); } else { stagger(A, .55f); talks(A, "Hic!", V_BREATH, .9f); } m.cool = rnd() * 1.4f; } }
}
static const Attack haze[] = {{"Roundhouse", SW_RIGHT, 1.5f, .95f, 1.4f, 0, 0, 1.4f, .4f, 1, AT_PLAIN}, {"What", SW_LEFT, .5f, 1, 1.2f, 0, 0, .8f, .3f, .8f, AT_PLAIN}, {"Merry go round", SW_SPIN, 1.1f, 1.1f, 2, 1.8f, 0, 1.2f, 0, .8f, AT_KNOCK | AT_PLAIN}, {"Timber", SW_LEAP, 1, 1, 2, 3.4f, 1.6f, 1.2f, 0, .5f, AT_KNOCK | AT_PLAIN}, {"Boot", SW_KICK, 1, 1, 1, 1.35f, 0, 1, 0, .5f}};

/* sneaks round, snatches the weapon out of the hand and runs. A blow makes him drop it */
static void snatch(Fighter &A, Fighter &D, Mind &m) {
	const int id = D.weapon; if (!game.disarm || id == W_FIST || !choosable(id) || D.mods.flags & MF_KEEP || D.held >= 0) { foeHit(A, D, .05f, 2.5f, false, "HE FOUND NOTHING"); return; }
	const u8 fx = D.kit.fx; dropWeapon(A, v3(rnd2(), 1, rnd2())); giveWeapon(D, W_FIST); giveWeapon(A, id, fx); stagger(D, .3f); event(E_DISARM, A.id, D.id, D.hand, 0, id); say(D, "HE STOLE YOUR WEAPON", SAY_BAD); buzz(D, .3f); jolt(D, .8f);
	m.phase = 1; m.mem[0] = 7; m.token = false; shout(A, "Thank you kindly!", 2, V_LAUGH);
}
static const Attack grab_[] = {{"Snatch", SW_TOUCH, .75f, 1, 1.2f, 2.6f, 0, 1, 0, 1, AT_PLAIN, -1, -1, snatch}};
static void brainThief(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (m.phase == 1 && m.news & (NW_HURT | NW_KICKED | NW_THROWN)) { m.phase = 2; m.mem[0] = 0; dropWeapon(A, v3(rnd2() * 2, 2.5f, rnd2() * 2)); m.list = NULL; talks(A, "Keep it! Keep it!", V_PLEASE); if (A.state == ALIVE) m.fear = 1; }
	A.mods.speed = m.phase == 1 ? 1.35f : 1.15f;
	if (m.phase == 1 && (m.mem[0] -= dt) > 0 && Dp && Dp->state == ALIVE && m.flee < .2f) { m.fear = 0; m.flee = .5f; }     /* runs in circles with it */
	if (m.phase == 1 && m.mem[0] <= 0) { m.phase = 2; m.flee = 0; talks(A, "Let's see if it's sharp!"); }
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; if (m.phase || D.weapon == W_FIST || !choosable(D.weapon) || !D.player || !game.disarm) { if (m.list == grab_) m.list = NULL; usual(A, D, m, w, dt); return; }
	if (!mindTurn(A, D, m)) { mindRing(A, D, m, w); return; }
	m.list = grab_; m.n = 1; mindKeep(A, D, m, w, 2.2f, 3); w.ix += .6f * m.turn; if (m.cool <= 0 && mindDist(A, D) < 2.6f) mindStrike(A, D, m, grab_[0]);
}
/* round and round like a dog, in, two stabs, out again */
static const Attack darts[] = {{"Dart", SW_THRUST, .75f, .85f, .1f, 2.6f, 0, .8f, 1.7f, 1, AT_PLAIN, 1}, {"and again", SW_THRUST, .45f, .9f, 1.1f, 1.9f, 0, 1, .4f, 0, AT_PLAIN}, {"Throat", SW_RIGHT, .8f, .85f, 1.1f, 2.2f, 0, 1.1f, 1.4f, .6f, AT_PLAIN, -1, HEAD}, {"Shin", SW_LOW, .75f, .9f, 1, 2.2f, 0, 1, 1.4f, .5f, AT_PLAIN}};
static void brainDog(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; if (A.weapon != kindOf(A).kit.weapon) { usual(A, D, m, w, dt); return; }
	if (mindReact(A, D, m, w, dt)) return;
	const float dist = mindDist(A, D), want = 2.5f + .3f * m.ring; if (rnd() < .008f) m.turn = -m.turn;
	bool wall; placeClamp(A.pos + rightOf(A) * (m.turn * .6f), .4f, &wall); if (wall) m.turn = -m.turn;
	w.ix = .85f * m.turn; w.iy = clampf((dist - want) * 2, -1, 1); if (dist > 4) { w.run = 1; w.iy = 1; } w.f = norm(v3(.3f, .1f + .1f * sinf(game.clock * 6), -.9f));
	if (m.cool <= 0 && A.stamina > .2f && dist < 2.9f && mindTurn(A, D, m)) if (const Attack *a = mindChoose(A, D, m, dist)) { mindStrike(A, D, m, *a); m.dur = fmaxf(m.dur, .30f); }
}
/* everything he has comes flying; when somebody gets near he runs */
static const Attack lob[] = {{"Throw", SW_THROW, 1, 1, 1, 10, 1.8f, 1, 0, 1, AT_PLAIN}};
static void brainThrower(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; const float dist = mindDist(A, D); if (mindReact(A, D, m, w, dt)) return;
	if (A.knives <= 0) { if (m.list == lob) m.list = NULL; usual(A, D, m, w, dt); return; }
	stayAway(A, D, m, w, 3.6f, 6.2f); m.mem[0] -= dt; if (dist < 1.9f && m.mem[0] <= 0 && rnd() < .06f) { m.mem[0] = 4; mindFlee(A, m, 1.3f); m.fled = 0; return; }
	if (dist < 1.6f && m.cool <= 0 && mindTurn(A, D, m)) { if (m.list == lob) m.list = NULL; if (const Attack *a = mindChoose(A, D, m, dist)) mindStrike(A, D, m, *a); return; }
	if (m.cool <= 0 && dist > 1.9f && dist < 9 && mindTurn(A, D, m)) { m.list = lob; m.n = 1; mindStrike(A, D, m, lob[0]); }
}
/* bombs. The last one he keeps, lit, and comes running with it */
static bool bomberDies(Fighter &f, int, int) {
	Mind &m = minds[f.id]; if (m.phase != 2) return false;
	m.phase = 3; int i = itemNew(W_BOMB, f.pos + v3(0, 1, 0), QID, v3(rnd2(), 2, rnd2())); if (i >= 0) items[i].fuse = fmaxf(.7f, m.mem[0]); return false;
}
static void bomberEach(Fighter &A, Mind &m, float dt) {
	const bool lit = m.phase == 2 || (m.st == M_WIND && m.atk == SW_THROW && A.kit.off == W_BOMB); if (!lit) return;
	V3 at = A.pos + facing(A) * .3f + rightOf(A) * -.25f + v3(0, 1.35f * A.c.size, 0); fxStream(P_SPARK, 60, dt, at, UP * 1.2f, 1, .9f); loopAt(40 + A.id, S_FUSE, at);
	if (m.phase != 2 || A.fallen > 0) return;
	if ((int)(m.mem[0] * 4) != (int)((m.mem[0] - dt) * 4)) { fxLight(at, 1.6f, v3(2, .6f, .2f), .15f); playAt(S_GLINT, at, .5f, 1.6f - .3f * m.mem[0]); }
	if ((m.mem[0] -= dt) <= 0) { m.phase = 3; blast(A.pos + v3(0, 1, 0), 2.5f, 11, A.id); if (A.state == ALIVE) { cutOff(A, FARM_L, A.id, UP); wound(A, 9, A.id, K_BY_BLAST); } }
}
static void brainBomber(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (m.phase == 2) { /* embraces everybody */
		m.flee = m.fear = 0; if (!Dp) return;
		m.st = M_GUARD; m.enter = 0; mindSee(A, *Dp, m, dt); w.f = norm(v3(.5f, 1, .2f)); const float dist = mindDist(A, *Dp); w.iy = dist > .8f ? 1.15f : 0; w.run = 1; if (dist < 1.1f) m.mem[0] = fminf(m.mem[0], .55f); return;
	}
	if (A.knives == 1 && m.st == M_GUARD && m.cool <= 0 && Dp && Dp->state == ALIVE && A.begging <= 0 && m.enter <= 0 && mindDist(A, *Dp) < 7) { A.knives = 0; m.phase = 2; m.mem[0] = 3.4f; shout(A, "HUG!", 3, V_LAUGH); event(E_WARN, A.id, Dp->id, A.pos, 3, SW_THROW); return; }
	brainThrower(A, Dp, m, w, dt);
}
/* the more he bleeds the faster he gets */
static void rageEach(Fighter &A, Mind &m, float dt) {
	const float rage = clampf(1.05f - A.blood, 0, 1); A.mods.swing = 1 + .55f * rage; A.mods.speed = 1 + .45f * rage; A.mods.power = 1 + .25f * rage; if (rage > .25f) A.stamina = fminf(1, A.stamina + .25f * rage * dt);
	if (rage > .3f) fxStream(P_LEECH, 26 * rage, dt, A.pos + v3(0, 1.3f * A.c.size, 0), UP * .5f, .5f, 1.2f);
	if (rage > .45f && !m.phase && A.fallen <= 0) { m.phase = 1; shout(A, "YES! BLOOD!", 2, V_EFFORT_BIG); m.taunt = .5f; m.flee = 0; fxLight(A.pos + UP * 1.3f, 4, v3(1.6f, .2f, .2f), .5f); }
}
/* waits for your blow, is not there any more, and lunges into the opening */
static void brainFencer(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	/* also out of his own lunge, as long as it has not begun */
	if (m.st == M_WIND && Dp && m.news & NW_SWUNG && m.mem[1] <= 0 && A.stagger <= 0 && mindDist(A, *Dp) < weapons[Dp->weapon].z1 + .9f && aside(*Dp, A.pos) < .4f && rnd() < kindOf(A).skill && dodge(A, facing(A) * -1 + rightOf(A) * (.5f * m.turn))) { m.st = M_GUARD; m.t = 0; m.mem[0] = .30f; m.mem[1] = 1.8f; return; }
	if (mindCommon(A, Dp, m, w, dt)) { if (m.st != M_GUARD) m.mem[0] = 0; return; }
	Fighter &D = *Dp; if (A.weapon != kindOf(A).kit.weapon) { usual(A, D, m, w, dt); return; }
	const float dist = mindDist(A, D);
	if (m.mem[0] > 0) { w.iy = dist > 1.9f ? .9f : 0; if ((m.mem[0] -= dt) <= 0 && dist < 2.7f && A.stamina > .15f) { m.token = true; m.list = fencer; m.n = 5; mindStrike(A, D, m, fencer[0]); m.dur *= .62f; talks(A, rnd() < .5f ? "Too slow!" : "Touche!", V_EFFORT, 1); } return; }
	if (m.news & NW_SWUNG && dist < weapons[D.weapon].z1 + .9f && aside(D, A.pos) < .4f && m.mem[1] <= 0 && rnd() < kindOf(A).skill && dodge(A, facing(A) * -1 + rightOf(A) * (.5f * m.turn))) { m.mem[0] = .30f; m.mem[1] = 1.8f; return; }
	if (m.mem[1] > 0) m.mem[1] -= dt;
	w.f = norm(v3(.05f + .1f * sinf(game.clock * 3), .10f + .06f * sinf(game.clock * 4.1f), -1));
	if (!mindTurn(A, D, m)) { V3 f = w.f; mindRing(A, D, m, w); if (m.act == 0) w.f = f; return; }
	mindKeep(A, D, m, w, 2.0f); w.iy += .35f * sinf(game.clock * 5 + A.id); if (m.cool <= 0 && A.stamina > .25f) if (const Attack *a = mindChoose(A, D, m, dist)) mindStrike(A, D, m, *a);
}
/* blocked a blow: the answer comes at once */
static void brainBlack(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; if (m.news & NW_GUARDED && mindDist(A, D) < weapons[A.weapon].ideal + .3f && A.stamina > .2f && rnd() < kindOf(A).skill && m.mem[0] <= 0) { m.token = true; m.mem[0] = 2.5f; if (!m.list) mindChoose(A, D, m, 1); if (m.list && m.n > 1) { mindStrike(A, D, m, m.list[rand() & 1]); m.dur *= .6f; } return; }
	if (m.mem[0] > 0) m.mem[0] -= dt;
	usual(A, D, m, w, dt);
}
/* on all fours; jumps, holds on and bites until he is shaken off */
static void hold(Fighter &A, Fighter &D, Mind &m) { m.phase = 1; m.mem[0] = 2.6f; m.mem[1] = 0; foeHit(A, D, .04f, 0, false, "HE HOLDS ON - kick him off"); shout(A, "GRRRAAH!", 1.4f, V_TAUNT); }
static const Attack claws[] = {{"Pounce", SW_LEAP, .85f, 1, 1.2f, 4.4f, 1.9f, 1.3f, 0, 1.2f, AT_PLAIN}, {"Claw", SW_RIGHT, .9f, 1, .15f, 1.3f, 0, 1.5f, .4f, .8f, AT_PLAIN, 2}, {"claw", SW_LEFT, .5f, 1, 1.1f, 1.4f, 0, 1.5f, .4f, 0, AT_PLAIN}, {"Grab", SW_TOUCH, .8f, 1, 1.4f, 2.3f, 0, 1, 0, 1, AT_PLAIN, -1, -1, hold}};
static void ghoulEach(Fighter &A, Mind &m, float) { if (A.fallen <= 0 && A.rising <= 0 && m.phase != 1 && !(m.st == M_SWING && m.atk == SW_LEAP) && A.legs > 0) A.drop = lerpf(A.drop, .40f * A.c.size, .2f); }
static void brainGhoul(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (m.phase == 1) {
		Fighter *D = Dp; bool off = !D || D->state != ALIVE || D->fallen > 0 || D->dodge > 0 || D->kick >= 0 || D->bash >= 0 || m.news & (NW_HURT | NW_KICKED) || A.stagger > .1f || (m.mem[0] -= dt) <= 0;
		if (off) { m.phase = 0; m.cool = 1.4f; if (D && m.mem[0] > 0) { stagger(A, .8f); pushBack(A, facing(A) * -5); if (D->player) say(*D, "SHAKEN OFF", SAY_GOOD); } return; }
		V3 d = A.pos - D->pos; d.y = 0; d = norm(d); A.pos = placeClamp(D->pos + d * .48f, .3f); D->reel = .2f; w.f = norm(v3(-.3f, .5f, -.8f)); m.st = M_GUARD;
		if ((m.mem[1] -= dt) <= 0) { m.mem[1] = .55f; wound(*D, .030f, A.id, K_BY_BLOOD); bleed(D->pos + v3(0, 1.2f, 0) + d * .15f, d, 6, 1.2f, .5f); play(S_SPLAT, .7f, 1.2f); jolt(*D, .6f); buzz(*D, .15f); A.c.wobv[HEAD] += v3(7, 0, 0); }
		return;
	}
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; const float dist = mindDist(A, D); if (!mindTurn(A, D, m)) { mindRing(A, D, m, w); w.ix *= 1.5f; return; }
	w.iy = clampf((dist - 1.8f) * 2, -.7f, 1.1f); w.ix = m.turn * .7f; if (rnd() < .01f) m.turn = -m.turn; if (m.cool <= 0) if (const Attack *a = mindChoose(A, D, m, dist)) mindStrike(A, D, m, *a);
}
/* The royal guard: one shields, one strikes. The first stands between you and the second and opens your guard, the second uses it */
static Fighter *partner(const Fighter &A, const Foe &kind) { Fighter *p = NULL; float best = 99; for (auto &o : fighters) if (o.state == ALIVE && o.id != A.id && o.team == A.team && o.type && o.type->name == kind.name) { float d = flat(o.pos - A.pos); if (d < best) { best = d; p = &o; } } return p; }
static void alone(Fighter &A, Mind &m) { if (m.phase) return; m.phase = 1; A.mods.swing = 1.18f; A.mods.speed = 1.15f; shout(A, "YOU WILL PAY FOR HIM!", 2, V_EFFORT_BIG); }
static void brainWarden(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	Fighter *L = partner(A, foes[FOE_LANCER]); if (L) m.mem[0] = 1; else if (m.mem[0] > 0) alone(A, m);
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; if (!L || flat(L->pos - D.pos) > 6) { usual(A, D, m, w, dt); return; }
	const float dist = mindDist(A, D); V3 to = L->pos - D.pos; to.y = 0; V3 p = D.pos + norm(to) * 1.55f; mindWalk(A, m, w, p, 1.1f); w.run = 0; if (dist < 1.0f) w.iy -= .4f;
	w.f = norm(v3(.35f, .75f, -.35f)); if (m.cool <= 0 && dist < 1.7f && A.stamina > .2f && mindTurn(A, D, m)) if (const Attack *a = mindChoose(A, D, m, dist)) mindStrike(A, D, m, *a);
}
static void brainLancer(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	Fighter *S = partner(A, foes[FOE_WARDEN]); if (S) m.mem[0] = 1; else if (m.mem[0] > 0) alone(A, m);
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; if (!S || A.weapon != kindOf(A).kit.weapon) { usual(A, D, m, w, dt); return; }
	const float dist = mindDist(A, D); V3 d = S->pos - D.pos; d.y = 0; V3 side = cross(UP, norm(d)); V3 p = S->pos + norm(d) * .85f + side * (.55f * m.turn); mindWalk(A, m, w, p, 1.1f); if (dist < 1.7f) w.iy = -1;
	const bool open = D.stagger > .15f || D.stamina < .25f || minds[S->id].news & (NW_HIT | NW_STOPPED); if (open && dist < 2.7f && m.mem[1] <= 0) { m.token = true; m.mem[1] = 2.2f; m.cool = 0; }
	if (m.mem[1] > 0) m.mem[1] -= dt;
	if (m.cool <= 0 && dist < 2.6f && A.stamina > .2f && mindTurn(A, D, m)) { if (!m.list) { m.list = pike; m.n = 9; } mindStrike(A, D, m, pike[rnd() < .6f ? 0 : 1]); if (open) m.dur *= .7f; }
}
/* throws whoever stands next to him, then stones */
static void toss(Fighter &A, Fighter &D, Mind &m) {
	const int v = (int)m.mem[1] - 1; m.mem[1] = 0; if (v < 0) return;
	Fighter &V = fighters[v]; V.busy = 0; V.drop = 0; if (V.state != ALIVE) return;
	V3 from = V.pos + v3(0, 1.4f, 0); foeHurl(A, V, aimThrow(from, D.pos + v3(0, .9f, 0), D.vel * .5f, 8.5f, 9.8f)); shout(A, "FLY!", 1.4f, V_LAUGH);
}
static void belly(Fighter &A, Fighter &D, Mind &) { foeHit(A, D, .10f, 5, true, "SQUASHED"); }
static const Attack fat[] = {
	{"Belly", SW_TOUCH, .95f, 1, 1.7f, 3.0f, 0, 1, 0, 1, AT_PLAIN | AT_ARMORED, -1, -1, belly}, {"Swat", SW_RIGHT, 1.15f, 1, 1.1f, 2.1f, 0, 1, .3f, 1, AT_KNOCK | AT_ARMORED}, {"Thump", SW_SLAM, 1.4f, 1.1f, 1.7f, 2.3f, 0, 1.1f, 0, .8f, AT_QUAKE | AT_BREAK | AT_ARMORED | AT_PLAIN}, {"Toss", SW_CALL, 1.6f, 1, 1.4f, 12, 0, 1, 0, 0, AT_PLAIN | AT_ARMORED, -1, -1, toss}, {"Rock", SW_THROW, 1.3f, 1, 1.2f, 10, 3, 1, 0, .9f, AT_PLAIN}};
static void fatEach(Fighter &A, Mind &m, float dt) {
	const int v = (int)m.mem[1] - 1; if (v < 0) return;
	Fighter &V = fighters[v]; if (V.state != ALIVE || A.fallen > 0 || !(m.list == fat && m.now == 3 && m.st == M_WIND)) { V.busy = 0; m.mem[1] = 0; return; }     /* struck down: the other one is lucky */
	const float u = clampf(m.t / fmaxf(m.dur * .5f, .1f), 0, 1); V.busy = acts[V.id].lifted = .1f; V.pos = A.pos + facing(A) * (.45f * (1 - u)) + rightOf(A) * .05f; V.drop = -1.05f * u; V.yaw = A.yaw + 1.3f; if (rnd() < 3 * dt) V.c.wobv[rnd() < .5f ? THIGH_L : THIGH_R] += v3(8, 0, rnd2() * 4);
}
static void brainFat(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (!m.list) { m.list = fat; m.n = 5; }
	if (mindCommon(A, Dp, m, w, dt)) return;
	Fighter &D = *Dp; const float dist = mindDist(A, D); m.mem[0] -= dt; if (!mindTurn(A, D, m)) { mindRing(A, D, m, w); return; }
	if (m.mem[0] <= 0 && dist > 2.6f && m.cool <= 0) for (auto &o : fighters) if (o.state == ALIVE && o.team == A.team && o.id != A.id && o.fallen <= 0 && o.busy <= 0 && o.safe <= 0 && o.c.size < 1.12f && !(kindOf(o).flags & FB_BOSS) && minds[o.id].st == M_GUARD && flat(o.pos - A.pos) < 1.7f) {
		m.mem[0] = 9; m.mem[1] = o.id + 1; mindStrike(A, D, m, fat[3]); minds[o.id].token = false; shout(o, "No! No! NOT AGAIN!", 1.6f, V_PLEASE); return;
	}
	/* he goes to fetch one */
	V3 to = v3(0, 0, 0); if (m.mem[0] <= 0) for (auto &o : fighters) if (o.state == ALIVE && o.team == A.team && o.id != A.id && o.c.size < 1.12f && flat(o.pos - A.pos) < 4.5f) { to = o.pos; break; }
	if (len(to) > 0 && dist > 3) mindWalk(A, m, w, to, 1); else mindKeep(A, D, m, w, 1.9f);
	if (m.cool <= 0 && A.stamina > .2f) if (const Attack *a = mindChoose(A, D, m, dist)) mindStrike(A, D, m, *a);
}
/* hops about and never stands still */
static void brainFool(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	if (Dp && Dp->state == ALIVE && A.fallen <= 0 && m.st == M_GUARD && (m.mem[1] -= dt) <= 0) { m.mem[1] = 1.2f + 2 * rnd(); if (mindDist(A, *Dp) < 4 && dodge(A, rightOf(A) * m.turn - facing(A) * .3f)) { m.turn = -m.turn; A.c.wobv[PELVIS] += v3(0, 0, m.turn * 16); shoutAt(A, SH_TAUNT, .25f); } }
	brainThrower(A, Dp, m, w, dt);
}

/* ------------------------------------------------------------------ bones */
/* falls apart where a man would die, and stands up again, twice at most. Not when the skull is gone, nor in fire or a blast */
static bool bonesRise(Fighter &f, int, int how) {
	Mind &m = minds[f.id]; if (isApart(f)) return false;
	if (!has(f.c, HEAD) || f.broken & 1 << HEAD || !has(f.c, CHEST) || !f.arms || f.legs < 1 || how == K_BY_FIRE || how == K_BY_BLAST || how == K_BY_FALL || how == K_BY_OTHER || m.phase >= 2 || game.mode != G_OPEN) return false;
	V3 push = f.lastBy >= 0 ? norm(f.pos - fighters[f.lastBy].pos) * 1.6f : v3(0, 0, 0); m.phase++; f.blood = m.phase == 1 ? .45f : .30f; fallApart(f, push, 2.6f + rnd()); shout(f, m.phase == 1 ? "One moment..." : "Not again...", 1.8f, V_CHOKE);
	if (f.lastBy >= 0 && fighters[f.lastBy].player && m.phase == 1) say(fighters[f.lastBy], "SMASH THE SKULL", SAY_GOOD);
	return true;
}

/* ------------------------------------------------------------------ champions: a glowing man with one gift */
static void gift(Fighter &A, Fighter &D, Mind &) {
	const int fx = A.kit.fx, kind = fx == FX_FIRE ? OM_FIRE : fx == FX_FROST ? OM_FROST : fx == FX_POISON ? OM_POISON : OM_BOLT; V3 to = D.pos - A.pos; to.y = 0; const float l = len(to); to = norm(to); V3 s = cross(UP, to);
	switch (kind) {
	case OM_FIRE: for (int i = 0; i < 4; i++) omen(kind, A.pos + to * (1.2f + 1.25f * i), .7f, .55f + .22f * i, A.id); break;        /* a road of fire */
	case OM_FROST: omen(kind, A.pos, 2.5f, 1.1f, A.id); break;                                                                      /* all round him */
	case OM_POISON: omen(kind, D.pos, 1.5f, .9f, A.id); omen(kind, D.pos + s * 2.3f, 1.2f, 1.2f, A.id); omen(kind, D.pos - s * 2.3f, 1.2f, 1.2f, A.id); break;
	default: omen(kind, D.pos, 1.0f, .95f, A.id); omen(kind, D.pos + D.vel * .9f + s * (rnd2() * .5f), 1.0f, 1.3f, A.id); omen(kind, D.pos + to * fminf(1.8f, l), 1.0f, 1.65f, A.id); break;        /* three strokes, the second where you will be */
	}
	play(S_BOOM, .5f, 1.6f);
}
static const Attack giftOf[] = {{"Gift", SW_CALL, 1.05f, 1, .9f, 6, 0, 1, 0, 1, AT_PLAIN | AT_ARMORED, -1, -1, gift}};
static void glows(Fighter &A, Mind &m, float dt) {
	static const s8 kind[FXS] = {-1, P_FIRE, P_FROST, P_POISON, P_LEECH, P_BOLT, P_HOLY}; static const V3 shine[FXS] = {{0, 0, 0}, {1.3f, .55f, .15f}, {.3f, .7f, 1.5f}, {.4f, 1.1f, .2f}, {1, .1f, .2f}, {.6f, .7f, 1.7f}, {1.2f, .9f, .4f}};
	const int fx_ = A.kit.fx; if (fx_ <= 0 || fx_ >= FXS) return;
	int b = A.c.body[rand() % HELMET]; if (b >= 0 && bodies[b].used) fxStream(kind[fx_], fx_ == FX_THUNDER ? 14 : 24, dt, bodies[b].pos, UP * .4f, fx_ == FX_THUNDER ? 2 : .25f, fx_ == FX_FIRE ? .7f : 1);
	if ((m.mem[7] -= dt) <= 0) { m.mem[7] = .30f; fxLight(A.pos + UP * 1.1f, 2.6f, shine[fx_] * .8f, .42f); }
}
static void championEach(Fighter &A, Mind &m, float dt) { glows(A, m, dt); if (kindOf(A).attacks == NULL) return; }
/* wraps the brain he has: every few seconds the gift comes instead of a blow */
static void brainGift(Fighter &A, Fighter *Dp, Mind &m, Wish &w, float dt) {
	m.mem[6] -= dt; if (m.list == giftOf && m.st == M_GUARD) { m.list = NULL; m.now = -1; }
	if (Dp && Dp->state == ALIVE && m.mem[6] <= 0 && m.st == M_GUARD && A.fallen <= 0 && A.stagger <= 0 && m.enter <= 0 && m.token && mindDist(A, *Dp) < 5) { m.mem[6] = 7 + 3 * rnd(); m.list = giftOf; m.n = 1; mindStrike(A, *Dp, m, giftOf[0]); shoutAt(A, SH_TAUNT, .5f); }
	brainSoldier(A, Dp, m, w, dt);
}
Foe foeGift(const Foe &b, int fx) {
	static const char *const who[FXS] = {"Champion", "Ember champion", "Frost champion", "Plague champion", "Blood champion", "Storm champion", "Holy champion"}; static const Col metal[FXS] = {{255, 236, 180, 255}, {255, 170, 110, 255}, {170, 214, 255, 255}, {176, 224, 130, 255}, {255, 130, 130, 255}, {190, 190, 255, 255}, {255, 232, 170, 255}};
	Foe f = b; f.name = who[fx]; f.kit.fx = fx; f.health *= 1.5f; f.tough *= 1.25f; f.might *= 1.1f; f.skill = clampf(f.skill + .12f, 0, .9f); f.points = f.points * 2 + 20; f.cost += 3; f.look.metal = metal[fx]; f.look.trim = metal[fx]; if (f.look.size < 1.1f) f.look.size *= 1.07f; f.flags &= ~FB_COWARD; f.flags |= FB_LEADER; f.mercy = 0; f.refuse = NULL;
	f.mods.flags |= fx == FX_FIRE ? MF_NOFIRE : fx == FX_FROST ? MF_NOFROST : fx == FX_POISON ? MF_NOPOISON : MF_NOSTUN; f.each = championEach; f.brain = brainGift; f.hint = fx == FX_FIRE ? "Get off the burning ground" : fx == FX_FROST ? "Leave the ring before it closes" : fx == FX_POISON ? "Do not breathe in the clouds" : "Never stand still when the ground glows"; return f;
}

/* ------------------------------------------------------------------ the table */
static Col hex(u32 c) { return {(u8)(c >> 16), (u8)(c >> 8), (u8)c, 255}; }
static Foe make(int i) {
	Foe f; f.kit = {};
	f.look = {hex(0xe2b08c), hex(0x80684e), hex(0x705c4e), hex(0x4e342a), hex(0xcebc96), false, false, false};
	auto wear = [&](u8 helm, u8 chest, u8 shoulders, u8 arms, u8 legs) { u8 a[ARMORS] = {helm, chest, shoulders, arms, legs}; for (int k = 0; k < ARMORS; k++) f.kit.armor[k] = a[k]; };
	auto be = [&](const char *n, const char *h, int w, int build, float tough, float health, float speed, float wind, float skill, float might, u32 fl, int points, int cost, int tribe) {
		f.name = n; f.hint = h; f.kit.weapon = w; f.kit.build = build; f.tough = tough; f.health = health; f.speed = speed; f.wind = wind; f.skill = skill; f.might = might; f.flags = fl; f.points = points; f.cost = cost; f.tribe = tribe;
	};
	/* head 0..7, hair and beard 0 none, else number + 1; colours of skin, cloth, trousers, trimmings, hair */
	auto face = [&](int head, int hair, int beard, u32 skin, u32 cloth, u32 legs, u32 trim, u32 hairc) { f.look.head = head; f.look.hair = hair; f.look.beard = beard; f.look.face = beard ? hair ? 3 : 1 : hair > 2 ? 2 : 0; f.look.skin = hex(skin); f.look.cloth = hex(cloth); f.look.trousers = hex(legs); f.look.trim = hex(trim); f.look.hairC = hex(hairc); };
	auto strikes = [&](const Attack *a, int n) { f.attacks = a; f.nAttacks = n; };
#define WITH(a) strikes(a, sizeof a / sizeof *a)
	auto bones = [&](u32 cloth) { f.look.set = SET_SKELETON; f.look.head = HEAD_SKULL; f.look.skin = f.look.trousers = f.look.boots = hex(0xdeccaa); f.look.cloth = hex(cloth); f.look.trim = hex(0x783c38); f.look.hair = f.look.beard = 0; f.look.face = 1; f.mods.flags |= MF_BLOODLESS | MF_UNDEAD | MF_NOPOISON; f.refuse = bonesRise; f.tribe = TR_DEAD; };
	switch (i) {
	case FOE_WAT: return crowd(0, FB_COWARD | FB_GREEDY);
	case FOE_ODO: return crowd(1, FB_DODGE | FB_KICK);
	case FOE_BERTA: return crowd(2, FB_BASH | FB_KICK);
	case FOE_GRIM: return crowd(3, FB_KICK | FB_RUSH);
	case FOE_ROLAND: return crowd(4, FB_KICK | FB_DODGE);
	case FOE_CHAMPION: return crowd(5, FB_KICK | FB_BASH | FB_DODGE | FB_GREEDY);

	/* ---- the village: many, untrained, easily frightened */
	case FOE_PEASANT: be("Peasant", "Many of them, and none of them trained", W_CLUB, 1, .58f, .50f, .92f, .95f, .12f, .60f, FB_COWARD | FB_GREEDY | FB_RUSH, 5, 1, TR_VILLAGE); f.mercy = .25f; f.vary = 3; face(3, 1, 1, 0xe0a27c, 0x8c7a52, 0x6a5a48, 0x54483a, 0x5a3820); WITH(club); break;
	case FOE_FORKMAN: be("Farmer", "Knock the fork aside and walk in", W_SPEAR, 1, .62f, .55f, .88f, .92f, .18f, .55f, FB_COWARD | FB_KICK | FB_BASH, 7, 1, TR_VILLAGE); f.mercy = .25f; f.vary = 3; face(1, 1, 2, 0xd89c74, 0x6f7f4c, 0x5a4c3c, 0xc8b070, 0x8a6a40); f.look.helm = 0; WITH(fork_); break;
	case FOE_STONER: be("Stone thrower", "Strike his stones back, or run him down", W_CLUB, 0, .55f, .45f, 1.05f, 1.0f, .30f, .60f, FB_THROW | FB_COWARD | FB_BACK, 7, 1, TR_VILLAGE); f.kit.off = W_ROCK; f.kit.offN = 7; f.mercy = .35f; f.vary = 3; face(4, 2, 0, 0xe8b890, 0xa07a4a, 0x57606a, 0x3f6a4a, 0x9a5a2c); WITH(club); f.brain = brainThrower; f.look.size = .90f; break;
	case FOE_DRUNK: be("Drunk", "Nobody knows what he will do, least of all he. Wait until he falls over", W_CLUB, 2, .95f, .95f, .80f, 1.0f, .10f, .75f, 0, 9, 1, TR_VILLAGE); f.mods.steady = .55f; f.vary = 1; face(0, 4, 3, 0xe89878, 0x7a4a52, 0x4c4a56, 0xd0c0a0, 0x5a3820); WITH(haze); f.each = drunkEach; f.pitch = .9f; f.look.size = 1.05f; f.look.helm = HELM_BUCKET; wear(AR_LEATHER, 0, 0, 0, 0); break;

	/* ---- bandits: dirty tricks */
	case FOE_THIEF: be("Thief", "He wants your weapon. Hit him once and he drops it", W_DAGGER, 0, .60f, .55f, 1.15f, .85f, .40f, .65f, FB_DODGE | FB_COWARD, 14, 2, TR_BANDIT); f.vary = 1; face(2, 3, 0, 0xd8a07a, 0x3a3e4a, 0x34323a, 0x6a2e34, 0x241c1c); f.look.helm = HELM_HOOD; wear(AR_LEATHER, 0, 0, 0, 0); f.brain = brainThief; break;
	case FOE_CUTTHROAT: be("Cutthroat", "Circles like a dog. Let him come, then cut", W_DAGGER, 0, .62f, .55f, 1.2f, .78f, .45f, .72f, FB_DODGE | FB_EAGER, 12, 2, TR_BANDIT); f.vary = 1; face(5, 3, 0, 0xd09a72, 0x5a3a30, 0x3a3434, 0x8c2a24, 0x2c1c18); f.look.set = SET_WOMAN; WITH(darts); f.brain = brainDog; wear(0, AR_LEATHER, 0, 0, 0); f.pitch = 1.22f; break;
	case FOE_AXEMAN: be("Axeman", "Step aside when he raises it. Then the axe is stuck", W_AXE, 2, .95f, .85f, .92f, .80f, .30f, .85f, FB_KICK | FB_GREEDY, 14, 2, TR_BANDIT); f.vary = 1; face(6, 0, 3, 0xc88e68, 0x4a5a34, 0x4a3e34, 0x3a3430, 0x7a3a1c); f.look.head = 1; WITH(hew); wear(0, AR_LEATHER, AR_LEATHER, 0, 0); f.look.size = 1.05f; break;
	case FOE_BOMBER: be("Bomb thrower", "Send the bombs back. The last one he brings himself", W_TORCH, 0, .62f, .55f, 1.0f, 1.0f, .45f, .60f, FB_THROW | FB_BACK, 16, 2, TR_BANDIT); f.vary = 1; f.kit.off = W_BOMB; f.kit.offN = 3; face(7, 0, 1, 0xb8805a, 0x8a5a20, 0x3c3430, 0x2a2624, 0x1c1614); WITH(fire); f.brain = brainBomber; f.each = bomberEach; f.refuse = bomberDies; f.mods.flags = MF_NOFIRE; f.look.helm = HELM_HOOD; wear(AR_LEATHER, 0, 0, AR_LEATHER, 0); break;
	case FOE_TORCHMAN: be("Torch bearer", "Keep off the flame. A roll puts you out", W_TORCH, 1, .70f, .65f, 1.0f, .85f, .30f, .80f, FB_RUSH | FB_GREEDY, 10, 1, TR_BANDIT); f.vary = 1; face(4, 5, 2, 0xc08a62, 0x8a3a20, 0x3a3230, 0x2c2826, 0x3a2418); WITH(fire); f.mods.flags = MF_NOFIRE; f.look.wear = WEAR_RAGS; break;
	case FOE_TWINBLADE: be("Twin blade", "Five cuts and he is out of breath. Hold on, then strike", W_DUAL, 1, .85f, .8f, 1.12f, .72f, .55f, .88f, FB_DODGE, 18, 3, TR_BANDIT); f.vary = 1; face(0, 3, 1, 0xd8a47c, 0x6a2a34, 0x2e2c34, 0xc0a060, 0x2a1c18); WITH(flurry); wear(0, AR_LEATHER, 0, AR_LEATHER, 0); break;
	case FOE_THROWER: be("Bottle thrower", "Everything he finds comes flying", W_CLEAVER, 0, .65f, .55f, 1.05f, .85f, .35f, .65f, FB_THROW | FB_COWARD | FB_DODGE | FB_BACK, 10, 1, TR_BANDIT); f.kit.off = W_BOTTLE; f.kit.offN = 5; f.vary = 1; face(6, 2, 0, 0xc68c66, 0x846078, 0x4a4450, 0x9a8a60, 0x6a3a1c); f.look.head = 2; f.mercy = .3f; f.brain = brainThrower; f.look.wear = WEAR_RAGS; f.look.size = .95f; break;

	/* ---- the army: rows, orders, long weapons */
	case FOE_SPEARMAN: be("Spearman", "Knock the point aside and step in", W_SPEAR, 1, .88f, .75f, .92f, .80f, .40f, .78f, FB_KICK | FB_BASH | FB_BACK, 13, 2, TR_ARMY); f.vary = 1; face(4, 1, 0, 0xe0ac86, 0x56684a, 0x5c4e40, 0xb8a070, 0x342828); f.look.helm = HELM_KETTLE; f.look.wear = WEAR_GAMBESON; wear(AR_MAIL, AR_LEATHER, 0, 0, 0); WITH(pike); break;
	case FOE_SWORDSMAN: be("Swordsman", "Parry him, or go round his blade", W_SWORD, 1, .92f, .8f, 1.0f, .72f, .50f, .76f, FB_KICK | FB_DODGE | FB_GREEDY, 12, 2, TR_ARMY); f.vary = 1; face(2, 1, 1, 0xe0a886, 0xa03a2c, 0x4a4038, 0xd4b06e, 0x3a281a); f.look.helm = HELM_NASAL; wear(AR_LEATHER, AR_LEATHER, AR_LEATHER, 0, 0); WITH(sword); break;
	case FOE_SHIELDMAN: be("Shield bearer", "Kick the shield aside, or go round it", W_MACE, 2, .95f, .8f, .85f, .82f, .45f, .80f, FB_BASH | FB_KICK | FB_FRONT, 15, 2, TR_ARMY); f.vary = 1; f.kit.shield = f.look.shield = true; f.look.shieldKind = SHIELD_HEATER; face(3, 1, 3, 0xc68c66, 0x40546f, 0x4a4640, 0xc8b070, 0x4a2c1c); wear(AR_MAIL, AR_LEATHER, 0, 0, 0); f.look.helm = HELM_NASAL; WITH(shieldwork); break;
	case FOE_SERGEANT: be("Sergeant", "Plate all over, and he drives the others on. Take him first", W_MACE, 2, 1.15f, 1.1f, .88f, .76f, .58f, .88f, FB_KICK | FB_BASH | FB_LEADER, 28, 4, TR_ARMY); face(1, 1, 3, 0xd09c78, 0x7a2420, 0x3a3634, 0xe0c070, 0x6a625a); f.look.helm = HELM_SALLET; wear(AR_PLATE, AR_PLATE, AR_PLATE, AR_MAIL, AR_MAIL); WITH(sergeant); f.mods.steady = .7f; f.pitch = .82f; break;
	case FOE_HALBERDIER: be("Halberdier", "Inside his reach he is helpless", W_HALBERD, 2, .95f, 1.0f, .86f, .78f, .42f, .95f, FB_BASH | FB_BACK, 18, 3, TR_ARMY); f.vary = 1; face(0, 1, 2, 0xe0a886, 0x3a4a6a, 0x4c4038, 0xd8b050, 0x5a3820); f.look.helm = HELM_KETTLE; wear(AR_PLATE, AR_MAIL, 0, 0, 0); WITH(pole); break;
	case FOE_ARCHER: be("Archer", "Strike the arrows out of the air, or get close", W_BOW, 0, .72f, .6f, 1.1f, 1.05f, .60f, .95f, FB_KICK | FB_DODGE | FB_BACK, 14, 2, TR_ARMY); f.vary = 1; face(5, 3, 0, 0xe0b08c, 0x465c3e, 0x4c4238, 0x967846, 0x7a3a1c); f.look.set = SET_WOMAN; wear(0, AR_LEATHER, 0, AR_LEATHER, 0); f.brain = brainArcher; f.pitch = 1.2f; break;
	case FOE_CROSSBOW: be("Marksman", "Hide behind the others while he aims", W_BOW, 1, .85f, .85f, .9f, 1.2f, .80f, 1.1f, FB_KICK | FB_BACK, 20, 3, TR_ARMY); f.vary = 1; face(2, 1, 1, 0xd8a07c, 0x2c3a34, 0x3c3834, 0xb0a080, 0x2c201c); f.look.helm = HELM_BARBUTE; wear(AR_PLATE, AR_LEATHER, AR_LEATHER, AR_LEATHER, 0); WITH(aimed); f.brain = brainArcher; break;

	/* ---- the arena: showmen */
	case FOE_DUELLIST: be("Duellist", "Parry his lunge. He is never where you strike first", W_RAPIER, 0, .78f, 1.0f, 1.12f, .72f, .75f, 1.05f, FB_DODGE, 20, 3, TR_ARENA); face(6, 2, 1, 0xe8b894, 0x2a2430, 0x24202a, 0xc83a34, 0x3a2418); f.look.head = 4; WITH(fencer); f.brain = brainFencer; f.pitch = 1.08f; break;
	case FOE_BERSERKER: be("Berserker", "The more he bleeds the faster he gets. Finish him quickly", W_FALX, 2, 1.0f, 1.15f, 1.0f, .82f, .20f, .90f, FB_RUSH | FB_EAGER, 22, 3, TR_ARENA); face(3, 5, 4, 0xd08c68, 0x4a3a30, 0x5a4636, 0x2e2622, 0xb0502c); f.look.helm = HELM_HORNED; f.look.wear = WEAR_RAGS; wear(AR_LEATHER, 0, 0, 0, 0); f.mods.flags = MF_FEARLESS; WITH(fury); f.each = rageEach; f.pitch = .78f; break;
	case FOE_EXECUTIONER: be("Executioner", "When the blade turns red no guard helps. Step aside", W_GREAT, 2, 1.2f, 1.5f, .82f, .84f, .40f, 1.0f, FB_KICK, 28, 4, TR_ARENA); face(1, 0, 0, 0xc88e6c, 0x2a2224, 0x28242a, 0x5a1c18, 0x2a2020); f.look.helm = HELM_EXECUTIONER; f.look.size = 1.08f; wear(AR_LEATHER, 0, AR_LEATHER, AR_LEATHER, 0); WITH(sentence); f.mods.steady = .7f; f.pitch = .76f; break;
	case FOE_GLADIATOR: be("Gladiator", "Behind that shield are two bare legs", W_SWORD, 2, 1.0f, 1.0f, .95f, .74f, .60f, .85f, FB_BASH | FB_FRONT, 22, 3, TR_ARENA); face(7, 3, 0, 0xc08a62, 0x8a2420, 0x8a5a40, 0xc8a050, 0x1c1614); f.kit.shield = f.look.shield = true; f.look.shieldKind = SHIELD_TOWER; f.look.wear = WEAR_GLADIATOR; f.look.helm = HELM_BARBUTE; wear(AR_LEATHER, 0, AR_LEATHER, AR_LEATHER, AR_LEATHER); WITH(gladius); break;
	case FOE_FATBRUTE: be("Fat Bertram", "He throws whoever stands next to him", W_CLUB, 2, 1.55f, 2.2f, .80f, 1.0f, .25f, 1.1f, FB_BOSS | FB_THROW, 50, 5, TR_BEAST); f.look.set = SET_BRUTE; f.look.head = HEAD_BRUTE; f.look.size = 1.28f; f.look.build = 2; f.look.skin = hex(0xd8a488); f.look.cloth = hex(0x6a4a34); f.look.trousers = hex(0x4a3a32); f.look.hair = f.look.beard = 0; f.kit.off = W_ROCK; f.kit.offN = 4; f.mods.flags = MF_STEADY | MF_KEEP; f.mods.steady = .5f; f.mods.push = 1.7f; f.brain = brainFat; f.each = fatEach; break;
	case FOE_BRUTE: be("Brute", "Never try to block him. Step aside, then cut", W_HAMMER, 2, 1.65f, 2.4f, .82f, 1.05f, .35f, 1.1f, FB_BOSS | FB_KICK, 60, 6, TR_BEAST); f.look.set = SET_BRUTE; f.look.head = HEAD_BRUTE; f.look.size = 1.34f; f.look.skin = hex(0xa8846c); f.look.cloth = hex(0x5c402c); f.look.trousers = hex(0x3a3032); f.look.face = 1; f.look.hair = f.look.beard = 0; f.mods.flags = MF_STEADY | MF_KEEP; f.mods.steady = .45f; f.mods.push = 1.8f; f.brain = brainBrute; wear(0, 0, AR_PLATE, AR_LEATHER, 0); break;

	/* ---- the dead */
	case FOE_SKELETON: be("Skeleton", "Smash the skull, or he stands up again", W_SCIMITAR, 0, .50f, .50f, .95f, .86f, .22f, .62f, FB_RUSH | FB_EAGER, 8, 1, TR_DEAD); bones(0x605248); f.look.trim = hex(0x783c38); wear(0, 0, AR_BONE, 0, 0); WITH(bones_); break;
	case FOE_BONEARCHER: be("Bone archer", "He has no blood to lose. Only a skull", W_BOW, 0, .50f, .45f, .95f, 1.15f, .55f, .85f, FB_BACK, 12, 2, TR_DEAD); bones(0x3a4a40); f.look.helm = HELM_HOOD; wear(AR_LEATHER, 0, 0, 0, 0); f.brain = brainArcher; break;
	case FOE_GHOUL: be("Ghoul", "When he holds you, kick", W_FIST, 0, .85f, .8f, 1.15f, .80f, .15f, .80f, FB_BARE | FB_EAGER, 10, 1, TR_BEAST); f.look.head = HEAD_GHOUL; f.look.skin = hex(0x8c9c78); f.look.cloth = hex(0x4a4438); f.look.trousers = hex(0x5a5648); f.look.boots = hex(0x7c8a68); f.look.trim = hex(0x3a342c); f.look.hair = f.look.beard = 0; f.look.wear = WEAR_RAGS; f.mods.flags = MF_UNDEAD | MF_NOPOISON; WITH(claws); f.brain = brainGhoul; f.each = ghoulEach; f.pitch = .72f; break;
	case FOE_DEADKNIGHT: be("Dead knight", "Slow, and nothing stops his swing. Do not trade blows", W_GREAT, 2, 1.15f, 1.3f, .72f, .95f, .45f, .95f, FB_FRONT, 26, 4, TR_DEAD); bones(0x5a2a24); f.look.metal = hex(0xa8a098); f.look.helm = HELM_SALLET; f.look.size = 1.06f; wear(AR_PLATE, AR_PLATE, AR_PLATE, AR_PLATE, AR_PLATE); f.mods.flags |= MF_FEARLESS | MF_STEADY; f.mods.steady = .5f; WITH(grave); f.refuse = NULL; break;

	/* ---- the court */
	case FOE_BLACKGUARD: be("Black guard", "He answers every blow he blocks. Kick first, then cut", W_SWORD, 1, 1.15f, 1.1f, 1.05f, .64f, .75f, .88f, FB_KICK | FB_DODGE, 32, 4, TR_COURT); face(2, 1, 1, 0xd8a886, 0x3a1212, 0x201c20, 0x1c1a1e, 0x241c1a); f.look.metal = hex(0x4a4a54); f.look.wear = WEAR_DARK; f.look.helm = HELM_BASCINET; wear(AR_PLATE, AR_MAIL, AR_PLATE, AR_MAIL, AR_MAIL); WITH(black); f.brain = brainBlack; break;
	case FOE_WARDEN: be("Warden", "One shields, one strikes. Part them", W_MACE, 2, 1.1f, 1.1f, .95f, .74f, .62f, .85f, FB_BASH | FB_KICK | FB_FRONT, 24, 3, TR_COURT); face(0, 1, 1, 0xe0b08c, 0x5a1f6a, 0x2c2434, 0xe0c878, 0x4a3020); f.kit.shield = f.look.shield = true; f.look.shieldKind = SHIELD_KITE; f.look.helm = HELM_GREAT; wear(AR_PLATE, AR_PLATE, 0, AR_MAIL, AR_MAIL); WITH(shieldwork); f.brain = brainWarden; f.mods.steady = .8f; break;
	case FOE_LANCER: be("Lancer", "One shields, one strikes. Part them", W_SPEAR, 1, .95f, .85f, 1.0f, .72f, .60f, .85f, FB_KICK | FB_BASH | FB_BACK, 20, 3, TR_COURT); face(4, 1, 0, 0xe8b894, 0x5a1f6a, 0x2c2434, 0xe0c878, 0x9a6a30); f.look.helm = HELM_SALLET; wear(AR_PLATE, AR_MAIL, AR_PLATE, 0, 0); WITH(pike); f.brain = brainLancer; break;
	case FOE_FOOL: be("Fool", "Bottles, bells and a knife. He cannot stand still", W_DAGGER, 0, .60f, .50f, 1.2f, .80f, .45f, .70f, FB_THROW | FB_DODGE | FB_KICK | FB_BACK, 14, 2, TR_FOOL); face(5, 0, 0, 0xf0d8cc, 0xc8a020, 0x6a1c58, 0x2a7a52, 0x9a3a1c); f.look.head = 0; f.look.helm = HELM_JESTER; wear(AR_LEATHER, 0, 0, 0, 0); f.kit.off = W_BOTTLE; f.kit.offN = 6; WITH(foolery); f.brain = brainFool; f.pitch = 1.2f; break;

	/* ---- champions */
	case FOE_FIRE: return foeGift(make(FOE_AXEMAN), FX_FIRE);
	case FOE_FROST: f = make(FOE_SWORDSMAN); f.kit.weapon = W_GREAT; f.attacks = grave; f.nAttacks = 4; f.kit.armor[A_CHEST] = AR_MAIL; return foeGift(f, FX_FROST);
	case FOE_POISON: f = make(FOE_TWINBLADE); return foeGift(f, FX_POISON);
	case FOE_THUNDER: f = make(FOE_SERGEANT); f.kit.weapon = W_HAMMER; f.attacks = hew; f.nAttacks = 5; f.health = .85f; f.might = .68f; f.kit.armor[A_SHOULDERS] = AR_PLATE; f.kit.armor[A_CHEST] = AR_MAIL; f.kit.armor[A_LEGS] = AR_LEATHER; return foeGift(f, FX_THUNDER);
	}
	return f;
}
/* No two peasants look the same. vary: 1 face and hair, 2 the colour of the cloth, bits */
Look foeLook(const Foe &t) {
	Look l = t.look; if (!t.vary || l.set == SET_SKELETON || l.set == SET_BRUTE) return l;
	auto shift = [](Col c, float k, float w) { return Col{(u8)clampf(c.r * (k + w), 0, 255), (u8)clampf(c.g * k, 0, 255), (u8)clampf(c.b * (k - w), 0, 255), 255}; };
	if (t.vary & 1) { static const u8 men[6] = {0, 1, 2, 3, 4, 7}; static const u32 hair[6] = {0x5a3820, 0x342828, 0x8a5a2c, 0x9a4a26, 0xb0a498, 0x201818}, skin[4] = {0xe8b894, 0xd8a07a, 0xb07c56, 0xc88e68};
		if (l.set == SET_MAN) { l.head = men[rand() % 6]; l.beard = rand() % 5 < 2 ? 0 : 1 + rand() % 4; if (l.beard > 4) l.beard = 4; l.hair = l.beard && rand() % 4 == 0 ? 0 : 1 + rand() % 6; } else { l.head = 5 + (rand() & 1); l.hair = 1 + rand() % 6; }
		l.hairC = hex(hair[rand() % 6]); l.skin = hex(skin[rand() % 4]); l.size *= t.vary & 2 ? .92f + .15f * rnd() : .96f + .08f * rnd(); }
	const float k = t.vary & 2 ? .72f + .5f * rnd() : .92f + .16f * rnd(), w = (t.vary & 2 ? .16f : .04f) * rnd2(); l.cloth = shift(l.cloth, k, w); l.trousers = shift(l.trousers, .8f + .4f * rnd(), .05f * rnd2()); return l;
}
#define TEN(n) make(n), make(n + 1), make(n + 2), make(n + 3), make(n + 4), make(n + 5), make(n + 6), make(n + 7), make(n + 8), make(n + 9)
static_assert(FOES == 42, "one make() for each");
const Foe foes[FOES] = {TEN(0), TEN(10), TEN(20), TEN(30), make(40), make(41)};
