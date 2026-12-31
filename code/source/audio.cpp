/* Events of the fight become things to hear and to feel. See audio.h; the sounds themselves are in sound.h. */
#include "audio.h"
#include "arena.h"
#include "dress.h"
#include "fight.h"
#include "finisher.h"
#include "heart.h"
#include "input.h"
#include "items.h"
#include "mind.h"
#include "place.h"
#include "profile.h"
#include "sound.h"
#include "style.h"
#include <initializer_list>
#include <string.h>

static int in(int v, int n) { return v < 0 ? 0 : v >= n ? n - 1 : v; }              /* a safe place in a list of n */

/* ------------------------------------------------------------------ motors */
static const u8 R_TAP[] = {5, 0}, R_HIT[] = {9, 0}, R_CUT[] = {14, 0}, R_BLOCK[] = {7, 0}, R_PARRY[] = {5, 5, 16, 0}, R_CLASH[] = {8, 4, 8, 4, 12, 0}, R_LIMB[] = {10, 6, 14, 0}, R_KILL[] = {10, 6, 10, 6, 24, 0},
	R_FLESH[] = {18, 0}, R_PLATE[] = {5, 3, 5, 3, 3, 0}, R_MAIL[] = {3, 2, 3, 2, 3, 2, 3, 0}, R_BONES[] = {4, 4, 9, 0}, R_WOOD[] = {13, 0}, R_GRAZE[] = {3, 0},
	R_HURT[] = {24, 0}, R_BAD[] = {34, 0}, R_GUARD[] = {12, 5, 12, 5, 12, 0}, R_WARN[] = {6, 7, 6, 0}, R_SET[] = {5, 6, 5, 0}, R_HEART[] = {5, 12, 5, 0}, R_BOOM[] = {40, 0}, R_DEAD[] = {60, 14, 24, 14, 12, 0}, R_DODGE[] = {4, 0}, R_PERFECT[] = {4, 4, 4, 4, 14, 0};
static struct { const u8 *p; int rank; float t; } motor[2];
void rumble(int slot, const u8 *p, int rank) {
	if (slot < 0 || slot > 1 || !p || (motor[slot].p && motor[slot].rank > rank)) return;
	motor[slot] = {p, rank, 0};
}
static void motors(float dt) {
	for (int s = 0; s < 2; s++) {
		auto &m = motor[s]; const Fighter &f = fighters[s]; if (!m.p) continue;
		if (!f.player || f.pad < 0 || !profile.set.rumble) { m.p = NULL; continue; }
		if (m.t <= 0) inputRumble(f.pad, *m.p * .01f);
		m.t += dt; if (m.t < *m.p * .01f) continue;
		m.t -= *m.p * .01f; if (!*++m.p) { m.p = NULL; continue; }                 /* now a pause, or the end */
		m.t -= *m.p * .01f; if (!*++m.p) m.p = NULL;                               /* t below 0: still quiet */
	}
}

/* ------------------------------------------------------------------ who speaks */
static bool quiet_, again;                       /* again: this is only the replay */
/* one voice for as long as somebody lives. The solids of a new man have new numbers */
static struct Man { u16 serial; float pitch; Throat throat; float tired, said; u8 maimed; float pain, gap, had; u8 words; } men[MAXF];   /* maimed: 1 a limb is off, 2 something is broken; pain: seconds since then; gap: until the next cry; had: his blood then; words: how often he has said something about it */
static Man &man(int who) {
	Man &m = men[who]; const Fighter &f = fighters[who]; int b = f.c.body[PELVIS]; if (b < 0) b = f.c.body[CHEST];
	if (b < 0 || !bodies[b].used || bodies[b].serial == m.serial) return m;
	m.serial = bodies[b].serial; m.tired = m.said = 0; m.maimed = 0; m.throat = (Throat)throatOf(f); m.pitch = pitchOf(f);      /* the same voice that shouts his lines (tricks.cpp) */
	if (m.throat == TH_MAN && f.name) { if (strstr(f.name, "Jester")) m.throat = TH_JESTER; else if (strstr(f.name, "King")) m.throat = TH_KING; if (m.throat != TH_MAN) m.pitch = clampf(1.12f / f.c.size, .85f, 1.15f); }
	if (f.player && m.throat == TH_MAN) m.pitch = who ? .98f : 1.14f;
	return m;
}
static bool bones(int who) { return who >= 0 && fighters[who].c.set == SET_SKELETON; }
/* who can scream in pain: not bones, not stone, not the dead who walk */
static bool lungs(int who) { const Fighter &f = fighters[who]; return !bones(who) && !(f.mods.flags & MF_BLOODLESS) && !(f.type && (f.type->tribe == TR_DEAD || f.type->look.head == HEAD_GHOUL)); }
static V3 mouth(int who) { const Fighter &f = fighters[who]; int h = f.c.body[HEAD]; return h >= 0 && bodies[h].used ? bodies[h].pos : f.pos + v3(0, 1.5f, 0); }
static void shout(int who, Voice v, float rest = 0) {
	if (who < 0) return;
	Man &m = man(who); if (m.said > 0 && rest > 0) return;
	if (!again && !has(fighters[who].c, HEAD)) return;
	if (m.maimed && (v == V_TAUNT || v == V_LAUGH) && m.throat != TH_JESTER) return;     /* nobody jokes with an arm off */
	if (v == V_SCREAM && !bones(who) && !lungs(who)) v = V_HIT;
	m.said = rest; voice(m.pitch, v, mouth(who), who, m.throat);
}

