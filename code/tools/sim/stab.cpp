/* Is stabbing any use? A made-up hand pushes at somebody who only stands there, as unsteadily as a real one: the aim is off, the wrist turns during the push. The push goes through the filter of input.cpp. stab.sh [pushes] */
#include "../../source/dress.h"
#include "../../source/rules.h"
#include "../../source/mind.h"
#include "../../source/items.h"
#include "../../source/place.h"
#include "../../source/people.h"
#include "../../source/finisher.h"
#include "../../source/style.h"
#include <wiiuse/wpad.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <functional>
bool simTalk; Pad pads[4]; float halfW = 320; bool wide; void inputRumble(int, float) {} void inputRecentre(int) {} void play(Snd, float, float) {}
void rect(float, float, float, float, Col) {} void text(Font, float, float, float, Col, int, const char *, ...) {} void fitText(Font, float, float, float, float, Col, int, const char *) {}
Col shade(Col c, V3) { return c; } void tri(V3, V3, V3, Col) {} void quad(V3, V3, V3, V3, Col) {} void quad4(V3, Col, V3, Col, V3, Col, V3, Col) {} void box(const Xf &, V3, V3, Col) {}
V3 lightDir, camPos, camRight, camUp; bool inView(V3, float) { return true; } extern int autoKind;
static u32 seen; static int count[E_USER + 1], failed; static Event last[E_USER + 1];
static void listen() { while (const Event *e = eventNext(seen)) { count[e->type]++; last[e->type] = *e; } }
static void run(float t, std::function<void(float)> hand = NULL) { for (float x = 0; x < t; x += 1 / 60.f) { if (hand) hand(x); fightStep(1 / 60.f); pads[0].down = 0; listen(); } if (simTalk && t > .3f) for (auto &f : fighters) if (f.state == ALIVE) printf("      %d at %.2f %.2f blood %.2f stagger %.2f weapon %d\n", f.id, f.pos.x, f.pos.z, f.blood, f.stagger, f.weapon); }
static Q pose(float yaw, float pitch, float roll) { return rotY(yaw * M_PI / 180) * rotX(pitch * M_PI / 180) * rotZ(roll * M_PI / 180); }
/* the remote goes from one angle to the other within t seconds */
static void turn(Q a, Q b, float t, float after = .2f) { V3 w = qlog(b * conj(a)) * (1 / t); run(t, [&](float x) { pads[0].q = nlerp(a, b, fminf(1, x / t)); pads[0].w = rot(conj(pads[0].q), w); }); pads[0].q = b; pads[0].w = v3(0, 0, 0); run(after); }
static void press(u32 b, float t = .05f) { pads[0].down = b; pads[0].held |= b; run(t); pads[0].held &= ~b; run(.02f); }
static void nun(u8 b, float x, float y, float t) { pads[0].nbtn = b; pads[0].nx = x; pads[0].ny = y; run(t); pads[0].nbtn = 0; pads[0].nx = pads[0].ny = 0; }
static void cut() { turn(pads[0].q, pose(-95, 12, 90), .3f, .12f); turn(pose(-95, 12, 90), pose(75, -4, 90), .22f, .15f); }
static Foe doll;    /* stands there and does nothing */
static void still(Fighter &, Fighter *, Mind &m, Wish &w, float) { m.cool = 9; w.f = norm(v3(.8f, -.6f, .1f)); w.e = v3(0, 1, 0); w.rate = .2f; }
static int dummy(float ahead, float side = 0, const Foe &f = doll) { Spawn s; s.type = &f; s.placed = true; s.at = me.pos + v3(-sinf(me.yaw), 0, -cosf(me.yaw)) * ahead + v3(cosf(me.yaw), 0, -sinf(me.yaw)) * side; s.yaw = me.yaw + M_PI; int n = spawn(s); run(.6f); return n; }
static void fresh(int weapon = W_SWORD, Mods m = {}, bool nunchuk = true) {
	memset(count, 0, sizeof count); Kit k = {}; k.weapon = weapon; k.build = 1; game.side[1].kit = k; game.side[1].mods = m; pads[0] = {}; pads[0].conn = pads[0].mp = pads[0].calibrated = true; pads[0].nunchuk = nunchuk; pads[0].q = pads[0].shield = QID;
	hazardN = 0; openFight(0); run(1); listen(); memset(count, 0, sizeof count);
}
#ifdef LL_OLDPUSH
static float pushOf(float f, float sp) { return sp > 3.5f || fabsf(f) < .12f ? 0 : f; }
#endif
static float gauss() { return (rnd2() + rnd2() + rnd2()) * .6f; }
int main(int n, char **v) {
	const int N = n > 1 ? atoi(v[1]) : 200; autoKind = 0; doll = foes[FOE_SWORDSMAN]; doll.brain = still; doll.flags = 0; doll.mercy = 0; doll.skill = .1f;
	struct { const char *name; u8 mode; bool versus; } where[] = {{"story", G_OPEN, false}, {"duel", G_QUICK, false}, {"duel for two", G_VERSUS, true}};
	for (auto &k : where) { printf("%-13s %-10s hurts  blood a push  pricks  pushes to the end   (cuts: blood a cut)\n", k.name, "");
	for (int w : {W_SWORD, W_DAGGER, W_RAPIER, W_SPEAR, W_TRIDENT, W_HALBERD}) for (float wob : {1.5f, 3.f}) {
		srand(7); int hurts = 0, pricks = 0, ends = 0; float lost = 0;
		for (int i = 0; i < N; i++) {
			fresh(w); int a = dummy(fminf(weapons[w].reach * .92f, 2.2f)); if (a < 0) continue; game.mode = k.mode; game.versus = k.versus; Fighter &D = fighters[a]; me.stamina = 1; me.rush = 0; const float was = D.blood;
			V3 to_ = rot(rotY(-me.yaw), D.pos + v3(0, 1.25f, 0) - me.hand); const float yaw = atan2f(-to_.x, -to_.z) * 57.3f + gauss() * 7, pit = atan2f(to_.y, len(v3(to_.x, 0, to_.z))) * 57.3f + gauss() * 7;
			turn(pads[0].q, pose(yaw, pit, 0), .3f, .25f);
			const float T = .25f + .2f * rnd(), hard = 1.f + 1.4f * rnd(), way = rnd() < .5f ? -1 : 1, tilt = way * wob; const bool turnBack = rnd() < .5f; float tv = 0, reach = 0, ang = 0; memset(count, 0, sizeof count);
			run(T + .5f, [&](float x) { const float h = 1 / 240.f; for (int j = 0; j < 4; j++) { const float u = (x + j * h) / T; const bool on = u < 1; const float W = on ? tilt * (turnBack ? sinf(2 * M_PI * u) : sinf(M_PI * u)) : 0; ang += W * h;
				tv = (tv + pushOf(on ? hard * M_PI / T * sinf(2 * M_PI * u) / 9.8f : 0, fabsf(W)) * PUSH_GAIN * 9.8f * h) * (1 - 4 * h); reach = clampf((reach + tv * h) * (1 - 4 * h), -.1f, .35f);
				pads[0].w = v3(W, 0, 0); } pads[0].q = pose(yaw, pit + ang * 57.3f, 0); pads[0].thrust += (reach - pads[0].thrust) * .5f; });
			const float l = was - (alive(a) ? D.blood : 0); hurts += l > .04f; lost += l; ends += !alive(a); pricks += l > 0 && l <= .04f; pads[0].thrust = 0;
		}
		float cuts = 0; if (wob < 2) { srand(7); for (int i = 0; i < N / 2; i++) { fresh(w); int a = dummy(weapons[w].strike * .95f); if (a < 0) continue; game.mode = k.mode; game.versus = k.versus; const float was = fighters[a].blood; cut(); cuts += was - (alive(a) ? fighters[a].blood : 0); } }
		printf("   %-14s wrist %.1f  %3d%%  %.2f  %3d%%  dead at once %3d%%", weapons[w].name, wob, hurts * 100 / N, lost / N, pricks * 100 / N, ends * 100 / N); if (wob < 2) printf("   cut %.2f", cuts / (N / 2)); printf("\n");
	} }
	return 0;
}
