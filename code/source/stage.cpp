/* People in menus, see stage.h. They are bodies like those of a fight, only nobody moves them but this. */
#include "stage.h"
#include "arena.h"
#include "dress.h"
#include "rules.h"
#include <initializer_list>
#include "assets.h"
#include "road.h"
#include "world.h"
#include <stdio.h>
#include <string.h>
static struct Actor { Character c; Kit kit; Look look; V3 at; float yaw, phase; int pose; bool on, shield; Xf w[2], s; } cast[PEOPLE];
static bool mine; static float t; float stageGlow = 1;

void stageClear() { fightClear(); for (auto &a : cast) a.on = false; mine = false; }
void stageOff(int i) { for (int k = 0; k < PEOPLE; k++) if ((i < 0 || k == i) && cast[k].on) { clearAway(cast[k].c); cast[k].on = false; } }
bool stageOn(int i) { return mine && cast[i].on; }
void stageCast(int i, const Look &look, const Kit &kit, V3 at, float yaw, int pose) {
	if (!mine) { stageClear(); mine = true; }
	Actor &a = cast[i]; if (a.on) clearAway(a.c);
	Look l = look; Kit k = kit; if (k.helmet && !k.armor[A_HELM]) k.armor[A_HELM] = AR_PLATE;
	if (k.plate && !k.armor[A_CHEST]) k.armor[A_CHEST] = AR_PLATE;
	l.build = k.build; l.helmet = k.armor[A_HELM]; l.plate = k.armor[A_CHEST] >= AR_PLATE; l.shield = false; memcpy(l.armor, k.armor, sizeof l.armor);
	bodyRoom(BONES + 4, 90); build(a.c, l, i, 1); a.kit = k; a.look = l; a.at = at; a.yaw = yaw; a.pose = pose; a.phase = i * 1.9f; a.on = true; a.shield = k.shield;
}
void stageTurn(int i, float yaw) { cast[i].yaw = yaw; }
void stagePose(int i, int pose) { cast[i].pose = pose; }
void stageMove(int i, V3 at) { cast[i].at = at; }

