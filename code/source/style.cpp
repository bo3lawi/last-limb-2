/* Rank, combo, favour, deeds and the presents of the stands, see style.h. Everything is read from the events of the fight, once a frame. */
#include "rules.h"
#include "fx.h"
#include "finisher.h"
#include "style.h"

const char *const rankNames[RANKS] = {"Dull", "Fair", "Bold", "Brutal", "Butcher"};
const Deed deeds[DEEDS] = {
	{"Down", 10, false, 0}, {"Off with his head", 40, true, SAY_DECAPITATED}, {"In two halves", 45, true, SAY_CUT_IN_HALF}, {"Skewered", 35, true, SAY_IMPALED}, {"Skull cracker", 35, true, SAY_BRUTAL}, {"Harmless", 40, true, SAY_DISMEMBERED}, {"No leg to stand on", 25, true, SAY_LEGLESS},
	{"Double kill", 60, true, SAY_DOUBLE_KILL}, {"Triple kill", 120, true, SAY_TRIPLE_KILL}, {"Massacre", 200, true, SAY_MASSACRE}, {"Two with one cut", 100, true, SAY_CLEAN_CUT}, {"First blood", 15, true, 0},
	{"Textbook riposte", 40, true, 0}, {"Heavy hand", 35, true, SAY_BRUTAL}, {"From behind", 10, true, 0}, {"Hit and run", 30, true, 0}, {"Dance of death", 50, true, 0}, {"No mercy", 20, true, 0}, {"Last breath", 70, true, 0}, {"Single handed", 60, true, 0}, {"On your knees", 80, true, 0}, {"While he is down", 15, true, 0},
	{"Parry", 12, false, 0}, {"Wall of steel", 60, true, SAY_PERFECT_PARRY}, {"Perfect dodge", 20, false, 0}, {"Blades clash", 10, false, 0},
	{"Special delivery", 50, true, 0}, {"Knife to meet you", 40, true, 0}, {"Buried the hatchet", 50, true, 0}, {"Long shot", 80, true, 0}, {"Return to sender", 100, true, 0}, {"Swatted", 15, true, 0}, {"Wrong hand", 120, true, SAY_BRUTAL}, {"Best foot forward", 120, true, SAY_BRUTAL}, {"Heads up", 120, true, SAY_BRUTAL}, {"Rock solid", 40, true, 0}, {"Last round", 50, true, 0}, {"Fire in the hole", 40, true, 0}, {"Crowd pleaser", 150, true, SAY_MASSACRE}, {"Fresh fish", 150, true, SAY_CROWD_LOVES}, {"Frisbee", 90, true, 0},
	{"That was his", 60, true, 0}, {"Butterfingers", 30, true, SAY_DISARMED}, {"Shield breaker", 30, true, 0}, {"Tin opener", 40, true, 0}, {"Hat off", 15, false, 0},
	{"This way down", 80, true, 0}, {"Sharp landing", 70, true, 0}, {"Well done", 40, true, 0}, {"Mind the blade", 70, true, 0}, {"Slow goodbye", 40, true, 0}, {"Bled dry", 20, true, 0}, {"Ice breaker", 60, true, 0},
	{"Bowling", 80, true, 0}, {"Boot to the face", 60, true, 0}, {"Door in the face", 60, true, 0}, {"Bare hands", 70, true, 0}, {"Friendly fire", 60, true, 0},
	{"Finisher", 40, false, 0}, {"Rampage", 120, true, SAY_BUTCHER}, {"Untouchable", 100, true, SAY_UNTOUCHABLE}, {"Ghost", 200, true, SAY_FLAWLESS}, {"Piece by piece", 90, true, SAY_DISMEMBERED}, {"Master of arms", 100, true, 0}, {"Ten in a row", 50, true, 0}, {"Unstoppable", 120, true, SAY_CROWD_LOVES}, {"Legend", 250, true, SAY_CROWD_MORE},
	{"Side by side", 50, true, 0}, {"Got your back", 50, true, 0}, {"Thank you", 10, false, 0},
};
Style styles[2]; CrowdRules crowdRules;

