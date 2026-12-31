/* Models on people: which one goes where, their colours, blood, and what happens to them when a body is cut. */
#include "heart.h"
#include "dress.h"
#include "prof.h"
#include <ogc/lwp_watchdog.h>
#include "assets.h"
#include "weapons.h"
#include "fight.h"
#include <stdio.h>
#include <string.h>
#include <initializer_list>
const char *const helmNames[HELMS] = {"", "greathelm", "bascinet", "nasal", "kettle", "barbute", "sallet", "horned", "crown", "jester", "hood", "executioner", "laurel", "pumpkin", "bucket", "turnip"};
const char *const shieldNames[SHIELDS] = {"round", "round", "buckler", "heater", "kite", "tower", "pavise", "spiked"};
static const char *const boneNames[BONES] = {"pelvis", "chest", "", "uarm_l", "uarm_r", "farm_l", "farm_r", "thigh_l", "thigh_r", "shin_l", "shin_r", "", ""};
static const char *const setNames[] = {"man", "skeleton", "brute", "woman"};
static bool plainNow = bodyPlain = true;        /* no trimmings of boxes: the models have better ones */
bool showSolids;

/* ------------------------------------------------------------------ colours */
enum { OUTFITS = 96 };
static Outfit outfits[OUTFITS];                  /* 0: loose things */
Outfit &outfit(int i) { return outfits[i > 0 && i < OUTFITS ? i : 0]; }
static int outfitNew() {
	static int at; bool used[OUTFITS] = {true};
	for (auto &b : bodies) if (b.used && b.paint > 0 && b.paint < OUTFITS) used[b.paint] = true;
	for (int k = 0; k < OUTFITS; k++) { at = at % (OUTFITS - 1) + 1; if (!used[at]) break; }
	outfits[at] = {PLAIN, {255, 255, 255, 255}, 0, 0, 0, 0, 0, 0, 0}; return at;
}

/* ------------------------------------------------------------------ made ready before it is needed */
/* A new kind of enemy brings some twenty models and their pictures. Unpacked at the moment he walks in they cost up to three pictures (measured: 27 to 56 ms). */
void dressWarm() {
	static const char *const what[] = {"body/", "head/", "hair/", "beard/", "brow/", "armor/", "helm/", "shield/", "weapon/", "item/"}; enum { WHATS = sizeof what / sizeof what[0], ROOM = 7 << 20 };
	static int k, at; if (k >= WHATS) return;
	const u64 t0 = gettime(); int made = 0;
	while (k < WHATS && ticks_to_microsecs(gettime() - t0) < 1500) {
		if (mem2Left() < ROOM) { SYS_Report("LL warm: no more room at %s\n", what[k]); k = WHATS;
#ifdef LL_TIGHT
			for (int i = 0; i < LL_TIGHT; i += 48) mem2New(48 << 10);
#endif
			return; }
		const char *n = assetNext(what[k], at); if (!n) { PROF(SYS_Report("LL warm %s, %u KB left\n", what[k], (unsigned)mem2Left() / 1024)); k++; at = 0; continue; }
		char s[96]; snprintf(s, sizeof s, "%s", n); char *e = strrchr(s, '.'); if (!e) continue;
		if (!strcmp(e, ".mesh")) { *e = 0; meshFind(s); made++; } else if (!strcmp(e, ".tex")) { *e = 0; texFind(s); made++; }
	}
#ifdef LL_TIGHT   /* tests: so many KB are missing, as after a long evening */
	if (k >= WHATS) for (int i = 0; i < LL_TIGHT; i += 48) mem2New(48 << 10);
#endif
	if (k >= WHATS) SYS_Report("LL warm: all is ready, %u KB left in MEM2\n", (unsigned)mem2Left() / 1024);
}

