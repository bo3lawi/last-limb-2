/* People who will be missed, see kin.h: who comes, what they do before they fight, and what happens when one of them dies.
 * It has dice of its own, so that a fight without names goes exactly as before. */
#include "kin.h"
#include "arena.h"
#include "finisher.h"
#include "profile.h"
#include "rules.h"
#include <stdio.h>
#include <string.h>
#pragma weak arena
#pragma weak profile

Kin kins[KINS]; int kinN, kinRun; KinCount kinCount;
#ifdef LL_KIN   /* test pictures: every death counts, and they kneel for long */
static const bool EVERY = true;
#else
static const bool EVERY = false;
#endif
static float wrap(float d) { while (d > M_PI) d -= 2 * M_PI; while (d < -M_PI) d += 2 * M_PI; return d; }
static u32 dice = 1; static u32 die() { dice = dice * 1664525u + 1013904223u; return dice >> 8; }
static int upTo(int n) { return die() % n; } static float chance() { return (die() & 0xffff) / 65536.f; }
struct Bits { u32 b[5]; bool has(int i) const { return b[i >> 5] >> (i & 31) & 1; } void set(int i) { b[i >> 5] |= 1u << (i & 31); } };
/* what a fighter of now is beside his name */
enum { DO_NOTHING, DO_GO, DO_KNEEL, DO_DRAG };
enum { GE_NONE, GE_STRAP, GE_CROSS, GE_LOOK, GE_WAVE, GE_STAMP, GE_COAT, GESTURES };
struct Soul { s16 k; s8 friend_; u8 act; float t, long_; bool said, called; s16 body; u16 serial; V3 at; s16 dead; u8 gesture; float gt, gall, gwait; float avengeT; char tag[44], call[44]; bool tagged; };
static Soul souls[MAXF];
static struct { bool on; Bits names, lives, pairs, things, lines; u32 seen; int since, half, fiveIn; float halfT, talk, hurt, last, call, quiet; int avenge; u8 who[3]; } G;
/* a death that waits for a quiet moment */
static struct { bool on; float t; int k, id; s16 body; u16 serial; V3 at; int friend_; } wait_;

/* ------------------------------------------------------------------ who he is */
static const KinHalf *halfOf(const Kin &k) { return k.name >= NAME_PAIR ? &kinPairs[(k.name - NAME_PAIR) / 2].who[(k.name - NAME_PAIR) & 1] : NULL; }
static const char *nameAt(int n) { return n >= NAME_PAIR ? (n - NAME_PAIR) / 2 < kinPairN ? kinPairs[(n - NAME_PAIR) / 2].who[n & 1].name : NULL : n < KIN_MEN ? kinMen[n] : n < KIN_MEN + KIN_WOMEN ? kinWomen[n - KIN_MEN] : NULL; }
static const char *tradeAt(int l) { return l >= NAME_PAIR && l < LIFE_NONE ? (l - NAME_PAIR) / 2 < kinPairN ? kinPairs[(l - NAME_PAIR) / 2].who[l & 1].trade : NULL : l < kinLifeN ? kinLives[l].trade : NULL; }
const char *kinName(const Kin &k) { const char *s = nameAt(k.name); return s ? s : "Somebody"; }
const char *kinTrade(const Kin &k) { const char *s = tradeAt(k.life); return s ? s : ""; }
const char *kinFact(const Kin &k) {
	static char s[64]; if (k.avenges) { const char *n = nameAt(k.avenges - 1); snprintf(s, sizeof s, "Came because of %s.", n ? n : "somebody"); return s; }
	if (const KinHalf *h = halfOf(k)) return h->fact;
	return k.life < kinLifeN ? kinLives[k.life].fact : "";
}
int kinKids(const Kin &k) { const KinHalf *h = halfOf(k); return h ? h->kids : k.life < kinLifeN ? kinLives[k.life].kids : 0; }
int kinThingOf(const Kin &k) { const KinHalf *h = halfOf(k); return h ? h->thing : k.life < kinLifeN ? kinLives[k.life].thing : (int)KT_BREAD; }
int kinBond(const Kin &k) { return k.name >= NAME_PAIR ? kinPairs[(k.name - NAME_PAIR) / 2].bond : (int)KB_NONE; }
const Kin *kinOf(int id) { return G.on && id >= 0 && id < MAXF && souls[id].k >= 0 ? &kins[souls[id].k] : NULL; }
const char *kinTag(int id) { return kinOf(id) && souls[id].tagged ? souls[id].tag : NULL; }
/* the other one of his pair, if he is here and alive; -1 */
static int partnerOf(int id) { const Kin *k = kinOf(id); if (!k || k->name < NAME_PAIR) return -1; for (int i = 0; i < MAXF; i++) if (const Kin *o = kinOf(i); o && i != id && o->name == (k->name ^ 1) && fighters[i].state == ALIVE) return i; return -1; }