/* what has been done to everybody lately, times in game.clock */
static struct Victim {
	int limbs, plates, weapon, thrown, why; float thrownT, whyT, kickT, flyT, bashT, throwPower; s8 kicker; bool returned, hot; V3 kickAt; s8 hitBy[2]; float hitT[2], own;
} vic[MAXF];
static struct Hand {                                          /* and by each of the players */
	float killT, parryT, dodgeT, moveT, retT, bombT, idle, hurtT; int part, multi, parries, clean, swing, cutSwing, cutKills, bombKills, retW, weapons; u8 recent[8]; int recentN; bool first; float wall; } hand[2];
static Victim whole() { Victim v = {}; v.kicker = -1; v.kickT = v.flyT = v.bashT = v.thrownT = v.whyT = v.hitT[0] = v.hitT[1] = -9; return v; }
static u32 seen; static float giftT, tomatoT; static int fishes;
void styleReset(int slot) {
	for (int i = 0; i < 2; i++) if (slot < 0 || slot == i) { styles[i] = Style(); Style &s = styles[i]; s = {}; s.favour = .5f; s.last = -1; furies[i] = {}; hand[i] = {}; hand[i].killT = hand[i].parryT = hand[i].dodgeT = hand[i].retT = hand[i].bombT = -9; }
	if (slot < 0) { crowdRules = CrowdRules(); furyAllowed = shieldAllowed = true; giftT = 8; tomatoT = 6; for (auto &v : vic) v = whole(); seen = eventN; }
}
/* the same thing over and over bores them: 1 for something new, down to a quarter */
static float fresh(Hand &h, u8 what) {
	int n = 0; for (int i = 0; i < 8 && i < h.recentN; i++) n += h.recent[(h.recentN - 1 - i) % 8] == what;
	h.recent[h.recentN++ % 8] = what; return n >= 5 ? .25f : 1 - .16f * n;
}
void styleDeed(int slot, int d, int whom, float k) {
	if (slot < 0 || slot > 1 || d < 0 || d >= DEEDS || !fighters[slot].player) return;
	Style &s = styles[slot]; const float v = fresh(hand[slot], (u8)(100 + d)), p = deeds[d].points * v * k; const int got = (int)(p * (1 + .5f * s.rank) + .5f);
	s.points = fminf(RANK_TOP, s.points + p * .45f); s.favour = clampf(s.favour + p * .0006f, 0, 1); s.score += got; s.tricks++; s.count[d]++; if (deeds[d].show) { s.last = d; s.lastT = 0; }
	event(E_DEED, slot, whom, whom >= 0 ? fighters[whom].pos + v3(0, 1.5f, 0) : fighters[slot].pos + v3(0, 1.5f, 0), got, d);
}
static void combo(int slot) {
	Style &s = styles[slot]; s.combo++; s.comboT = 4.5f; if (s.combo > s.bestCombo) s.bestCombo = s.combo;
	if (s.combo == 10) styleDeed(slot, DD_COMBO10); else if (s.combo == 25) styleDeed(slot, DD_COMBO25); else if (s.combo == 50) styleDeed(slot, DD_COMBO50);
}
/* a player is hit: the stands hold it against him */
static void sting(int slot, float k) { Style &s = styles[slot]; Hand &h = hand[slot]; s.points = fmaxf(0, s.points - 55 * k); s.favour = fmaxf(0, s.favour - .035f * k); s.combo = 0; s.comboT = 0; h.clean = 0; h.multi = 0; h.hurtT = game.clock; }

