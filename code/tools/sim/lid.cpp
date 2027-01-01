/* How many blows does a shield on the Nunchuk stop that is held in one place? lid.sh */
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
int only = 0; static Foe doll;    /* stands there and does nothing */
static void still(Fighter &, Fighter *, Mind &m, Wish &w, float) { m.cool = 9; w.f = norm(v3(.8f, -.6f, .1f)); w.e = v3(0, 1, 0); w.rate = .2f; }
static int dummy(float ahead, float side = 0, const Foe &f = doll) { Spawn s; s.type = &f; s.placed = true; s.at = me.pos + v3(-sinf(me.yaw), 0, -cosf(me.yaw)) * ahead + v3(cosf(me.yaw), 0, -sinf(me.yaw)) * side; s.yaw = me.yaw + M_PI; int n = spawn(s); run(.6f); return n; }
static void fresh(int kind) { extern int only; (void)only; memset(count, 0, sizeof count); Kit k = {}; k.weapon = W_SWORD; k.build = 1; k.shield = true; game.side[1].kit = k; pads[0] = {}; pads[0].conn = pads[0].mp = pads[0].calibrated = pads[0].nunchuk = true; pads[0].q = pads[0].shield = QID; hazardN = 0; openFight(0); me.shieldKind = kind; run(.8f); listen(); memset(count, 0, sizeof count); }
int main() {
	autoKind = 0; printf("%-22s stopped of blows\n", "");
	/* he only hides behind it, and his breath is real: how much blood does it cost him, how often is his guard broken? */
	for (int kind : {SHIELD_BUCKLER, SHIELD_ROUND, SHIELD_TOWER}) for (int men : {1, 3}) {
		int st = 0, hit = 0, broken = 0; float lost = 0; for (int s = 0; s < 24; s++) { srand(s + 3); fresh(kind); pads[0].q = pose(20, -50, 0); for (int i = 0; i < men; i++) dummy(1.6f, i - (men - 1) * .5f, foes[s & 1 ? FOE_SWORDSMAN : FOE_PEASANT]); run(20, [&](float) { lost += fmaxf(0, 1 - me.blood); me.blood = 1; me.stun = fminf(me.stun, 1.1f); }); st += count[E_SHIELD]; hit += count[E_HIT]; broken += count[E_GUARD]; }
		printf("kind %d against %d, only hiding: stops %3d%%, guard broken %.1f and %.2f lives lost in 20 s\n", kind, men, 100 * st / (st + hit ? st + hit : 1), broken / 24.f, lost / 24);
	}
	for (int kind : {SHIELD_BUCKLER, SHIELD_ROUND, SHIELD_TOWER}) for (auto h : {v3(0, 0, 0), v3(-1, 0, 0), v3(1, 0, 0), v3(0, 1, 0), v3(0, -1, 0)}) {
		int st = 0, hit = 0; for (int s = 0; s < 24; s++) { srand(s + 3); fresh(kind); pads[0].q = pose(20, -50, 0); pads[0].up = h.y; pads[0].side = h.x; dummy(1.6f, 0, foes[s & 1 ? FOE_SWORDSMAN : FOE_PEASANT]); run(20, [&](float) { me.blood = 1; me.stamina = 1; me.stun = 0; for (auto &f : fighters) if (!f.player) f.blood = f.stamina = 1; }); st += count[E_SHIELD]; hit += count[E_HIT]; }
		printf("kind %d side %2.0f up %2.0f   %3d%% of %d\n", kind, h.x, h.y, 100 * st / (st + hit ? st + hit : 1), st + hit);
	}
}