/* ------------------------------------------------------------------ the beginning */
void kinOff() { G.on = false; wait_.on = false; for (auto &s : souls) { s = Soul(); s.k = -1; s.friend_ = -1; } }
void kinBegin(bool fresh) {
	kinOff(); dice = dice * 31 + rand(); G.on = true; G.seen = eventN; G.half = -1; G.quiet = 0; G.talk = 2.5f; G.hurt = G.last = G.call = 0;
	if (!fresh) return;
	kinRun++; G.names = G.lives = G.pairs = G.things = G.lines = Bits(); kinN = 0; G.since = 0; G.fiveIn = chance() < .5f ? 1 + upTo(5) : -1; G.avenge = -1;
	/* somebody who was killed on another day may be missed today */
	if (&profile) for (int tries = 0; tries < 5 && G.avenge < 0; tries++) { const u8 *e = profile.spare + 24 + 3 * upTo(5); if (e[0] && nameAt(e[0] - 1) && e[2] < KIN_PLACES && chance() < .08f) { memcpy(G.who, e, 3); G.avenge = 4 + upTo(5); const int n = e[0] - 1; if (n < NAME_PAIR) G.names.set(n); else G.pairs.set((n - NAME_PAIR) / 2); } }
}
static int freeName(bool woman) {
	const int from = woman ? KIN_MEN : 0, n = woman ? KIN_WOMEN : KIN_MEN, at = upTo(n); for (int i = 0; i < n; i++) { const int k = from + (at + i) % n; if (!G.names.has(k)) { G.names.set(k); return k; } }
	for (int i = 0; i < n; i++) G.names.b[(from + i) >> 5] &= ~(1u << ((from + i) & 31));      /* all of them were here: from the beginning, but never two at once */
	for (int i = 0; i < n; i++) { const int k = from + (at + i) % n; bool here = false; for (auto &s : souls) here |= s.k >= 0 && kins[s.k].name == k; if (!here) { G.names.set(k); return k; } }
	return from + at;
}
static int freeLife(int sex, int group, bool five) {
	const int at = upTo(kinLifeN); for (int i = 0; i < kinLifeN; i++) { const int k = (at + i * 37) % kinLifeN; const KinLife &l = kinLives[k]; if (!(l.flags & sex) || !(l.flags & group) || !(l.flags & KL_FIVE) == five || G.lives.has(k)) continue; G.lives.set(k); return k; }
	return five ? freeLife(sex, group, false) : (int)LIFE_NONE;
}
/* a boss, the dead, brutes, fools and the old champions with a name of their own are nobody of ours */
static bool somebody(const Foe &t) {
	if (t.flags & FB_BOSS || t.look.set == SET_SKELETON || t.look.set == SET_BRUTE || t.mods.flags & (MF_UNDEAD | MF_BYSTANDER) || t.tribe > TR_COURT) return false;
	for (int i = FOE_WAT; i <= FOE_CHAMPION; i++) if (!strcmp(t.name, foes[i].name)) return false;
	return true;
}
void kinCome(int id, const Foe &t, Look &l, bool theirs) {
	Soul &s = souls[id]; if (s.k >= 0 && kins[s.k].fate == KF_HERE) kins[s.k].fate = KF_HOME;
	s = Soul(); s.k = -1; s.friend_ = -1; s.gwait = .2f + chance(); if (!G.on || !theirs || kinN >= KINS || !somebody(t)) return;
	const bool loose = t.vary & 1 && l.set == SET_MAN && !(heartKnew && heartKnew(id)), army = t.tribe == TR_ARMY || t.tribe == TR_COURT; const int group = army ? KL_ARMY : KL_TOWN;
	bool woman = l.set == SET_WOMAN || (loose && !army && chance() < .22f); Kin k = {}; k.home = upTo(KIN_HOMES); int age = KA_MID;
	auto fits = [&](const KinHalf &h) { return h.sex == KL_WOMAN ? l.set == SET_WOMAN || loose : l.set == SET_MAN; };
	int half = -1; if (G.half >= 0) { if (kinPairs[G.half / 2].flags & group && fits(kinPairs[G.half / 2].who[G.half & 1])) { half = G.half; G.half = -1; } }
	else if (G.fiveIn != 1 && G.avenge != 1 && chance() < .26f && arenaCount(TEAM_ENEMY) - crowdSize() > 1) { const int at = upTo(kinPairN); for (int i = 0; i < kinPairN && half < 0; i++) { const int p = (at + i) % kinPairN; if (!G.pairs.has(p) && kinPairs[p].flags & group && fits(kinPairs[p].who[0]) && fits(kinPairs[p].who[1])) { half = p * 2; G.pairs.set(p); G.half = half + 1; G.halfT = 14; } } }
	if (half >= 0) { const KinPair &p = kinPairs[half / 2]; k.name = k.life = NAME_PAIR + half; woman = p.who[half & 1].sex == KL_WOMAN; age = p.who[half & 1].age; }
	else {
		if (G.avenge > 0 && --G.avenge == 0) { k.avenges = G.who[0]; G.avenge = -1; age = KA_MID; if (loose) woman = !strcmp(tradeAt(G.who[1]) ? tradeAt(G.who[1]) : "", "spoon maker") || (!army && chance() < .4f); if (G.who[0] - 1 >= KIN_MEN && G.who[0] - 1 < NAME_PAIR) woman = false; k.life = LIFE_NONE; s.avengeT = 1.6f; kinCount.avengers++; }
		k.name = freeName(woman); const bool five = !k.avenges && G.fiveIn > 0 && --G.fiveIn == 0;
		if (!k.avenges) { k.life = freeLife(woman ? KL_WOMAN : KL_MAN, group, five); if (k.life < kinLifeN) { age = kinLives[k.life].age; kinCount.five += kinLives[k.life].kids == 5; } }
	}
	k.woman = woman; k.voice = woman ? KV_WOMAN : age == KA_YOUNG ? KV_MAN1 : age == KA_OLD ? KV_MAN2 : KV_MAN3;
	/* he looks like what is said about him, as far as his clothes allow it */
	if (loose) {
		if (woman) { l.set = SET_WOMAN; l.head = 5 + upTo(2); l.hair = 1 + upTo(6); l.beard = 0; }
		else if (age == KA_YOUNG) l.beard = 0;
		if (age == KA_OLD) l.hairC = {176, 168, 158, 255};
		if (half >= 0) { const int b = kinPairs[half / 2].bond; const Kin *o = NULL; int at = -1; for (int i = 0; i < MAXF; i++) if (i != id && kinOf(i) && kinOf(i)->name == (k.name ^ 1)) { o = kinOf(i); at = i; } static Look first; static int whose = -1;
			if (o && at >= 0 && whose == k.name - 1 && b != KB_COUPLE && b != KB_FRIENDS && b != KB_OLD) { l.skin = first.skin; if (b != KB_FATHER) l.hairC = first.hairC; if (b == KB_TWINS) { l.head = first.head; l.hair = first.hair; l.size = first.size; } } else { first = l; whose = k.name; } }
	}
	s.k = kinN; kins[kinN++] = k; const char *trade = kinTrade(kins[s.k]); s.tagged = !(t.kit.fx && t.kit.fx != weapons[t.kit.weapon].fx) && !(t.flags & FB_LEADER);      /* a glowing champion keeps his title: it is a warning */
	snprintf(s.tag, sizeof s.tag, *trade ? "%s, %s" : "%s", kinName(k), trade);
}

