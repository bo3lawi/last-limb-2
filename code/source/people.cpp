#include "people.h"
#include "fx.h"
#include "events.h"
#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include <string.h>
#include <initializer_list>

const s8 parentOf[BONES] = {-1, PELVIS, CHEST, CHEST, CHEST, UARM_L, UARM_R, PELVIS, PELVIS, THIGH_L, THIGH_R, HEAD, FARM_L};
const V3 anchorOf[BONES] = {{0, .95f, 0}, {0, 1.06f, 0}, {0, 1.47f, 0}, {.215f, 1.41f, 0}, {-.215f, 1.41f, 0}, {.235f, 1.13f, 0}, {-.235f, 1.13f, 0},
	{.095f, .94f, 0}, {-.095f, .94f, 0}, {.1f, .5f, 0}, {-.1f, .5f, 0}, {0, 1.7f, 0}, {.24f, .92f, .02f}};
const s8 slotOf[BONES] = {-1, A_CHEST, A_HELM, A_SHOULDERS, A_SHOULDERS, A_ARMS, A_ARMS, A_LEGS, A_LEGS, A_LEGS, A_LEGS, -1, -1};
const ArmorSet armorSets[ARMOR_SETS] = {
	{"", 0, 0, 0, {255, 255, 255, 255}},
	{"leather", 9, .40f, .03f, {120, 78, 52, 255}},
	{"mail", 17, .68f, .06f, {136, 140, 152, 255}},
	{"plate", 28, 1, .09f, {164, 170, 184, 255}},
	{"gold", 36, 1, .08f, {222, 170, 76, 255}},
	{"bone", 13, .6f, .03f, {214, 204, 178, 255}},
};
bool bodyPlain;
__attribute__((weak)) void meshBodyStain(int, V3, float, float) {}
__attribute__((weak)) void dress(Character &, const Look &) {}   /* the models, see dress.cpp */
static const float toughOf[BONES] = {13, 12, 7, 7, 7, 5.5f, 5.5f, 9.5f, 9.5f, 7.5f, 7.5f, 99, 99};
static void add(int b, int p) { if (p >= 0) { if (bodies[b].np < BODY_P) bodies[b].poly[bodies[b].np++] = p; else polys[p].used = 0; } }
/* trimmings: they are drawn and cut, but do not change how easy the fighter is to hit */
static void deco(int b, int p) { if (p < 0) return; if (bodyPlain) { polys[p].used = 0; return; } polys[p].used = 2; add(b, p); }
/* a piece of armour: solid 1 stops blades by itself (the chest), 2 only covers what is below */
static void piece(int b, int p, int solid) { if (p >= 0) { polys[p].used = solid; polys[p].piece = 1; add(b, p); } }
static V3 joint(const Character &c, int i) { return anchorOf[i] * c.size; }
/* a block that may lean: half sizes at the bottom and at the top */
static int block(Mat m, V3 bot, float x0, float z0, V3 top, float x1, float z1, Col c) { const float k = 1.4142f; return polyPrism(m, 4, bot, x0 * k, z0 * k, top, x1 * k, z1 * k, c, c); }
static int turn(int p, V3 at, Q q) { if (p >= 0) for (int f = 0; f < polys[p].nf; f++) { Face &a = polys[p].f[f]; a.nrm = rot(q, a.nrm); for (int v = 0; v < a.n; v++) a.v[v] = at + rot(q, a.v[v] - at); } return p; }
static Col dim(Col c, float k) { return {(u8)fminf(255, c.r * k), (u8)fminf(255, c.g * k), (u8)fminf(255, c.b * k), c.a}; }
static int paint(int p, int from, int step, Col c) { if (p >= 0) for (int f = from; f < polys[p].nf - 2; f += step) polys[p].f[f].col = c; return p; }
static const Col LEATHER = {96, 60, 40, 255}, GOLD = {222, 170, 76, 255}, STEEL = {164, 170, 184, 255}, BRIGHT = {194, 200, 210, 255}, DARK = {112, 116, 128, 255}, FUR = {92, 70, 56, 255};
void build(Character &c, const Look &k, int owner, float tough) {
	static u16 men; men++;
	memset((void *)&c, 0, sizeof c); c.owner = owner; c.size = k.size; c.set = k.set;
	Mat F = k.set == SET_SKELETON ? M_BONE : M_FLESH; bool light = k.build == 0, heavy = k.build == 2; const u8 *ar = k.armor;
	/* the build shows mostly in what is worn; the body itself changes only a little, so nobody is much easier to hit */
	const float w = k.set == SET_SKELETON ? .72f : k.set == SET_BRUTE ? 1.22f : light ? .95f : heavy ? 1.06f : 1;
	const Col fold = dim(k.cloth, .78f), hem = dim(k.trim, .92f);
	for (int i = 0; i < BONES; i++) {
		c.pose[i] = QID; c.body[i] = -1;
		if ((i == HELMET && !ar[A_HELM]) || (i == SHIELD && !k.shield)) continue;
		int kind = slotOf[i] >= 0 ? ar[slotOf[i]] : 0; bool steel = kind >= AR_MAIL; const Col mc = armorSets[kind].col, hi = dim(mc, 1.17f), lo = dim(mc, .7f);   /* what covers this bone */
		int b = bodyNew(); if (b < 0) continue;
		c.body[i] = b;
		bodies[b].bone = i; bodies[b].owner = bodies[b].was = owner; bodies[b].man = men; bodies[b].tough = i < HELMET ? toughOf[i] * tough : toughOf[i];
		float s = (i == UARM_L || i == FARM_L || i == THIGH_L || i == SHIN_L) ? 1 : -1;
		switch (i) {
		case PELVIS:
			add(b, polyPrism(F, 6, v3(0, .86f, 0), .15f * w, .11f * w, v3(0, 1.02f, 0), .155f * w, .11f * w, k.cloth, k.cloth));
			add(b, polyPrism(F, 6, v3(0, 1.0f, 0), .165f * w, .12f * w, v3(0, 1.07f, 0), .165f * w, .12f * w, k.boots, k.boots));
			/* the skirt of the tunic, in folds, with a hem */
			deco(b, paint(polyPrism(F, 6, v3(0, light ? .82f : .765f, 0), .212f * w, .222f * w, v3(0, 1.005f, 0), .164f * w, .120f * w, k.cloth, fold), 0, 2, fold));
			if (!light) deco(b, polyPrism(F, 6, v3(0, .738f, 0), .221f * w, .232f * w, v3(0, .768f, 0), .215f * w, .225f * w, hem, hem));
			deco(b, block(M_STEEL, v3(0, 1.008f, .112f * w), .027f, .012f, v3(0, 1.062f, .112f * w), .027f, .012f, GOLD));
			if (ar[A_LEGS] >= AR_PLATE) for (int z = -1; z <= 1; z += 2) deco(b, block(M_STEEL, v3(z * .095f, .80f, .172f), .066f, .014f, v3(z * .083f, 1.02f, .098f), .070f, .016f, z < 0 ? STEEL : BRIGHT));
			else deco(b, block(F, v3(-.142f * w, .905f, .062f), .030f, .034f, v3(-.135f * w, .995f, .058f), .036f, .030f, LEATHER));
			break;
		case CHEST: {
			int t = polyPrism(F, 6, v3(0, 1.05f, 0), .155f * w, .108f * w, v3(0, 1.34f, 0), .215f * w, .135f * w, k.cloth, k.cloth);
			add(b, t); if (!light && !heavy) paint(t, 5, 9, k.trim);
			add(b, polyPrism(F, 6, v3(0, 1.335f, 0), .218f * w, .137f * w, v3(0, 1.475f, 0), .125f * w, .09f * w, light ? k.cloth : k.trim, light ? k.cloth : k.trim));
			if (kind) {
				piece(b, paint(polyPrism(M_STEEL, 6, v3(0, 1.10f, 0), .172f * w, .126f * w, v3(0, 1.33f, 0), .226f * w, .150f * w, mc, lo), 0, 2, dim(mc, .93f)), 1);
				piece(b, polyPrism(M_STEEL, 6, v3(0, 1.33f, 0), .228f * w, .152f * w, v3(0, 1.43f, 0), .165f * w, .118f * w, hi, lo), 1);
				if (kind >= AR_PLATE && !bodyPlain) {
					piece(b, polyPrism(M_STEEL, 4, v3(0, 1.11f, .098f * w), .040f, .036f, v3(0, 1.40f, .108f * w), .030f, .030f, hi, hi, M_PI / 4), 2);  /* the keel down the middle */
					piece(b, polyPrism(M_STEEL, 6, v3(0, 1.085f, 0), .182f * w, .136f * w, v3(0, 1.125f, 0), .183f * w, .137f * w, GOLD, GOLD), 2);
					piece(b, polyPrism(M_STEEL, 8, v3(0, 1.425f, .003f), .125f, .108f, v3(0, 1.505f, .008f), .084f, .084f, hi, lo), 2);   /* collar */
				}
			} else if (light) {
				deco(b, paint(polyPrism(F, 6, v3(0, 1.395f, .002f), .188f, .134f, v3(0, 1.505f, .006f), .084f, .084f, k.trim, fold), 0, 2, hem));   /* a scarf */
				deco(b, turn(block(F, v3(0, 1.03f, .121f), .021f, .014f, v3(0, 1.43f, .121f), .021f, .014f, LEATHER), v3(0, 1.24f, .121f), rotZ(.62f) * rotX(.10f)));
			} else if (heavy) {
				deco(b, paint(polyPrism(F, 6, v3(0, 1.055f, .008f), .174f, .132f, v3(0, 1.20f, .010f), .200f, .150f, LEATHER, LEATHER), 0, 2, dim(LEATHER, .85f)));   /* a belly under leather */
				deco(b, paint(polyPrism(F, 6, v3(0, 1.365f, 0), .224f, .160f, v3(0, 1.500f, .004f), .128f, .104f, FUR, dim(FUR, .8f)), 0, 2, dim(FUR, 1.22f)));      /* a fur over the shoulders */
			} else {
				deco(b, polyPrism(F, 8, v3(0, 1.440f, .004f), .106f, .090f, v3(0, 1.500f, .008f), .074f, .074f, fold, fold));
				for (int z = 0; z < 2; z++) deco(b, block(M_STEEL, v3(0, 1.13f + z * .09f, .110f + z * .008f), .013f, .010f, v3(0, 1.155f + z * .09f, .112f + z * .008f), .013f, .010f, GOLD));
			}
			break; }
		case HEAD: {
			Col shadow = dim(k.skin, .86f), h2 = dim(k.hairC, .8f);
			add(b, polyPrism(F, 6, v3(0, 1.45f, 0), .056f, .056f, v3(0, 1.57f, .01f), .052f, .052f, shadow, k.skin));
			add(b, polyPrism(F, 8, v3(0, 1.545f, .020f), .052f, .062f, v3(0, 1.625f, .012f), .088f, .098f, k.skin, shadow));
			add(b, polyPrism(F, 8, v3(0, 1.625f, .012f), .088f, .098f, v3(0, 1.735f, .004f), .092f, .100f, k.skin, k.skin));
			add(b, polyPrism(F, 8, v3(0, 1.735f, .004f), .092f, .100f, v3(0, 1.795f, -.004f), .058f, .064f, k.face == 1 ? k.skin : k.hairC, k.face == 1 ? k.skin : k.hairC));
			add(b, polyPrism(F, 4, v3(0, 1.612f, .108f), .022f, .026f, v3(0, 1.672f, .098f), .011f, .012f, dim(k.skin, 1.06f), shadow));
			for (int z = -1; z <= 1; z += 2) deco(b, turn(block(F, v3(z * .037f, 1.683f, .098f), .026f, .012f, v3(z * .037f, 1.697f, .097f), .024f, .010f, h2), v3(z * .037f, 1.69f, .1f), rotZ(z * .24f)));   /* brows, a little cross */
			if (k.face != 1) { /* hair: a cap, and what hangs down behind */
				deco(b, paint(polyPrism(F, 8, v3(0, 1.712f, -.010f), .098f, .096f, v3(0, 1.812f, -.012f), .062f, .066f, k.hairC, k.hairC), 0, 2, h2));
				float low = k.face == 2 ? 1.50f : k.face == 3 ? 1.66f : 1.59f;
				deco(b, block(F, v3(0, low, -.074f), .056f, .024f, v3(0, 1.75f, -.068f), .058f, .020f, h2));
			}
			if (k.face == 1 || k.face == 3) { /* beard and moustache */
				deco(b, polyPrism(F, 6, v3(0, k.face == 1 ? 1.475f : 1.515f, .052f), .026f, .022f, v3(0, 1.600f, .030f), .077f, .082f, k.hairC, h2));
				deco(b, block(F, v3(0, 1.594f, .104f), .036f, .012f, v3(0, 1.612f, .106f), .026f, .012f, h2));
			} else deco(b, block(F, v3(0, 1.586f, .088f), .022f, .006f, v3(0, 1.593f, .091f), .024f, .006f, dim(k.skin, .55f)));   /* a mouth */
			break; }
		case UARM_L: case UARM_R:
			add(b, polyPrism(F, 6, v3(s * .24f, 1.13f, 0), .047f * w, .05f * w, v3(s * .228f, 1.45f, 0), .066f * w, .07f * w, k.cloth, k.cloth));
			deco(b, polyPrism(F, 6, v3(s * .24f, 1.125f, 0), .055f * w, .058f * w, v3(s * .239f, 1.165f, 0), .053f * w, .056f * w, hem, hem));
			if (kind) {
				if (steel) piece(b, polyPrism(M_STEEL, 6, v3(s * .246f, 1.32f, 0), .086f * w, .092f * w, v3(s * .238f, 1.40f, 0), .082f * w, .088f * w, mc, lo), 2);
				piece(b, polyPrism(M_STEEL, 6, v3(s * .242f, 1.385f, 0), .098f * w, .106f * w, v3(s * .226f, 1.488f, 0), .066f * w, .071f * w, hi, hi), 2);
			} else if (heavy) deco(b, paint(polyPrism(F, 6, v3(s * .246f, 1.345f, 0), .092f, .100f, v3(s * .226f, 1.485f, 0), .068f, .073f, FUR, FUR), 0, 2, dim(FUR, 1.22f)));
			else if (!light) deco(b, paint(polyPrism(F, 6, v3(s * .244f, 1.375f, 0), .083f, .089f, v3(s * .228f, 1.475f, 0), .066f, .071f, k.trim, k.trim), 0, 2, hem));
			break;
		case FARM_L: case FARM_R:
			add(b, polyPrism(F, 6, v3(s * .24f, .87f, 0), .034f * w, .038f * w, v3(s * .24f, 1.145f, 0), .046f * w, .05f * w, k.skin, k.skin));
			add(b, polyPrism(F, 5, v3(s * .24f, .77f, .008f), .032f, .046f, v3(s * .24f, .875f, .004f), .036f, .046f, k.boots, k.boots));
			deco(b, block(F, v3(s * .213f, .795f, .034f), .012f, .014f, v3(s * .206f, .862f, .022f), .014f, .016f, k.boots));     /* thumb */
			if (kind) piece(b, polyPrism(M_STEEL, 6, v3(s * .24f, .875f, 0), .054f * w, .058f * w, v3(s * .24f, 1.06f, 0), .052f * w, .057f * w, mc, lo), 2);
			else deco(b, polyPrism(F, 6, v3(s * .24f, .868f, 0), .043f * w, .047f * w, v3(s * .24f, heavy ? 1.04f : 1.0f, 0), .047f * w, .051f * w, LEATHER, LEATHER));
			break;
		case THIGH_L: case THIGH_R:
			add(b, polyPrism(F, 6, v3(s * .1f, .49f, 0), .06f * w, .064f * w, v3(s * .092f, .93f, 0), .082f * w, .088f * w, k.trousers, k.trousers));
			deco(b, polyPrism(F, 6, v3(s * .096f, light ? .84f : .78f, 0), .078f * w, .084f * w, v3(s * .092f, .945f, 0), .086f * w, .092f * w, fold, fold));   /* cloth on the thigh too: it shows when a long step pushes through the skirt */
			if (kind) piece(b, polyPrism(M_STEEL, 6, v3(s * .1f, .52f, .006f), .069f * w, .073f * w, v3(s * .096f, .73f, .004f), .080f * w, .084f * w, mc, lo), 2);
			break;
		case SHIN_L: case SHIN_R:
			add(b, polyPrism(F, 6, v3(s * .1f, .07f, 0), .044f * w, .048f * w, v3(s * .1f, .505f, 0), .058f * w, .062f * w, k.trousers, k.trousers));
			add(b, block(F, v3(s * .102f, .0f, .040f), .049f, .112f, v3(s * .1f, .085f, .012f), .040f, .066f, k.boots));
			deco(b, polyPrism(F, 6, v3(s * .1f, .06f, 0), .051f * w, .055f * w, v3(s * .1f, .33f, 0), .061f * w, .065f * w, k.boots, k.boots));
			if (kind) {
				piece(b, polyPrism(M_STEEL, 6, v3(s * .1f, .10f, .006f), .055f * w, .062f * w, v3(s * .1f, .42f, .006f), .066f * w, .072f * w, mc, lo), 2);
				if (steel) piece(b, polyPrism(M_STEEL, 5, v3(s * .1f, .435f, .030f), .054f * w, .052f * w, v3(s * .1f, .535f, .026f), .046f * w, .046f * w, hi, hi), 2);
			} else deco(b, polyPrism(F, 6, v3(s * .1f, .305f, 0), .068f * w, .072f * w, v3(s * .1f, .355f, 0), .072f * w, .076f * w, dim(k.boots, 1.35f), dim(k.boots, 1.2f)));   /* turned-down tops */
			break;
		case HELMET:
			add(b, polyPrism(M_STEEL, 8, v3(0, 1.678f, .005f), .113f, .122f, v3(0, 1.765f, .003f), .108f, .116f, STEEL, DARK));
			add(b, paint(polyPrism(M_STEEL, 8, v3(0, 1.765f, .003f), .108f, .116f, v3(0, 1.845f, 0), .068f, .074f, BRIGHT, BRIGHT), 0, 2, STEEL));
			add(b, polyPrism(M_STEEL, 8, v3(0, 1.845f, 0), .068f, .074f, v3(0, 1.89f, 0), .016f, .018f, BRIGHT, BRIGHT));
			add(b, block(M_STEEL, v3(0, 1.600f, .130f), .011f, .008f, v3(0, 1.72f, .122f), .014f, .010f, BRIGHT));
			deco(b, polyPrism(M_STEEL, 8, v3(0, 1.672f, .005f), .120f, .129f, v3(0, 1.698f, .005f), .119f, .128f, ar[A_CHEST] >= AR_PLATE ? GOLD : DARK, DARK));    /* brow band */
			deco(b, block(M_STEEL, v3(0, 1.545f, -.092f), .080f, .010f, v3(0, 1.70f, -.090f), .088f, .016f, DARK));          /* neck guard */
			for (int z = -1; z <= 1; z += 2) deco(b, block(M_STEEL, v3(z * .082f, 1.555f, .030f), .008f, .034f, v3(z * .102f, 1.69f, .012f), .010f, .062f, STEEL));   /* cheeks */
			if (ar[A_CHEST] >= AR_PLATE) { /* the breath plate of a visor below the eyes, and a crest */
				for (int z = -1; z <= 1; z += 2) deco(b, turn(block(M_STEEL, v3(z * .046f, 1.555f, .098f), .044f, .007f, v3(z * .046f, 1.632f, .112f), .052f, .007f, z < 0 ? STEEL : BRIGHT), v3(z * .046f, 1.6f, .105f), rotY(z * .55f)));
				deco(b, block(F, v3(0, 1.80f, -.028f), .012f, .125f, v3(0, 1.965f, -.052f), .009f, .100f, k.trim));
			} else if (heavy) deco(b, polyPrism(M_STEEL, 4, v3(0, 1.88f, 0), .012f, .012f, v3(0, 1.945f, 0), .003f, .003f, GOLD, GOLD));
			break;
		case SHIELD: { /* a round shield, built flat and then stood up in front of the forearm */
			int p = polyPrism(M_WOOD, 9, v3(0, 0, 0), .27f, .27f, v3(0, .035f, 0), .25f, .25f, {104, 70, 44, 255}, k.trim);
			int q = polyPrism(M_STEEL, 6, v3(0, .03f, 0), .07f, .07f, v3(0, .075f, 0), .035f, .035f, {180, 184, 194, 255}, {200, 204, 212, 255});
			for (int z : {p, q}) if (z >= 0) for (int f = 0; f < polys[z].nf; f++) {
				Face &a = polys[z].f[f];
				for (int v = 0; v < a.n; v++) a.v[v] = v3(a.v[v].x + .2f, a.v[v].z + .92f, a.v[v].y + .06f);
				a.nrm = v3(a.nrm.x, a.nrm.z, a.nrm.y);
				/* swapping axes mirrors the solid, so turn the corners round again */
				for (int v = 0; v < a.n / 2; v++) { V3 t = a.v[v]; a.v[v] = a.v[a.n - 1 - v]; a.v[a.n - 1 - v] = t; }
			}
			add(b, p); add(b, q); break; }
		}
		if (k.size != 1) for (int n = 0; n < bodies[b].np; n++) { Poly &p = polys[bodies[b].poly[n]]; for (int f = 0; f < p.nf; f++) for (int v = 0; v < p.f[f].n; v++) p.f[f].v[v] *= k.size; }
		bodyFinish(b, 900);
	}
	for (int i = 1; i < BONES; i++) if (c.body[i] >= 0 && c.body[parentOf[i]] >= 0) jointNew(c.body[parentOf[i]], c.body[i], joint(c, i));
	dress(c, k);
}
void clearAway(Character &c) {
	for (int i = 0; i < MAXBODY; i++) if (bodies[i].used && bodies[i].owner == c.owner) bodyFree(i);
	for (auto &i : c.body) i = -1;
}
static void steps(const Character &c);
void place(Character &c) {
	Q R[BONES]; V3 T[BONES];
	for (int i = 0; i < BONES; i++) {
		Q l = c.pose[i] * qexp(c.wob[i]);
		if (i == 0) { R[0] = rotY(c.yaw) * l; T[0] = c.pos + (rot(rotY(c.yaw), joint(c, 0)) - rot(R[0], joint(c, 0))); }
		else { int p = parentOf[i]; R[i] = R[p] * l; T[i] = T[p] + rot(R[p], joint(c, i)) - rot(R[i], joint(c, i)); }
		int b = c.body[i];
		if (b < 0 || !bodies[b].used || bodies[b].owner != c.owner || bodies[b].bone != i) continue;
		bodies[b].q = R[i]; bodies[b].pos = T[i] + rot(R[i], bodies[b].org);
	}
	steps(c);
}
void sway(Character &c, float dt) {
	for (int i = 0; i < BONES; i++) {
		float k = i <= CHEST ? 120 : i >= THIGH_L && i <= SHIN_R ? 200 : 70;
		int st = (int)(dt / .005f) + 1; float h = dt / st;
		for (int s = 0; s < st; s++) { c.wobv[i] += (c.wob[i] * -k - c.wobv[i] * 7) * h; c.wob[i] += c.wobv[i] * h; }
		float l = len(c.wob[i]); if (l > 1.1f) c.wob[i] *= 1.1f / l;
	}
}
void wobble(Character &c, int bone, V3 at, V3 vel) {
	/* the pictures of both sides are knocked the way the blow goes */
	V3 kick = norm(vel) * clampf(len(vel) * .55f, 0, 2.2f);
	if (c.owner >= 0 && c.owner < 2) { kicked[c.owner] += kick; kicked[1 - c.owner] += kick * .35f; } else for (auto &k : kicked) k += kick * .3f;
	for (int k = 0; bone >= 0 && k < 3; k++, bone = parentOf[bone]) {
		V3 r = at - (c.pos + rot(rotY(c.yaw), joint(c, bone)));
		V3 t = rot(rotY(-c.yaw), cross(r, vel));
		t = t * (k ? .7f : 2.2f);
		float l = len(t); if (l > 13) t *= 13 / l;
		c.wobv[bone] += t;
	}
}
void limb(Character &c, int up, int low, V3 S, V3 H, V3 pole) {
	const float a = .29f * c.size, b = .30f * c.size;
	V3 d = H - S; float L = clampf(len(d), .08f * c.size, a + b - .005f); d = norm(d); H = S + d * L;
	float x = (a * a - b * b + L * L) / (2 * L), y = sqrtf(fmaxf(0, a * a - x * x));
	V3 e = S + d * x + norm(pole - d * dot(pole, d)) * y;
	Q Y = rotY(c.yaw);
	struct { int bone; V3 p, dir; } k[2] = {{up, S, e - S}, {low, e, H - e}};
	for (auto &z : k) {
		int i = c.body[z.bone]; if (i < 0 || !bodies[i].used || bodies[i].owner != c.owner || bodies[i].bone != z.bone) continue;
		Body &B = bodies[i];
		B.q = qfromto(rot(Y, v3(0, -1, 0)), z.dir) * Y;
		B.pos = z.p + rot(B.q, B.org - joint(c, z.bone));
	}
}
/* two bones to H, the elbow on the side of out (a direction, not yet square to the arm); lengths a, b */
static V3 elbowAt(V3 S, V3 &H, float a, float b, V3 out) {
	V3 d = H - S; const float L = clampf(len(d), fabsf(a - b) + .02f, a + b - .004f); d = norm(d); H = S + d * L;
	const float x = (a * a - b * b + L * L) / (2 * L), y = sqrtf(fmaxf(0, a * a - x * x)); return S + d * x + norm(out - d * dot(out, d)) * y;
}
static Body *boneOf(Character &c, int n) { const int i = c.body[n]; return i < 0 || !bodies[i].used || bodies[i].owner != c.owner || bodies[i].bone != n ? NULL : &bodies[i]; }
void armHold(Character &c, bool left, V3 S, V3 H, V3 hold, V3 pole, float dt) {
	const float s = c.size, a = .29f * s, b = (1.13f - WRIST_Y) * s, g = (WRIST_Y - .80f) * s; const Q Y = rotY(c.yaw); const V3 d = norm(H - S); V3 &was = c.elbow[left];
	/* The elbow: round the line from shoulder to fist in steps. Good is where the forearm stands across the handle, or the handle leans a little forward, as in a real grip; near the usual
	 * place, near where it was, not in the ribs and not above the shoulder */
	const V3 p0 = norm(pole - d * dot(pole, d)), p1 = cross(d, p0), last = rot(Y, was); const bool knew = dot(was, was) > .1f; V3 best = p0; float least = 1e9f;
	const V3 side = rot(Y, v3(left ? 1 : -1, 0, 0));
	for (int k = -5; k <= 5; k++) {
		const float w = k * .30f; const V3 o = p0 * cosf(w) + p1 * sinf(w); V3 h = H; const V3 e = elbowAt(S, h, a, .30f * s, o), u = norm(H - e); const float lean = dot(u, hold), in = dot(e - S, side), over = (e.y - S.y) / s;
		float cost = .16f * w * w + (lean > .62f ? 5 * (lean - .62f) * (lean - .62f) : 0) + (lean < -.15f ? 3.5f * (lean + .15f) * (lean + .15f) : 0) + (in < -.05f * s ? 4 * (-in / s - .05f) : 0) + (over > 0 ? 3 * over : 0) + (knew ? .30f * (1 - dot(o, last)) : 0);
		if (cost < least) { least = cost; best = o; }
	}
	if (knew) { best = norm(lerp(last - d * dot(last, d), best, fminf(1, 13 * dt))); } was = rot(conj(Y), best);
	/* the wrist lies behind the fist, on the line of the bent hand: twice round is near enough */
	V3 W = H - norm(H - S) * g, e = S, u = d, across = hold; float bend = 0;
	for (int k = 0; k < 3; k++) {
		e = elbowAt(S, W, a, b, best); u = norm(W - e); const float lean = clampf(dot(u, hold), -1, 1); across = hold - u * lean; const float l = len(across);
		if (l < .25f) across = across * (1 / fmaxf(l, .02f)) * l + (p0 - u * dot(p0, u)) * (.25f - l) * (lean > 0 ? -1.f : 1.f);      /* the handle runs along the arm: any turn would do, so take the one next to it */
		across = norm(across); bend = clampf(asinf(lean) * .88f, -.50f, .90f); W = H - (u * cosf(bend) - across * sinf(bend)) * g;
	}
	e = elbowAt(S, W, a, b, best); u = norm(W - e);
	if (Body *B = boneOf(c, left ? UARM_L : UARM_R)) { B->q = qfromto(rot(Y, v3(0, -1, 0)), norm(e - S)) * Y; B->pos = S + rot(B->q, B->org - joint(c, left ? UARM_L : UARM_R)); }
	if (Body *B = boneOf(c, left ? FARM_L : FARM_R)) {
		const Q q = qfromto(rot(Y, v3(0, -1, 0)), u) * Y; const V3 z = rot(q, v3(0, 0, 1)); B->q = qnorm(qexp(u * atan2f(dot(cross(z, across), u), dot(z, across))) * q);
		B->pos = e + rot(B->q, B->org - joint(c, left ? FARM_L : FARM_R)); B->bend = rotX(bend);
	}
}
void armRest(Character &c, bool left, float dt) { Body *B = boneOf(c, left ? FARM_L : FARM_R); if (B && B->bend.w) B->bend = nlerp(B->bend, QID, fminf(1, 10 * dt)); c.elbow[left] = v3(0, 0, 0); }
V3 fistAt(const Character &c, bool left) {
	const int i = c.body[left ? FARM_L : FARM_R]; if (i < 0) return c.pos; const Body &B = bodies[i]; const V3 f = v3(left ? .24f : -.24f, .80f, .008f) * c.size, w = v3(f.x, WRIST_Y * c.size, .004f * c.size);
	return B.pos + rot(B.q, w - B.org + (B.bend.w ? rot(B.bend, f - w) : f - w));
}
float secondHand(Character &c, V3 S, V3 H, V3 hold, float from, float to, float want, float dt) {
	const float s = c.size, most = .555f * s; const V3 spine = c.pos + v3(0, 1.2f * s, 0); float best = want, least = 1e9f;
	for (int k = 0; k <= 14; k++) {
		const float t = lerpf(from, to, k / 14.f); if (fabsf(t) < .125f * s) continue;
		const V3 p = H - hold * t; const float l = len(p - S); V3 r = p - spine; const float high = fabsf(r.y) / s; r.y = 0; const float in = high < .32f ? fmaxf(0, .19f - len(r) / s) : 0;
		const float cost = (l > most ? 30 * (l - most) / s : 0) + (l < .2f * s ? 4 * (.2f - l / s) : 0) + 14 * in + 1.1f * fabsf(t - want) + (c.slide ? .55f * fabsf(t - c.slide) : 0);
		if (cost < least) { least = cost; best = t; }
	}
	if (!c.slide) c.slide = best; const float step = 2.4f * dt; c.slide += clampf(best - c.slide, -step, step); return c.slide;
}
bool has(const Character &c, int bone) {
	int b = c.body[bone]; if (bone < 0) return false;
	return b >= 0 && bodies[b].used && bodies[b].owner == c.owner && bodies[b].bone == bone;
}
static void letGo(Body &b) { b.owner = OWN_LOOSE; b.dyn = true; b.asleep = false; b.age = b.still = 0; b.hold = fmaxf(b.hold, 3); }
/* everything no longer connected to the hips falls off */
void detach(Character &c, V3 vel) {
	bool on[MAXBODY] = {}; int root = c.body[PELVIS]; if (root < 0) return;
	on[root] = true;
	for (int k = 0; k < BONES; k++) for (auto &j : joints) if (j.used && on[j.a] && bodies[j.b].owner == c.owner) on[j.b] = true;
	for (int i = 0; i < MAXBODY; i++) { Body &b = bodies[i]; if (b.used && b.owner == c.owner && !on[i]) { letGo(b); b.v = vel; b.w = v3(rnd2(), rnd2(), rnd2()) * 2; } }
}
/* How fast every part of a living body moves, from one picture to the next: whoever falls goes on with the movement he was in, and feet push aside what lies in their way */
static struct Move { V3 pos, v, w; Q q; u16 serial; } moved[MAXBODY];
void bodiesMoved(float dt) {
	if (dt < .002f) return;                      /* the world stands still for a blow */
	for (int i = 0; i < MAXBODY; i++) {
		const Body &b = bodies[i]; Move &m = moved[i]; if (!b.used || b.owner < 0 || b.dyn) { m.serial = 0; continue; }
		if (m.serial == b.serial) {
			V3 v = (b.pos - m.pos) * (1 / dt), w = qlog(b.q * conj(m.q)) * (1 / dt); const float s = len(v), t = len(w);
			if (s > 12) v = v3(0, 0, 0); else if (s > 4) v *= 4 / s;      /* set down somewhere else: that was no movement */
			if (t > 9) w *= 9 / t;
			m.v += (v - m.v) * .5f; m.w += (w - m.w) * .5f;
		} else m.v = m.w = v3(0, 0, 0);
		m.pos = b.pos; m.q = b.q; m.serial = b.serial;
	}
	for (int i = 0; i < MAXBODY; i++) {          /* a foot that walks into a dead man shoves him a little */
		const Body &f = bodies[i]; if (!moved[i].serial || (f.bone != SHIN_L && f.bone != SHIN_R) || !f.used) continue;
		V3 v = moved[i].v; v.y = 0; const float s = len(v); if (s < .9f) continue; const V3 foot = f.pos + rot(f.q, v3(0, f.lo.y * .8f, 0));
		for (auto &b : bodies) if (b.used && b.dyn && b.owner == OWN_LOOSE && !b.hidden && b.fade <= 0 && b.bone <= SHIN_R && b.pos.y < .45f && fabsf(foot.y - b.pos.y) < .35f) {
			V3 d = b.pos - foot; d.y = 0; const float l = len(d); if (l > .24f || dot(d, v) < 0) continue;
			const float want = fminf(s, 2.5f) * .45f, has_ = dot(b.v, v) / s; if (has_ < want) { b.v += v * ((want - has_) / s); b.asleep = false; b.still = 0; }
		}
	}
}
static void keepMoving(int i, float k) { const Move &m = moved[i]; Body &b = bodies[i]; if (m.serial != b.serial) return; b.v += m.v * k; b.w += m.w * k; }
void collapse(Character &c, V3 push) {
	for (auto &b : bodies) if (b.used && b.owner == c.owner) {
		bool lay = b.dyn; letGo(b); if (lay) continue;
		b.v = push * (.4f + .6f * b.pos.y / 1.5f); b.w = v3(rnd2(), rnd2(), rnd2()) * .8f; keepMoving(&b - bodies, .8f);
	}
}
int armorFalls(Character &c, int bone, V3 vel) {
	if (!has(c, bone)) return -1;
	Body &b = bodies[c.body[bone]]; int n = 0; for (int i = 0; i < b.np; i++) n += polys[b.poly[i]].piece;
	if (!n || n == b.np) return -1;
	int o = bodyNew(); if (o < 0) return -1;
	Body &p = bodies[o]; int k = 0;
	for (int i = 0; i < b.np; i++) { Poly &q = polys[b.poly[i]]; if (q.piece) { q.used = 1; q.piece = 0; p.poly[p.np++] = b.poly[i]; } else b.poly[k++] = b.poly[i]; }
	b.np = k; p.bone = PLATE; p.was = b.was; p.man = b.man; p.dyn = true; p.pos = b.pos; p.q = b.q; p.org = b.org; p.paint = b.paint; p.hold = 3; p.tough = 20; p.from = b.serial;
	p.mesh[MESH_BODY] = b.mesh[MESH_ARMOR]; b.mesh[MESH_ARMOR] = -1;
	if (bone == FARM_L || bone == FARM_R) { p.mesh[MESH_GAUNTLET] = b.mesh[MESH_GAUNTLET]; b.mesh[MESH_GAUNTLET] = -1; p.bend = b.bend; p.wrist = b.wrist; }
	V3 out = b.pos - (c.pos + v3(0, 1.1f, 0)); p.v = vel + norm(out) * .8f; p.w = v3(rnd2(), rnd2(), rnd2()) * 6;
	bodyFinish(o, 900); return o;
}
void shatter(Character &c, V3 vel) {
	for (int i = 0; i < MAXBODY; i++) {
		Body &b = bodies[i]; if (!b.used || b.owner != c.owner) continue;
		for (auto &j : joints) if (j.used && (j.a == i || j.b == i)) j.used = false;
		letGo(b); b.v = vel * .4f + (b.pos - (c.pos + v3(0, .9f, 0))) * 2.2f + v3(rnd2(), 1 + rnd(), rnd2()); b.w = v3(rnd2(), rnd2(), rnd2()) * 7;
	}
}
void tumble(Character &c, V3 push) {
	for (auto &b : bodies) if (b.used && b.owner == c.owner) {
		b.dyn = true; b.asleep = false; b.age = b.still = 0;
		b.v = push * (.35f + .65f * b.pos.y / 1.5f); b.w = v3(rnd2(), rnd2(), rnd2()) * .6f; keepMoving(&b - bodies, .6f);
	}
}
void getUp(Character &c) {
	for (int i = 0; i < BONES; i++) if (has(c, i)) { Body &b = bodies[c.body[i]]; b.dyn = b.asleep = false; b.v = b.w = v3(0, 0, 0); c.was[i] = b.pos; c.wasQ[i] = b.q; }
}
void settle(Character &c, float k) {
	k = k * k * (3 - 2 * k);
	for (int i = 0; i < BONES; i++) if (has(c, i)) { Body &b = bodies[c.body[i]]; b.pos = lerp(c.was[i], b.pos, k); b.q = nlerp(c.wasQ[i], b.q, k); }
}
bool sever(Character &c, int id, V3 at, V3 n, V3 vel) {
	Body &b = bodies[id];
	bool mine = b.owner == c.owner; int bone = b.bone;
	V3 keep = v3(0, 0, 0);
	if (mine && bone == PELVIS) keep = v3(0, -.2f, 0);
	else for (auto &j : joints) if (j.used && j.b == id) keep = j.lb;
	int o = bodyCut(id, toLocal(b, at), rot(conj(b.q), n), keep);
	if (o < 0) return false;
	Body &p = bodies[o]; Body &b2 = bodies[id];
	float s = len(vel); V3 fly = vel * (fminf(s, 9) / fmaxf(s, .01f) * .2f) + v3(0, .9f, 0);
	V3 side = p.pos - b2.pos; p.v = fly + norm(side) * .7f; p.w = cross(side, vel) * 2 + v3(rnd2(), rnd2(), rnd2()) * 2;
	b2.cool = p.cool = .22f;
	if (b2.dyn) { b2.v += vel * .06f; b2.asleep = false; }
	if (mine) {
		for (auto &j : joints) if (j.used && j.a == o) { Body &h = bodies[j.b]; if (h.owner == c.owner) h.cool = .15f; }
		detach(c, fly);
	}
	Mat m = polys[b2.poly[0]].mat;
	if (b2.juice.a) juice(at, n, norm(vel), clampf(s * .5f, 2.2f, 5), b2.juice);
	else if (m == M_FLESH) { spray(at, n, norm(vel), clampf(s * .5f, 2.6f, 5.5f)); bleed(at, n, 6, 2, .4f); bleed(at, -n, 6, 2, .4f); stain(at, .16f); }
	else chips(at, norm(vel), m == M_STEEL ? 0 : 12, m == M_WOOD ? Col{190, 140, 90, 255} : Col{230, 220, 194, 255});
	if (mine) { if (c.owner >= 0 && c.owner < 2) kicked[1 - c.owner] += norm(vel) * 1.1f; else for (auto &k : kicked) k += norm(vel) * .8f; }
	return true;
}