/* ------------------------------------------------------------------ putting it on */
static MeshId find(const char *f, const char *a, const char *b = NULL) {
	char s[96], e[104]; snprintf(s, sizeof s, f, a, b); snprintf(e, sizeof e, "%s.mesh", s); return assetHas(e) ? meshFind(s) : -1;
}
/* A copy that stands where the solids of the unposed character stand: sized round its joint, then the whole person round the feet. */
static MeshId fit(MeshId m, V3 joint, V3 s, float size) {
	if (m < 0) return -1;
	return meshCopy(m, v3(joint.x - joint.x / s.x, joint.y - joint.y / s.y, joint.z - joint.z / s.z), s * size);
}
static MeshId solids(const Body &b, int piece) {
	const Poly *p[BODY_P]; int n = 0; for (int i = 0; i < b.np; i++) if (piece < 0 || polys[b.poly[i]].piece == piece) p[n++] = &polys[b.poly[i]];
	return n ? meshSolid(p, n, b.org) : -1;
}
/* the name of the models over a bone, NULL: bare */
static const char *wears(int kind, int wear) {
	if (wear == WEAR_GLADIATOR || (kind && wear == WEAR_DARK)) return wear == WEAR_DARK ? "dark" : "gladiator";
	return kind ? armorSets[kind].name : wear == WEAR_RAGS ? "rags" : wear == WEAR_GAMBESON ? "gambeson" : NULL;
}
void dress(Character &c, const Look &k) {
	meshInit();
	int id = outfitNew(); Outfit &o = outfits[id]; Paint &q = o.paint; q.tint[T_SKIN] = k.skin; q.tint[T_CLOTH] = k.cloth; q.tint[T_TRIM] = k.trim; q.tint[T_HAIR] = k.hairC; q.tint[T_METAL] = k.metal; o.trousers = k.trousers; o.shield = k.shieldKind;
	const char *set = setNames[k.set < 4 ? k.set : 0]; const float w = k.set ? 1 : k.build == 0 ? .92f : k.build == 2 ? 1.11f : 1;    /* thin or broad */
	for (int i = 0; i < BONES; i++) {
		int n = c.body[i]; if (n < 0 || !bodies[n].used) continue;
		Body &b = bodies[n]; b.paint = id; for (auto &m : b.mesh) { meshFree(m); m = -1; }
		V3 s = i == HEAD || i == HELMET ? v3(1, 1, 1) : v3(w, 1, i <= CHEST ? (w + 1.5f * (w - 1)) : w), j = anchorOf[i]; char num[8];
		int kind = slotOf[i] >= 0 ? k.armor[slotOf[i]] : 0;
		switch (i) {
		case HEAD: {
			int h = k.set == SET_SKELETON ? HEAD_SKULL : k.set == SET_BRUTE && k.head < 8 ? HEAD_BRUTE : k.head; snprintf(num, sizeof num, "%d", h);
			MeshId m = find("head/%s", h == HEAD_SKULL ? "skull" : h == HEAD_BRUTE ? "brute" : h == HEAD_GHOUL ? "ghoul" : num);
			b.mesh[MESH_BODY] = m >= 0 ? fit(m, j, s, k.size) : solids(b, -1);
			if (h < 8 || h == HEAD_BRUTE) {
				static const char *const moods[] = {"calm", "angry", "scared", "hurt"}; const char *who = h == HEAD_BRUTE ? "brute" : num;
				for (int f = 0; f < 4; f++) b.mesh[MESH_FACE + f] = fit(find("brow/%s_%s", who, moods[f]), j, s, k.size);
				if (h == HEAD_BRUTE) j = v3(0, 1.47f, -.01f), s = v3(1.13f, 1.13f, 1.13f);
				if (k.hair) { snprintf(num, sizeof num, "%d", k.hair - 1); b.mesh[MESH_HAIR] = fit(find("hair/%s", num), j, s, k.size); }
				if (k.beard) { snprintf(num, sizeof num, "%d", k.beard - 1); b.mesh[MESH_BEARD] = fit(find("beard/%s", num), j, s, k.size); }
			}
			break; }
		case HELMET: {
			int h = k.helm < HELMS ? k.helm : 0; if (!h) { int a = k.armor[A_HELM]; h = a == AR_LEATHER ? HELM_NASAL : a == AR_MAIL ? HELM_KETTLE : k.armor[A_CHEST] >= AR_PLATE ? HELM_BASCINET : HELM_BARBUTE; }
			o.helm = h; MeshId m = find("helm/%s", helmNames[h]);
			if (k.set == SET_BRUTE) { j = v3(0, 1.47f, -.01f); s = v3(1.13f, 1.13f, 1.13f); }      /* his head is that much larger */
			b.mesh[MESH_BODY] = m >= 0 ? fit(m, j, s, k.size) : solids(b, -1); break; }
		case SHIELD: {
			MeshId m = find("shield/%s", shieldNames[k.shieldKind < SHIELDS ? k.shieldKind : 0]);      /* made round its grip: the arm's place in the unposed character */
			b.mesh[MESH_BODY] = m >= 0 ? meshCopy(m, v3(.2f, -.92f, .085f), v3(-k.size, k.size, -k.size)) : solids(b, -1); break; }
		default: {
			MeshId m = find("body/%s/%s", set, boneNames[i]); if (m < 0 && k.set == SET_BRUTE) { m = find("body/%s/%s", "man", boneNames[i]); s = v3(1.22f, 1, 1.25f); }
			b.mesh[MESH_BODY] = m >= 0 ? fit(m, j, s, k.size) : solids(b, 0); const char *suit = i == PELVIS ? NULL : wears(kind, k.wear); if (suit) {
			MeshId a = find("armor/%s/%s", suit, boneNames[i]); if (a < 0 && kind == AR_BONE) a = find("armor/%s/%s", "leather", boneNames[i]);
			b.mesh[MESH_ARMOR] = a >= 0 ? fit(a, j, s, k.size) : kind ? solids(b, 1) : -1; }
			if (i == FARM_L || i == FARM_R) { const char *hand = i == FARM_L ? "hand_l" : "hand_r"; b.bend = QID; b.wrist = v3(0, WRIST_Y, .004f) * k.size; if (m >= 0) b.mesh[MESH_HAND] = fit(find("body/%s/%s", set, hand), j, s, k.size); if (suit) b.mesh[MESH_GAUNTLET] = fit(find("armor/%s/%s", suit, hand), j, s, k.size); } }
		}
	}
	if (int p = c.body[PELVIS]; p >= 0) if (const char *suit = wears(k.armor[A_LEGS] ? k.armor[A_LEGS] : k.armor[A_CHEST], k.wear)) bodies[p].mesh[MESH_EXTRA] = fit(find("armor/%s/pelvis", suit), anchorOf[PELVIS], v3(w, 1, w + 1.5f * (w - 1)), k.size);
}

