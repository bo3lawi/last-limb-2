/* Every rule once, through the buttons a player presses: check.sh prints one line for each and ends with how many failed. */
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
static void check(const char *what, bool ok) { if (!ok) { printf("      seen:"); for (int i = 0; i < E_USER; i++) if (count[i]) printf(" %d:%d(%d>%d n%d %.2f)", i, count[i], last[i].who, last[i].whom, last[i].n, last[i].power); printf("\n"); } printf("%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) failed++; }
#include "checkmoves.h"
int main(int n, char **) {
	simTalk = n > 1; srand(getenv("SEED") ? atoi(getenv("SEED")) : 4); autoKind = 0; doll = foes[FOE_PEASANT]; doll.brain = still; doll.name = "Doll"; doll.flags = 0; doll.health = 3; doll.mercy = 0;
	fresh(); int a = dummy(2); check("somebody is spawned and faced", a >= 0 && me.target == a && arenaCount(TEAM_ENEMY) == 1 && !arenaClear());
	for (int i = 0; i < 6 && alive(a); i++) { nun(0, 0, .6f, .25f); cut(); } check("clean cuts kill a peasant", !alive(a) && count[E_KILL] == 1 && me.kills == 1); run(2); check("the arena is clear", arenaClear());
	fresh(); a = dummy(1.2f); nun(2, 0, 0, .1f); run(.4f); check("C alone kicks", count[E_KICK] == 1 && last[E_KICK].whom == a);
	fresh(); a = dummy(1.2f); pads[0].ny = 1; nun(2, 0, 1, .1f); run(.4f); check("C with the stick forward kicks", count[E_KICK] == 1 && !count[E_DODGE]);
	fresh(); a = dummy(1.6f); V3 p = me.pos; nun(2, 1, 0, .1f); run(.4f); check("C with the stick aside steps", count[E_DODGE] == 1 && !count[E_KICK] && len(me.pos - p) > 1);
	fresh(); a = dummy(1.1f); nun(1, 0, 0, .1f); run(.4f); check("Z bashes with the shield", count[E_BASH] == 1 && last[E_BASH].whom == a);
	fresh(W_SPEAR); a = dummy(1.0f); nun(1, 0, 0, .1f); run(.4f); check("Z shoves with the shaft", count[E_BASH] + count[E_SHOVE] >= 1);
	fresh(W_SWORD, {}, false); a = dummy(1.2f); press(WPAD_BUTTON_UP); press(WPAD_BUTTON_UP); run(.4f); check("without Nunchuk: up twice kicks", count[E_KICK] == 1);
	fresh(W_SWORD, {}, false); a = dummy(1.6f); press(WPAD_BUTTON_LEFT); press(WPAD_BUTTON_LEFT); run(.4f); check("without Nunchuk: left twice steps", count[E_DODGE] == 1);
	fresh(W_SWORD, {}, false); a = dummy(1.1f); press(WPAD_BUTTON_2); run(.4f); check("without Nunchuk: 2 pushes", count[E_BASH] + count[E_SHOVE] >= 1);
	fresh(); a = dummy(2.5f, -1.5f); int b = dummy(2.5f, 1.5f); (void)b; run(.6f); int t = me.target; press(WPAD_BUTTON_RIGHT); int t1 = me.target; press(WPAD_BUTTON_LEFT); check("d-pad changes the target", t1 != t && me.target != t1);
	t = me.target; pads[0].nbtn = 2; run(.25f); pads[0].nx = t == a ? 1 : -1; run(.1f); check("C held and the stick changes the target", me.target != t); pads[0].nbtn = 0; pads[0].nx = 0;
	fresh(W_SWORD, {}, false); a = dummy(2.5f, -1.5f); b = dummy(2.5f, 1.5f); run(.6f); t = me.target; press(WPAD_BUTTON_MINUS); check("without Nunchuk: - changes the target", me.target != t);
	fresh(); a = dummy(1.25f); turn(QID, pose(0, 115, 0), .4f, 1.3f); check("held back the blow is charged", me.charged && count[E_CHARGED] == 1); fighters[a].stagger = 1; turn(pose(0, 115, 0), pose(0, -45, 0), .2f); check("and lands as a charged blow", count[E_CRIT] >= 1 && last[E_CRIT].n == C_CHARGED);
	fresh(); itemNew(W_MACE, me.pos + v3(.3f, .3f, 0), QID); run(1); const char *what = ""; int it = itemNear(me, &what); press(WPAD_BUTTON_B, .1f); run(.6f); check("B picks up the mace and lays down the sword", it >= 0 && me.weapon == W_MACE && itemWeapon(me, 2) >= 0);
	a = dummy(4); float blood = fighters[a].blood; turn(QID, pose(0, 100, 0), .3f, .1f); pads[0].down = pads[0].held = WPAD_BUTTON_B; run(.05f); turn(pose(0, 100, 0), pose(0, -40, 0), .2f, 1); pads[0].held = 0; check("B held and a swing throws it", count[E_THROW] == 1 && me.weapon == W_FIST); check("what is thrown hits", count[E_THROWN] >= 1 && fighters[a].blood < blood);
	for (int w : {W_KNIFE, W_HATCHET, W_BOTTLE, W_BOMB}) { fresh(); me.kit.off = w; me.kit.offN = me.knives = 3; a = dummy(3.5f); blood = fighters[a].blood; nun(1, 0, 0, .1f); run(2.2f);  char s[64]; sprintf(s, "Z throws: %s", weapons[w].name); check(s, count[E_THROW] == 1 && me.knives == 2 && (fighters[a].blood < blood || !alive(a))); }
	fresh(W_SWORD, {}, false); a = dummy(6); itemShoot(fighters[a], fighters[a].pos + v3(0, 1.3f, 0), norm(me.pos + v3(0, 1.3f, 0) - fighters[a].pos - v3(0, 1.3f, 0)) * 16); blood = me.blood; run(.8f); check("an arrow hurts", me.blood < blood);
	int back = 0; for (int i = 0; i < 20; i++) { fresh(W_SWORD, {}, false); a = dummy(6); itemShoot(fighters[a], fighters[a].pos + v3(0, 1.3f, 0), norm(me.pos + v3(0, 1.3f, 0) - fighters[a].pos - v3(0, 1.3f, 0)) * 16); run(.01f + .01f * i); turn(QID, pose(-60, 10, 0), .12f, .02f); turn(pose(-60, 10, 0), pose(60, 10, 0), .14f, .3f); back += count[E_DEFLECT] > 0; } check("arrows can be struck away", back > 2); printf("      %d of 20 moments\n", back);
	fresh(); a = dummy(3); fighters[a].mods.flags = 0; for (int s = 0; s < STATUSES; s++) if (s != ST_DOWN) { blood = fighters[a].blood; addStatus(fighters[a], s, 3, 1); run(1); bool on = fighters[a].status[s] > 0, cost = statusKinds[s].drain <= 0 || fighters[a].blood < blood; run(4); char c[64]; sprintf(c, "status: %s comes, works and goes", statusKinds[s].name); check(c, on && cost && fighters[a].status[s] <= 0); }
	fresh(); a = dummy(2); knockDown(fighters[a], v3(0, 1, -2), .8f, 1); bool down = !upright(fighters[a]); run(3); check("knocked down and up again", down && upright(fighters[a]) && count[E_KNOCK] == 1 && count[E_RISE] == 1);
	fresh(); knockDown(me, v3(0, 1, 2), .8f); run(3); check("so does the player", upright(me) && count[E_RISE] == 1);
	fresh(); a = dummy(2); b = dummy(3, 1); blast(fighters[a].pos + v3(0, .5f, 0), 2.5f, 1, 1); run(1); check("a blast throws people about", count[E_KNOCK] + count[E_KILL] >= 2);
	fresh(); a = dummy(2); check("arms and legs come off", cutOff(fighters[a], FARM_R, 1, v3(1, 0, 0)) && fighters[a].arms == 1); run(.5f); check("the head too, and that is the end", cutOff(fighters[a], HEAD, 1, v3(1, 0, 0))); run(.5f); if (alive(a)) kill(fighters[a], 0, 1, K_BY_HEAD); run(3); check("dead men leave their place", fighters[a].state == DOWN);
	fresh(); a = dummy(3); disarm(fighters[a], v3(0, 3, 0), 1); run(1); check("disarmed, the weapon lies there", fighters[a].weapon != doll.kit.weapon && count[E_DISARM] == 1 && itemWeapon(me, 9) >= 0);
	fresh(); Foe steel = doll; steel.kit.armor[A_CHEST] = AR_PLATE; steel.kit.armor[A_HELM] = AR_PLATE; a = dummy(2, 0, steel); finishRules.on = false; float ar = fighters[a].armor[CHEST]; for (int i = 0; i < 12 && fighters[a].armor[CHEST] > 0 && alive(a); i++) { nun(0, 0, .6f, .25f); cut(); } check("armour takes the blows and comes off", ar > 0 && count[E_DENT] + count[E_ARMOR] > 0); printf("      %d dents, %d pieces off, chest %.1f of %.1f\n", count[E_DENT], count[E_ARMOR], fighters[a].armor[CHEST], ar);
	for (int k : {HZ_SPIKES, HZ_FIRE, HZ_PIT, HZ_BLADE}) { static const char *s[] = {"", "spikes hurt", "fire burns", "a pit swallows", "the blade cuts"}; fresh(); a = dummy(3); hazards[0] = {(u8)k, fighters[a].pos, 1, 1, 0, 0}; hazardN = 1; blood = fighters[a].blood; run(6); check(s[k], !alive(a) || fighters[a].blood < blood); hazardN = 0; }
	fresh(); hazards[0] = {HZ_PIT, me.pos, 1, 1, 0, 0}; hazardN = 1; run(2); hazardN = 0; run(3); check("the player climbs out of a pit", alive(me) && me.blood < .9f && upright(me));
	/* the places of the crypt: a pillar with a pit close behind it must not throw him back in again and again */
	for (int k = 0; k < 3; k++) { fresh(); memset(&ground, 0, sizeof ground); ground.bound[0] = {true, 0, 0, 12, 0, 0}; ground.bounds = 1; ground.block[0] = k == 0 ? PlaceBlock{-4.5f, 1.6f, .58f, 3} : k == 1 ? PlaceBlock{-4.95f, 2.6f, .45f, .4f} : PlaceBlock{5, .3f, .45f, .4f}; ground.blocks = 1;
		hazards[0] = {HZ_PIT, k == 2 ? v3(6.1f, 0, -.65f) : v3(-6.1f, 0, 2.05f), .55f, 1.1f, 0, 0}; hazardN = 1; const PlaceBlock &b = ground.block[0]; const float side = k == 2 ? 1 : -1; me.firm = me.pos = v3(b.x + side * (b.r + .36f), 0, b.z); me.pos.x += side * .5f;
		memset(count, 0, sizeof count); run(5); check("out of a pit beside a pillar he falls in only once", alive(me) && count[E_HAZARD] == 1 && placeHazard(me.pos, .12f) < 0); hazardN = 0; memset(&ground, 0, sizeof ground); }
	/* a square room with a pillar in the middle, a wall and a fire */
	{ fresh(); memset(&ground, 0, sizeof ground); ground.bound[0] = {false, -5, -5, 0, 5, 7}; ground.bounds = 1; ground.block[0] = {0, 0, .6f, 3}; ground.blocks = 1; ground.wall[0] = {2, -5, 2, 0, 2}; ground.walls = 1; ground.gate[0] = {v3(0, 0, -4.6f), (float)M_PI}; ground.gates = 1; ground.spawn[0] = {false, 0, 5, 0}; ground.spawns = 1; placeReady();
	hazards[0] = {HZ_FIRE, v3(-3.5f, 0, 0), 1.5f, .5f, 0, 0}; hazardN = 1; openFight(0); run(1); check("the players begin where the arena says", fabsf(me.pos.z - 5) < .3f);
	float u; V3 no; check("blocks and walls stop arrows", placeHit(v3(0, 1, 5), v3(0, 1, -4), u, no) && no.z > .9f && placeHit(v3(1, 1, -3), v3(4, 1, -3), u, no) && no.x < -.9f && !placeSee(v3(0, 0, 3), v3(0, 0, -3)) && !placeHit(v3(1, 1, 3), v3(3, 1, 3), u, no));
	Foe f = foes[FOE_SWORDSMAN]; a = spawn(f, 0); float t0 = 0; while (a >= 0 && t0 < 14 && flat(fighters[a].pos - me.pos) > 2) { run(.1f); t0 += .1f; me.blood = 1; } printf("      %.1f s on the way\n", t0); check("he walks round the pillar, not through the fire", a >= 0 && t0 < 13 && !count[E_HAZARD]);
	/* his sword lies in the fire: he may look at it for a moment, then he takes it or fights without it */
	for (int far = 0; far < 2; far++) { fresh(); hazards[0] = {HZ_FIRE, v3(-2.8f, 0, 2), far ? 1.5f : .45f, 3, 0, 0}; hazardN = 1; a = spawn(foes[FOE_DEADKNIGHT], 0); run(1); me.pos = v3(3, 0, 3); fighters[a].pos = v3(-.9f, 0, 2); fighters[a].stagger = 0; disarm(fighters[a], v3(0, 2, 0), 1); for (auto &i : items) i.mode = IT_NONE; itemNew(W_GREAT, v3(-2.9f, .2f, 2), QID);
		float idle = 0, worst = 0, close = 9; bool armed = false; for (int i = 0; i < 100 && alive(a); i++) { const V3 was = fighters[a].pos; run(.1f); me.blood = 1; armed |= fighters[a].weapon != W_FIST; idle = flat(fighters[a].pos - was) < .01f && minds[a].st == M_GUARD && fighters[a].weapon == W_FIST && flat(fighters[a].pos - me.pos) > 2 ? idle + .1f : 0; worst = fmaxf(worst, idle); close = fminf(close, flat(fighters[a].pos - me.pos)); }
		printf("      stood still for %.1f s, %s, came as near as %.1f m\n", worst, armed ? "has it back" : "bare hands", close); check(far ? "a weapon deep in the fire: he fights without it" : "a weapon in the fire does not hold him up", worst < 2 && close < 2.2f && (!far || !armed)); hazardN = 0; }
	/* a limb in the hand points away from him, and he can throw it */
	for (int k : {FARM_R, UARM_L, SHIN_L, THIGH_R, HEAD}) { fresh(); hazardN = 0; me.pos = v3(0, 0, 4); a = dummy(1.6f); cutOff(fighters[a], k, 1, v3(1, 0, 0)); int n = -1; for (int i = 0; i < MAXBODY; i++) if (bodies[i].used && bodies[i].owner == OWN_LOOSE && bodies[i].bone == k) n = i;
		const bool got = n >= 0 && itemTake(me, PART + n); run(.5f); if (alive(a)) kill(fighters[a], 0, 1, K_BY_BLOOD); run(.5f); const float out = me.held >= 0 ? dot(bodies[me.held].pos - me.hand, rot(me.q, v3(0, 0, -1))) : -9; a = dummy(4); const float had = fighters[a].blood; turn(QID, pose(0, 100, 0), .3f, .1f); pads[0].down = pads[0].held = WPAD_BUTTON_B; run(.05f); turn(pose(0, 100, 0), pose(0, -40, 0), .2f, 1); pads[0].held = 0;
		printf("      part %d: %.2f m ahead of the hand, thrown: blood %.2f -> %.2f\n", k, out, had, fighters[a].blood); check("a limb in the hand points forward and can be thrown", got && out > .08f && me.held < 0 && count[E_THROW] == 1); }
	bool in = true; for (int i = 0; i < 40; i++) { V3 q = placeClamp(v3(rnd2() * 9, 0, rnd2() * 9), .35f); in &= q.x > -4.7f && q.x < 4.7f && q.z > -4.7f && q.z < 6.7f && flat(q) > .9f; } check("nobody stands in a wall", in);
	for (int i = 0; i < 10; i++) spawn(foes[FOE_PEASANT], i * .1f); run(12, [&](float) { me.blood = 1; }); for (auto &b : bodies) if (b.used && b.owner == OWN_LOOSE) in &= b.pos.x > -5.7f && b.pos.x < 5.7f && b.pos.z > -5.7f && b.pos.z < 7.7f; check("nor do loose things leave", in); placePlain(); }
	{ Mods m; m.flags = MF_KICK_KNOCK; fresh(W_SWORD, m); a = dummy(1.2f); nun(2, 0, 0, .1f); run(.4f); check("mods: kicks knock down", count[E_KNOCK] == 1); }
	{ Mods m; m.flags = MF_SECOND_LIFE; fresh(W_SWORD, m); wound(me, 5, -1, K_BY_BLOOD); run(3); bool up = alive(me); wound(me, 5, -1, K_BY_BLOOD); run(4); check("mods: a second life, once", up && !alive(me) && game.state == R_LOST); }
	{ Mods m; m.leech = .5f; fresh(W_SWORD, m); a = dummy(1.7f); me.blood = .5f; nun(0, 0, .6f, .2f); fighters[a].stagger = 1; cut(); check("mods: leech gives blood", me.blood > .5f); }
	{ Mods m; m.regen = .02f; fresh(W_SWORD, m); me.blood = .5f; run(5); check("mods: regen", me.blood > .55f); }
	{ Mods m; m.flags = MF_THROW_STAY; fresh(W_HATCHET, m); a = dummy(4); turn(QID, pose(0, 100, 0), .3f, .1f); pads[0].down = pads[0].held = WPAD_BUTTON_B; run(.05f); turn(pose(0, 100, 0), pose(0, -40, 0), .2f, .1f); pads[0].held = 0; bool gone = me.weapon == W_FIST; run(4); check("mods: the thrown weapon comes back", gone && me.weapon == W_HATCHET); }
	for (int fx = FX_FIRE; fx < FXS; fx++) { Mods m; m.fx = fx; fresh(W_SWORD, m); a = dummy(1.7f); fighters[a].mods.flags = MF_UNDEAD; if (fx == FX_POISON) fighters[a].mods.flags = 0; me.blood = .5f; bool any = false; for (int i = 0; i < 4 && alive(a) && !any; i++) { nun(0, 0, .6f, .25f); cut(); for (int s = 0; s < STATUSES; s++) any |= fighters[a].status[s] > 0 && s != ST_BLEED; any |= fx == FX_LEECH && me.blood > .5f; } static const char *s[] = {"", "fire", "frost", "poison", "leech", "thunder", "holy"}; char c[64]; sprintf(c, "blade of %s", s[fx]); check(c, any || !alive(a)); }
	fresh(); for (int i = 0; i < 12; i++) spawn(foes[FOE_PEASANT], i * .1f); run(3); int on = 0; for (auto &f : fighters) on += f.state == ALIVE; check("twelve are sent, eight stand, the others wait", on == MAXF && arenaCount(TEAM_ENEMY) == 12);
	arenaDrop(); check("the waiting ones can be dropped", arenaCount(TEAM_ENEMY) == MAXF - 1);
	fresh(); a = dummy(3); fighters[a].busy = 2; p = fighters[a].pos; run(1); check("busy: nobody leads him", len(fighters[a].pos - p) < .05f); me.safe = 1; blood = me.blood; wound(me, .3f, a, K_BY_BLOOD); check("safe: nothing hurts", me.blood == blood);
	pads[1] = pads[0]; pads[1].conn = true; game.side[0].kit = game.side[1].kit; memset(count, 0, sizeof count); openFight(0, 1); run(.5f); a = dummy(2); check("two on one side", foe.player && foe.team == me.team && !hostile(foe, me) && hostile(foe, fighters[a]) && a > 1); kill(foe, 0, a, K_BY_BLOOD); run(4); bool goes = game.state == R_FIGHT && !alive(foe); check("one falls, the other goes on, and he can be raised", goes && playerRise(0) && alive(foe));
	fightEnd(R_WON); run(1); check("the mode ends it", game.state == R_WON);
	/* nobody hangs in the air: a leap that is cut short in its highest moment has to end on the ground */
	for (int how = 0; how < 5; how++) {
		static const char *const name[] = {"leap: broken off by a finisher he comes down", "leap: knocked down in the air he gets up on the ground", "leap: killed in the air he comes down", "leap: a whole one ends on the ground", "leap: held up by the entrance of a boss he still comes down"};
		static const Attack hop[] = {{"Leap", SW_LEAP}};
		fresh(); a = dummy(3); Fighter &V = fighters[a]; Mind &m = minds[a]; m.list = hop; m.n = 1; m.now = 0; m.atk = SW_LEAP; m.st = M_SWING; m.t = 0; m.dur = .46f; doll.brain = brainSoldier; me.safe = 9;
		float top = 0, worst = 0; for (int i = 0; i < 14; i++) { run(1 / 60.f); top = fminf(top, V.drop); }
		if (how == 0) V.busy = 1.2f;
		if (how == 1) knockDown(V, v3(0, 1, -1), .6f, 1);
		if (how == 2) kill(V, 1, 1, K_BY_BLOOD);
		for (int i = 0; i < 80; i++) { if (how == 4) V.busy = .06f; run(1 / 60.f); if (i > 26 && V.state != DOWN && V.fallen <= 0 && (how == 4 || !(m.st == M_SWING && m.atk == SW_LEAP))) worst = fminf(worst, V.drop); }
		if (simTalk) printf("      %.2f high, later %.2f\n", -top, -worst);
		check(name[how], top < -.3f && worst > -.03f); doll.brain = still;
	}
	theRest(); fists();
	/* the same angle over the one shoulder or the other: the way there decides, a blow from there lands, and the hand never jumps */
	for (int left = 0; left < 2; left++) for (int over = 0; over < 2; over++) {
		static const char *const name[] = {"shoulder: up and over the head, the hand is at its own one", "shoulder: round the far side, the hand is at the other one"}; const float k = left ? -1 : 1;
		fresh(); me.lefty = left; a = dummy(1.25f); me.safe = 9; const float fresh_ = fighters[a].blood; auto at = [&] { return rot(conj(rotY(me.yaw)), me.hand - me.pos).x * k; }; float jump = 0; V3 was = me.hand; auto go = [&](float y, float p, float t) { const Q q = pads[0].q, b = pose(y * k, p, 0); turn(q, b, t, 0); jump = fmaxf(jump, len(me.hand - was) / t); was = me.hand; };
		if (over == 0) { go(0, 60, .15f); go(0, 95, .1f); } else { go(60, 20, .15f); go(100, 15, .1f); }
		go(-32, 155, .2f); run(.4f); const float x = at(); if (simTalk) printf("      hand %.2f to the side, %.1f m/s\n", x, jump);
		check(name[over], over ? x < -.12f : x > .12f);
		const Q from = pads[0].q; fighters[a].stagger = 1; if (over == 0) { turn(from, pose(0, 80, 0), .12f, 0); turn(pose(0, 80, 0), pose(0, -35, 0), .18f, 0); } else { turn(from, pose(95 * k, 12, 90), .12f, 0); turn(pose(95 * k, 12, 90), pose(-75 * k, -4, 90), .22f, 0); }
		run(.2f); check("shoulder: a blow from there lands", !alive(a) || fighters[a].blood < fresh_);
	}
	/* a slow blade that slides over somebody is noticed and does no harm, goes on its way, and the real blow after it lands */
	{ fresh(); const int a = dummy(1.5f); Fighter &D = fighters[a]; D.stagger = 1; const float was = D.blood; int bodies_ = D.arms * 10 + D.legs; turn(pads[0].q, pose(-60, -4, 90), .25f, .2f); memset(count, 0, sizeof count);
		D.stagger = 1; turn(pose(-60, -4, 90), pose(60, -4, 90), 3.2f, 0); const V3 f = rot(conj(rotY(me.yaw)) * me.q, v3(0, 0, -1));
		check("touch: a slow blade is noticed", count[E_GRAZE] >= 1 && count[E_GRAZE] < 9); check("touch: no harm, no hit", alive(a) && D.blood >= was && D.arms * 10 + D.legs == bodies_ && !count[E_HIT] && !count[E_DENT]);
		check("touch: the sword goes on", fabsf(f.x) > .6f); D.stagger = 1; cut(); check("touch: the real blow lands", !alive(a) || D.blood < was); }
	/* dead men: on each other and not in each other, nobody hangs in the air when the lower one goes, and a runner falls onwards */
	{ auto lay = [&](V3 at, float h) { const int a = dummy(1.5f); Fighter &D = fighters[a]; for (int i = 0; i < BONES; i++) if (has(D.c, i)) bodies[D.c.body[i]].pos += at + v3(0, h, 0) - v3(D.pos.x, 0, D.pos.z); const int c = D.c.body[CHEST]; collapse(D.c, v3(0, 0, 0)); D.state = DOWN; return c; };
		fresh(); const V3 at = me.pos + v3(0, 0, -3); const int a = lay(at, 0); run(4); const V3 p = bodies[a].pos; const int b = lay(v3(p.x, 0, p.z), .9f); float worst = 9; run(5, [&](float t) { if (t > 1) worst = fminf(worst, len(bodies[a].pos - bodies[b].pos)); });
		int near = 0; float least = 9; for (auto &x : bodies) for (auto &y : bodies) if (&x < &y && x.used && y.used && x.owner == OWN_LOOSE && y.owner == OWN_LOOSE && x.man != y.man && x.bone <= HEAD && y.bone <= HEAD) { const float d = len(x.pos - y.pos); least = fminf(least, d); near += d < .5f; }
		printf("      two dead: chests %.2f apart, nearest lumps %.2f, %d near\n", worst, least, near); check("dead men: not in each other", least > .15f);
		bool still = true; for (auto &x : bodies) if (x.used && x.dyn && x.owner == OWN_LOOSE && !x.asleep) still = false; check("dead men: both lie still", still);
		const int was = bodies[a].man; for (int i = 0; i < MAXBODY; i++) if (bodies[i].used && bodies[i].owner == OWN_LOOSE && bodies[i].man == was) bodyFree(i);
		run(3); float top = 0; for (auto &x : bodies) if (x.used && x.owner == OWN_LOOSE && x.bone <= HEAD) top = fmaxf(top, x.pos.y); printf("      highest afterwards %.2f\n", top); check("dead men: the upper one comes down", top < .35f); }
	{ float far[2]; for (int k = 0; k < 2; k++) { fresh(); const int a = dummy(4); Fighter &D = fighters[a]; for (int i = 0; i < 12; i++) { for (int n = 0; n < BONES; n++) if (has(D.c, n)) bodies[D.c.body[n]].pos.x += k * .05f; bodiesMoved(1 / 60.f); }
			const float x = bodies[D.c.body[PELVIS]].pos.x; const int h = D.c.body[PELVIS]; collapse(D.c, v3(0, 0, 0)); D.state = DOWN; run(2); far[k] = bodies[h].pos.x - x; }
		printf("      falls %.2f m standing, %.2f m running\n", far[0], far[1]); check("dead men: a runner falls onwards", far[1] > far[0] + .3f); }
	/* the shield of a player: thrown with B and Z, taken again with B, given back when it is out of reach */
	{ const auto hurl = [] { pads[0].down = pads[0].held = WPAD_BUTTON_B; run(.08f); nun(1, 0, 0, .1f); run(.1f); pads[0].held = 0; run(.05f); };
		fresh(); run(.1f); check("a shield is on the arm", me.shield.p.y > 0 && carries(me)); int hits = 0; float cost = 0; for (int i = 0; i < 10; i++) { fresh(); a = dummy(3 + i * .4f); const float was = fighters[a].blood; hurl(); if (i == 0) check("B and Z throw the shield, not the sword, and nobody bashes", me.noShield && me.shield.p.y <= 0 && me.weapon == W_SWORD && !count[E_BASH] && count[E_THROW] == 1); run(2); hits += count[E_THROWN]; cost += was - fighters[a].blood; }
		printf("      %d of 10 hit, %.2f blood each\n", hits, cost / 10); check("it hits what he looks at", hits >= 9 && cost > .1f);
		fresh(); a = dummy(3); hurl(); run(2.5f); const int at = me.shieldAt; check("then it lies there", at >= 0 && items[at].mode == IT_LIES && me.noShield); const V3 p0 = itemPlace(at); fighters[a].pos = me.pos + v3(9, 0, 0); me.pos = p0 + v3(0, 0, .3f); me.pos.y = 0; run(.1f); const char *what = ""; const int n = itemNear(me, &what); check("B offers it", n == at && !strcmp(what, "Shield")); press(WPAD_BUTTON_B, .1f); run(.6f); check("and puts it on the arm again, sword in hand", !me.noShield && me.shield.p.y > 0 && me.weapon == W_SWORD && !items[at].mode);
		fresh(); hurl(); run(2); me.pos += v3(0, 0, 60); fightStep(1 / 60.f); check("out of reach it comes back by itself", !me.noShield && me.shieldAt < 0);
		fresh(); hurl(); run(.6f); a = dummy(1.1f); run(.2f); nun(1, 0, 0, .1f); run(.4f); check("without it Z still pushes", me.noShield && count[E_BASH] + count[E_SHOVE] >= 1);
		fresh(W_GREAT); a = dummy(3); hurl(); run(.5f); check("no shield with two hands on the sword: Z pushes as before", !me.noShield && me.weapon == W_GREAT);
		fresh(W_SWORD, {}, false); a = dummy(3); hurl(); check("none without the Nunchuk", !me.noShield && !count[E_THROW]);
		fresh(); me.noShield = true; run(.2f); check("a player who wants none has none", me.shield.p.y <= 0 && !shieldAt(me, me.pos + v3(0, 1.1f, 0) + facing(me) * .4f));
		/* with everything a shield goes with: rested, out of breath, and with Z pressed a moment before B */
		{ int bad = 0; for (int i = 0; i < ARMS; i++) { const int w = armAt(i); for (int how = 0; how < 3; how++) { fresh(w); a = dummy(3); run(.1f); const bool has_ = carries(me); if (how == 1) me.stamina = .03f;
				if (how == 2) { nun(1, 0, 0, .05f); pads[0].down = pads[0].held = WPAD_BUTTON_B; nun(1, 0, 0, .05f); pads[0].held = 0; run(.3f); } else { hurl(); run(.3f); }
				const bool gone = me.noShield, ok = weapons[w].shield > 0 ? has_ && gone && me.weapon == w : !gone && me.weapon == w; if (!ok) { bad++; printf("      %s, way %d: %s\n", weapons[w].name, how, gone ? "thrown" : "not thrown"); } } } check("every weapon with a shield can throw it, tired or not", !bad); }
		/* what the kinds are good for */
		{ float size[3], feet[3], cost[3], rest[3]; bool beats[3]; static const u8 kind[3] = {SHIELD_BUCKLER, SHIELD_ROUND, SHIELD_TOWER}; const auto as = [&](int k) { me.shieldKind = kind[k]; };
			for (int k = 0; k < 3; k++) { fresh(); as(k); run(.1f); size[k] = shieldSize(me); const V3 p = me.pos; run(1, [&](float) { pads[0].ny = 1; }); pads[0].ny = 0; feet[k] = len(me.pos - p);
				fresh(); as(k); run(.6f); beats[k] = shieldBeat(me) > PARRY; pads[0].side = .5f; pads[0].up = .4f; run(.05f); beats[k] = !beats[k] && shieldBeat(me) > PARRY; pads[0].side = pads[0].up = 0; fresh(); as(k); a = dummy(1.1f); run(.1f); nun(1, 0, 0, .1f); rest[k] = me.bashRest; cost[k] = shieldKinds[shieldClass(kind[k])].cost; }
			printf("      size %.2f %.2f %.2f, walks %.2f %.2f %.2f m, next bash %.2f %.2f %.2f\n", size[0], size[1], size[2], feet[0], feet[1], feet[2], rest[0], rest[1], rest[2]);
			check("shields: small, round, large cover more and more", size[0] < size[1] && size[1] < size[2]); check("shields: the larger the slower", feet[0] > feet[1] && feet[1] > feet[2]); check("shields: only the small one parries when it is moved", beats[0] && !beats[1] && !beats[2]); check("shields: the small one bashes again sooner", rest[0] < rest[1] && rest[1] < rest[2]); }
		Foe bearer = doll; bearer.kit.shield = bearer.look.shield = true; bearer.kit.weapon = W_MACE; a = dummy(1.2f, 0, bearer); const bool had = fighters[a].hasShield; const int s = fighters[a].c.body[SHIELD]; cutOff(fighters[a], FARM_L, 1, v3(1, 0, 0)); run(2); fighters[a].pos = me.pos + v3(9, 0, 0);
		if (had && bodies[s].used) { me.pos = v3(bodies[s].pos.x, 0, bodies[s].pos.z + .3f); run(.1f); for (int k = 0; k < 6 && me.noShield; k++) { const int m = itemNear(me); if (m < 0) break; itemTake(me, m); run(.4f); } } check("the shield of an enemy goes to the empty arm", had && !me.noShield);
	}
	printf("%d failed\n", failed); return failed > 0;
}