static void pose(Actor &a) {
	Character &c = a.c; const Weapon &W = weapons[a.kit.weapon]; const float s = c.size, b = sinf(t * 1.5f + a.phase), slow = sinf(t * .37f + a.phase * 2);
	const bool pole = W.z1 > 1.34f || (W.kind == K_POINT && W.twoHanded), planted = !pole && W.z1 > .84f && W.kind != K_BLUNT && !W.dual && a.kit.weapon != W_AXE; int p = a.pose;
	Q Y = rotY(a.yaw); V3 f = rot(Y, v3(0, 0, 1)), l = rot(Y, v3(1, 0, 0)), up = v3(0, 1, 0); for (auto &q : c.pose) q = QID;
	c.yaw = a.yaw; c.pos = a.at; float low = 0;
	if (p == ST_KNEEL) { low = .42f; c.pose[THIGH_L] = rotX(-1.45f); c.pose[SHIN_L] = rotX(1.5f); c.pose[THIGH_R] = rotX(-.1f); c.pose[SHIN_R] = rotX(1.7f); c.pose[CHEST] = rotX(.30f + .02f * b); c.pose[HEAD] = rotX(.35f); }
	else {
		float shift = .025f * slow; c.pos += l * shift; c.pose[PELVIS] = rotZ(-shift * .8f); c.pose[THIGH_L] = rotZ(.085f - shift * .6f) * rotX(p == ST_GUARD ? -.34f : -.05f); c.pose[THIGH_R] = rotZ(-.085f - shift * .6f) * rotX(p == ST_GUARD ? .26f : .03f);
		c.pose[SHIN_L] = rotX(p == ST_GUARD ? .36f : .07f); c.pose[SHIN_R] = rotX(p == ST_GUARD ? .22f : .03f); low = p == ST_GUARD ? .045f : .006f;
		c.pose[CHEST] = rotX(.02f + .018f * b) * rotY(p == ST_GUARD ? -.35f : .05f * slow); c.pose[HEAD] = rotY(p == ST_GUARD ? .30f : .30f * sinf(t * .23f + a.phase)) * rotX(p == ST_PROUD ? -.18f : .02f * slow);
	}
	c.pos.y -= low * s; place(c);
	V3 top = a.at + up * ((1.41f - low + .004f * b) * s), sl = top + l * (.215f * s), sr = top - l * (.215f * s); V3 hr, hl = sl + l * (.07f * s) - up * (.56f * s) + f * ((.09f + .01f * b) * s); Q q;
	auto blade = [&](V3 d, V3 edge) { return lookQ(norm(d), edge); };
	if (p == ST_PROUD) { hr = sr - l * (.12f * s) + up * ((.50f + .01f * b) * s) + f * (.10f * s); q = blade(up + l * -.18f + f * .10f, l); }
	else if (p == ST_GUARD) { hr = top - l * (.16f * s) + f * (.36f * s) - up * ((.26f - .008f * b) * s); q = blade(up * .78f + f * .55f + l * .22f, f * -1 + up); if (W.twoHanded) hl = hr - rot(q, v3(0, 0, -1)) * .20f; else hl = top + l * (.24f * s) + f * (.38f * s) - up * (.30f * s); }
	else if (planted && p == ST_REST) { float y = fminf(W.z1 + .02f, 1.22f * s); V3 g = a.at + f * (.30f * s) + up * y; hr = g; hl = g + up * .07f - f * .015f; q = blade(up * -1 + f * .03f, l); }
	else if (pole) { hr = sr - l * (.17f * s) + f * (.20f * s) - up * ((.28f + low * .5f) * s); q = blade(up + l * -.05f + f * .03f, l * -1); }
	else { hr = sr - l * (.09f * s) - up * (.55f * s) + f * (.10f * s); q = blade(up * -.78f + f * .62f - l * .10f, f * -1 - up); }
	/* hands on a sword that stands on its point have the thumb up */
	const bool rests = planted && p == ST_REST, bare = a.kit.weapon == W_FIST || a.kit.weapon == W_BOW; const V3 way = rot(q, v3(0, 0, rests ? 1 : -1)), outR = up * -1 - l * .55f - f * .35f, outL = up * -1 + l * .55f - f * .35f;
	const Q q2 = p == ST_PROUD || p == ST_REST ? blade(up * -.78f + f * .62f + l * .10f, f * -1 - up) : blade(up * .78f + f * .55f - l * .22f, f * -1 + up); const float dt = 1 / 60.f;
	if (bare || p == ST_KNEEL) { limb(c, UARM_R, FARM_R, sr, hr, outR); armRest(c, false, dt); } else armHold(c, false, sr, hr, way, outR, dt);
	if (!bare && (rests || (p == ST_GUARD && W.twoHanded) || W.dual)) armHold(c, true, sl, hl, W.dual ? rot(q2, v3(0, 0, -1)) : way, outL, dt); else { limb(c, UARM_L, FARM_L, sl, hl, outL); armRest(c, true, dt); }
	/* the weapon lies where the fist really is */
	if (has(c, FARM_R)) hr = fistAt(c, false);
	a.w[0] = {q, hr};
	if (W.dual) a.w[1] = {q2, has(c, FARM_L) ? fistAt(c, true) : hl};
	a.s = p == ST_GUARD ? Xf{Y * rotY(M_PI - .35f), hl} : Xf{Y * rotY(M_PI + 1.35f), hl + l * (.07f * s) + up * .14f};
}
void stageDraw(float dt, V3 eye, V3 at, float fov) {
	t += dt; stageBegin(); bool any = false;
	for (auto &a : cast) if (a.on) {
		pose(a); any = true; const Weapon &W = weapons[a.kit.weapon]; const int fx = a.kit.fx ? a.kit.fx : W.fx, paint = a.c.body[CHEST] >= 0 ? bodies[a.c.body[CHEST]].paint : 0;
		if (a.kit.weapon != W_FIST) for (int k = 0; k < (W.dual ? 2 : 1); k++) if (!dressWeapon(a.kit.weapon, a.w[k], 0, fx)) drawWeapon(a.kit.weapon, a.w[k], 0);
		if (W.flags & WF_CHAIN) { V3 e = a.w[0].p + rot(a.w[0].q, v3(0, 0, -CHAIN_AT)); drawChain(e, e + v3(.03f * sinf(t * 2), -CHAIN, .02f * sinf(t * 1.6f)), 0); }
		if (a.shield && W.shield > 0) dressShield(a.look.shieldKind ? a.look.shieldKind : SHIELD_ROUND, a.s, .27f, outfit(paint).paint);
	}
	if (any) {
		dressDraw(-1, -1); V3 m = v3(0, 0, 0); int n = 0; for (auto &a : cast) if (a.on) { m += a.at; n++; } m *= 1.f / n; V3 d = eye - m; d.y = 0; d = norm(d); const V3 r = norm(cross(d, v3(0, 1, 0)));
		lightAdd(m + d * 1.7f + r * 1.3f + v3(0, 2.3f, 0), 4.2f, v3(.85f, .72f, .52f) * stageGlow, true); lightAdd(m + d * -1.4f - r * 1.5f + v3(0, 2.1f, 0), 3.6f, v3(.30f, .42f, .75f) * stageGlow, true);
	}
	worldStage(t, dt, eye, at, fov);
}
void stageView(const char *name, float dt, V3 &eye, V3 &at, float &fov) {
	static float m; m += dt; const ArenaView *v = arenaView(name); if (!v) v = arenaView("menu"); eye = v ? v->eye : v3(4.2f, 1.5f, 0); at = v ? v->at : v3(-1.5f, 1.55f, 0); fov = v ? v->fov : 55;
	V3 side = norm(cross(at - eye, v3(0, 1, 0))); eye += side * (.28f * sinf(m * .16f)) + v3(0, .07f * sinf(m * .12f), 0);
}
V3 stageSpot(V3 eye, V3 at, float far, float side, float *yaw) {
	V3 f = at - eye; f.y = 0; f = norm(f); V3 r = norm(cross(f, v3(0, 1, 0))), p = eye + f * far + r * side; p.y = 0; if (yaw) *yaw = atan2f(eye.x - p.x, eye.z - p.z); return p;
}