/* ------------------------------------------------------------------ pain that does not stop
 * Whoever has lost an arm or a leg screams, and goes on: first in long cries, then sobbing and groaning, at last hardly gasping, as his blood runs out.
 * It ends in the same picture in which he dies, loses his head or the fight is over. Only the nearest few are heard, below the warnings (sound.cpp) */
enum { MOANERS = 3 };
static void maim(int who, int how) { if (who < 0 || again || fighters[who].state != ALIVE || !lungs(who)) return; Man &m = man(who); if (how == 2 && m.maimed) return; m.maimed = how; m.words = 0; m.pain = 0; m.gap = .1f + .3f * rnd(); m.had = 0; }
static void hush(int who) { if (who < 0 || again) return; man(who).maimed = 0; voiceStop(who, .012f); }
static void agony(float dt) {
	int near[MOANERS], n = 0; float far[MOANERS];
	for (auto &f : fighters) {
		Man &m = men[f.id]; if (!m.maimed) continue;
		if (f.state != ALIVE || game.state != R_FIGHT || !has(f.c, HEAD) || !has(f.c, CHEST) || man(f.id).maimed == 0) { if (m.maimed) hush(f.id); continue; }
		if (m.had <= 0) m.had = fmaxf(f.blood, .35f);
		m.pain += dt; const bool hard = f.player || (f.type && f.type->flags & FB_BOSS);      /* a player and the great names pull themselves together: they still have a fight to talk through */
		if (m.pain > (m.maimed == 2 ? 6 : hard ? 7 : 60)) { m.maimed = 0; continue; }
		float d = 99; for (int s = 0; s < 2; s++) if (fighters[s].player) d = fminf(d, len(f.pos - fighters[s].pos));
		int k = n; if (n < MOANERS) n++; else { k = 0; for (int i = 1; i < MOANERS; i++) if (far[i] > far[k]) k = i; if (far[k] <= d) continue; }
		near[k] = f.id; far[k] = d;
	}
	for (int i = 0; i < n; i++) {
		const int who = near[i]; Man &m = men[who]; const Fighter &f = fighters[who]; if (voiceBusy(who) || (m.gap -= dt) > 0) continue;
		const float s = (m.maimed == 2 ? .5f : 1) * clampf(f.blood / m.had, 0, 1) * clampf(1.1f - m.pain / 45, .2f, 1), r = rnd();     /* what is left in him */
		Voice v = s > .55f ? r < .75f ? V_AGONY : V_SOB : s > .24f ? r < .15f ? V_AGONY : r < .85f ? V_SOB : V_WEAK : r < .2f ? V_SOB : V_WEAK;
		if (m.maimed == 1 && m.pain > 2.5f && m.words < 2 && s > .3f && rnd() < .14f) { m.words++; v = f.arms == 0 ? V_ARMLESS : f.arms < 2 && (f.legs == 2 || rnd() < .5f) ? V_MY_ARM : f.legs < 2 ? V_MY_LEG : V_PLEASE; }     /* now and then he finds words */
		voice(m.pitch, v, mouth(who), who, m.throat, (.72f + .28f * s) * (n > 1 ? .8f : 1)); m.gap = (s > .55f ? .25f + 1.1f * rnd() : s > .24f ? .6f + 1.7f * rnd() : 1 + 2.4f * rnd()) * (n > 1 ? 1.35f : 1);
	}
}

/* ------------------------------------------------------------------ the stands and the announcer */
void audioCalm(bool on) { quiet_ = on; }
static float loud_ = 1, bored, lastDeed;
static void at(Snd s, V3 p, float vol, float pitch = 1) { playAt(s, p, vol * loud_, pitch); }
/* two robbers on a log are no stands, and the few at court are heard as a few */
static bool crowded() { return arena.seats >= 4; }
static void stands(Snd s, float vol, float pitch = 1) { if (crowded()) play(s, vol * loud_ * (arena.seats < 20 ? .4f : arena.seats < 90 ? .85f : 1), pitch); if (s != S_BOO) bored = 0; }
/* a line for something somebody did: not too often, and never over something more important */
static bool styled;                              /* the deeds of style.h come: they say it better */
static void deed(Line l, float often = 1) { if (again || quiet_ || styled || lastDeed > 0 || rnd() > often) return; lastDeed = 5; announce(l, 0); }

