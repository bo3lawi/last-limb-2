/* The second part of the tutorial: everything a fight has besides cutting and parrying. Each lesson is a small open fight of its own, passes by doing it and can be
 * skipped by holding minus. Nothing can kill the player here. */
#include "mode.h"
#include "tutor.h"
#include "hud.h"
#include "intro.h"
#include "finisher.h"
#include "hints.h"
#include "input.h"
#include "items.h"
#include "mind.h"
#include "rules.h"
#include "style.h"
#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <wiiuse/wpad.h>

enum { L_STAB, L_BREATH, L_STEP, L_KICK, L_HEAVY, L_THROW, L_TARGET, L_FINISH, L_FURY, LESSONS };
/* how: with a Nunchuk; pad: without one, NULL the same */
struct Lesson { const char *name, *how, *pad, *more, *atlas, *pic, *padPic; int times; };
static const Lesson lesson[LESSONS] = {
	{"The stab", "Point the sword at him, step close and push the remote quickly forward.", NULL, "A stab goes where a cut finds steel.", "motions", "stab", NULL, 2},
	{"Breath", "Swing wildly until the yellow bar is nearly empty.", NULL, "Tired blows do nothing. Never just shake.", "icons", "lungs", NULL, 2},
	{"The quick step", "When he strikes: C and the stick to a side.", "When he strikes: left or right twice on the pad.", "Red blades cannot be blocked. Step aside.", "buttons", "stick_right", "pad_right", 2},
	{"The kick", "Behind the shield nothing hits him. C and the stick forward, then cut.", "Behind the shield nothing hits him. Up twice on the pad, then cut.", "A kick opens every guard.", "icons", "boot", NULL, 2},
	{"The heavy blow", "Hold the sword back over your shoulder until it flashes. Then strike.", NULL, "It breaks armour and guards.", "motions", "raise", NULL, 2},
	{"Throwing", "Hold B and swing: the sword flies.", NULL, "Everything that lies about is a weapon.", "buttons", "b", NULL, 2},
	{"More than one", "Left or right on the pad of the remote: look at the next one.", "Press minus: look at the next one.", "Keep them all before you. Never stand in the middle.", "buttons", "pad_sides", "minus", 3},
	{"The finisher", "He is broken. Swing the way the sign shows, before the ring is empty.", NULL, "Look for the sign beside men who stagger.", "icons", "skull", NULL, 2},
	{"Fury", "The red bar is full. Sword over your head, then Z.", "The red bar is full. Sword over your head, then 2.", "Good fighting fills it. Keep it for many.", "icons", "flame", NULL, 1},
};
int schoolFrom; static int at, done, stage_, pad_, met; static float won, t, held, gone, kicked_, beat, rest; static u32 seen, blows; static bool over_, tried; static float flick;
static Kit kept; static Mods keptM; static Foe man; static int who[3];