/* ------------------------------------------------------------------ cutting: the models follow the solids */
void meshBodyFree(int b) { for (auto &m : bodies[b].mesh) { meshFree(m); m = -1; } }
/* the bone inside, in the unposed character: two ends and how thick */
static Bone boneAt(const Body &b, V3 p, V3 n) {
	static const struct { V3 a, b; float r; } k[HELMET] = {{{0, .88f, -.05f}, {0, 1.1f, -.05f}, .034f}, {{0, 1, -.055f}, {0, 1.5f, -.035f}, .034f}, {{0, 1.44f, -.015f}, {0, 1.6f, 0}, .024f}, {{.215f, 1.41f, 0}, {.235f, 1.13f, 0}, .017f}, {{-.215f, 1.41f, 0}, {-.235f, 1.13f, 0}, .017f},
		{{.235f, 1.13f, 0}, {.24f, .85f, 0}, .017f}, {{-.235f, 1.13f, 0}, {-.24f, .85f, 0}, .017f}, {{.095f, .94f, 0}, {.1f, .5f, 0}, .024f}, {{-.095f, .94f, 0}, {-.1f, .5f, 0}, .024f}, {{.1f, .5f, 0}, {.1f, .08f, 0}, .021f}, {{-.1f, .5f, 0}, {-.1f, .08f, 0}, .021f}};
	if (b.bone >= HELMET) return {p, 0};
	/* how tall he is shows in the solids: the joint of this bone lies at anchorOf x size */
	float size = clampf(b.org.y / k[b.bone].a.y, .8f, 1.6f); size = size > 1.12f ? size : 1; auto &q = k[b.bone]; V3 a = q.a * size, d = (q.b - q.a) * size; float v = dot(d, n), t = fabsf(v) > .02f ? clampf(dot(p - a, n) / v, 0, 1) : .5f;
	return {a + d * t, q.r * size};
}
void meshBodyCut(int bi, int ni, V3 p, V3 n) {
	Body &b = bodies[bi], &o = bodies[ni]; o.paint = b.paint; o.bend = b.bend; o.wrist = b.wrist; V3 at = p + b.org; Bone bone = boneAt(b, at, n);
	for (int i = 0; i < MESHES; i++) {
		if (b.mesh[i] < 0) continue;
		MeshId f, k; meshCut(b.mesh[i], at, n, i == MESH_BODY ? bone : Bone{at, 0}, f, k); meshFree(b.mesh[i]); b.mesh[i] = k; meshFree(o.mesh[i]); o.mesh[i] = f;
		if (b.bone < HELMET) for (MeshId *m : {&b.mesh[i], &o.mesh[i]}) if (*m >= 0) meshStain(*m, bone.p, .17f, .9f);
	}
}
void meshBodyStain(int bi, V3 p, float r, float k) { Body &b = bodies[bi]; for (auto &m : b.mesh) if (m >= 0) meshStain(m, p + b.org, r, k); }