/* ------------------------------------------------------------------ steel, wood, flesh */
static struct { s8 whom; u8 weapon; float t; } flew;                                /* what a thrown thing is that hits right now */
static int weaponOf(const Event &e) { return flew.t == e.t && flew.whom == e.whom ? flew.weapon : e.who >= 0 ? fighters[e.who].weapon : W_FIST; }
static bool wooden(int w) { return w == W_CLUB || w == W_TORCH || w == W_BOW || w == W_LIMB || w == W_HEAD || w == W_FIST || w == W_SHIELD; }
static float strength(float power, float low = .35f) { return clampf(low + power * .045f, low, 1.15f); }
static void meet(const Event &e) { /* blade on blade */
	int a = weaponOf(e), b = e.whom >= 0 ? fighters[e.whom].weapon : W_SWORD; float v = strength(e.power, .4f);
	if (a == W_FIST || b == W_FIST) { at(a == b ? S_PUNCH : S_PUNCH_PLATE, e.at, v * .8f); return; }
	if (wooden(a) || wooden(b)) { at(S_WOOD, e.at, v); if (wooden(a) && wooden(b)) return; }
	at(e.power > 7 ? S_CLANG : S_BLOCK, e.at, v, weapons[a].heavy ? .86f : 1); if (e.power > 5 && rnd() < .45f) at(S_SCRAPE, e.at, v * .6f);
	if (weapons[a].heavy) at(S_THUD, e.at, v * .7f, .7f);
}
static void armour(const Event &e) {
	const Fighter &D = fighters[e.whom]; const int set = D.kit.armor[in(e.n, ARMORS)]; float v = strength(e.power);
	if (weaponOf(e) == W_FIST) { v = strength(e.power, .55f); at(set == AR_PLATE || set == AR_GOLD || (e.n == A_HELM && set != AR_LEATHER) ? S_PUNCH_PLATE : set == AR_MAIL ? S_PUNCH_MAIL : S_PUNCH, e.at, v); return; }
	if (e.n == A_HELM && set != AR_LEATHER) at(S_HELMET, e.at, v); else if (set == AR_PLATE || set == AR_GOLD) at(S_PLATE, e.at, v); else if (set == AR_MAIL) at(S_MAIL, e.at, v);
	else if (set == AR_BONE) at(S_BONE, e.at, v * .7f); else at(S_THUD, e.at, v * .7f, 1.1f);
}
static void flesh(const Event &e) {
	const int w = weaponOf(e); const Weapon &W = weapons[w]; float v = strength(e.power, .4f);
	if (bones(e.whom)) { at(S_BONE, e.at, v * .8f); if (e.power > 6) at(S_BONES, e.at, v * .5f); return; }
	if (w == W_ARROW) { at(S_ARROW_HIT, e.at, v); return; }
	if (w == W_FIST) { v = strength(e.power, .6f); at(e.n == HEAD ? S_PUNCH_FACE : S_PUNCH, e.at, v); if (e.power > 7) at(S_THUD, e.at, v * .6f, 1.1f); return; }
	if (W.kind == K_BLUNT || W.flags & WF_LOOSE) { at(S_PUNCH, e.at, v, .82f); if (e.power > 7) at(S_THUD, e.at, v, .8f); if (e.n == HEAD) at(S_BONK, e.at, v * .6f, .8f); }
	else if (W.kind == K_POINT && e.power > 1.5f) at(S_STAB, e.at, v); else at(S_SLICE, e.at, v, W.heavy ? .88f : 1);
	if (e.power > 5) at(S_SPLAT, e.at, v * .55f);
}