static void killed(const Event &e) {
	Fighter &D = fighters[e.whom]; Victim &v = vic[e.whom]; const float now = e.t; const int how = e.n; if (D.player) return;
	int slot = e.who; if (slot < 0 && v.kicker >= 0 && now - fmaxf(v.kickT, v.flyT) < 3) slot = v.kicker;
	if (slot < 0) return;
	if (!fighters[slot].player) { /* they did it to each other: whoever stands best takes the credit */
		if (hostile(fighters[slot], D)) return;
		int best = -1; float d = 99; for (int i = 0; i < 2; i++) if (fighters[i].player && alive(i)) { float x = flat(fighters[i].pos - D.pos); if (x < d) { d = x; best = i; } }
		if (best >= 0) { styleDeed(best, DD_FRIENDLY, e.whom); furyAdd(best, .03f); }
		return;
	}
	Fighter &A = fighters[slot]; Hand &h = hand[slot]; const bool thrown = now - v.thrownT < .25f && v.thrown > 0, kicked = now - v.kickT < .15f && v.kicker == slot, bashed = now - v.bashT < .15f; const bool blow = how <= K_BY_LIMBS && !thrown && !kicked && !bashed;
	if (!h.first) { h.first = true; styleDeed(slot, DD_FIRST, e.whom); }
	styleDeed(slot, DD_KILL, e.whom);
	if (finishers[slot].on && finishers[slot].victim == e.whom) { furyAdd(slot, .05f); }
	else if (thrown) {
		const int w = v.thrown; int d = v.returned ? DD_RETURN : w == W_LIMB ? h.part >= THIGH_L ? DD_LEG_KILL : DD_ARM_KILL : w == W_HEAD ? h.part == SHIELD ? DD_SHIELD_THROW : DD_HEADS_UP : w == W_SHIELD ? DD_SHIELD_THROW : w == W_FISH ? DD_FISH : w == W_KNIFE ? DD_KNIFE : w == W_HATCHET ? DD_HATCHET : w == W_ROCK ? DD_ROCK : w == W_BOTTLE ? DD_BOTTLE : DD_THROWN;
		styleDeed(slot, d, e.whom); if (flat(A.pos - D.pos) > 6) styleDeed(slot, DD_LONG_SHOT, e.whom);
	} else if (kicked) styleDeed(slot, DD_BOOT, e.whom); else if (bashed) styleDeed(slot, DD_BASH, e.whom);
	else if (blow && (how != K_BY_BLOOD || now - v.hitT[slot] < 2) && (A.weapon == W_LIMB || A.weapon == W_HEAD || A.weapon == W_FISH || A.weapon == W_FIST)) { /* the funny ones */
		const int part = A.held >= 0 ? bodies[A.held].bone : 0; styleDeed(slot, A.weapon == W_LIMB ? part >= THIGH_L ? DD_LEG_KILL : DD_ARM_KILL : A.weapon == W_HEAD ? part == SHIELD ? DD_BASH : DD_HEADS_UP : A.weapon == W_FISH ? DD_FISH : DD_FISTS, e.whom);
	} else switch (how) {
	case K_BY_HEAD: styleDeed(slot, DD_HEAD, e.whom); break;
	case K_BY_HALF: styleDeed(slot, DD_HALF, e.whom); break;
	case K_BY_IMPALE: styleDeed(slot, DD_IMPALE, e.whom); break;
	case K_BY_CRUSH: styleDeed(slot, DD_CRUSH, e.whom); break;
	case K_BY_LIMBS: if (D.arms == 0) styleDeed(slot, DD_ARMLESS, e.whom); else if (D.legs < 2) styleDeed(slot, DD_LEGLESS, e.whom); break;
	case K_BY_FIRE: styleDeed(slot, DD_FIRE, e.whom); break;
	case K_BY_POISON: styleDeed(slot, DD_POISON, e.whom); break;
	case K_BY_BLOOD: if (now - v.hitT[slot] > .3f) styleDeed(slot, DD_BLED, e.whom); break;
	case K_BY_FALL: styleDeed(slot, DD_PIT, e.whom); break;
	case K_BY_SPIKES: styleDeed(slot, DD_SPIKES, e.whom); break;
	case K_BY_OTHER: if (v.hot) styleDeed(slot, DD_BLADE, e.whom); break;
	case K_BY_BLAST: if (h.bombT < now - .3f) { h.bombKills = 0; styleDeed(slot, DD_BOMB, e.whom); } h.bombT = now; if (++h.bombKills == 3) styleDeed(slot, DD_BOMB_MANY, e.whom); break;
	}
	if (D.status[ST_SLOW] > 0 && how <= K_BY_LIMBS) styleDeed(slot, DD_ICE, e.whom);
	if (blow && !finishers[slot].on) {
		if (now - v.whyT < .1f) switch (v.why) { case C_RIPOSTE: styleDeed(slot, DD_RIPOSTE, e.whom); break; case C_CHARGED: styleDeed(slot, DD_CHARGED, e.whom); break; case C_BACK: styleDeed(slot, DD_BACK, e.whom); break; case C_RUNNING: styleDeed(slot, DD_RUNNING, e.whom); break; case C_FALLEN: styleDeed(slot, DD_DOWN, e.whom); break; }
		if (now - h.dodgeT < 1.6f) styleDeed(slot, DD_DANCE, e.whom);
		if (h.cutSwing != h.swing) { h.cutSwing = h.swing; h.cutKills = 0; } if (++h.cutKills == 2) styleDeed(slot, DD_ONE_CUT, e.whom);
		if (v.own > 0 && A.weapon == (int)v.own - 1 && A.weapon != A.kit.weapon) styleDeed(slot, DD_OWN_WEAPON, e.whom);
	}
	if (D.begging > 0) { styleDeed(slot, DD_NO_MERCY, e.whom); styles[slot].favour = fmaxf(0, styles[slot].favour - .02f); }
	if (A.blood < .15f) styleDeed(slot, DD_LAST_BREATH, e.whom);
	if (A.arms == 1) styleDeed(slot, DD_ONE_ARM, e.whom);
	if (A.legs < 2) styleDeed(slot, DD_KNEES, e.whom);
	if (v.limbs >= 3) styleDeed(slot, DD_PIECES, e.whom);
	if (game.coop) { const int o = 1 - slot; if (now - v.hitT[o] < 1.2f && v.hitT[o] > 0) styleDeed(slot, DD_TOGETHER, e.whom); else if (D.target == o && alive(o) && flat(fighters[o].pos - D.pos) < 2.2f && fighters[o].blood < .5f) styleDeed(slot, DD_SAVED, e.whom); }
	/* several in a row */
	h.multi = now - h.killT < 1.7f ? h.multi + 1 : 1; h.killT = now; if (h.multi == 2) styleDeed(slot, DD_DOUBLE, e.whom); else if (h.multi == 3) styleDeed(slot, DD_TRIPLE, e.whom); else if (h.multi == 4) styleDeed(slot, DD_MASSACRE, e.whom);
	h.clean++; if (h.clean == 6) styleDeed(slot, DD_UNTOUCHED, e.whom); else if (h.clean == 15) styleDeed(slot, DD_GHOST, e.whom);
	const int w = thrown ? v.thrown : A.weapon; const int bit = 1 << (w % 31); if (!(h.weapons & bit)) { h.weapons |= bit; if (__builtin_popcount(h.weapons) == 4) { styleDeed(slot, DD_MASTER, e.whom); h.weapons = 0; } }
	furyAdd(slot, .035f + (h.multi > 1 ? .02f : 0)); if (furies[slot].on) { Fury &f = furies[slot]; f.left = fminf(f.all, f.left + .45f); if (++f.kills == 4) styleDeed(slot, DD_RAMPAGE, e.whom); }
}
static void read(const Event &e) {
	const int a = e.who, b = e.whom; const bool pa = a >= 0 && a < 2 && fighters[a].player, pb = b >= 0 && b < 2 && fighters[b].player; const float now = e.t; Victim none, &v = b >= 0 ? vic[b] : none; Hand noHand, &h = pa ? hand[a] : noHand;
	if (pa) h.idle = 0;
	switch (e.type) {
	case E_SPAWN: vic[a] = whole(); vic[a].own = fighters[a].weapon + 1; break;
	case E_SWING: if (pa) h.swing++; break;
	case E_CRIT: v.why = e.n; v.whyT = now; break;
	case E_THROW: if (pa) { h.part = 0; for (auto &t : items) if (t.mode == IT_FLIES && t.by == a && t.part >= 0) h.part = bodies[t.part].bone; } break;
	case E_THROWN: v.thrown = e.n; v.thrownT = now; v.returned = pa && now - h.retT < 2 && h.retW == e.n; if (v.returned && alive(b)) styleDeed(a, DD_RETURN, b); break;
	case E_HIT:
		if (pb) sting(b, clampf(e.power * .12f, .3f, 1.2f));
		if (pa && b >= 0 && !pb) {
			const Fighter &A = fighters[a]; v.hitT[a] = now; if (e.power < 2.5f || A.rush > .95f) break;
			const int way = fabsf(e.dir.y) > .7f ? 2 : dot(e.dir, rightOf(A)) > 0 ? 1 : 0; const float f = fresh(h, (u8)(way + 3 * (e.n <= HEAD ? 0 : e.n <= FARM_R ? 1 : 2) + 9 * (A.weapon % 9))); styles[a].points = fminf(RANK_TOP, styles[a].points + 5 * f); styles[a].score += 2; combo(a); furyAdd(a, .014f);
		}
		break;
	case E_KICK: case E_BASH:
		if (pb) sting(b, .4f);
		if (b >= 0) { (e.type == E_KICK ? v.kickT : v.bashT) = now; v.kicker = pa ? a : -1; v.kickAt = fighters[b].pos; if (pa) { styles[a].points = fminf(RANK_TOP, styles[a].points + 6 * fresh(h, e.type == E_KICK ? 90 : 91)); furyAdd(a, .008f); } }
		break;
	case E_LIMB: v.limbs++; if (pa) furyAdd(a, .02f); break;
	case E_ARMOR: if (pa && b >= 0) { if (e.n == A_HELM) styleDeed(a, DD_HAT, b); if (++v.plates == 3) styleDeed(a, DD_NAKED, b); } break;
	case E_SHIELD_OFF: if (pa) styleDeed(a, DD_SHIELD, b); break;
	case E_DISARM: if (pa && !pb) styleDeed(a, DD_DISARM, b); if (pb) sting(b, .5f); break;
	case E_PARRY: if (pb) { Hand &g = hand[b]; g.parries = now - g.parryT < 6 ? g.parries + 1 : 1; g.parryT = now; g.idle = 0; styleDeed(b, g.parries == 3 ? DD_PARRIES : DD_PARRY, a); furyAdd(b, .05f); } break;
	case E_CLASH: if (pa) styleDeed(a, DD_CLASH, b); break;
	case E_GUARD: if (pb) sting(b, .6f); else if (pa) furyAdd(a, .02f); break;
	case E_PERFECT: if (pa) { h.dodgeT = now; styleDeed(a, DD_PERFECT, b); furyAdd(a, .05f); } break;
	case E_DEFLECT: if (pa) { styleDeed(a, DD_SWAT, b); furyAdd(a, .02f); } break;
	case E_RETURN: if (pa) { h.retT = now; h.retW = e.n; } break;
	case E_HAZARD: v.hot = e.n == HZ_BLADE; if (pb) sting(b, .7f); break;
	case E_KNOCK: { /* somebody who flies takes another one along */
		if (pb) { sting(b, .6f); break; } if (pa) { v.flyT = now; v.kicker = a; } else if (a < 0 && b >= 0) break;
		break; }
	case E_FINISHED: if (pa) { const FinishType &T = finishTypes[e.n]; styleDeed(a, DD_FINISH, b, T.points / 60.f * (styles[a].count[DD_FINISH] < 1 ? 1.5f : 1)); furyAdd(a, .06f); } break;
	case E_KILL: if (b >= 0) killed(e); break;
	default: break;
	}
}
/* a man who was kicked or thrown runs others over */
static void bowling() {
	for (auto &V : fighters) {
		if (V.state == DOWN || V.player) continue;
		Victim &v = vic[V.id]; const float age = game.clock - fmaxf(v.kickT, v.flyT); if (v.kicker < 0 || age > .7f || age < .04f) continue;
		const V3 go = V.fallen > 0 && has(V.c, PELVIS) ? bodies[V.c.body[PELVIS]].v : V.push + V.vel; if (flat(go) < 2.2f) continue;
		for (auto &o : fighters) {
			if (o.id == V.id || o.state != ALIVE || o.player || hostile(o, V) || o.fallen > 0 || o.safe > 0 || o.busy > 0) continue;
			V3 d = o.pos - V.pos; d.y = 0; if (len(d) > .75f * (o.c.size + V.c.size) * .5f || dot(norm(d), norm(v3(go.x, 0, go.z))) < .3f) continue;
			const int by = v.kicker; knockDown(o, norm(d) * 2.4f + v3(0, 1, 0), 1.1f, by); wound(o, .06f, by, K_BY_CRUSH); play(S_BONK, .9f, .8f); vic[o.id].kicker = by; vic[o.id].kickT = game.clock; if (by >= 0) { styleDeed(by, DD_BOWLING, o.id); furyAdd(by, .03f); }
			V.push *= .5f;
		}
	}
}