/* ------------------------------------------------------------------ drawing */
static Col mix(Col a, Col b, float k) { return {(u8)lerpf(a.r, b.r, k), (u8)lerpf(a.g, b.g, k), (u8)lerpf(a.b, b.b, k), a.a}; }
void dressStep(float dt) {
	for (auto &o : outfits) {
		o.flash = fmaxf(0, o.flash - dt * 4); o.burn = fmaxf(0, o.burn - dt * 1.5f); o.ice = fmaxf(0, o.ice - dt * .8f); o.venom = fmaxf(0, o.venom - dt * .9f); if (o.burn > .3f) o.soot = fminf(.85f, o.soot + dt * .16f);
	}
}
void dressCrown(Character &c) {
	const MeshId m = meshFind("helm/crown"); const bool h = has(c, HELMET); if (m < 0 || !has(c, HEAD)) return; Body &b = bodies[c.body[h ? HELMET : HEAD]]; const int at = h ? MESH_BODY : MESH_EXTRA;
	if (b.mesh[at] >= 0) meshFree(b.mesh[at]); const V3 j = v3(0, 1.50f, 0); b.mesh[at] = fit(m, j, v3(1, 1, 1), c.size); if (h) outfit(b.paint).helm = HELM_CROWN;
}
/* fire, frost and poison change all of his colours */
static void mood(Paint &c, const Outfit &o) {
	if (o.soot > .01f) for (auto &t : c.tint) t = mix(t, {40, 32, 32, 255}, o.soot);
	if (o.ice > .01f) { for (auto &t : c.tint) t = mix(t, {150, 205, 255, 255}, .72f * o.ice); c.edge = {90, 170, 255, (u8)(200 * o.ice)}; }
	if (o.venom > .01f) { for (auto &t : c.tint) t = mix(t, {130, 200, 70, 255}, .42f * o.venom); if (o.ice < o.venom) c.edge = {110, 220, 40, (u8)(120 * o.venom)}; }
	c.burn = fmaxf(c.burn, .75f * o.burn); c.flash = fmaxf(c.flash, o.flash);
}
/* what his brows say; a head without its owner keeps the look of the blow */
static int faceOf(int body) {
	const Body &b = bodies[body]; if (b.owner < 0 || b.owner >= MAXF) return b.was >= 0 ? FACE_HURT : FACE_CALM;
	const Fighter &f = fighters[b.owner]; if (f.c.body[HEAD] != body) return FACE_CALM;              /* somebody in a menu */
	if (f.state != ALIVE || f.hurtAgo < .8f || f.fallen > 0 || f.status[ST_STUN] > 0) return FACE_HURT;
	if (f.begging > 0 || heartNerve(f.id) < .22f || f.blood < .35f || f.arms < 2 || f.legs < 2 || f.status[ST_BURN] > 0) return FACE_SCARED;
	return f.charge > .15f || f.glint > 0 || len(f.w) > 4 || (f.target >= 0 && len(fighters[f.target].pos - f.pos) < 3.2f) ? FACE_ANGRY : FACE_CALM;
}
void dressDraw(int hide0, int hide1) {
	bool covered[MAXBODY] = {}; for (auto &j : joints) if (j.used && bodies[j.b].used && bodies[j.b].bone == HELMET) covered[j.a] = true;
	for (int i = 0; i < MAXBODY; i++) {
		Body &b = bodies[i]; if (!b.used || b.hidden || (dressGone >= 0 && b.owner == dressGone)) continue;
		if (b.mesh[MESH_BODY] < 0 && b.np) b.mesh[MESH_BODY] = solids(b, -1);             /* something without a model */
		const Outfit &o = outfit(b.paint); Paint c = o.paint; if (b.bone >= THIGH_L && b.bone <= SHIN_R) c.tint[T_CLOTH] = o.trousers;
		if (b.paint) mood(c, o);
		c.blood = fminf(1, c.blood + (b.bone < HELMET ? .45f * clampf(b.dmg / fmaxf(b.tough, 1), 0, 1) : 0)); if (b.fade > 0) c.ghost = fmaxf(c.ghost, b.fade);
		int fl = 0; if (b.bone <= UARM_R || b.bone == HELMET) { if (hide0 >= 0 && b.owner == hide0) fl |= MD_NOT0; if (hide1 >= 0 && b.owner == hide1) fl |= MD_NOT1; }
		if (b.bone == PELVIS) fl = 0;
		Xf x = {b.q, b.pos - rot(b.q, b.org)}, hand = x; const bool wrist = b.bend.w && b.bend.w < .9999f && (b.mesh[MESH_HAND] >= 0 || b.mesh[MESH_GAUNTLET] >= 0) && b.bone != HEAD && b.bone != PELVIS && b.bone != HELMET;
		if (wrist) { hand.q = qnorm(b.q * b.bend); hand.p = x.p + rot(b.q, b.wrist) - rot(hand.q, b.wrist); }
		const bool crown = o.helm == HELM_CROWN || o.helm == HELM_LAUREL, open = crown || o.helm == HELM_NASAL || o.helm == HELM_KETTLE || o.helm == HELM_HORNED;      /* what shows below a helmet */
		const int face = b.mesh[MESH_FACE] >= 0 ? MESH_FACE + faceOf(i) : MESH_FACE;
		for (int m = 0; m < MESHES; m++) if (b.mesh[m] >= 0 && (m < MESH_FACE || m == face) && !(covered[i] && ((m == MESH_HAIR && !crown) || (m == MESH_BEARD && !open)))) meshDraw(b.mesh[m], wrist && (m == MESH_HAND || m == MESH_GAUNTLET) ? hand : x, c, fl);
	}
}
const char *weaponModel(int id) {
	static char s[48]; const char *m = weapons[id].model; if (!m || !*m) return "";
	bool item = id == W_ROCK || id == W_BOTTLE || id == W_BOMB || weapons[id].flags & WF_GOOD; if (id == W_KNIFE) m = "throwknife"; else if (id == W_HATCHET) m = "throwaxe"; else if (id == W_FLAIL) m = "flail_handle";
	snprintf(s, sizeof s, "%s/%s", item ? "item" : "weapon", m); return s;
}
const char *weaponPicture(int id) {
	if (id < 0 || id >= W_ALL || id == W_SHIELD || id == W_FIST || id == W_LIMB || id == W_HEAD) return NULL;
	if (id == W_FLAIL) return "flail";
	const char *n = strrchr(weaponModel(id), '/'); return n ? n + 1 : NULL;
}
static MeshId weaponMesh[W_ALL]; static bool asked[W_ALL];
bool dressWeapon(int id, const Xf &x, float blood, int fx) {
	if (id < 0 || id >= W_ALL) return false;
	if (!asked[id]) { asked[id] = true; const char *n = weaponModel(id); weaponMesh[id] = *n ? find("%s", n) : -1; }
	if (id == W_FIST || id == W_LIMB || id == W_HEAD) return true;               /* nothing, or a body that is drawn anyway */
	if (weaponMesh[id] < 0) return false;
	MeshId m = weaponMesh[id];
	if (id == W_SWORD && (fx == FX_FIRE || fx == FX_FROST || fx == FX_HOLY)) { /* the famous ones */
		static MeshId great[3] = {-2, -2, -2}; int k = fx == FX_FIRE ? 0 : fx == FX_FROST ? 1 : 2; static const char *const n[3] = {"emberblade", "frostbrand", "kingsword"};
		if (great[k] == -2) great[k] = find("weapon/%s", n[k]); if (great[k] >= 0) m = great[k];
	}
	static const Col shine[FXS] = {{0, 0, 0, 0}, {255, 110, 20, 190}, {70, 150, 255, 190}, {90, 220, 40, 130}, {255, 30, 60, 150}, {130, 130, 255, 200}, {255, 210, 90, 170}};
	Paint c = PLAIN; c.blood = blood * .8f; if (fx > 0 && fx < FXS) c.edge = shine[fx];
	if (id == W_SCYTHE) { meshDraw(m, {x.q, x.p + rot(x.q, v3(0, .032f, 0))}, c); return true; }      /* its crooked shaft passes below the middle of the hand */
	if (id == W_TITAN) meshDrawScaled(m, x, v3(1.45f, 1.3f, 1.29f), c); else meshDraw(m, x, c);
	return true;
}
bool dressChain(V3 from, V3 ball, float blood) {
	static MeshId link = -2, head = -2; if (link == -2) { link = find("weapon/%s", "flail_link"); head = find("weapon/%s", "flail_ball"); }
	if (link < 0 || head < 0) return false;
	Paint c = PLAIN; c.blood = blood * .7f; V3 d = ball - from; float l = len(d); d = norm(d); const int n = 9;
	/* a loose chain hangs through between its ends */
	float sag = sqrtf(fmaxf(0, CHAIN * CHAIN - l * l)) * .42f; V3 was = from;
	for (int i = 0; i < n; i++) {
		float t = (i + 1.f) / (n + 1); V3 p = from + d * (l * t) - v3(0, 4 * t * (1 - t) * sag, 0), e = norm(p - was);
		meshDraw(link, {qfromto(v3(0, 0, 1), e) * rotZ(i & 1 ? M_PI / 2 : 0), (p + was) * .5f}, c); was = p;
	}
	meshDraw(head, {qfromto(v3(0, 0, -1), d), ball}, c); return true;
}
static_assert((int)SHIELDS == (int)Look::NO_SHIELD);
bool dressShield(int kind, const Xf &x, float r, const Paint &c) {
	static MeshId m[SHIELDS]; static bool ask[SHIELDS]; if (kind < 0 || kind >= SHIELDS) kind = 0;
	if (!ask[kind]) { ask[kind] = true; m[kind] = find("shield/%s", shieldNames[kind]); }
	if (m[kind] < 0) return false;
	float s = r / (kind == SHIELD_BUCKLER ? .17f : .265f); meshDrawScaled(m[kind], x, v3(s, s, s), c); return true;
}
