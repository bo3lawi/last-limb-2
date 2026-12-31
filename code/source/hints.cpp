#include "hints.h"
#include "camera.h"
#include "fight.h"
#include "finisher.h"
#include "hud.h"
#include "input.h"
#include "intro.h"
#include "items.h"
#include "mind.h"
#include "profile.h"
#include "style.h"
#include <string.h>
enum { H_GUARD, H_PARRY, H_DODGE, H_KICK, H_FINISH, H_FURY, H_BREATH, H_CHARGE, H_TAKE, H_THROW, HINTS };
static const struct { const char *nun, *pad, *icon; bool button; } help[HINTS] = {
	{"Hold your weapon across his way: it stops the blow", NULL, "shield", false},
	{"Knock his blade away as it comes, then strike", NULL, "swords", false},
	{"C and the stick to a side: step out of a blow", "Left or right twice: step out of a blow", "wind", false},
	{"C and the stick forward: a kick breaks his guard", "Up twice: a kick breaks his guard", "boot", false},
	{"Swing the way the sign shows before the ring is empty", NULL, "target", false},
	{"Weapon over your head, then Z: fury", "Weapon over your head, then 2: fury", "flame", false},
	{"Hold still for a moment: your breath comes back", NULL, "lungs", false},
	{"Hold the weapon back for a moment: the next blow is heavy", NULL, "hammer", false},
	{"B takes what lies at your feet", NULL, "b", true},
	{"Hold B and swing: the weapon flies", NULL, "b", true}};
struct Pupil { u8 shown[HINTS]; u16 did[HINTS]; float fought, rest, t, tired; int now; bool good; int hits, blocks, tells, walls, signs; float fury; };
static Pupil pupils[2]; static u32 seen; static bool known;
static void clear(Pupil &p) { p = Pupil(); p.now = -1; p.rest = 14; }
void hintsForget() { for (auto &p : pupils) clear(p); known = true; seen = eventN; }
static void did(int s, int h) { if (s < 0 || s > 1 || !fighters[s].player) return; Pupil &p = pupils[s]; if (p.did[h] < 999) p.did[h]++; if (p.now == h && !p.good) { p.good = true; p.t = 1.0f; } }
static void listen() {
	while (const Event *e = eventNext(seen)) {
		const int a = e->who, d = e->whom; Pupil *D = d >= 0 && d < 2 && fighters[d].player ? &pupils[d] : NULL, *A = a >= 0 && a < 2 && fighters[a].player ? &pupils[a] : NULL;
		switch (e->type) {
		case E_TELL: for (int s = 0; s < 2; s++) if (a >= 0 && fighters[s].player && fighters[a].target == s) pupils[s].tells++; break;
		case E_HIT: case E_DENT: if (D) D->hits++; break;
		case E_BLOCK: if (D) D->blocks++, did(d, H_GUARD); break;
		case E_PARRY: did(d, H_PARRY); break; case E_DODGE: did(a, H_DODGE); break; case E_KICK: did(a, H_KICK); break;
		case E_SHIELD: if (A) A->walls++; break;
		case E_SIGN: if (A) A->signs++; break; case E_FINISH: did(a, H_FINISH); break; case E_FURY: did(a, H_FURY); break;
		case E_CHARGED: did(a, H_CHARGE); break; case E_PICK: did(a, H_TAKE); break; case E_THROW: did(a, H_THROW); break;
		default: break;
		}
	}
}
/* does this one fit right now, and is it needed */
static bool fits(int s, int h) {
	const Pupil &p = pupils[s]; const Fighter &v = fighters[s]; const Fighter *T = targetOf(v); const float r = T ? len(T->pos - v.pos) : 99; const Mind *m = T && !T->player ? &minds[T->id] : NULL; const Stats &old = profile.stats;
	switch (h) {
	case H_GUARD: return p.hits >= 4 && p.blocks < 2 && r < 3.5f;
	case H_PARRY: return p.did[H_PARRY] < 1 && old.parries < 12 && p.blocks + p.hits >= 6 && p.tells > 5 && r < 3 && m && m->st == M_WIND;
	case H_DODGE: return p.did[h] < 1 && p.hits >= 5 && r < 3.5f;
	case H_KICK: return p.did[h] < 1 && p.walls >= 4 && r < 2.6f;
	case H_FINISH: return p.did[h] < 1 && p.signs >= 2 && finishers[s].offer;
	case H_FURY: return p.did[h] < 1 && furies[s].bar >= .99f && !furies[s].on && p.fury > 5;
	case H_BREATH: return p.tired > 2.5f && r > 1.8f;
	case H_CHARGE: return p.did[h] < 1 && p.fought > 75 && r > 2.5f && r < 6;
	case H_TAKE: return !v.armed && p.did[h] < 2 && itemWeapon(v, 5) >= 0;
	default: return p.did[h] < 1 && old.throws < 5 && p.fought > 110 && r > 3.2f && r < 9 && v.armed;
	}
}
void hintsStep(float dt) {
	if (!known) hintsForget();
	listen(); if (hintsOff || !profile.set.hints || game.mode == G_TUTOR || game.state != R_FIGHT || game.stand || showing()) return;
	for (int s = 0; s < 2; s++) {
		const Fighter &v = fighters[s]; Pupil &p = pupils[s]; if (!v.player || v.state != ALIVE) { p.now = -1; continue; }
		const bool foes_ = targetOf(v); if (foes_) p.fought += dt; p.tired = v.stamina < .12f ? p.tired + dt : 0; p.fury = furies[s].bar >= .99f ? p.fury + dt : 0; p.rest -= dt;
		if (p.now < 0 && p.rest <= 0 && foes_ && !cameraShot(s)) for (int h = 0; h < HINTS; h++) if (p.shown[h] < 2 && fits(s, h)) { p.now = h; p.shown[h]++; p.t = 5.5f; p.good = false; break; }
		if (p.now < 0) continue;
		p.t -= dt; const auto &k = help[p.now]; const bool nun = v.pad < 0 || pads[v.pad].nunchuk; if (p.t <= 0) { p.now = -1; p.rest = p.good ? 12 : 26; continue; }
		hudHint(s, !nun && k.pad ? k.pad : k.nun, p.good ? "done" : k.icon, p.good || k.button ? "buttons" : "icons");
	}
}