/* ------------------------------------------------------------------ words */
static void speak(int id, const char *text, const char *key, float more = 0) {
	const Fighter &f = fighters[id]; float t = 1.3f + .055f * strlen(text) + more; if (key) t = fmaxf(t, voiceLine(key, f.pos + v3(0, 1.6f * f.c.size, 0), id, 1, 1) + .3f);
	shouts[id] = {text, t}; minds[id].talk = t + 3;                   /* not shout(): its event would add one of the old taunts */
}
/* one that fits him and was not heard in this run; about: whom he speaks to or of, -1 */
static bool line(int id, int when, int about = -1, int bone = -1) {
	const Kin *k = kinOf(id); if (!k || kinCount.words < 0) return false; const Kin *o = about >= 0 ? &kins[about] : NULL; const int bond = kinBond(*k); const bool own = bond && o && o->name == (k->name ^ 1); int best = -1; float most = 0;
	for (int i = 0; i < kinLineN; i++) {
		const KinLine &q = kinLines[i]; if (q.when != when || q.voice != k->voice || G.lines.has(i)) continue;
		if (q.bond && (!own || !(q.bond >> bond & 1))) continue;
		if (q.part && q.part < 3 && ((k->name - NAME_PAIR) & 1) != q.part - 1) continue;
		if (q.part == 4 && !(o && !o->woman && o->voice == KV_MAN1 && !own)) continue;
		if ((q.part == 5 && !kinKids(*k)) || (q.part == 6 && !(o && !o->woman)) || (q.part == 7 && !(bone >= UARM_L && bone <= FARM_R)) || (q.part == 8 && !(bone >= THIGH_L && bone <= SHIN_R))) continue;
		const float w = (q.bond && q.bond != KB_ANY ? 6 : 1) + (q.part >= 3 ? 1 : 0) + (q.key ? .5f : 0) + 2 * chance(); if (w > most) { most = w; best = i; }
	}
	if (best < 0) return false;
	G.lines.set(best); if (kinLines[best].part == 3) { souls[id].gesture = GE_WAVE; souls[id].gt = 0; souls[id].gall = 2.2f; } speak(id, kinLines[best].text, kinLines[best].key); kinCount.words++; return true;
}
static void callOut(int id, const Kin &whom, const char *more) {
	Soul &s = souls[id]; const char *n = kinName(whom); if (kinBond(whom) == KB_FATHER && kinOf(id) && kinOf(id)->name == (whom.name ^ 1)) { if (!(whom.name & 1)) n = "Dad"; else if (!strncmp(n, "Young ", 6)) n += 6; }
	snprintf(s.call, sizeof s.call, "%s!%s", n, more); speak(id, s.call, NULL);
}

