/* Pictures of the plain bodies without Dolphin, in a second: poses, how blows are taken, how people fall. look.sh <scenes> <out.png>
 * One row for each scene, time goes to the right. The people are the solids that blades meet, not the models. */
#include "../../source/rules.h"
#include "../../source/mind.h"
#include "../../source/items.h"
#include "../../source/people.h"
#include "../../source/finisher.h"
#include "../../source/style.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <functional>
bool simTalk; Pad pads[4]; float halfW = 320; bool wide; void inputRumble(int, float) {} void inputRecentre(int) {} void play(Snd, float, float) {}
void rect(float, float, float, float, Col) {} void text(Font, float, float, float, Col, int, const char *, ...) {} void fitText(Font, float, float, float, float, Col, int, const char *) {}
Col shade(Col c, V3) { return c; } void tri(V3, V3, V3, Col) {} void quad(V3, V3, V3, V3, Col) {} void quad4(V3, Col, V3, Col, V3, Col, V3, Col) {} void box(const Xf &, V3, V3, Col) {}
V3 lightDir, camPos, camRight, camUp; bool inView(V3, float) { return true; } extern int autoKind;
static const int CW = 150, CH = 170, COLS = 10; static std::vector<u8> pic; static std::vector<float> deep; static int rows, row, col; static float turned = .9f, high = .35f, far_ = 3.6f;
static void shot(V3 mid) {
	if (col >= COLS) return; const int x0 = col++ * CW, y0 = row * CH, W = CW * COLS; const V3 at = mid + v3(0, .85f, 0), F = norm(v3(-sinf(turned), -high, -cosf(turned))), eye = at - F * far_, R = norm(cross(F, v3(0, 1, 0))), U = cross(R, F); const float zoom = CH * 1.75f;
	auto put = [&](int x, int y, float z, V3 c) { if (x < 0 || y < 0 || x >= CW || y >= CH) return; int i = (y0 + y) * W + x0 + x; if (z >= deep[i]) return; deep[i] = z; pic[i * 3] = clampf(c.x, 0, 255); pic[i * 3 + 1] = clampf(c.y, 0, 255); pic[i * 3 + 2] = clampf(c.z, 0, 255); };
	for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) { V3 d = F + R * ((x - CW / 2) / zoom) - U * ((y - CH / 2) / zoom); if (d.y > -.01f) { put(x, y, 99, v3(120, 140, 170)); continue; } float t = eye.y / -d.y; V3 p = eye + d * t; bool k = ((int)floorf(p.x * 2) + (int)floorf(p.z * 2)) & 1; put(x, y, t * 1.0005f, k ? v3(196, 176, 140) : v3(180, 160, 126)); }
	auto tri = [&](V3 a, V3 b, V3 c, V3 co) {
		V3 s[3] = {a, b, c}; for (V3 &p : s) { V3 q = p - eye; float z = dot(q, F); if (z < .1f) return; p = v3(CW / 2 + dot(q, R) / z * zoom, CH / 2 - dot(q, U) / z * zoom, z); }
		float ar = (s[1].x - s[0].x) * (s[2].y - s[0].y) - (s[2].x - s[0].x) * (s[1].y - s[0].y); if (fabsf(ar) < 1e-4f) return;
		for (int y = fmaxf(0, floorf(fminf(s[0].y, fminf(s[1].y, s[2].y)))); y <= fminf(CH - 1, ceilf(fmaxf(s[0].y, fmaxf(s[1].y, s[2].y)))); y++) for (int x = fmaxf(0, floorf(fminf(s[0].x, fminf(s[1].x, s[2].x)))); x <= fminf(CW - 1, ceilf(fmaxf(s[0].x, fmaxf(s[1].x, s[2].x)))); x++) {
			float u = ((x - s[0].x) * (s[2].y - s[0].y) - (s[2].x - s[0].x) * (y - s[0].y)) / ar, v = ((s[1].x - s[0].x) * (y - s[0].y) - (x - s[0].x) * (s[1].y - s[0].y)) / ar; if (u < -.01f || v < -.01f || u + v > 1.01f) continue;
			put(x, y, s[0].z + (s[1].z - s[0].z) * u + (s[2].z - s[0].z) * v, co);
		}
	};
	const V3 L = norm(v3(.4f, .8f, .5f));
	for (auto &b : bodies) if (b.used && !b.hidden) for (int i = 0; i < b.np; i++) { const Poly &p = polys[b.poly[i]]; for (int f = 0; f < p.nf; f++) { const Face &q = p.f[f]; V3 n = rot(b.q, q.nrm); float l = .45f + .55f * fmaxf(0, dot(n, L)); V3 c = v3(q.col.r, q.col.g, q.col.b) * l; for (int k = 2; k < q.n; k++) tri(toWorld(b, q.v[0]), toWorld(b, q.v[k - 1]), toWorld(b, q.v[k]), c); } }
	for (auto &f : fighters) if (f.state != DOWN && f.weapon != W_FIST) for (int k = 0; k < (f.two ? 2 : 1); k++) { V3 h = k ? f.off.hand : f.hand; Q q = k ? f.off.q : f.q; const Weapon &W = weapons[f.weapon]; V3 x = rot(q, v3(.012f, 0, 0)), y = rot(q, v3(0, .025f, 0)), a = h + rot(q, v3(0, 0, .15f)), b = h + rot(q, v3(0, 0, -W.z1)); V3 c = v3(235, 240, 250); tri(a - y, a + y, b, c); tri(a - x, a + x, b, c * .8f); }
}
static Foe doll; static float ahead = 1.6f;
static void still(Fighter &, Fighter *, Mind &m, Wish &w, float) { m.cool = 9; w.f = norm(v3(-.15f, .75f, -.6f)); w.e = v3(0, 1, 0); w.rate = .2f; w.ix = w.iy = 0; }
static V3 going; static float running;
static void goes(Fighter &a, Fighter *d, Mind &m, Wish &w, float t) { still(a, d, m, w, t); w.ix = going.x; w.iy = going.z; w.run = running; }
static void run(float t, std::function<void()> f = NULL) { for (float x = 0; x < t; x += 1 / 60.f) { if (f) f(); fightStep(1 / 60.f); } }
static Fighter &set(void (*brain)(Fighter &, Fighter *, Mind &, Wish &, float) = still, int weapon = W_SCIMITAR, int own = W_SWORD) {
	Kit k = {}; k.weapon = own; k.build = 1; game.side[1].kit = k; game.side[1].mods = Mods(); pads[0] = {}; pads[0].conn = pads[0].mp = pads[0].calibrated = pads[0].nunchuk = true; pads[0].q = pads[0].shield = QID; hazardN = 0; openFight(0); crowdRules.gifts = crowdRules.tomatoes = false;
	doll = foes[FOE_PEASANT]; doll.brain = brain; doll.flags = 0; doll.health = 9; doll.tough = 1; doll.mercy = 0; doll.kit.weapon = weapon; Spawn s; s.type = &doll; s.placed = true; s.at = me.pos + v3(0, 0, -ahead); s.yaw = M_PI; run(.5f); return fighters[spawn(s)];
}
static void calm(float t) { run(t); game.hitstop = 0; game.slow = 1; game.slowT = 0; }
static void strip(Fighter &V, std::initializer_list<float> at, bool follow = true) { float was = 0; V3 m = V.pos; for (float t : at) { run(t - was, [&] { game.hitstop = 0; game.slow = 1; game.slowT = 0; }); was = t; shot(follow ? V.pos : m); } }
static void blow(Fighter &V, int with, int bone, V3 dir, float power, bool stab = false) {
	const Body &b = bodies[V.c.body[bone]]; const V3 d = norm(dir); Blow w = {1, &weapons[with], power, b.pos - d * .1f, d * 9, norm(cross(d, fabsf(d.y) > .8f ? v3(1, 0, 0) : v3(0, 1, 0))), true, stab, false, false, 1, 1, 0, 1, 9, 0, 1, 0, 0}; V.safe = 0; hurt(w, &V, V.c.body[bone], M_FLESH);
}
static void quiet(int bone, V3 dir, int with, float power, bool stab = false, float tough = 9) { Fighter &V = set(); calm(.4f); for (int b : V.c.body) if (b >= 0) bodies[b].tough = tough; blow(V, with, bone, dir, power, stab); strip(V, {.017f, .08f, .15f, .25f, .35f, .5f, .65f, .85f, 1.1f, 1.5f}); }
static void falls(const char *what, Fighter &V) { /* how long until all lies still, and does anything tremble in between */
	float t = 0, late = 0; bool awake = true; while (awake && t < 9) { run(1 / 60.f); t += 1 / 60.f; awake = false; for (auto &b : bodies) if (b.used && b.dyn && !b.asleep && !b.hidden) { awake = true; if (t > 2.5f) late += (len(b.v) + len(b.w) * .1f) / 60; } }
	printf("%s: still after %.1f s, way after 2.5 s %.2f\n", what, t, late);
}
static void fall(const char *what, std::function<void(Fighter &)> how) { Fighter &V = set(); calm(.4f); for (int b : V.c.body) if (b >= 0) bodies[b].tough = 9; how(V); far_ = 5.5f; strip(V, {.05f, .15f, .25f, .35f, .5f, .65f, .8f, 1.0f, 1.4f, 2.2f}, false); far_ = 3.6f; falls(what, V); }
struct Scene { const char *name; std::function<void()> play; };
static void walks(V3 way, float r, float blood = 1, float breath = 1, int weapon = W_SCIMITAR) { going = way; running = r; ahead = 5; Fighter &V = set(goes, weapon); V.locked = r <= 0; ahead = 1.6f; run(1.0f, [&] { V.blood = blood; V.stamina = breath; V.safe = 1; }); for (int i = 0; i < COLS; i++) { shot(V.pos); run(.075f, [&] { V.blood = blood; V.stamina = breath; V.safe = 1; }); } }
static const Scene scenes[] = {
	{"guard", [] { walks(v3(0, 0, 0), 0); }}, {"walks ahead", [] { walks(v3(0, 0, .8f), 0); }}, {"walks back", [] { walks(v3(0, 0, -.8f), 0); }}, {"to the side", [] { walks(v3(.8f, 0, 0), 0); }}, {"runs", [] { walks(v3(0, 0, 1), 1); }},
	{"wounded", [] { walks(v3(0, 0, .6f), 0, .08f); }}, {"wounded, on guard", [] { walks(v3(0, 0, 0), 0, .08f); }}, {"out of breath", [] { walks(v3(0, 0, 0), 0, 1, .02f); }}, {"guard with an axe", [] { walks(v3(0, 0, 0), 0, 1, 1, W_AXE); }}, {"player", [] { Fighter &V = me; set(); high = .25f; turned = .3f; run(.5f); strip(V, {.1f, .5f, 1, 1.5f}); turned = .9f; high = .35f; }},
	{"mace on the head from his left", [] { quiet(HEAD, v3(-1, 0, .2f), W_MACE, 9); }}, {"cut on the chest", [] { quiet(CHEST, v3(1, 0, .1f), W_SWORD, 8); }}, {"stab in the belly", [] { quiet(CHEST, v3(0, 0, -1), W_SPEAR, 4, true); }}, {"cut on the leg", [] { quiet(SHIN_L, v3(1, 0, 0), W_SWORD, 6); }}, {"blow on the arm", [] { quiet(UARM_R, v3(0, -.3f, -1), W_CLUB, 7); }},
	{"arm off", [] { quiet(UARM_L, v3(-1, -.4f, -.2f), W_SWORD, 12, false, 1); }}, {"leg off", [] { quiet(SHIN_L, v3(1, 0, 0), W_SWORD, 12, false, 1); }}, {"fish", [] { quiet(HEAD, v3(1, 0, -.1f), W_FISH, 6); }}, {"from behind", [] { quiet(CHEST, v3(0, 0, 1), W_CLUB, 8); }}, {"overhead", [] { quiet(HEAD, v3(0, -1, -.2f), W_CLUB, 8); }},
	{"knocked down", [] { fall("knocked down", [](Fighter &V) { V.safe = 0; knockDown(V, v3(0, .8f, -3), 6, 1); }); }}, {"dies of blood", [] { fall("dies of blood", [](Fighter &V) { kill(V, 1, 1, K_BY_BLOOD); }); }}, {"head off", [] { fall("head off", [](Fighter &V) { V.safe = 0; bodies[V.c.body[HEAD]].tough = 1; blow(V, W_SWORD, HEAD, v3(1, 0, -.2f), 12); }); }},
	{"hammer", [] { fall("hammer", [](Fighter &V) { bodies[V.c.body[CHEST]].tough = 1; blow(V, W_HAMMER, CHEST, v3(.7f, .1f, -1), 18); }); }}, {"cut in half", [] { fall("cut in half", [](Fighter &V) { bodies[V.c.body[CHEST]].tough = 1; blow(V, W_GREAT, CHEST, v3(1, 0, -.1f), 20); }); }}, {"run through", [] { fall("run through", [](Fighter &V) { bodies[V.c.body[CHEST]].tough = 1; blow(V, W_SPEAR, CHEST, v3(0, 0, -1), 9, true); }); }},
	{"gets up", [] { Fighter &V = set(); calm(.4f); knockDown(V, v3(1, .8f, -1), 1.0f, 1); strip(V, {.3f, .7f, 1.0f, 1.1f, 1.2f, 1.3f, 1.4f, 1.5f, 1.6f, 1.8f}); }},
};
int main(int n, char **a) {
	std::vector<int> l; if (n > 1) for (char *t = strtok(a[1], ","); t; t = strtok(NULL, ",")) { int x = atoi(t), y = strchr(t, '-') ? atoi(strchr(t, '-') + 1) : x; for (; x <= y; x++) l.push_back(x); }
	const int all = sizeof scenes / sizeof *scenes; if (l.empty()) { for (int i = 0; i < all; i++) printf("%d %s\n", i, scenes[i].name); return 0; }
	rows = l.size(); pic.assign(rows * CH * CW * COLS * 3, 40); deep.assign(rows * CH * CW * COLS, 1e9f); srand(3); simTalk = false; autoKind = 0;
	for (int s : l) if (s < all) { col = 0; scenes[s].play(); row++; }
	FILE *f = fopen(n > 2 ? a[2] : "/tmp/look.ppm", "wb"); fprintf(f, "P6\n%d %d\n255\n", CW * COLS, CH * rows); fwrite(pic.data(), 1, pic.size(), f); fclose(f);
}