/* ------------------------------------------------------------------ one event */
static int slotOf_(int who) { return who >= 0 && who < 2 && fighters[who].player ? who : -1; }
static void both(const u8 *p, int rank) { for (int s = 0; s < 2; s++) rumble(s, p, rank); }
static struct { int n; float t; } chain[2];                                         /* kills right after each other */
static void rounds(int state) {
	if (state == R_READY) { play(S_DRUM, .55f, .8f); stands(S_CHEER, .7f); if (game.versus) announce(game.side[0].wins == duelRules.wins - 1 && game.side[1].wins == duelRules.wins - 1 ? SAY_FINAL_ROUND : (Line)(SAY_ROUND1 + (game.round < 5 ? game.round : 4)), 2); return; }
	if (state == R_FIGHT) { play(S_DRUM, .95f); if (game.mode != G_OPEN) announce(SAY_FIGHT, 2); else play(S_HORN, .5f); stands(S_CHEER, .8f); return; }
	if (state == R_WON || state == R_LOST || state == R_DRAW) {
		play(S_DRUM, .8f, .8f); const bool won = state == R_WON;
		if (game.versus) { announce(state == R_DRAW ? SAY_DRAW : won ? SAY_RED_WINS : SAY_BLUE_WINS, 2); stands(S_CHEER_BIG, 1); } else { announce(won ? SAY_VICTORY : SAY_DEAD, 2); stands(won ? S_CHEER_BIG : S_GASP, 1); if (won) stands(S_APPLAUSE, .8f); }
	}
}
/* what the announcer has to say to a deed, and how often */
static void praise(int n) {
	static const struct { u8 deed; u8 line, other; float often; } say[] = {{DD_HEAD, SAY_HEAD_OFF, SAY_DECAPITATED, .5f}, {DD_HALF, SAY_CUT_IN_HALF, 0, .6f}, {DD_IMPALE, SAY_IMPALED, 0, .4f}, {DD_CRUSH, SAY_BRUTAL, 0, .4f}, {DD_ARMLESS, SAY_DISMEMBERED, 0, .6f},
		{DD_LEGLESS, SAY_LEGLESS, 0, .5f}, {DD_PARRIES, SAY_PERFECT_PARRY, 0, 1}, {DD_DISARM, SAY_DISARMED, 0, .5f}, {DD_ONE_CUT, SAY_CLEAN_CUT, 0, 1}, {DD_UNTOUCHED, SAY_UNTOUCHABLE, 0, 1}, {DD_GHOST, SAY_FLAWLESS, 0, 1}, {DD_RAMPAGE, SAY_BRUTAL, 0, 1},
		{DD_COMBO10, SAY_CROWD_MORE, 0, 1}, {DD_COMBO25, SAY_CROWD_LOVES, 0, 1}, {DD_COMBO50, SAY_BUTCHER, 0, 1}, {DD_PIECES, SAY_DISMEMBERED, 0, 1}, {DD_RETURN, SAY_CROWD_LOVES, 0, .5f}};
	if (again || quiet_) return;
	if (n == DD_DOUBLE || n == DD_TRIPLE || n == DD_MASSACRE) { lastDeed = 4; announce(n == DD_DOUBLE ? SAY_DOUBLE_KILL : n == DD_TRIPLE ? SAY_TRIPLE_KILL : SAY_MASSACRE, 1); stands(S_CHEER_BIG, .8f); return; }
	for (auto &k : say) if (k.deed == n && lastDeed <= 0 && rnd() < k.often) { lastDeed = 5; announce((Line)(k.other && rnd() < .5f ? k.other : k.line), 0); return; }
	if (n >= 0 && n < DEEDS && deeds[n].line && lastDeed <= 0 && rnd() < .5f) { for (auto &k : say) if (k.deed == n) return; lastDeed = 5; announce((Line)deeds[n].line, 0); }
}
static void one(const Event &e) {
	const int a = slotOf_(e.who), d = slotOf_(e.whom);
	switch (e.type) {
	case E_SWING: {
		const Weapon &W = weapons[in(e.n, W_ALL)]; if (e.n == W_FIST) { at(S_WHOOSH_FIST, e.at, clampf(.45f + e.power * .05f, .45f, 1.1f), .9f + clampf(e.power, 0, 16) * .012f); if (a < 0 ? rnd() < .4f : (e.power > 9 && rnd() < .3f)) shout(e.who, V_EFFORT, 1.2f); break; }
		const bool fast = e.n == W_DAGGER || e.n == W_RAPIER || e.n == W_DUAL || e.n == W_SICKLES || e.n == W_KATANA; float v = clampf(e.power * .055f, .35f, 1.15f);
		at(W.heavy ? S_WHOOSH_BIG : fast ? S_WHOOSH_FAST : S_WHOOSH, e.at, W.heavy || fast ? v * 1.35f : v, .84f + clampf(e.power, 0, 22) * .013f);
		if (a < 0 ? rnd() < .5f : (e.power > 15 && rnd() < .3f)) shout(e.who, W.heavy || e.power > 17 ? V_EFFORT_BIG : V_EFFORT, 1.2f);
		break; }
	case E_TELL: at(S_GLINT, e.at, d >= 0 ? .75f : .3f); if (rnd() < .6f) shout(e.who, V_EFFORT, 1); break;
	case E_WARN: at(S_GLINT, e.at, 1.6f, .8f); shout(e.who, V_EFFORT_BIG); rumble(d, R_WARN, 2); break;
	case E_TOUCH: at(S_BLOCK, e.at, .22f, 1.2f); if (rnd() < .3f) at(S_SCRAPE, e.at, .22f); rumble(a, R_TAP, 0); rumble(d, R_TAP, 0); break;
	case E_GRAZE: { static float last; const bool soon = game.clock >= last && game.clock - last < .55f; if (soon) { rumble(a, R_GRAZE, 0); break; } last = game.clock; const float v = clampf(.12f + e.power * .10f, .12f, .32f); if (e.n == M_STEEL) at(S_SCRAPE, e.at, v, .9f); else if (e.n == M_WOOD || e.n == M_BONE) at(S_WOOD, e.at, v * .6f, 1.3f); else at(S_CLOTH, e.at, v * 1.6f, 1.15f); rumble(a, R_GRAZE, 0); break; }
	case E_BLOCK: meet(e); rumble(d, R_BLOCK, 1); rumble(a, R_HIT, 1); break;
	case E_SHIELD: if (weaponOf(e) == W_FIST) { at(S_PUNCH, e.at, strength(e.power, .5f)); }
		at(S_WOOD, e.at, strength(e.power, .5f), weapons[weaponOf(e)].heavy ? .8f : 1); if (e.power > 7) at(S_PLATE, e.at, .35f, 1.2f); rumble(d, R_HIT, 1); rumble(a, R_WOOD, 1); break;
	case E_PARRY: at(S_PARRY, e.at, 1.1f); at(S_SCRAPE, e.at, .5f); stands(S_CHEER, .4f, 1.1f); shout(e.who, V_HIT); rumble(d, R_PARRY, 3); rumble(a, R_CLASH, 2); if (d >= 0) deed(SAY_PERFECT_PARRY, .3f); break;
	case E_CLASH: at(S_CLANG, e.at, 1.1f, .9f); at(S_SCRAPE, e.at, .9f); at(S_PARRY, e.at, .4f, .8f); stands(S_GASP, .6f); both(R_CLASH, 2); break;
	case E_GUARD: at(S_CLANG, e.at, 1, .7f); at(S_PUNCH, e.at, .7f); shout(e.whom, V_HIT); stands(S_GASP, .5f); rumble(d, R_GUARD, 4); rumble(a, R_CUT, 2); break;
	case E_HIT: flesh(e); if (!bones(e.whom) && e.power > 2) shout(e.whom, V_HIT, .35f); rumble(a, bones(e.whom) ? R_BONES : e.power > 7 ? R_FLESH : R_HIT, 1); rumble(d, e.power > 9 ? R_BAD : R_HURT, 4); break;
	case E_FLAT: at(S_THUD, e.at, .6f, 1.2f); at(S_BONK, e.at, .3f); rumble(a, R_TAP, 1); break;
	case E_CHOP: at(e.n == M_FLESH ? S_SLICE : e.n == M_STEEL ? S_PLATE : e.n == M_WOOD ? S_WOOD : S_BONE, e.at, strength(e.power) * .7f); if (e.n == M_FLESH) at(S_SPLAT, e.at, .4f); rumble(a, R_HIT, 0); break;
	case E_DENT: armour(e); { const int s = fighters[e.whom].kit.armor[in(e.n, ARMORS)]; rumble(a, s == AR_PLATE || s == AR_GOLD || (e.n == A_HELM && s != AR_LEATHER) ? R_PLATE : s == AR_MAIL ? R_MAIL : s == AR_BONE ? R_BONES : R_HIT, 1); } rumble(d, R_CUT, 3); break;
	case E_ARMOR: at(S_ARMOR_OFF, e.at, .9f); break;
	case E_SHIELD_OFF: at(S_SHIELD_BREAK, e.at, 1); stands(S_CHEER, .4f); rumble(d, R_GUARD, 4); break;
	case E_BONE: at(S_BONE, e.at, 1); shout(e.whom, V_SCREAM); maim(e.whom, 2); stands(S_GASP, .6f); rumble(a, R_LIMB, 2); break;
	case E_LIMB: {
		if (bones(e.whom)) { at(S_BONE, e.at, 1); at(S_BONES, e.at, .8f); } else { at(S_SEVER, e.at, 1); at(S_SPRAY, e.at, .7f); }
		const bool arm = e.n >= UARM_L && e.n <= FARM_R, fool = e.whom >= 0 && man(e.whom).throat == TH_JESTER;       /* he screams. Words are rare, only a jester still has some */
		if (e.whom >= 0 && shouts[e.whom].t > 1.4f && voiceBusy(e.whom)) {} else shout(e.whom, rnd() < (fool ? .6f : .92f) ? V_SCREAM : arm ? fighters[e.whom < 0 ? 0 : e.whom].arms ? V_MY_ARM : V_ARMLESS : V_MY_LEG);
		maim(e.whom, 1); stands(S_CHEER, .7f); rumble(a, R_LIMB, 3); rumble(d, R_BAD, 5);
		if (e.whom >= 0 && a >= 0) deed(fighters[e.whom].legs == 0 ? SAY_LEGLESS : rnd() < .5f ? SAY_CLEAN_CUT : SAY_DISMEMBERED, .3f); break; }
	case E_HEAD: case E_HALF: {
		hush(e.whom);
		const bool crush = e.who >= 0 && weapons[weaponOf(e)].kind == K_BLUNT; if (bones(e.whom)) { at(S_CRUSH, e.at, .8f, 1.2f); at(S_BONES, e.at, 1); } else { at(crush || e.type == E_HALF ? S_CRUSH : S_SEVER, e.at, 1.1f); at(S_SPRAY, e.at, 1); if (!crush) at(S_SLICE, e.at, .9f, .85f); }
		stands(S_CHEER_BIG, .9f); if (a >= 0) deed(e.type == E_HALF ? SAY_CUT_IN_HALF : crush ? SAY_BRUTAL : rnd() < .5f ? SAY_HEAD_OFF : SAY_DECAPITATED, .55f); break; }
	case E_IMPALE: at(S_STAB, e.at, 1.1f, .9f); at(S_PULL, e.at, .7f); shout(e.whom, V_CHOKE); stands(S_CHEER, .8f); if (a >= 0) deed(SAY_IMPALED, .4f); break;
	case E_CRIT: at(S_THUD, e.at, .9f, .6f); if (e.n == C_FROZEN) at(S_FROST, e.at, 1); if (e.n == C_CHARGED) at(S_BOOM, e.at, .45f, 1.4f); break;
	case E_KILL: {
		static const Voice cry[] = {V_CHOKE, V_CHOKE, V_CHOKE, V_CHOKE, V_DEATH, V_LAST, V_SCREAM, V_CHOKE, V_SCREAM, V_SCREAM, V_CHOKE, V_DEATH}; hush(e.whom); const bool whole = e.n != K_BY_HEAD && e.n != K_BY_HALF && e.n != K_BY_CRUSH;
		if (whole) shout(e.whom, cry[in(e.n, 12)]); if (bones(e.whom)) at(S_BONES, e.at, 1); if (fighters[e.whom < 0 ? 0 : e.whom].status[ST_SLOW] > 0) at(S_FROST, e.at, 1);
		const bool last = game.mode != G_OPEN || arenaCount(TEAM_ENEMY) == 0 || d >= 0; at(S_BOOM, e.at, last ? 1 : .45f, last ? .9f : 1.2f); const bool shame = heartShame(e.whom); if (shame) stands(S_GASP, .55f, .85f); else stands(last ? S_CHEER_BIG : S_CHEER, last ? 1 : .75f); rumble(a, R_KILL, 4); rumble(d, R_DEAD, 9);
		if (shame) break;
		if (a < 0 || again || styled) break;
		auto &c = chain[a]; c.n = c.t > 0 ? c.n + 1 : 1; c.t = 2.6f; if (c.n >= 2 && !quiet_) { lastDeed = 4; announce(c.n == 2 ? SAY_DOUBLE_KILL : c.n == 3 ? SAY_TRIPLE_KILL : c.n == 4 ? SAY_BUTCHER : SAY_MASSACRE, 1); stands(S_CHEER_BIG, .8f); }
		break; }
	case E_DODGE: at(S_DASH, e.at, .7f); rumble(a, R_DODGE, 0); break;
	case E_PERFECT: at(S_DASH, e.at, 1, .7f); stands(S_CHEER, .5f, 1.1f); rumble(a, R_PERFECT, 3); if (a >= 0) deed(SAY_UNTOUCHABLE, .2f); break;
	case E_KICK: if (e.whom < 0) at(S_WHOOSH, e.at, .5f, .8f); else { at(S_KICK, e.at, 1); shout(e.whom, V_HIT, .4f); rumble(a, R_HIT, 1); rumble(d, R_HURT, 4); } break;
	case E_BASH: if (e.whom < 0) at(S_WHOOSH_BIG, e.at, .4f); else { at(S_PUNCH, e.at, .9f); at(S_WOOD, e.at, .9f, .85f); shout(e.whom, V_HIT, .4f); rumble(a, R_CUT, 1); rumble(d, R_HURT, 4); } break;
	case E_SHOVE: at(S_WOOD, e.at, .8f, .8f); at(S_CLOTH, e.at, .8f); shout(e.whom, V_HIT, .5f); rumble(a, R_HIT, 1); rumble(d, R_HURT, 4); break;
	case E_KNOCK: at(S_CLOTH, e.at, .9f); shout(e.whom, V_HIT, .3f); stands(S_CHEER, .35f); rumble(d, R_BAD, 5); break;
	case E_RISE: at(S_CLOTH, e.at, .8f); if (e.who >= 0) at(S_LAND, e.at, .3f); break;
	case E_CHARGE: at(S_DRAW, e.at, .5f, .8f); break;
	case E_CHARGED: at(S_GLINT, e.at, .8f, 1.25f); at(S_IGNITE, e.at, .25f, 1.4f); rumble(a, R_SET, 2); break;
	case E_DISARM: at(S_CLANG, e.at, 1, 1.25f); at(S_THROW, e.at, .7f); stands(S_CHEER, .5f); if (d < 0) deed(SAY_DISARMED, .6f); rumble(d, R_GUARD, 5); rumble(a, R_PARRY, 2); break;
	case E_PICK: at(e.n == W_LIMB || e.n == W_HEAD ? S_SPLAT : S_PICKUP, e.at, .8f); if (e.n == W_LIMB || e.n == W_HEAD) stands(S_LAUGH, .5f); rumble(a, R_TAP, 1); break;
	case E_THROW: at(e.n == W_ARROW ? S_BOW : S_THROW, e.at, 1); rumble(a, R_CUT, 1); break;
	case E_THROWN: flew = {e.whom, (u8)e.n, e.t}; if (e.n == W_BOTTLE) at(S_BREAK, e.at, .9f, 1.6f); rumble(a, R_CUT, 2); if (a >= 0) stands(S_CHEER, .4f); break;
	case E_STICK: at(e.n == W_ARROW ? S_ARROW_HIT : S_STICK, e.at, .8f); break;
	case E_DEFLECT: at(e.n == W_ARROW ? S_ARROW_OFF : S_CLANG, e.at, 1, 1.2f); rumble(a, R_BLOCK, 2); break;
	case E_RETURN: at(S_PARRY, e.at, .9f, 1.15f); at(S_THROW, e.at, .8f, 1.2f); stands(S_CHEER, .7f); rumble(a, R_PARRY, 3); break;
	case E_BREAK: at(S_BREAK, e.at, .9f, 1.7f); break;
	case E_BOOM: if (e.n == 1) { at(S_LAND, e.at, 1.2f, .7f); at(S_BOOM, e.at, .8f, 1.2f); at(S_STONE, e.at, .7f, .8f); } else { at(S_BOMB, e.at, 1.2f); stands(S_GASP, .7f); }
		for (int s = 0; s < 2; s++) if (fighters[s].player && len(fighters[s].pos - e.at) < 6) rumble(s, R_BOOM, 5);
		break;
	case E_STATUS: if (e.n == ST_BURN) { at(S_IGNITE, e.at, .9f); shout(e.whom, V_SCREAM, 1); } else if (e.n == ST_SLOW) at(S_FREEZE, e.at, .9f); else if (e.n == ST_POISON) at(S_POISON, e.at, .8f); else if (e.n == ST_STUN && e.power > .3f) at(S_THUNDER, e.at, .5f, 1.2f); break;
	case E_HAZARD: if (e.n == HZ_SPIKES) { at(S_SPIKES, e.at, 1); at(S_STAB, e.at, .9f); shout(e.whom, V_SCREAM); } else if (e.n == HZ_BLADE) { at(S_SAW, e.at, 1); at(S_SEVER, e.at, .8f); } else if (e.n == HZ_PIT) { shout(e.whom, V_SCREAM); stands(S_GASP, .8f); } rumble(d, R_BAD, 5); break;
	case E_TIRED: if (a >= 0) shout(e.who, V_BREATH, 2); break;
	case E_BEG: shout(e.who, rnd() < .5f ? V_MERCY : V_PLEASE); stands(S_LAUGH, .6f); if (e.whom >= 0 && slotOf_(e.whom) >= 0) deed(SAY_FINISH_HIM, .8f); break;
	case E_YIELD: at(S_CLOTH, e.at, .6f); stands(S_GASP, .4f, 1.1f); break;
	case E_SPARE: if (e.n) stands(S_CHEER, .35f, .85f); break;
	case E_FLEE: shout(e.who, V_PLEASE); stands(S_BOO, .5f); break;
	case E_TAUNT: if (rnd() < (game.mode == G_OPEN ? .25f : .6f)) { shout(e.who, rnd() < .4f || game.mode == G_OPEN ? V_LAUGH : V_TAUNT, 2.5f); } break;      /* where they have lines of their own (tricks.cpp) nobody says one that does not stand over his head */
	case E_SPAWN: { static float last = -9; if (game.clock - last > 2 || game.clock < last) at(S_GATE, e.at + v3(0, 1, 0), .8f); last = game.clock; man(e.who); break; }
	case E_ROUND: if (!again) rounds(e.n); break;
	case E_WAVE: if (again) break; play(S_HORN, .8f); play(S_DRUM, .95f); announce(e.n >= 1 && e.n <= 10 ? (Line)(SAY_WAVE1 + e.n - 1) : SAY_NEXT_WAVE, 2); break;
	case E_CLEAR: stands(S_CHEER_BIG, 1); stands(S_APPLAUSE, .7f); break;
	case E_SECOND: at(S_HEAL, e.at, 1); if (a >= 0 && !again) announce(SAY_GET_UP, 1); break;
	case E_SHOUT: if (!e.n && e.who >= 0 && !voiceBusy(e.who)) shout(e.who, V_TAUNT, 1.5f); break;
	case E_PHASE: play(S_DRUM, .95f, .8f); shout(e.who, V_EFFORT_BIG); stands(S_GASP, 1); both(R_BOOM, 5); break;
	case E_SIGN: play(S_COMBO, .8f, 1.3f); rumble(a, R_SET, 3); break;
	case E_FINISH: play(S_SLOW_IN, .7f); stands(S_CHANT, .8f); rumble(a, R_CUT, 3); break;
	case E_FINISHED: at(S_BOOM, e.at, 1, .85f); stands(S_CHEER_BIG, 1); rumble(a, R_KILL, 8); if (a >= 0 && !again && rnd() < .5f) { lastDeed = 5; announce(SAY_BRUTAL, 0); } break;
	case E_DEED: styled = true; praise(e.n); break;
	case E_RANK: if (e.power > 0) { play(S_COMBO, .7f, 1 + .12f * e.n); if (e.n >= RANK_A) { stands(S_CHANT, .8f); if (!again && !quiet_) announce(e.n == RANK_S ? SAY_CROWD_LOVES : SAY_CROWD_MORE, 0); } } else play(S_COMBO, .3f, .7f); break;
	case E_GIFT: at(S_THROW, e.at + v3(0, 3, 0), .8f, 1.1f); stands(e.power > 0 ? S_APPLAUSE : S_BOO, .8f); break;
	case E_GOOD: play(e.n == W_COINS ? S_COINS : e.n == W_POTION ? S_DRINK : e.n == W_TOMATO ? S_SPLAT : S_PICKUP, .9f); if (e.power > 0 && e.n != W_COINS) play(S_HEAL, .5f); rumble(a, R_TAP, 1); break;
	case E_FURY_READY: play(S_IGNITE, .8f, 1.2f); play(S_COMBO, .8f, 1.6f); stands(S_CHANT, .8f); rumble(a, R_PERFECT, 3); break;
	case E_FURY: play(S_BOOM, 1, 1.2f); play(S_IGNITE, 1); if (e.who >= 0) shout(e.who, V_EFFORT_BIG); stands(S_CHEER_BIG, 1); rumble(a, R_BOOM, 6); break;
	case E_FURY_END: at(S_BOMB, e.at, .8f, .8f); play(S_SLOW_OUT, .6f); rumble(a, R_BOOM, 6); break;
	case E_WALL: at(e.n == M_WOOD ? S_WOOD : S_STONE, e.at, strength(e.power)); rumble(a, R_HIT, 1); break;
	case E_STEP: at(S_STEP, e.at, a >= 0 ? .16f : e.who >= 0 && fighters[e.who].c.size > 1.15f ? .6f : .26f, e.who >= 0 && fighters[e.who].c.size > 1.15f ? .75f : 1); if (e.who >= 0 && fighters[e.who].c.size > 1.25f) at(S_LAND, e.at, .5f); break;
	case E_LAND: {
		static const struct { Snd s; float vol, pitch; } on[] = {{S_FALL, 1, 1}, {S_THUD, .7f, 1.1f}, {S_HEAD_DROP, 1, 1}, {S_DROP, 1, 1}, {S_DROP, .8f, .85f}, {S_WOOD, .5f, .9f}, {S_BONE, .5f, 1.2f}};
		auto &k = on[in(e.n, 7)]; float v = clampf(e.power * .2f, .12f, 1); at(k.s, e.at, v * k.vol, k.pitch); if (e.n == LAND_LIMB && e.power > 2) at(S_SPLAT, e.at, v * .5f); break; }
	default: break;
	}
}
void audioEvent(const Event &e, float loud) {
	switch (e.type) { case E_STEP: case E_SPAWN: case E_WAVE: case E_CLEAR: case E_ROUND: case E_TELL: case E_WARN: case E_TOUCH: case E_GRAZE: return; default: break; }
	again = true; loud_ = loud; auto a = motor[0], b = motor[1]; float l = lastDeed; one(e); motor[0] = a; motor[1] = b; lastDeed = l; again = false; loud_ = 1;
}