/* ------------------------------------------------------------------ a death that counts */
/* somebody is about to strike a player, or an execution has the picture */
static bool danger() {
	for (int s = 0; s < 2; s++) { const Fighter &p = fighters[s]; if (!p.player || p.state != ALIVE) continue; if (finishers[s].on || p.fallen > 0 || p.blood < .12f) return true;
		for (auto &f : fighters) if (f.state == ALIVE && hostile(f, p) && f.fallen <= 0 && (minds[f.id].st == M_WIND || minds[f.id].st == M_SWING) && mindDist(f, p) < 3) return true; }
	return false;
}
static int friendFor(const Kin &d, V3 at) {
	int best = -1; float b0 = 9; for (auto &f : fighters) {
		const Kin *k = kinOf(f.id); if (!k || !upright(f) || f.player || f.legs < 2 || !f.arms || f.begging > 0 || f.busy > 0 || f.stagger > 0 || (heartKneels && heartKneels(f.id)) || souls[f.id].act) continue;
		const bool own = k->name >= NAME_PAIR && k->name == (d.name ^ 1); const Mind &m = minds[f.id]; if (m.st == M_WIND || m.st == M_SWING || (!own && (m.token || f.hurtAgo < 1.5f)) || m.flee > 0) continue;
		const float r = flat(f.pos - at) - (own ? 20 : 0); if (r < b0) { b0 = r; best = f.id; }
	}
	return best;
}
static bool corpse(s16 b, u16 serial) { return b >= 0 && b < MAXBODY && bodies[b].used && bodies[b].serial == serial; }
/* the last five are kept: name, life, place */
static void remember(const Kin &k) {
	if (!&profile) return; u8 *e = profile.spare + 24; int place = 0; if (&arena) for (int i = 1; i < KIN_PLACES; i++) if (!strcmp(arena.name, kinPlaces[i].arena)) place = i;
	memmove(e + 3, e, 12); e[0] = k.name + 1; e[1] = k.life; e[2] = place;
}
static void moment() {
	Kin &k = kins[wait_.k]; k.weight = true; G.since = 0; kinCount.moments++; const V3 at = corpse(wait_.body, wait_.serial) ? bodies[wait_.body].pos : wait_.at;
	soundHush(2.2f); G.quiet = 4; if (game.excite > .3f) game.excite = .3f; remember(k);
	const int f = friendFor(k, at); if (f < 0) return;
	Soul &s = souls[f]; s.act = DO_GO; s.t = 0; s.said = s.called = false; s.body = wait_.body; s.serial = wait_.serial; s.at = at; s.dead = wait_.k; s.gesture = GE_NONE; minds[f].token = false; if (corpse(s.body, s.serial)) bodies[s.body].hold = 12;
	const bool drag = chance() < .3f; s.long_ = drag ? -3.2f - chance() : 4.2f + 1.6f * chance(); if (EVERY) s.long_ = drag ? -9 : 40; callOut(f, k, ""); SYS_Report("LL kin %s at the body of %s\n", souls[f].tag, kinName(k));
}
static void died(const Event &e) {
	const int id = e.whom; Soul &s = souls[id]; if (s.k < 0 || kins[s.k].fate == KF_DEAD) return;
	Kin &k = kins[s.k]; k.fate = KF_DEAD; kinCount.kills++; G.since++; if (e.n == K_BY_FALL || e.n == K_BY_BLAST || wait_.on) return;
	const int other = partnerOf(id); if (!EVERY && G.since < 2) return;
	if (!EVERY && chance() > (other >= 0 && flat(fighters[other].pos - fighters[id].pos) < 9 ? 1 : k.avenges ? 1 : s.said ? .6f : .24f)) return;
	const int b = fighters[id].c.body[CHEST]; wait_ = {true, 0, s.k, id, (s16)b, b >= 0 ? bodies[b].serial : (u16)0, fighters[id].pos + v3(0, .9f, 0), -1};
}