static MeshId model(const char *folder, const char *name) { char s[48], f[56]; if (!name) return -1; snprintf(s, sizeof s, "%s/%s", folder, name); snprintf(f, sizeof f, "%s.mesh", s); return assetHas(f) ? meshFind(s) : -1; }
void stageFace(const Portrait &p, float x, float y, float size, bool talks) {
	static float m; m += 1 / 60.f; const float far = .5f, unit = far * tanf(14 * M_PI / 180) / 240, k = size * unit / .52f;      /* the box shows half a metre of him */
	auto col = [](u32 c) { return Col{(u8)(c >> 16), (u8)(c >> 8), (u8)c, 255}; }; Paint c = PLAIN; c.tint[T_SKIN] = col(p.skin); c.tint[T_HAIR] = col(p.hairC); c.tint[T_CLOTH] = col(p.cloth); c.tint[T_TRIM] = col(p.trim);
	const float nod = talks ? .05f * sinf(m * 9) * (.5f + .5f * sinf(m * 2.3f)) : 0; const Q body = rotY(.42f + .04f * sinf(m * .9f)), head = body * rotY(-.12f + .08f * sinf(m * .7f)) * rotX(nod);
	const float X = 320 - halfW, sx = scrW / (2 * halfW), sy = scrH / 480.f; const int x0 = (int)((x - size * .5f - X) * sx), y0 = (int)((y - size * .5f) * sy);
	gfxCamera(v3(0, 0, far), v3(0, 0, 0), 28); gfxFog(0, 0, FOG_COL, false); GX_SetScissor(x0 < 0 ? 0 : x0, y0 < 0 ? 0 : y0, (int)(size * sx), (int)(size * sy)); gfxBlend(B_NONE, true);
	const V3 mid = v3((x - 320) * unit, (240 - y) * unit, 0), neck = v3(0, 1.47f, 0), at = mid - rot(body, v3(0, 1.585f, .02f)) * k, joint = at + rot(body, neck) * k, over = joint - rot(head, neck) * k; const V3 s = v3(k, k, k);
	const bool bone = !strcmp(p.head, "skull");
	for (const char *b : {"chest", "uarm_l", "uarm_r"}) { if (MeshId a = model(bone ? "body/skeleton" : "body/man", b); a >= 0) meshDrawScaled(a, {body, at}, s, c); if (MeshId a = model(bone ? "armor/bone" : "armor/gambeson", b); a >= 0) meshDrawScaled(a, {body, at}, s, c); }
	const MeshId part[4] = {model("head", p.head), p.helm && strcmp(p.helm, "crown") ? -1 : model("hair", p.hair), model("beard", p.beard), model("helm", p.helm)};
	for (MeshId a : part) if (a >= 0) meshDrawScaled(a, {head, over}, s, c);
	gfxView(0, 1); gfx2D();
}
