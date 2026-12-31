/* States that last for a while: burning, bleeding ... */
#include "rules.h"
const StatusKind statusKinds[STATUSES] = {
	{"Burning", .042f, 1, .7f, 6, {255, 150, 60, 255}},
	{"Bleeding", .030f, 1, 1, 8, {206, 40, 44, 255}},
	{"Frozen", 0, .55f, .8f, 6, {150, 210, 255, 255}},
	{"Poisoned", .022f, .9f, .35f, 12, {140, 210, 90, 255}},
	{"Stunned", 0, .3f, 1, 2, {255, 236, 160, 255}},
	{"Down", 0, 0, 1, 3, {255, 246, 232, 255}},
};
void addStatus(Fighter &f, int st, float t, int by, float dose) {
	if (f.state != ALIVE || f.safe > 0 || (drill.on && f.player)) return;
	const u32 no = f.mods.flags;
	if ((st == ST_BURN && no & MF_NOFIRE) || (st == ST_SLOW && no & MF_NOFROST) || (st == ST_STUN && no & MF_NOSTUN) ||
		(st == ST_POISON && no & (MF_NOPOISON | MF_UNDEAD)) || (st == ST_BLEED && no & MF_BLOODLESS)) return;
	if (st != ST_DOWN) t *= f.mods.resist * (by >= 0 ? fighters[by].mods.status : 1);
	if (st == ST_BURN) f.status[ST_SLOW] = 0;                     /* fire and ice put each other out */
	if (st == ST_SLOW) f.status[ST_BURN] = 0;
	bool begins = f.status[st] <= 0;
	f.status[st] = fminf(fmaxf(f.status[st], t) + (begins ? 0 : t * .3f), statusKinds[st].most); f.dose[st] = begins ? dose : fminf(f.dose[st] + dose * .35f, 2.5f); f.statusBy[st] = by;
	if (st == ST_STUN) { stagger(f, t); f.stun = fmaxf(f.stun, human(f) ? t : 0); }
	if (begins) event(E_STATUS, by, f.id, f.pos + v3(0, 1.2f, 0), t, st);
}
void clearStatus(Fighter &f) { for (int i = 0; i < STATUSES; i++) f.status[i] = 0; }
float slowed(const Fighter &f) {
	float k = 1; for (int i = 0; i < STATUSES; i++) if (f.status[i] > 0) k *= statusKinds[i].walk;
	return k;
}
void statusStep(Fighter &f, float dt) {
	if (f.state != ALIVE) return;
	for (int i = 0; i < STATUSES; i++) {
		if (f.status[i] <= 0) continue;
		f.status[i] -= dt; const StatusKind &k = statusKinds[i];
		V3 at = f.pos + v3(rnd2() * .2f, .5f + rnd() * 1.0f, rnd2() * .2f);
		if (i == ST_BURN && rnd() < dt * 30) { drops[rand() % 380] = {at, v3(rnd2() * .3f, 1.2f + rnd(), rnd2() * .3f), .5f, .018f, {255, (u8)(130 + rand() % 90), 50, 255}, false}; }
		if (i == ST_BLEED && rnd() < dt * 5) bleed(at, v3(rnd2(), 0, rnd2()), 1, .6f, .5f);
		if (f.status[i] <= 0) { f.status[i] = 0; event(E_STATUS_END, -1, f.id, f.pos, 0, i); }
		if (k.drain > 0) wound(f, k.drain * f.dose[i] * dt, f.statusBy[i], i == ST_BURN ? K_BY_FIRE : i == ST_POISON ? K_BY_POISON : K_BY_BLOOD);
		if (f.state != ALIVE) return;
	}
	if (f.mods.regen > 0) heal(f, f.mods.regen * dt);
}
