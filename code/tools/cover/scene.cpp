/* Writes the game's own models, posed for the cover, as plain polygons for Blender (see cover.sh).
 * One polygon a line: group r g b n x y z ... ; lights: "torch x y z". */
#include <cstdlib>
#include <gccore.h>
#undef GX_Color4u8
static void vcol(int r, int g, int b); 
#define GX_Color4u8(r, g, b, a) vcol(r, g, b)
#include "../../source/arena.cpp"
#include "people.h"
#include "weapons.h"
#include <vector>
static FILE *out; static const char *group = "still"; static std::vector<V3> vb; static Col vk; static int prim;
static void face(std::vector<V3> v, Col c) { fprintf(out, "%s %d %d %d %d", group, c.r, c.g, c.b, (int)v.size()); for (V3 p : v) fprintf(out, " %.4f %.4f %.4f", p.x, p.y, p.z); fputc('\n', out); }
static void vcol(int r, int g, int b) { vk = {(u8)r, (u8)g, (u8)b, 255}; if (prim == GX_QUADS && vb.size() == 4) { face(vb, vk); vb.clear(); } }
void hostBegin(int p, int) { prim = p; vb.clear(); } void hostVertex(float x, float y, float z) { vb.push_back(v3(x, y, z)); } void hostEnd() { vb.clear(); }
static Col mean(Col a, Col b) { return {(u8)((a.r + b.r) / 2), (u8)((a.g + b.g) / 2), (u8)((a.b + b.b) / 2), 255}; }
/* light and shade are Blender's job here */
Col shade(Col c, V3) { return c; } void tri(V3 a, V3 b, V3 c, Col k) { face({a, b, c}, k); } void quad(V3 a, V3 b, V3 c, V3 d, Col k) { face({a, b, c, d}, k); } void quad4(V3 a, Col ka, V3 b, Col, V3 c, Col kc, V3 d, Col) { face({a, b, c, d}, mean(ka, kc)); }
void box(const Xf &x, V3 l, V3 h, Col c) {
	V3 v[8]; for (int i = 0; i < 8; i++) v[i] = x.p + rot(x.q, v3(i & 1 ? h.x : l.x, i & 2 ? h.y : l.y, i & 4 ? h.z : l.z));
	static const int f[6][4] = {{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 4, 6, 2}, {1, 3, 7, 5}, {0, 1, 5, 4}, {2, 6, 7, 3}}; for (auto &q : f) face({v[q[0]], v[q[1]], v[q[2]], v[q[3]]}, c);
}
void glow(V3, float, Col) {} void glow(V3, V3, V3, float, Col, u8) {} void gfxFog(float, float, Col) {} void gfxBlend(Blend, bool, bool) {} void play(Snd, float, float) {} void crowdLevel(float) {} u64 gettime() { return 0; }
V3 lightDir, camPos, camRight = {1, 0, 0}, camUp = {0, 1, 0}, lightSun, lightSky, lightLow; void SYS_Report(const char *, ...) {}
static void put(int b, Q q, V3 p) { Body &o = bodies[b]; for (int i = 0; i < o.np; i++) { Poly &y = polys[o.poly[i]]; for (int f = 0; f < y.nf; f++) { std::vector<V3> v; for (int k = 0; k < y.f[f].n; k++) v.push_back(p + rot(q, y.f[f].v[k])); face(v, y.f[f].col); } } }
static void put(int b) { put(b, bodies[b].q, bodies[b].pos); }
/* moves a part so that its point `from` comes to `to`, turned by q */
static void put(int b, Q q, V3 from, V3 to) { put(b, qnorm(q * bodies[b].q), to + rot(q, bodies[b].pos - from)); }
static Q blade(V3 dir, float turn) { return qfromto(v3(0, 0, -1), norm(dir)) * rotZ(turn); }
static void eyes(int head, Q q, V3 p) { for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; k++) { V3 c = v3(s * (.037f - .002f * k), 1.662f, .1035f + .002f * k) - bodies[head].org; float w = k ? .009f : .018f, h = k ? .0115f : .0125f; std::vector<V3> v; for (int i = 0; i < 4; i++) v.push_back(p + rot(q, c + v3((i == 1 || i == 2) ? w : -w, i > 1 ? h : -h, 0))); face(v, k ? Col{24, 16, 20, 255} : Col{244, 236, 224, 255}); } }
int main(int, char **a) {
	out = fopen(a[1], "w"); srand(5); lightDir = v3(0, 1, 0); seed = 7;
	buildStill(moods[1]); for (Torch &t : torches) if (&t - torches < nt) fprintf(out, "torch %.3f %.3f %.3f\n", t.p.x, t.p.y, t.p.z);
	group = "flag"; for (int i = 0; i < nf; i++) { Flag &f = flags[i]; V3 d = norm(v3(.9f, 0, .3f)), o = f.p; float h = .19f; for (int k = 0; k < 5; k++) { float u = (k + 1) / 5.f, h2 = .19f * (1 - u * .92f); V3 q = f.p + d * (f.len * u) + v3(-d.z, sinf(k * 1.5f + i) * .3f, d.x) * (.14f * u); quad(o + v3(0, -h, 0), q + v3(0, -h2, 0), q + v3(0, h2, 0), o + v3(0, h, 0), f.c); o = q; h = h2; } }
	group = "crowd"; for (int g = 0; g < GROUPS; g++) buildCrowd(g, g % 4 != 0);
	static Character h, e; Look hero = {{222, 170, 132, 255}, {150, 34, 38, 255}, {74, 56, 58, 255}, {70, 46, 36, 255}, {200, 44, 44, 255}, true, false, true}, foe = {{216, 162, 126, 255}, {52, 78, 140, 255}, {70, 66, 78, 255}, {64, 46, 40, 255}, {226, 206, 168, 255}, true, false, false};
	build(h, hero, 1, 1); h.pos = v3(0, 0, 0); h.yaw = .30f;
	h.pose[THIGH_L] = rotZ(.20f) * rotX(-.10f); h.pose[SHIN_L] = rotZ(-.12f) * rotX(.10f); h.pose[THIGH_R] = rotZ(-.24f) * rotX(.12f); h.pose[SHIN_R] = rotZ(.14f) * rotX(.10f); h.pose[CHEST] = rotZ(.07f) * rotY(-.10f); h.pose[HEAD] = rotY(-.22f) * rotX(-.10f) * rotZ(-.05f);
	h.pose[UARM_L] = rotZ(.62f) * rotX(-.25f); place(h);
	Body &ch = bodies[h.body[CHEST]]; V3 S = toWorld(ch, anchorOf[UARM_R] - ch.org), H = S + v3(-.17f, .50f, .13f); limb(h, UARM_R, FARM_R, S, H, v3(-1, -.1f, .1f));
	/* the arm that is gone */
	int ua = h.body[UARM_L]; V3 at = v3(.236f, 1.27f, 0) - bodies[ua].org; int off = bodyCut(ua, at, norm(v3(.25f, 1, .1f)), v3(.228f, 1.45f, 0) - bodies[ua].org); if (off < 0) puts("no cut");
	V3 stump = toWorld(bodies[ua], at), sdir = rot(bodies[ua].q, v3(.1f, -1, 0));
	group = "hero"; for (int i = 0; i < BONES; i++) if (h.body[i] >= 0 && i != FARM_L) put(h.body[i]); eyes(h.body[HEAD], bodies[h.body[HEAD]].q, bodies[h.body[HEAD]].pos);
	Q fq = bodies[h.body[FARM_R]].q; V3 grip = toWorld(bodies[h.body[FARM_R]], v3(-.24f, .815f, .012f) - bodies[h.body[FARM_R]].org); (void)fq;
	group = "steel"; drawWeapon(W_SWORD, {blade(v3(.20f, 1, .10f), 1.25f), grip}, .55f);
	/* it lies in front, palm up */
	group = "loose"; { V3 A = toWorld(bodies[ua], at); Q q = rotY(.5f) * rotZ(1.45f) * rotX(.2f) * conj(bodies[ua].q); if (off >= 0) put(off, q, A, v3(.62f, .075f, 1.02f)); put(h.body[FARM_L], q, A, v3(.62f, .075f, 1.02f)); }
	/* what is left of the other one: a head, and a sword in the sand with the hand still on it */
	build(e, foe, 0, 1); e.pos = v3(0, 0, 0); e.yaw = 0; place(e);
	{ int hd = e.body[HEAD]; Q q = rotY(-.35f) * rotZ(.62f) * rotX(-.25f); V3 to = v3(-.74f, .165f, 1.05f), from = v3(0, 1.72f, 0); bodyCut(hd, v3(0, 1.52f, 0) - bodies[hd].org, norm(v3(.2f, 1, .1f)), v3(0, 1.7f, 0) - bodies[hd].org); put(hd, q, from, to); put(e.body[HELMET], q, from, to); Q hq = qnorm(q * bodies[hd].q); eyes(hd, hq, to + rot(q, bodies[hd].pos - from)); }
	{ int fa = e.body[FARM_R]; bodyCut(fa, v3(-.24f, 1.09f, 0) - bodies[fa].org, norm(v3(.3f, 1, 0)), v3(-.24f, .8f, 0) - bodies[fa].org); V3 g = v3(.95f, .70f, -.55f); V3 dn = norm(v3(-.22f, -1, .10f)); Q q = rotZ(-1.05f) * rotX(-.3f); put(fa, q, v3(-.24f, .815f, .012f), g); group = "steel"; drawWeapon(W_SWORD, {blade(dn, 1.5f), g}, .3f); }
	fprintf(out, "stump %.4f %.4f %.4f %.4f %.4f %.4f\n", stump.x, stump.y, stump.z, sdir.x, sdir.y, sdir.z); fprintf(out, "grip %.4f %.4f %.4f\n", grip.x, grip.y, grip.z);
	fclose(out);
}