/* ------------------------------------------------------------------ the stands give and take */
void crowdThrow(int w, V3 to) {
	float a = rnd() * 6.283f; V3 from = placeMid + v3(sinf(a), 0, cosf(a)) * (placeR * .92f); from = placeClamp(from, .4f); from.y = 3.4f; const float T = .95f; V3 v = (v3(to.x, .2f, to.z) - from) * (1 / T) + v3(0, 4.9f * T, 0);
	if (w == W_TOMATO) { /* that one is meant to hit */
		int s = -1; float d = 9; for (int i = 0; i < 2; i++) if (fighters[i].player && alive(i)) { float x = flat(fighters[i].pos - to); if (x < d) { d = x; s = i; } }
		if (s < 0) return;
		Fighter &D = fighters[s]; itemPelt(w, from, aimThrow(from, D.pos + v3(rnd2() * .25f, 1.35f, rnd2() * .25f), D.vel, 11, 9.8f));
	} else { int i = itemNew(w, from, rotY(rnd() * 6), v, v3(rnd2(), rnd2(), rnd2()) * 5); if (i < 0) return; if (w == W_KNIFE || w == W_HATCHET || w == W_BOMB) items[i].count = w == W_KNIFE ? 4 : 2; }
	play(S_WHOOSH, .4f, 1.2f); event(E_GIFT, -1, -1, to, w == W_TOMATO ? -1 : 1, w);
}
static void crowd(float dt) {
	if (game.mode != G_OPEN || game.state != R_FIGHT) return;
	for (int s = 0; s < 2; s++) {
		const Fighter &A = fighters[s]; if (!A.player || A.state != ALIVE) continue;
		const float f = styles[s].favour; V3 near = placeClamp(A.pos + facing(A) * 1.6f + rightOf(A) * (rnd2() * 1.3f), .5f); if (placeHazard(near, .4f) >= 0) near = A.pos;
		if (f > .68f && crowdRules.gifts) {
			if ((giftT -= dt * (.6f + f)) > 0) continue;
			giftT = crowdRules.every * (.8f + .5f * rnd()); int w; const float r = rnd();
			if (A.blood < .35f && r < .75f) w = r < .4f ? W_POTION : W_MEAT;
			else if (A.blood < .75f && r < .7f) { static const u8 food[4] = {W_BREAD, W_APPLE, W_MEAT, W_BREAD}; w = food[rand() % 4]; }
			else { static const u8 things[16] = {W_GREAT, W_HALBERD, W_HAMMER, W_SCIMITAR, W_FALX, W_AXE, W_KNIFE, W_HATCHET, W_BOMB, W_BOMB, W_FISH, W_COINS, W_PAN, W_ROSE, W_SICKLES, W_COINS}; w = things[rand() % 16]; if (w == W_FISH && fishes++ % 2) w = W_SCYTHE; }
			crowdThrow(w, near); if (f > .9f && rnd() < .4f) crowdThrow(W_ROSE, placeClamp(A.pos + v3(rnd2(), 0, rnd2()) * 2, .5f)); play(S_CHEER, .5f, 1.1f);
		} else if (f < .2f && crowdRules.tomatoes && crowdSize() > 0) { if ((tomatoT -= dt) <= 0) { tomatoT = 5 + rnd() * 5; crowdThrow(W_TOMATO, A.pos); } }
	}
}
/* goods are taken by walking over them */
static void goods() {
	for (int i = 0; i < MAXITEM; i++) {
		Item &t = items[i]; if (t.mode != IT_LIES || !(weapons[t.weapon].flags & WF_GOOD)) continue;
		if (t.age > 25) { itemFree(i); continue; } if (t.age < .7f) continue;
		const V3 p = itemPlace(i);
		for (int s = 0; s < 2; s++) {
			Fighter &A = fighters[s]; if (!A.player || !upright(A) || flat(p - A.pos) > .75f) continue;
			const int w = t.weapon; const float food = w == W_BREAD ? .18f : w == W_APPLE ? .12f : w == W_MEAT ? .32f : w == W_POTION ? .45f : w == W_TOMATO ? .06f : 0; float power = food;
			if (food > 0 && A.blood > .97f && w != W_POTION) continue;
			if (food > 0) { heal(A, food * A.mods.health); fx(P_HOLY, 10, A.pos + v3(0, 1, 0), v3(0, .6f, 0), .8f, .8f); }
			if (w == W_POTION) { A.stamina = 1; clearStatus(A); furyAdd(s, .15f); say(A, "POTION", SAY_GOOD); } else if (w == W_ROSE) { styles[s].favour = fminf(1, styles[s].favour + .12f); furyAdd(s, .06f); power = 1; } else if (w == W_COINS) { power = 15 + rand() % 26; say(A, "GOLD", SAY_GOOD); } else say(A, "TASTY", SAY_GOOD);
			play(S_CLANG, w == W_COINS ? .5f : .2f, w == W_COINS ? 2.2f : 1.5f); buzz(A, .08f); styleDeed(s, DD_GIFT); event(E_GOOD, s, -1, p, power, w); itemFree(i); break;
		}
	}
}