/* ------------------------------------------------------------------ what goes on */
enum { L_BURN = 0, L_BLADE = 8, L_FLY = 16, L_FUSE = 24, L_PLACE = 32 };              /* numbers of loopAt */
static void loops() {
	for (auto &f : fighters) if (f.state != DOWN) {
		if (f.status[ST_BURN] > 0) loopAt(L_BURN + f.id, S_FIRE, f.pos + v3(0, 1, 0), .9f, 1.1f);
		const int fx = f.mods.fx ? f.mods.fx : f.kit.fx; if (f.armed && (f.weapon == W_TORCH || fx == FX_FIRE)) loopAt(L_BLADE + f.id, S_FIRE, f.hand, .28f, 1.35f);
	}
	static u32 passed[2]; int fly = 0, fuse = 0;
	for (int i = 0; i < MAXITEM; i++) {
		const Item &t = items[i]; const u32 bit = 1u << (i & 31); u32 &seen = passed[i >> 5];
		if (t.mode == IT_NONE || t.mode != IT_FLIES) seen &= ~bit;
		if (t.mode != IT_NONE && t.fuse > 0 && fuse < 4) loopAt(L_FUSE + fuse++, S_FUSE, t.pos, .7f, 1.3f - .2f * t.fuse);
		if (t.mode != IT_FLIES) continue;
		if (t.weapon != W_ARROW && fly < 6) loopAt(L_FLY + fly++, S_SPIN, t.pos, .7f, weapons[t.weapon].heavy ? .8f : 1.1f);
		if (!(seen & bit)) for (int s = 0; s < 2; s++) if (fighters[s].player && t.by != s && len(t.pos - fighters[s].pos - v3(0, 1.4f, 0)) < 2.2f) { seen |= bit; if (t.weapon == W_ARROW) playAt(S_ARROW_FLY, t.pos, 1); }
	}
	/* the nearest fires of the arena */
	struct { V3 p; float d, size; } near[4]; int n = 0;
	auto fire = [&](V3 p, float size) {
		float d = 99; for (int s = 0; s < 2; s++) if (fighters[s].player) d = fminf(d, len(p - fighters[s].pos)); if (d > 9) return;
		int k = n < 4 ? n++ : 4; if (k == 4) { k = 0; for (int i = 1; i < 4; i++) if (near[i].d > near[k].d) k = i; if (near[k].d < d) return; }
		near[k] = {p, d, size};
	};
	for (int i = 0; i < hazardN; i++) if (hazards[i].kind == HZ_FIRE) fire(hazards[i].at, 1);
	for (int i = 0; i < arena.torches; i++) fire(arena.torch[i].p, .4f * arena.torch[i].size);
	for (int i = 0; i < n; i++) loopAt(L_PLACE + i, S_FIRE, near[i].p, .55f * near[i].size, .9f);
}
/* the player's own body: heart, breath; and what no event tells */
static void self(float dt) {
	static float beat[2]; static int target[2];
	for (int s = 0; s < 2; s++) {
		const Fighter &f = fighters[s]; if (!f.player || f.state != ALIVE || game.state != R_FIGHT) { beat[s] = 0; continue; }
		if (f.blood < .3f && (beat[s] -= dt) <= 0) { beat[s] = .62f + f.blood * 1.6f; play(S_HEART, .95f - f.blood * 1.6f); rumble(s, R_HEART, 1); }
		Man &m = man(s); if (f.stamina < .2f && (m.tired -= dt) <= 0) { m.tired = 2.4f; shout(s, V_BREATH, .5f); }
		if (f.target != target[s] && f.flickT > 3.3f) play(U_MOVE, .5f); target[s] = f.target;
	}
}
/* the stands get bored when nothing happens for long */
static void mood(float dt) {
	crowdLevel(game.excite); if (game.excite > .3f || game.state != R_FIGHT || game.mode != G_OPEN || arenaCount(TEAM_ENEMY) == 0 || !(crowdRules.gifts || crowdRules.tomatoes)) bored = 0;      /* in a challenge or a lesson nobody waits for blood */
	if (!crowded() || quiet_ || (bored += dt) < 16) return;
	bored = 4; stands(S_BOO, .7f); if (rnd() < .5f && !again) announce(SAY_CROWD_BORED, 0);
}
static bool silent = true;
void audioStep(float dt) {
	static u32 seen; static float clock_, slow = 1; static char air[24];
	if (silent) { silent = false; seen = eventN; for (u32 k = 1; k <= MAXEVENT && k <= eventN; k++) if (events[(eventN - k) % MAXEVENT].type == E_ROUND) { seen = eventN - k; break; } air[0] = 0; for (auto &m : motor) m.p = NULL; }
	if (strcmp(air, arena.sound)) { strncpy(air, arena.sound, sizeof air - 1); ambience(air); }
	const float now = game.t + game.clock; if (now == clock_) return;                /* the fight stands still: pause, cards, a lost remote */
	clock_ = now;
	/* slow motion, not the short stops of a hit */
	soundSlow(game.slow); if (slow > .6f && game.slow <= .6f && game.slowT > .2f) play(S_SLOW_IN, .5f); if (slow < .6f && game.slow >= .6f) play(S_SLOW_OUT, .4f); slow = game.slow;
	lastDeed -= dt; for (auto &c : chain) c.t -= dt * game.slow; for (auto &m : men) m.said -= dt;
	while (const Event *e = eventNext(seen)) one(*e);
	loops(); agony(fminf(dt, .1f) * game.slow); self(dt); mood(dt); motors(dt);
}
void audioLeave() { if (silent) return; silent = true; for (auto &m : motor) m.p = NULL; for (auto &m : men) m.maimed = 0; soundStop(); }
