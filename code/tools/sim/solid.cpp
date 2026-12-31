/* A hand that cannot be stopped and a blade that can: solid.sh leads a made up remote into walls, round pillars, down on shields, through crowds and corpses, for every weapon,
 * and measures what a person would feel. For each path: deepest place of the blade in something (cm), trembling (turns of the blade's direction a second that the hand did not make),
 * how long it takes to be back at the hand once the way is free (s), longest time it hung far behind (s). */
#include "../../source/rules.h"
#include "../../source/solid.h"
#include "../../source/people.h"
#include "stub/quiet.h"
#include <functional>
#include <string.h>
#include <time.h>
static int failed; static bool all_; static Foe doll;
static void still(Fighter &, Fighter *, Mind &m, Wish &w, float) { m.cool = 9; w.f = norm(v3(.8f, -.6f, .1f)); w.e = v3(0, 1, 0); w.rate = .2f; }
static void across_(Fighter &, Fighter *, Mind &m, Wish &w, float) { m.cool = 9; w.f = norm(v3(-1, .15f, -.55f)); w.e = v3(0, 1, 0); w.rate = .2f; }
static Q pose(float yaw, float pitch, float roll) { return rotY(yaw * M_PI / 180) * rotX(pitch * M_PI / 180) * rotZ(roll * M_PI / 180); }
struct Key { float t, yaw, pitch, roll; };
struct Got { float deep, shake, back, stuck, worst; bool bad; int touched; float blood, in; };
static void fresh(int weapon) { Kit k = {}; k.weapon = weapon; k.build = 1; game.side[1].kit = k; game.side[1].mods = {}; pads[0] = {}; pads[0].conn = pads[0].mp = pads[0].calibrated = true; pads[0].nunchuk = true; pads[0].q = pads[0].shield = QID; hazardN = 0; placePlain(); solidReset(); openFight(0); me.safe = 99; me.locked = false; }
static int dummy(float ahead, float side, const Foe &f = doll) { Spawn s; s.type = &f; s.placed = true; s.at = me.pos + v3(-sinf(me.yaw), 0, -cosf(me.yaw)) * ahead + v3(cosf(me.yaw), 0, -sinf(me.yaw)) * side; s.yaw = me.yaw + M_PI; return spawn(s); }
static void run(float t, std::function<void()> each = NULL) { for (float x = 0; x < t; x += 1 / 60.f) { fightStep(1 / 60.f); if (each) each(); } }
static V3 tipOf(V3 h, Q q, float z) { return h + rot(q, v3(0, 0, -z)); }
/* how deep the middle line of the blade sits in walls, blocks, the ground and living bodies, measured without solid.cpp */
static float depth() {
	const Weapon &W = weapons[me.weapon]; const float z1 = W.flags & WF_CHAIN ? CHAIN_AT : W.z1; const V3 a = tipOf(me.hand, me.q, .07f), b = tipOf(me.hand, me.q, z1); float d = fmaxf(0, -b.y);
	for (int i = 0; i <= 12; i++) { const V3 p = lerp(a, b, i / 12.f);
		for (int k = 0; k < ground.blocks; k++) { const PlaceBlock &B = ground.block[k]; if (p.y < B.h) d = fmaxf(d, fminf(B.h - p.y, B.r - flat(p - v3(B.x, 0, B.z)))); }
		for (int k = 0; k < ground.walls; k++) { const PlaceWall &w = ground.wall[k]; if (p.y > w.h) continue; const V3 e = v3(w.x1 - w.x0, 0, w.z1 - w.z0), n = norm(v3(e.z, 0, -e.x)), o = v3(w.x0, 0, w.z0); const float u = dot(p - o, e) / dot(e, e); if (u < 0 || u > 1) continue; const float s = dot(me.pos - o, n) > 0 ? 1 : -1; d = fmaxf(d, -s * dot(p - o, n)); }
		for (auto &o : bodies) if (o.used && o.owner != me.id && o.owner != OWN_HELD && !o.hidden) { const V3 l = toLocal(o, p); float in = 9; bool any = false; for (int k = 0; k < o.np; k++) { const Poly &P = polys[o.poly[k]]; if (P.used == 2) continue; float m = 9; for (int f = 0; f < P.nf; f++) m = fminf(m, dot(P.f[f].v[0] - l, P.f[f].nrm)); if (m > 0) { any = true; in = m; } } if (any) d = fmaxf(d, in); }
	}
	return d;
}
/* the hand goes from key to key; free: at the end it is taken to a place where nothing is, and the time until the blade is there counts */
static Got lead(std::initializer_list<Key> keys, Key free_, std::function<void(float)> each = NULL, float leave = .25f) {
	Got g = {}; const float dt = 1 / 60.f, z = weapons[me.weapon].z1; Key at = *keys.begin(); pads[0].q = pose(at.yaw, at.pitch, at.roll); run(.4f); V3 wasT = tipOf(me.hand, me.q, z), wasD = v3(0, 0, 0), wantWas = wasT; float turns = 0, time = 0, far = 0; const float blood0 = fighters[2].blood;
	auto step = [&](Q to) { const Q b = pads[0].q; pads[0].q = to; pads[0].w = rot(conj(to), qlog(to * conj(b)) * (1 / dt)); fightStep(dt); };
	auto look = [&]() {
		const SolidInfo s = solidInfo(me); const V3 t = tipOf(me.hand, me.q, z), d = t - wasT; g.touched += s.touching; if (!(dot(t, t) < 1e4f) || !(fabsf(me.q.w) <= 1.001f)) g.bad = true;
		/* trembling: it turns back while the hand goes on */
		static float sway[3]; if (len(d) > .004f && len(wasD) > .004f && dot(d, wasD) < -.2f * len(d) * len(wasD)) turns++; if (len(d) > .0015f) wasD = d; wasT = t; (void)sway; (void)wantWas; time += dt;
		far = s.behind > .30f && !s.flat ? far + dt : 0; g.stuck = fmaxf(g.stuck, far); if (!s.past) g.deep = fmaxf(g.deep, depth()); else if (depth() > .05f) g.in += dt; };
	for (const Key *k = keys.begin() + 1; k != keys.end(); k++) { for (float x = 0; x < k->t; x += dt) { const float u = fminf(1, x / k->t); step(nlerp(pose(at.yaw, at.pitch, at.roll), pose(k->yaw, k->pitch, k->roll), u)); if (each) each(dt); look(); if (getenv("TRACE")) { const SolidInfo i = solidInfo(me); const V3 t = tipOf(me.hand, me.q, z); printf("%.2f tip %.3f %.3f %.3f hand %.3f %.3f %.3f behind %.3f press %.3f touch %d turns %.0f\n", time, t.x, t.y, t.z, me.hand.x, me.hand.y, me.hand.z, i.behind, i.press, i.touching, turns); } } at = *k; }
	g.shake = turns / fmaxf(time, .1f); g.blood = blood0 - fighters[2].blood;
	const float b0 = solidInfo(me).behind; if (b0 > .02f) { /* everything vanishes: how long until it is at the hand? */ ground.blocks = ground.walls = 0; const V3 p = me.pos; for (int i = 2; i < MAXF; i++) if (fighters[i].state != DOWN) fighterGone(i); for (int i = 0; i < MAXBODY; i++) if (bodies[i].used && bodies[i].owner == OWN_LOOSE) bodyFree(i); (void)p; float x = 0, over = 0, last = b0; for (; x < 1; x += dt) { step(pose(0, 25, 0)); const float b = solidInfo(me).behind; over = fmaxf(over, b - last); last = b; if (b < fmaxf(.04f, b0 * .08f)) break; } g.back = x + dt; if (over > .02f) g.bad = true; (void)free_; (void)leave; }
	return g;
}
static float worstDeep, worstShake, worstBack, worstStuck;
static void tell_(const char *path, int w, const Got &g, float deep, float shake, float stuck, bool touch = true) {
	const bool ok = g.deep <= deep && g.shake <= shake && g.back <= .20f && g.stuck <= stuck && g.in <= .45f && !g.bad && (!touch || g.touched > 0); if (!ok) failed++;
	if (all_ || !ok) printf("%s  %-28s %-12s deep %4.1f cm  tremble %.1f/s  back in %.2f s  far behind %.2f s  touched %d%s\n", ok ? "ok  " : "FAIL", path, weapons[w].name, g.deep * 100, g.shake, g.back, g.stuck, g.touched, g.bad ? "  BAD" : "");
	worstDeep = fmaxf(worstDeep, g.deep); worstShake = fmaxf(worstShake, g.shake); worstBack = fmaxf(worstBack, g.back); worstStuck = fmaxf(worstStuck, g.stuck);
}
static void line(const char *what) { printf("%-34s deepest %4.1f cm, tremble %.1f/s, back in %.2f s, far behind %.2f s\n", what, worstDeep * 100, worstShake, worstBack, worstStuck); worstDeep = worstShake = worstBack = worstStuck = 0; }
static void check(const char *what, bool ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }
static void wallAt(float z) { ground.wall[ground.walls++] = {-4, z, 4, z, 3}; placeReady(); }
static void pillar(float x, float z, float r, float h = 3) { ground.block[ground.blocks++] = {x, z, r, h}; placeReady(); }
int main(int n, char **) {
	all_ = n > 1; srand(4); autoKind = 0; doll = foes[FOE_PEASANT]; doll.brain = still; doll.flags = 0; doll.health = 9; doll.tough = 9; doll.mercy = 0; game.disarm = true;
	static const int kinds[] = {W_SWORD, W_AXE, W_MACE, W_SPEAR, W_DAGGER, W_DUAL, W_GREAT, W_HALBERD, W_HAMMER, W_FLAIL, W_RAPIER, W_SCIMITAR, W_FALX, W_CLUB, W_SCYTHE};
	for (int w : kinds) { fresh(w); wallAt(me.pos.z - weapons[w].z1 * .7f - .35f); tell_("into a wall", w, lead({{0, 80, 20, 90}, {1.2f, 0, 0, 90}, {.8f, -10, 0, 90}, {.8f, 20, 5, 90}}, {}), .05f, 3, 9); } line("slowly into a wall");
	for (int w : kinds) { fresh(w); wallAt(me.pos.z - weapons[w].z1 * .8f - .35f); tell_("along a wall", w, lead({{0, 70, 5, 90}, {2.0f, -70, 5, 90}, {2.0f, 70, 5, 90}}, {}), .05f, 3, 9); } line("along a wall");
	for (int w : kinds) { fresh(w); tell_("on the ground", w, lead({{0, 20, 30, 0}, {.8f, 10, -70, 0}, {1.0f, -40, -60, 0}, {1.0f, 40, -65, 0}}, {}), .03f, 3, 9, weapons[w].z1 > .95f); } line("down on the ground");
	for (int w : kinds) { fresh(w); pillar(me.pos.x, me.pos.z - .55f - weapons[w].z1 * .55f, .22f); tell_("round a pillar", w, lead({{0, 70, 5, 90}, {1.4f, -60, 5, 90}, {.9f, -60, 5, 90}, {1.4f, 70, 5, 90}, {.9f, 70, 5, 90}}, {}), .14f, 4, 1.0f); } line("round a pillar");
	for (int w : kinds) { fresh(w); pillar(me.pos.x, me.pos.z - .55f - weapons[w].z1 * .5f, .3f, .9f); tell_("down on a barrel", w, lead({{0, 0, 60, 0}, {1.0f, 0, -30, 0}, {.8f, 25, -30, 0}, {.8f, -25, -30, 0}}, {}), .12f, 4, 1.0f, false); } line("down on a barrel");
	for (int w : kinds) { fresh(w); dummy(1.35f, 0); run(.6f); tell_("across a man", w, lead({{0, 70, 0, 90}, {1.8f, -60, 0, 90}, {.6f, -60, 0, 90}, {1.8f, 70, 0, 90}}, {}), .16f, 4, 1.0f, false); } line("slowly across a man");
	for (int w : kinds) { Foe s = doll; s.kit.shield = true; fresh(w); dummy(1.3f, 0, s); run(.6f); tell_("down on a shield", w, lead({{0, 0, 70, 0}, {1.4f, 0, -35, 0}, {.8f, 10, -35, 0}, {.8f, 0, 60, 0}}, {}), .16f, 6, 1.0f, false); } line("down on a man with a shield");
	for (int w : kinds) { fresh(w); for (int i = 0; i < 4; i++) dummy(1.2f + .2f * (i & 1), -1.05f + .7f * i); run(.6f); tell_("through a crowd", w, lead({{0, 80, 0, 90}, {2.4f, -80, 0, 90}, {2.4f, 80, -15, 90}}, {}), .16f, 5, 1.0f, false); } line("slowly through a crowd");
	for (int w : kinds) { fresh(w); int a = dummy(1.1f, -.25f), b = dummy(1.3f, .25f); run(.5f); for (int i : {a, b}) { kill(fighters[i], .01f, -1, K_BY_OTHER); } run(3); tell_("through two corpses", w, lead({{0, 40, -30, 90}, {1.2f, 30, -65, 90}, {1.6f, -40, -62, 90}, {1.2f, 30, -60, 90}}, {}), .17f, 5, 1.0f, false); } line("through two corpses");
	float moved = 0; for (int w : kinds) { Foe s = doll; s.brain = across_; fresh(w); const int a = dummy(1.45f, 0, s); run(.8f); const Q q0 = fighters[a].q; float push = 0; tell_("binding", w, lead({{0, 0, 65, 0}, {1.0f, 0, 0, 0}, {.8f, 10, -20, 0}, {.8f, -10, -20, 0}}, {}, [&](float) { push = fmaxf(push, len(qlog(fighters[a].q * conj(q0)))); }), .16f, 5, 1.0f, false); moved = fmaxf(moved, push); } line("blade against blade"); printf("      his blade is moved aside by up to %.0f degrees\n", moved * 57.3f); check("bind: the stronger push moves his blade", moved > .15f);
	/* free air: the same numbers with and without */
	{ bool same = true; float most = 0; for (int w : kinds) { V3 way[2][240]; Q q[2][240]; for (int on = 0; on < 2; on++) { solidOn = on; srand(3); fresh(w); me.stamina = 1; for (int i = 0; i < 240; i++) { const float t = i / 60.f; pads[0].q = pose(80 * sinf(t * 7), 25 + 30 * sinf(t * 5), 90 * sinf(t * 2)); fightStep(1 / 60.f); way[on][i] = me.hand; q[on][i] = me.q; } }
			solidOn = true; for (int i = 0; i < 240; i++) if (memcmp(&way[0][i], &way[1][i], sizeof(V3)) || memcmp(&q[0][i], &q[1][i], sizeof(Q))) { if (same) printf("      %s differs from frame %d\n", weapons[w].name, i); same = false; most = fmaxf(most, len(way[0][i] - way[1][i])); break; } }
		check("free air: bit for bit the hand", same); }
	/* what it does to people */
	{ fresh(W_SWORD); const int a = dummy(1.3f, 0); run(.5f); const V3 p = fighters[a].pos; const float b = fighters[a].blood; float step = 0, lean = 0, lost = 0; lead({{0, 60, 0, 90}, {.8f, 8, 0, 90}, {1.2f, -25, 0, 90}}, {}, [&](float) { step = fmaxf(step, len(fighters[a].pos - p)); lean = fmaxf(lean, fabsf(acts[a].lean) + fabsf(acts[a].roll)); lost = b - fighters[a].blood; }); printf("      leaned on, he steps %.2f m, leans %.2f, loses %.3f blood\n", step, lean, lost); check("people: he gives way and is not harmed much", step > .08f && step < .9f && lean > .03f && lost < .10f); }
	/* a light thing goes, a heavy one stays */
	{ float way[2] = {}; for (int k = 0; k < 2; k++) { fresh(W_SWORD); run(.2f); const int i = itemNew(k ? W_HAMMER : W_DAGGER, me.pos + v3(-.05f, .1f, -.72f), rotY(.1f)); run(1.5f); const V3 p = itemPlace(i); lead({{0, 60, -45, 90}, {.4f, 55, -74, 90}, {1.0f, -55, -74, 90}}, {}, [&](float) { way[k] = fmaxf(way[k], len(itemPlace(i) - p)); }); } printf("      a dagger on the ground is pushed %.2f m, a hammer %.2f m\n", way[0], way[1]); check("things: pushed along, a light one further", way[0] > .08f); }
	/* on foot: along a passage with the blade out, turning round in it */
	for (int w : kinds) { fresh(w); for (float x : {-.75f, .75f}) ground.wall[ground.walls++] = {x, -5, x, 5, 3}; ground.wall[ground.walls++] = {-2, -2.2f, 2, -2.2f, 3}; placeReady(); me.pos.z = 2; float t = 0;
		tell_("walking in a passage", w, lead({{0, 0, 10, 90}, {2.5f, 25, 10, 90}, {2.0f, -25, 0, 60}, {2.0f, 20, 10, 90}}, {}, [&](float dt) { t += dt; pads[0].ny = t < 3 ? .8f : 0; pads[0].nx = t > 3 ? .8f : .15f * sinf(t * 4); }), .06f, 4, 1.0f); pads[0].nx = pads[0].ny = 0; } line("walking and turning in a passage");
	/* the second remote: its blade too */
	{ fresh(W_DUAL); game.side[1].left = 1; pads[0].nunchuk = false; pads[1] = pads[0]; wallAt(me.pos.z - 1.0f); run(.3f); float deep = 0; int touched = 0; for (float x = 0; x < 3; x += 1 / 60.f) { pads[1].q = pose(60 * cosf(x * 2), 5, 90); pads[0].q = pose(0, 60, 0); fightStep(1 / 60.f); if (x > .3f) deep = fmaxf(deep, (me.pos.z - 1.0f) - tipOf(me.off.hand, me.off.q, weapons[me.offW].z1).z - (me.pos.z - 1.8f) * 0); touched += solidInfo(me, true).touching; } printf("      the left blade in the wall: %.1f cm, touching %d pictures\n", fmaxf(0, deep) * 100, touched); check("the second remote: its blade is held as well", me.two && touched > 20 && deep < .05f); pads[1] = {}; game.side[1].left = -1; }
	/* an edge in wood: stays for a moment, comes out when it is drawn back */
	{ fresh(W_SWORD); Foe s = doll; s.kit.shield = true; const int a = dummy(1.3f, 0, s); run(.6f); pads[0].q = pose(20, 0, 90); run(.5f); const int b = fighters[a].c.body[SHIELD]; if (b >= 0) { const V3 at = me.hand + rot(me.q, v3(0, 0, -.7f)); solidBite(me, b, at, v3(-1, 0, 0)); int held = 0, freed = 0; for (int i = 0; i < 60; i++) { pads[0].q = pose(20 - i * .6f, 0, 90); fightStep(1 / 60.f); const V3 n = me.hand + rot(me.q, v3(0, 0, -.7f)); if (len(n - at) < .10f && !freed) held++; else freed = 1; } printf("      in the wood for %.2f s\n", held / 60.f); check("wood: holds the edge for a moment", held > 5 && held < 40); } }
	{ fresh(W_SWORD); for (int i = 0; i < 6; i++) dummy(1.3f + .3f * (i % 3), -1.2f + .45f * i); run(.5f); const clock_t c = clock(); for (int k = 0; k < 20; k++) for (int i = 0; i < 300; i++) { const float t = i / 60.f; pads[0].q = pose(60 * sinf(t * 1.5f), -10, 90); solidStep(1 / 60.f, 1 / 60.f); } printf("      %.1f microseconds a frame here\n", (clock() - c) * 1e6f / CLOCKS_PER_SEC / 6000); }
	printf("%d failed\n", failed); return failed > 0;
}