void styleStep(float dt) {
	while (const Event *e = eventNext(seen)) { Event c = *e; read(c); }
	if (game.mode == G_OPEN) bowling();
	const bool fight = game.state == R_FIGHT && crowdSize() > 0;
	for (int i = 0; i < 2; i++) {
		Style &s = styles[i]; Hand &h = hand[i]; const Fighter &A = fighters[i]; if (!A.player) continue;
		s.lastT += dt; if (fight) h.idle += dt; if (s.combo && fight && (s.comboT -= dt) <= 0) { s.combo = 0; s.comboT = 0; }
		/* it falls by itself, the higher the faster; between the waves everybody rests */
		const float fall = (3.5f + 4.2f * s.points / 100) * (h.idle > 5 ? 2.2f : 1) * (finishers[i].on || furies[i].on ? .3f : 1); if (fight) s.points = fmaxf(0, s.points - fall * dt);
		int r = s.rank; while (r < RANK_S && s.points >= (r + 1) * 100) r++; while (r > 0 && s.points < r * 100 - 22) r--;
		if (r != s.rank) { event(E_RANK, i, -1, A.pos + v3(0, 2, 0), r > s.rank ? 1 : -1, r); s.rank = r; if (r > s.bestRank) s.bestRank = r; }
		s.meter = clampf(s.points / 100 - s.rank, 0, 1);
		static const float want[RANKS] = {.12f, .36f, .56f, .78f, 1}; if (fight) s.favour += clampf(want[s.rank] + .15f * s.meter - s.favour, -1, 1) * dt * .06f * (h.idle > 8 ? 2 : 1);
		s.favour = clampf(s.favour, 0, 1);
	}
	if (game.coop && fighters[0].player && fighters[1].player) { float f = (styles[0].favour + styles[1].favour) * .5f; styles[0].favour = styles[1].favour = f; }
	crowd(dt); goods();
}