/* what was cut near p stays red */
void stain(V3 p, float reach) {
	if (!bloodLevel) return;
	for (auto &b : bodies) {
		if (!b.used || b.bone == SHIELD) continue;
		V3 l = toLocal(b, p); if (len(l) > .6f) continue;
		meshBodyStain(&b - bodies, l, reach, .8f);
		for (int i = 0; i < b.np; i++) for (int f = 0; f < polys[b.poly[i]].nf; f++) {
			Face &a = polys[b.poly[i]].f[f]; if (a.cap) continue;
			V3 c = {0, 0, 0}; for (int v = 0; v < a.n; v++) c += a.v[v];
			c *= 1.f / a.n; float d = len(c - l); for (int v = 0; v < a.n; v++) d = fminf(d, len(a.v[v] - l) + .03f);
			float k = (1 - d / reach) * (polys[b.poly[i]].mat == M_STEEL ? .3f : .45f); if (k <= 0) continue;
			a.col = {(u8)lerpf(a.col.r, 158, k), (u8)lerpf(a.col.g, 14, k), (u8)lerpf(a.col.b, 22, k), 255};
		}
	}
}
void onLand(int b, float speed) {
	static u64 last, heavy; u64 now = gettime(); Body &o = bodies[b]; bool big = o.bone <= CHEST && o.gen < 3; if (!o.np) return;
	const Mat m = polys[o.poly[0]].mat; const int kind = o.item >= 0 ? LAND_WEAPON : big ? LAND_BODY : m == M_STEEL ? LAND_ARMOR : m == M_WOOD ? LAND_WOOD : o.bone == HEAD ? LAND_HEAD : m == M_BONE ? LAND_BONE : LAND_LIMB;
	if (big && speed > 1.3f && ticks_to_millisecs(now - heavy) > 160) { event(E_LAND, o.was, -1, o.pos, speed, kind); dust(v3(o.pos.x, .05f, o.pos.z), 9, 1.1f); heavy = last = now; }
	else if (ticks_to_millisecs(now - last) > 70) {
		event(E_LAND, o.was, -1, o.pos, speed, kind); last = now;
		if (speed > 1.5f) dust(v3(o.pos.x, .03f, o.pos.z), 3, .5f);
	}
	if (o.bone < HELMET && speed > 2 && !o.juice.a && m == M_FLESH) splat(o.pos, .05f + rnd() * .08f, o.v);
}
/* a foot comes down whenever the thigh turns round after enough way */
static void steps(const Character &c) {
	static struct { V3 at; float was, dir, way; bool left; } st[PEOPLE];
	if (c.owner < 0 || c.owner >= PEOPLE || !has(c, SHIN_L) || !has(c, SHIN_R)) return;
	auto &s = st[c.owner]; float a = c.pose[THIGH_L].x, d = a - s.was, go = len(c.pos - s.at);
	s.at = c.pos; s.was = a; if (go > .5f) { s.way = 0; return; }        /* put somewhere else: a new round */
	s.way += go; if (fabsf(d) < 1e-4f) return;
	if (d * s.dir < 0 && s.way > .25f) {
		s.way = 0; s.left = d > 0; Body &f = bodies[c.body[s.left ? SHIN_L : SHIN_R]]; V3 p = toWorld(f, v3(s.left ? .1f : -.1f, .02f, .04f) - f.org), F = rot(rotY(c.yaw), v3(0, 0, 1));
		event(E_STEP, c.owner, -1, p); if (rnd() < .5f) dust(v3(p.x, .02f, p.z), 1, .3f);
		fxMark(K_FOOT, p, v3(0, 1, 0), .13f, F);
	}
	s.dir = d;
}