/* ------------------------------------------------------------------ beside the body */
bool kinQuiet() { return G.on && G.quiet > 0; }
bool kinKneels(int id) { return G.on && souls[id].act == DO_KNEEL && fighters[id].state == ALIVE; }
static void getOver(Fighter &A, Mind &m) { souls[A.id].act = DO_NOTHING; m.cool = fmaxf(m.cool, .7f); m.sinceToken = 0; }
bool kinMind(Fighter &A, Mind &m, Wish &w, float dt) {
	if (!G.on || !souls[A.id].act) return false;
	Soul &s = souls[A.id]; s.t += dt; m.token = false; if (A.hurtAgo < .25f || A.stagger > 0 || A.fallen > 0 || A.begging > 0 || A.legs < 2 || (heartKneels && heartKneels(A.id))) { getOver(A, m); return false; }
	m.st = M_GUARD; m.enter = 0; const bool there = corpse(s.body, s.serial); if (there) s.at = bodies[s.body].pos; V3 to = s.at - A.pos; to.y = 0; const float far = len(to); Act &X = acts[A.id];
	auto turn = [&]() { w.face = false; w.yaw = far > .1f ? clampf(wrap(atan2f(-to.x, -to.z) - A.yaw) * 5, -5, 5) : 0; };
	if (s.act == DO_GO) {
		if (far < .75f || (s.t > 3.2f && far < 1.7f)) { s.act = s.long_ < 0 && there ? DO_DRAG : DO_KNEEL; s.t = 0; if (s.act == DO_KNEEL) kinCount.kneels++; else kinCount.drags++; }
		else if (s.t > 3.2f) { getOver(A, m); return false; }
		turn(); mindWalk(A, m, w, s.at, 1.1f); w.run = .5f; w.f = norm(v3(.35f, -.55f, -.7f)); return true;
	}
	if (s.act == DO_KNEEL) {
		turn(); w.f = norm(v3(.75f, -.42f, -.45f)); w.rate = fminf(1, 4 * dt); X.nod = .55f; X.lean = .38f; X.handL = s.at + v3(0, .13f, 0) + rightOf(A) * -.08f; X.holdL = clampf(s.t * 2.5f, 0, 1) * (far < .95f ? 1 : 0);
		if (s.t > 1 && !s.called) { s.called = true; line(A.id, KW_BODY, s.dead); }
		if (s.t > s.long_) getOver(A, m);
		return true;
	}
	/* he keeps his eyes on you and pulls with one hand */
	w.iy = -.42f; w.f = norm(v3(.5f, -.2f, -.8f)); X.lean = .5f; X.nod = -.2f; X.handL = s.at + v3(0, .12f, 0); X.holdL = clampf(s.t * 3, 0, 1);
	if (!there || far > 1.8f || s.t > -s.long_) { getOver(A, m); return true; }
	Body &b = bodies[s.body]; b.asleep = false; b.hold = 10; const V3 goal = A.pos + facing(A) * .5f; V3 pull = goal - b.pos; pull.y = 0; if (len(pull) > .12f) { const V3 v = norm(pull) * fminf(1.3f, len(pull) * 4); b.v.x = v.x; b.v.z = v.z; b.v.y = fmaxf(b.v.y, .25f); }
	if (s.t > .8f && !s.called) { s.called = true; line(A.id, KW_BODY, s.dead); }
	return true;
}