static bool nun() { return pads[pad_].conn && pads[pad_].nunchuk; }
/* ---- those who are practised on */
static void stands(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {
	if (mindBusy(A, D, m, w, dt) || !D) return;
	m.enter = 0; w.ix = 0; w.iy = 0; w.rate = fminf(1, 6 * dt); w.f = norm(v3(.5f, -.6f, -.4f)); w.e = v3(1, 0, 0);
	if (at != L_KICK || kicked_ > 0) A.stamina = .05f; else A.stamina = 1;       /* out of breath: his blade is no guard */
	if (at == L_KICK) { mindSee(A, *D, m, dt); mindGuard(A, *D, m, w); w.iy = clampf((mindDist(A, *D) - 1.5f) * 2, -.3f, .35f); }
}
static void strikes(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {        /* one slow blow from above after the other, no guard stops it */
	static const Attack chop[] = {{"Chop", SW_OVER, 1.7f, 1.1f, 1.5f, 2.4f, 0, 1, .2f, 1, AT_BREAK | AT_PLAIN}};
	if (mindBusy(A, D, m, w, dt) || !D) return;
	m.enter = 0; mindSee(A, *D, m, dt); mindGuard(A, *D, m, w); const float d = mindDist(A, *D); w.iy = clampf((d - 1.5f) * 2.5f, -.7f, .8f); m.list = chop; m.n = 1;
	if (t > 2.2f && won <= 0 && d < 1.9f && m.cool <= 0) mindStrike(A, *D, m, chop[0]);
}
static int put(const Foe &f, float ahead_, float side) {
	Spawn s; s.type = &f; s.placed = true; s.at = placeClamp(me.pos + facing(me) * ahead_ + rightOf(me) * side, .4f); const V3 d = me.pos - s.at; s.yaw = atan2f(-d.x, -d.z); return spawn(s);
}
static void people() {
	who[0] = who[1] = who[2] = -1;
	man = foes[at == L_KICK ? FOE_SHIELDMAN : at == L_STEP ? FOE_AXEMAN : at == L_HEAVY ? FOE_SWORDSMAN : FOE_PEASANT]; man.mercy = 0; man.flags = FB_FRONT | FB_KICK * 0; man.brain = at == L_STEP ? strikes : stands; man.might = .15f; man.skill = .1f; man.tribe = TR_NONE; man.mods.flags |= MF_KEEP | MF_NOFINISH;
	switch (at) {
	case L_FINISH: man.mods.flags &= ~(u32)MF_NOFINISH; man.health = 3; who[0] = put(man, 1.9f, 0); break;
	case L_THROW: who[0] = put(man, 4.2f, 0); break;
	case L_TARGET: for (int i = 0; i < 3; i++) who[i] = put(man, i == 1 ? 2.8f : 2.2f, (i - 1) * 1.7f); break;
	case L_FURY: man = foes[FOE_PEASANT]; man.might = .15f; man.mercy = 0; man.flags = FB_RUSH; for (int i = 0; i < 3; i++) who[i] = put(man, 3.2f + .3f * i, (i - 1) * 1.5f); break;
	case L_BREATH: man.health = 9; man.tough = 9; who[0] = put(man, 2.2f, 0); break;
	case L_HEAVY: man.tough = 2.6f; man.health = 2; man.kit.armor[A_CHEST] = AR_MAIL; who[0] = put(man, 1.9f, 0); break;
	default: if (at == L_STAB) { man.health = 2; } who[0] = put(man, 1.9f, 0); }
}
static void begin(int l) {
	at = l; done = stage_ = 0; won = t = held = gone = kicked_ = rest = 0; tried = false; flick = 0; if (at >= LESSONS) { over_ = true; at = LESSONS - 1; return; }
	SYS_Report("LL school %d begins\n", at + 1); game.side[1].kit = {W_SWORD, 1, false, false, false}; game.side[1].mods = Mods();
	openFight(pad_); furyAllowed = at == L_FURY; crowdRules.gifts = crowdRules.tomatoes = false; finishRules.on = at == L_FINISH; finishRules.seconds = 2.6f; game.disarm = at == L_THROW; directorLevel(0); seen = eventN; blows = blowN; hintsOff = true;
	people(); if (at == L_FURY) { furies[1].bar = 1; furies[1].ready = true; }
	if (at == L_THROW) for (int i = 0; i < 4; i++) { static const u8 w[4] = {W_AXE, W_MACE, W_SCIMITAR, W_SPEAR}; itemNew(w[i], me.pos + facing(me) * (.9f + .25f * (i & 1)) + rightOf(me) * ((i - 1.5f) * .85f) + v3(0, .25f, 0), rotY(i * 1.3f)); }
}
static void start(int pad, int) { pad_ = pad; kept = game.side[1].kit; keptM = game.side[1].mods; over_ = false; modeArena("yard"); begin(schoolFrom); schoolFrom = 0; }
static void did() { done++; inputRumble(pad_, .12f); SYS_Report("LL school %d, %d of %d\n", at + 1, done, lesson[at].times); if (done >= lesson[at].times) { won = 2.6f; play(S_CHEER, .8f); play(S_PARRY, .5f, 1.4f); } else play(S_CLANG, .4f, 1.4f); }
static void tell_(const char *s) { say(me, s, SAY_BAD); }
static bool talk() { return over_; }
static bool step(float dt, const Nav &nav) {
	beat += dt; if (over_) { t += dt; if (t > .5f && (nav.ok || nav.back)) { play(U_OK); return false; } return true; }
	t += dt; const Pad &p = pads[pad_];
	held = p.held & WPAD_BUTTON_MINUS ? held + dt : 0; if (held > .55f) { play(U_OK); begin(at + 1); held = -9; return true; }
	/* nothing goes wrong here for good */
	me.blood = fmaxf(me.blood, .6f); if (me.arms < 2 || me.legs < 2 || me.broken) playerMend(SLOT_RED); if (at != L_BREATH) me.stamina = fmaxf(me.stamina, .45f); if (me.state != ALIVE) { begin(at); return true; }
	if (won > 0) { if ((won -= dt) <= 0) begin(at + 1); return true; }
	kicked_ -= dt; Fighter *F = who[0] >= 0 ? &fighters[who[0]] : NULL; const bool up = F && F->state == ALIVE; const Mind *m = F ? &minds[F->id] : NULL;
	/* one who fell is replaced */
	if (at != L_FURY && at != L_TARGET && !up && (gone += dt) > 1.1f) { gone = 0; people(); } if (up) gone = 0;
	if (at == L_TARGET) { int n = 0; for (int w : who) n += alive(w); if (n < 2 && (gone += dt) > 1.1f) { for (int w : who) if (alive(w)) kill(fighters[w], 0, -1, K_BY_OTHER); gone = 0; people(); } }
	if (at == L_KICK && kicked_ > 0 && up) F->stagger = fmaxf(F->stagger, .35f);
	while (const Event *e = eventNext(seen)) switch (e->type) {
	case E_DODGE: if (at == L_STEP && e->who == 1 && m) { if (m->st == M_SWING || (m->st == M_WIND && m->t > m->dur * .5f) || (m->st == M_RECOVER && m->t < .15f)) did(); else tell_("TOO EARLY - wait for the blow"); } break;
	case E_KICK: if (at == L_KICK && e->who == 1) { if (e->whom >= 0) kicked_ = 2.6f; else tell_("TOO FAR - walk up to him"); } break;
	case E_CRIT: if (at == L_HEAVY && e->who == 1 && e->n == C_CHARGED && !tried) { did(); tried = true; } break;
	case E_THROW: if (at == L_THROW && e->who == 1 && stage_ == 0) { stage_ = 1; did(); } break;
	case E_PICK: if (at == L_THROW && e->who == 1 && stage_ == 1) did(); break;
	case E_FINISHED: if (at == L_FINISH && e->who == 1) { did(); rest = 1.2f; } break;
	case E_FURY: if (at == L_FURY && e->who == 1) { stage_ = 1; met = 0; } break;
	case E_KILL: if (at == L_FURY && stage_ == 1 && e->who == 1 && ++met >= 3) did(); break;
	case E_FURY_END: if (at == L_FURY && won <= 0 && stage_ == 1 && done < 1) did(); break;
	case E_CHARGE: tried = false; break;
	default: break;
	}
	if (won > 0) return true;
	if (blowN - blows > BLOWS) blows = blowN - BLOWS;
	for (; blows != blowN; blows++) { const BlowLog &b = blowLog[blows % BLOWS]; if (b.by != 1 || b.whom < 2 || won > 0) continue;
		if (at == L_STAB) { if (b.stab && b.power > 1.2f) did(); else if (b.stab) tell_("PUSH HARDER"); } else if (at == L_KICK && kicked_ > 0 && b.arc > .3f) { kicked_ = 0; did(); } else if (at == L_HEAVY && !me.charged && b.arc > .4f && !tried && done == 0) tell_("HOLD IT BACK UNTIL IT FLASHES"); }
	switch (at) {
	case L_BREATH: if (stage_ == 0 && me.stamina < .22f) { stage_ = 1; did(); } else if (stage_ == 1 && me.stamina > .85f) did(); break;
	case L_TARGET: if (me.flickT > flick + .01f) did(); flick = me.flickT; break;
	case L_FINISH: rest -= dt; if (up && !finishers[1].offer && !finishers[1].on && rest <= 0 && t > 1) { F->stagger = fmaxf(F->stagger, .8f); F->blood = fminf(F->blood, .8f); if (mindDist(me, *F) < 2.4f && finishOffer(1, F->id)) rest = 3.4f; } if (up && finishers[1].offer) F->stagger = fmaxf(F->stagger, .3f); break;
	case L_FURY: if (!stage_) { furies[1].bar = 1; furies[1].ready = true; for (auto &f : fighters) if (f.id > 1 && f.state == ALIVE) minds[f.id].cool = 1; } break;
	}
	return true;
}
static void screen() {
	if (over_) {
		uiNine("paper", 110, 110, 420, 214, 30); text(F_TITLE, 320, 132, 52, INKRED, 0, "That is all");
		uiWrap(F_TEXT, 320, 200, 24, 350, INK, 0, "The rest comes with practice. Under Training you can try every weapon on every enemy."); uiKeys("a On"); return;
	}
	if (showing()) return;                                                 /* the look at the arena has the picture for itself */
	const Lesson &l = lesson[at]; const bool n = nun(); const char *how = !n && l.pad ? l.pad : l.how, *pic = !n && l.padPic ? l.padPic : l.pic, *atlas = l.atlas; char s[24];
	if (at == L_BREATH && stage_) how = "Now hold still until the yellow bar is full again.";
	if (at == L_KICK && kicked_ > 0) { how = "His guard is open. Cut him now!"; atlas = "motions"; pic = "right"; }
	if (at == L_HEAVY && me.charged) { how = "Now strike!"; pic = "down"; }
	if (at == L_THROW && stage_) how = "Walk to one of the weapons and press B.";
	if (at == L_FURY && stage_) { how = "Everything you touch falls. At them!"; atlas = "motions"; pic = "right"; }
	if (at == L_FINISH && finishers[1].offer) { static const char *const way[FW_WAYS] = {"left", "right", "up", "down", "stab"}; atlas = "motions"; pic = way[finishers[1].way]; }
	if (at == L_FINISH && !finishers[1].offer && who[0] >= 0 && alive(who[0]) && mindDist(me, fighters[who[0]]) > 2.4f) how = "He is broken. Walk up to him.";
	snprintf(s, sizeof s, "%d of %d", at + 1, LESSONS); lessonSheet(l.name, s, how, won > 0 ? l.more : NULL, atlas, pic, done, l.times, beat);
	if (at == L_STEP && who[0] >= 0 && alive(who[0]) && won <= 0) { const Mind &m = minds[who[0]]; if (m.st == M_SWING || (m.st == M_WIND && m.t > m.dur * .62f)) hudCue(1, "Now!", BAD, 56); else if (m.st == M_WIND) hudCue(1, "Here it comes...", WHITE, 42); }
	uiKeys("a Centre the sword     minus Hold to skip     1 Menu", 446); if (held > .05f) rect(uiLeft(), 440, (uiRight() - uiLeft()) * clampf(held / .55f, 0, 1), 4, GOOD);
}
static void leave() { game.side[1].kit = kept; game.side[1].mods = keptM; hintsOff = false; finishRules.on = true; furyAllowed = true; }
int schoolAt(int &d) { d = won > 0 ? -1 : done; return over_ ? LESSONS : at; }
static void paused() { fitText(F_TEXT, 320, 404, 22, 560, DIM, 0, "In a lesson: hold minus to skip it."); }
const Mode school = {"More moves", start, step, NULL, NULL, screen, leave, true, NULL, NULL, talk, paused};