/* ------------------------------------------------------------------ before they fight */
/* he stands there with nothing to do, and nobody is after him */
static bool idle(const Fighter &f) {
	const Mind &m = minds[f.id]; const Fighter *D = targetOf(f); return upright(f) && !f.player && !m.token && m.st == M_GUARD && m.flee <= 0 && f.begging <= 0 && f.busy <= 0 && f.stagger <= 0 && f.hurtAgo > 2.5f && !souls[f.id].act && (!D || mindDist(f, *D) > 2.7f) && !(heartKneels && heartKneels(f.id));
}
static void gesture(Fighter &f, Soul &s, float dt) {
	if (!s.gesture) {
		if ((s.gwait -= dt) > 0) return;
		s.gwait = EVERY ? .3f : 5 + 7 * chance(); const bool hand = has(f.c, FARM_L) && !f.hasShield && !f.two && !weapons[f.weapon].twoHanded && f.weapon != W_BOW; const int p = partnerOf(f.id);
		static const u8 free_[] = {GE_STRAP, GE_CROSS, GE_COAT, GE_COAT, GE_WAVE, GE_STAMP, GE_STRAP}, full[] = {GE_STAMP, GE_LOOK, GE_STAMP}; s.gesture = p >= 0 && chance() < .5f ? (int)GE_LOOK : hand ? free_[upTo(7)] : full[upTo(3)]; s.gt = 0; s.gall = s.gesture == GE_CROSS ? 2.2f : s.gesture == GE_WAVE ? 2 : 1.5f + .6f * chance(); return;
	}
	if (s.gt == 0) kinCount.gestures++;
	s.gt += dt; if (s.gt > s.gall || f.legs < 2) { s.gesture = GE_NONE; return; }
	Act &X = acts[f.id]; if (X.led || X.clutch > 0) return; const float u = s.gt / s.gall, in = clampf(fminf(u, 1 - u) * 6, 0, 1), k = in * in * (3 - 2 * in), z = f.c.size; const Q Y = rotY(f.yaw); auto hand = [&](V3 p) { X.handL = f.pos + rot(Y, p * z); X.holdL = k; };
	switch (s.gesture) {
	case GE_STRAP: hand(v3(.10f, 1.30f + .03f * sinf(s.gt * 14), -.20f)); X.nod = .35f * k; X.roll = -.06f * k; break;
	case GE_CROSS: { static const V3 way[4] = {{0, 1.63f, -.17f}, {0, 1.08f, -.24f}, {-.17f, 1.40f, -.20f}, {.17f, 1.40f, -.20f}}; const float q = clampf((u - .12f) / .76f, 0, .999f) * 4; const int i = (int)q; const float v = clampf((q - i) * 2.2f, 0, 1); hand(lerp(way[i ? i - 1 : 0], way[i], v)); X.nod = .4f * k; break; }
	case GE_LOOK: { const int p = partnerOf(f.id); if (p < 0) { s.gesture = GE_NONE; break; } const V3 d = fighters[p].pos - f.pos; X.look = -clampf(wrap(atan2f(d.x, d.z) - atan2f(facing(f).x, facing(f).z)), -1.1f, 1.1f) * -k; X.nod = u > .5f && u < .75f ? .25f : 0; break; }
	case GE_WAVE: hand(v3(-.34f + .12f * sinf(s.gt * 10), 1.92f, -.10f)); X.look = .8f * k; X.nod = -.25f * k; break;
	case GE_STAMP: X.paces = fmaxf(X.paces, .5f * k); break;
	case GE_COAT: hand(v3(-.05f, 1.22f, -.19f)); X.nod = .25f * k; break;             /* what he carries there is still there */
	}
}
static void live(float dt) {
	G.quiet -= dt; G.talk -= dt; G.hurt -= dt; G.last -= dt; G.call -= dt; if (G.half >= 0 && (G.halfT -= dt) <= 0) G.half = -1;
	int who[MAXF], n = 0;
	for (auto &f : fighters) {
		Soul &s = souls[f.id]; if (s.k < 0) continue; Kin &k = kins[s.k];
		if (k.fate == KF_HERE && (f.state == DOWN || (heartSpared && heartSpared(f.id)))) k.fate = KF_HOME;      /* he is gone, and nobody has killed him */
		if (f.state != ALIVE || k.fate == KF_HOME) { s.act = DO_NOTHING; continue; }
		const bool free_ = idle(f);
		/* came for somebody */
		if (s.avengeT > 0 && minds[f.id].enter <= 0) {
			const Fighter *D = targetOf(f); if (s.avengeT > 1 && D && mindDist(f, *D) < 6.5f && f.fallen <= 0) {
				const char *t = tradeAt(G.who[1]); const bool her = G.who[0] - 1 >= KIN_MEN && G.who[0] - 1 < KIN_MEN + KIN_WOMEN, spoons = t && !strcmp(t, "spoon maker"); s.avengeT = 1;
				if (her) speak(f.id, "You killed my sister. You don't remember.", NULL); else if (k.woman) speak(f.id, spoons ? "You killed my husband. He made spoons." : "You killed my husband. You don't remember.", spoons ? "k26" : NULL); else speak(f.id, "You killed my brother. You don't remember.", k.voice == KV_MAN3 ? "k25" : NULL);
			} else if (s.avengeT <= 1 && shouts[f.id].t <= 0) { s.avengeT = 0; const char *n = nameAt(G.who[0] - 1); snprintf(s.call, sizeof s.call, "%s. %s", n ? n : "", kinPlaces[G.who[2] < KIN_PLACES ? G.who[2] : 0].text); speak(f.id, s.call, NULL, .6f); }
		}
		/* he bleeds, and it will not be long */
		if (!s.said && f.blood < .16f && f.blood > .02f && (f.arms + f.legs < 4 || f.status[ST_BLEED] > 0) && f.begging <= 0 && !(heartKneels && heartKneels(f.id))) { s.said = true; if (G.last <= 0 && chance() < .5f && line(f.id, KW_LAST)) { kinCount.last++; G.last = 16; } else s.said = true; }
		if (!free_) { s.gesture = GE_NONE; s.gwait = fmaxf(s.gwait, .8f); continue; }
		gesture(f, s, dt); if (shouts[f.id].t <= 0 && s.avengeT <= 0) who[n++] = f.id;
		/* two who belong together drift towards each other while they wait */
		if (const int p = partnerOf(f.id); p >= 0) if (const Fighter *D = targetOf(f)) { const V3 a = f.pos - D->pos, b = fighters[p].pos - D->pos; if (flat(fighters[p].pos - f.pos) > 1.8f) minds[f.id].turn = a.z * b.x - a.x * b.z > 0 ? 1 : -1; }
	}
	if (G.talk <= 0 && G.quiet <= 0 && n) { const int id = who[upTo(n)], p = partnerOf(id); G.talk = line(id, KW_BEFORE, p >= 0 ? souls[p].k : -1) ? 18 + 15 * chance() : 1.5f; }
}
void kinStep(float dt) {
	if (!G.on) { G.seen = eventN; return; }
	while (const Event *e = eventNext(G.seen)) switch (e->type) {
	case E_KILL: if (e->whom >= 0) died(*e); break;
	case E_HIT: if (e->whom >= 0 && kinOf(e->whom) && fighters[e->whom].state == ALIVE) {
		const Fighter &f = fighters[e->whom]; if (const int p = partnerOf(f.id); p >= 0 && G.call <= 0 && idle(fighters[p]) && chance() < .4f) { static const char *const more[] = {"", " Get back!", " Mind yourself!", " I'm coming!"}; G.call = 14; callOut(p, *kinOf(f.id), more[upTo(4)]); }
		if (G.hurt <= 0 && e->power > 1.2f && f.blood > .25f && f.arms + f.legs == 4 && chance() < .3f && line(f.id, KW_HURT, -1, e->n)) G.hurt = 17 + 8 * chance(); } break;
	}
	if (wait_.on) { wait_.t += dt; if (corpse(wait_.body, wait_.serial)) wait_.at = bodies[wait_.body].pos; if (wait_.t > .35f && !danger()) { wait_.on = false; moment(); } else if (wait_.t > 2.4f) wait_.on = false; }
	live(dt); 
}
