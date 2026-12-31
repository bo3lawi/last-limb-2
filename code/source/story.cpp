/* The story: plays the chapters of tale.cpp, see story.h. */
#include "story.h"
#include "arena.h"
#include "armoury.h"
#include "bosses.h"
#include "boons.h"
#include "camera.h"
#include "dress.h"
#include "encounter.h"
#include "fx.h"
#include "heart.h"
#include "hud.h"
#include "input.h"
#include "intro.h"
#include "items.h"
#include "kin.h"
#include "place.h"
#include "rules.h"
#include "sound.h"
#include "stage.h"
#include "things.h"
#include "ui.h"
#include "world.h"
#include <stdio.h>
#include <string.h>

int storyAt; static CampaignSave &C = profile.campaign;
enum { CH = 32, CH_DONE = 1, CH_SPARED = 2, CH_STRUCK = 4, CH_TURNIP = 8 };          /* C.stars[CH + chapter], C.best[CH + chapter]: minutes of the quickest time in tens of seconds; C.spare[chapter]: number of the T_SAVE + 1 where it goes on */
bool chapterDone(int r) { return C.stars[CH + r] & CH_DONE; }
bool chapterSpared(int r) { return C.stars[CH + r] & CH_SPARED; }
bool chapterStruck(int r) { return C.stars[CH + r] & CH_STRUCK; }
int sparedAll() { int n = 0; for (int r = 0; r < REGIONS - 1; r++) n += chapterSpared(r); return n; }
int struckAll() { int n = 0; for (int r = 0; r < REGIONS - 1; r++) n += chapterStruck(r); return n; }
bool turnipFound(int r) { return C.stars[CH + r] & CH_TURNIP; }
int turnipsAll() { int n = 0; for (int r = 0; r < REGIONS; r++) n += turnipFound(r); return n; }
int chapterFrom(int r) { return C.spare[r] ? C.spare[r] - 1 : 0; }
int chapterRooms(int r) { int n = 0; for (const Beat *b = chapters[r].beat; b->op != T_END; b++) n += b->op == T_SAVE; return n; }
int endingSeen() { return C.flags >> 1 & 3; }

enum { P_PLAY, P_LOST, P_PRIZE_ };
static struct {
	const Beat *list; int at; bool first; float bt;          /* the beat that runs, and since when */
	int phase, save, room; bool two, over; float t, clock, dark, darkTo; bool wantDark;
	bool film, skip, next; float filmT; int cam; float camT; V3 eye, look, eye1, look1; float fov; int speaker; bool flip;
	bool risen; int choice, chose, guest; float choiceT; float goT; int go; float rest; int gold, before; bool kept; const char *arena;
	float doorK[6]; bool doorOpen[6]; int doorWall;
} S;
static struct Line_ { s8 who; const char *text, *key; } queue[8]; static int queued; static Line_ now_; static float lineT, lineAll, pause_, held;
static int startAt = -1, falls, fallsAt = -1, words;
static const Chapter &chapter() { return chapters[storyAt]; }
static float hardness() { const int d = profile.set.difficulty, pity = d < 2 && fallsAt == storyAt * 16 + S.save ? falls > 8 ? 8 : falls : 0; return chapter().hard * (1 - .08f * pity) * (d == 0 ? .72f : d == 1 ? 1 : 1.35f) * (S.two ? 1.1f : 1); }

/* ------------------------------------------------------------------ what is said */
static void begin(const Line_ &l) { now_ = l; lineT = 0; const float v = l.key ? storyVoice(l.key) : 0; lineAll = v > 0 ? v + .25f : .9f + strlen(l.text) * .052f; pause_ = 0; }
static bool talking() { return now_.text || queued; }
static void hush() { queued = 0; now_ = {}; storyHush(); }
static void sayStep(float dt) {
	if (now_.text) { lineT += dt; if (lineT > lineAll) { now_ = {}; pause_ = .28f; } return; }
	if (pause_ > 0) { pause_ -= dt; return; }
	held = queued && announcing() ? held + dt : 0;                        /* the announcer may finish his word, but nobody waits for him long */
	if (queued && (!announcing() || held > 1.6f)) { const Line_ l = queue[0]; for (int i = 1; i < queued; i++) queue[i - 1] = queue[i]; queued--; begin(l); }
}

/* ------------------------------------------------------------------ people who are not enemies */
enum { ROLES = SPEAKERS }; static s8 seat_[ROLES]; static Foe cast[ROLES];
static Fighter *body(int who) { if (who <= 0 || who >= ROLES || seat_[who] < 0) return NULL; Fighter &f = fighters[seat_[who]]; return f.state == ALIVE && f.type == &cast[who] ? &f : NULL; }
static bool speaks(const Fighter &f) { return now_.text && now_.who > 0 && body(now_.who) == &f; }
static V3 dirOf(float yaw) { return rot(rotY(yaw), v3(0, 0, -1)); }
static float yawTo(V3 d) { return atan2f(-d.x, -d.z); }
static float turnTo(const Fighter &A, V3 p) { V3 d = p - A.pos; d.y = 0; if (len(d) < .05f) return 0; float a = yawTo(d) - A.yaw; while (a > M_PI) a -= 2 * M_PI; while (a < -M_PI) a += 2 * M_PI; return clampf(a * 5, -4, 4); }
/* at ease, the hands move while he speaks */
static void ease_(Fighter &A, Wish &w) {
	const float t = game.clock * 1.3f + A.id, k = speaks(A) ? 1 : 0; w.face = false; w.f = norm(v3(.18f + .25f * k * sinf(t * 3.1f), -.75f + k * (.55f + .3f * sinf(t * 2.3f)), -.55f)); w.e = v3(1, 0, 0); w.ix = w.iy = 0; w.rate = .08f;
}
static void brainStill(Fighter &A, Fighter *, Mind &m, Wish &w, float) { m.st = M_GUARD; m.token = false; ease_(A, w); w.yaw = turnTo(A, me.pos); if (A.begging > 0) w.f = norm(v3(0, .6f, -1)); }
/* Gristle and whoever walks with him: near the players, but out of the way when people fight */
static V3 hide_;
static void brainWalk(Fighter &A, Fighter *D, Mind &m, Wish &w, float) {
	m.st = M_GUARD; m.token = false; ease_(A, w); const Fighter &P = me.state == ALIVE || !game.coop ? me : foe; const bool fight = arenaCount(TEAM_ENEMY) > 0 && D;
	V3 to = fight ? hide_ : P.pos - dirOf(P.yaw) * 1.3f + v3(cosf(P.yaw), 0, -sinf(P.yaw)) * -1.0f; V3 d = to - A.pos; d.y = 0; const float l = len(d);
	if (S.film || l < (fight ? .5f : .9f)) { w.yaw = turnTo(A, fight && D ? D->pos : P.pos); return; }
	w.yaw = turnTo(A, A.pos + d); mindWalk(A, m, w, to, l > 4 ? 1.6f : l > 2 ? 1.1f : .7f); if (l > 4) w.run = 1;
}
static Col hex(u32 c) { return {(u8)(c >> 16), (u8)(c >> 8), (u8)c, 255}; }
static void dressAs(int who, bool fights) {
	Foe &f = cast[who]; const Portrait &p = speakers[who]; const int easy = 2 - profile.set.difficulty; static const s8 bossOf[SPEAKERS] = {-1, -1, -1, BOSS_HEADSMAN, BOSS_TWINS, BOSS_BONEKING, BOSS_MORCANT, BOSS_JESTER, BOSS_MADKING, -1, -1, -1, -1, -1, -1, -1};
	if (bossOf[who] >= 0) { f = *bosses[bossOf[who]].foe[0]; f.attacks = NULL; f.nAttacks = 0; f.each = NULL; f.refuse = NULL; f.flags = FB_EAGER; if (f.throat == TH_KING + 1) f.throat = 0; f.tough = 1.4f; }
	else if (who == COUNT_) { f = foes[FOE_FROST]; f.name = p.name; }
	else {
		f = foes[who == BERTA_ ? FOE_BERTA : who == SMITH_ ? FOE_BRUTE : FOE_PEASANT]; Look &l = f.look; if (who != SMITH_) { l = Look(); l.set = who == NAN_ || who == BERTA_ ? SET_WOMAN : SET_MAN; }
		l.head = p.head ? atoi(p.head) : 0; l.hair = p.hair ? atoi(p.hair) + 1 : 0; l.beard = p.beard ? atoi(p.beard) + 1 : 0; l.skin = hex(p.skin); l.hairC = hex(p.hairC); l.cloth = hex(p.cloth); l.trim = hex(p.trim); l.trousers = {92, 82, 72, 255}; l.boots = {70, 52, 42, 255}; l.build = who == BERTA_ ? 2 : who == SMITH_ ? 2 : 0;
		memset(&f.kit, 0, sizeof f.kit); f.kit.build = l.build; f.kit.weapon = who == GRISTLE ? W_CLEAVER : who == NAN_ ? W_FIST : who == BERTA_ ? W_MACE : W_HAMMER; if (who == BERTA_) { f.kit.shield = l.shield = true; f.kit.armor[A_CHEST] = AR_LEATHER; } if (who == SMITH_) { l.size = 1.08f; f.attacks = NULL; f.nAttacks = 0; f.brain = NULL; f.refuse = NULL; f.each = NULL; }
	}
	f.name = p.name; f.hint = ""; f.vary = 0; f.mercy = 0; f.points = 0; f.cost = 2; f.tribe = TR_NONE; f.flags &= ~(u32)(FB_COWARD | FB_LEADER | FB_BOSS);
	if (fights) { f.brain = NULL; f.flags |= FB_EAGER; f.skill = .72f; f.might = 1; f.health = 2.6f + .6f * easy; f.tough = 1.8f; f.mods.regen = .01f; }
	else { f.brain = who == GRISTLE ? brainWalk : brainStill; f.mods.flags |= MF_BYSTANDER | MF_NOFINISH; }
}
static void go_(int who) { if (who == 0) { for (int i = 1; i < ROLES; i++) if (i != GRISTLE) go_(i); return; } if (Fighter *f = body(who)) fighterGone(f->id); seat_[who] = -1; }
static Fighter *comes(int who, bool fights, V3 at, float yaw) {
	go_(who); dressAs(who, fights); Spawn s; s.type = &cast[who]; s.team = TEAM_PLAYER; s.placed = true; s.at = at; s.yaw = yaw; const int id = spawn(s); seat_[who] = id; if (id < 0) { SYS_Report("LL story: no room for %d\n", who); arenaDrop(); return NULL; } return &fighters[id];
}

/* ------------------------------------------------------------------ rooms and doors */
static bool inRoom(int n, V3 p, float edge = .3f) { if (n < 0 || n >= arena.rooms) return true; const ArenaRoom &r = arena.room[n]; return p.x > r.x0 + edge && p.x < r.x1 - edge && p.z > r.z0 + edge && p.z < r.z1 - edge; }
static V3 middle(int n) { if (n < 0 || n >= arena.rooms) return v3(0, 0, 0); const ArenaRoom &r = arena.room[n]; return v3((r.x0 + r.x1) * .5f, 0, (r.z0 + r.z1) * .5f); }
static V3 through(int door) { const ArenaDoor &d = arena.door[door]; return v3(sinf(d.yaw), 0, cosf(d.yaw)); }
/* once in every room and once against every boss the arm parries by itself; Gristle speaks of it after the market of the first chapter, so there it does it at the first blow */
static void enter(int n) {
	for (float &a : armGuard) a = storyAt == 0 && n == 2 ? 2 : storyAt > 0 || n < 0 ? 1 : 0;
	S.room = n; placeHeart = middle(n); gatesOpen = 0; if (n < 0 || !arena.rooms) return;
	for (int i = 0; i < ground.gates; i++) { int best = 0; float b0 = 1e9f; for (int k = 0; k < arena.rooms; k++) { const ArenaRoom &r = arena.room[k]; const V3 g = ground.gate[i].p; const float dx = fmaxf(0, fmaxf(r.x0 - g.x, g.x - r.x1)), dz = fmaxf(0, fmaxf(r.z0 - g.z, g.z - r.z1)); if (dx + dz < b0) { b0 = dx + dz; best = k; } } if (best == n) gatesOpen |= 1u << i; }
	/* where the old man waits while people fight: beside the door through which they came */
	if (n > 0) { const V3 d = through(n - 1), q = arena.door[n - 1].p; hide_ = placeClamp(q + d * 2.6f + v3(d.z, 0, -d.x) * 2.6f, .5f); } else { float y; hide_ = placeClamp(placeStart(0, y) - v3(0, 0, .6f), .4f); }
}
static void doorSet(int i, bool open, bool now = false) {
	if (i < 0 || i >= arena.doors || S.doorWall < 0) return; if (S.doorOpen[i] != open && !now) { const V3 p = arena.door[i].p + v3(0, 1, 0); playAt(open ? S_GATE : S_GATE_SHUT, p, .9f); if (open) playAt(S_CHAIN, p, .6f); }
	S.doorOpen[i] = open; if (now) S.doorK[i] = open; ground.wall[S.doorWall + i].h = open ? 0 : 4;
}
static const Beat *saveBeat(int k) { for (const Beat *b = chapter().beat; b->op != T_END; b++) if (b->op == T_SAVE && !k--) return b; return chapter().beat; }

/* the players stand at the beginning of a room, everybody else is new */
static void eyesOff(), eyesOn();
static void blessings() { for (int s = 0; s < (S.two ? 2 : 1); s++) boonsApply(S.two ? s : SLOT_RED); }
/* ---- barrels along the walls with things on them that can be cut: something to do with the sword between two fights. On one of them, in the corner of a room
 * where nobody has to go, stands the golden turnip of the chapter. Whoever cuts all seven gets the hat */
enum { STANDS = 13, NIP = 0, EACH = 4 };                        /* stand 0 is the one of the turnip, then EACH for the rooms 1 to 3 */
static struct Stand { bool on, cut; int thing; V3 at; } stand[STANDS]; static float standTop = .9f; static MeshId barrel = -1;
static const float rim[REGIONS] = {.5f, 1.7f, 1.0f, 1.0f, .8f, .8f, .9f};                /* trees and rocks reach into some rooms */
static bool standSpot(int room, bool corner, V3 &spot) { /* far from doors, gates, fire and the other barrels, and somebody can stand beside it */
	const ArenaRoom &r = arena.room[room]; const V3 m = middle(room); const float edge = rim[storyAt]; float top = -1e9f;
	for (float x = r.x0 + edge; x < r.x1 - edge + .01f; x += .4f) for (float z = r.z0 + edge; z < r.z1 - edge + .01f; z += .4f) {
		const V3 p = v3(x, 0, z); if (len(placeClamp(p, .45f) - p) > .02f || placeHazard(p, 1.2f) >= 0 || len(placeWay(m, p) - p) > .01f) continue;
		float near_ = 99, other = 99; for (int i = 0; i < arena.doors; i++) near_ = fminf(near_, len(arena.door[i].p - p)); for (int i = 0; i < ground.gates; i++) near_ = fminf(near_, len(ground.gate[i].p - p) + (corner ? 1.5f : .5f));
		for (auto &q : stand) if (q.on) other = fminf(other, len(q.at - p)); if (!corner && (near_ < 2.8f || other < 2.4f)) continue;
		const float v = corner ? fminf(near_, 6) + .5f * len(p - m) : fminf(other, 4) * .5f + len(p - m); if (v > top) { top = v; spot = p; }
	}
	return top > -1e8f;
}
/* once for every level that is loaded: where the barrels stand. They are in the way like any other barrel */
static void standsFind() {
	for (auto &q : stand) q = {false, false, -1, {}}; if (arena.rooms < 4) return;
	barrel = meshFind("prop/barrel"); if (barrel >= 0) { V3 lo, hi; meshBounds(barrel, lo, hi); standTop = hi.y - lo.y; }
	static const u8 where[REGIONS] = {1, 2, 1, 2, 2, 1, 1}; stand[NIP].on = standSpot(where[storyAt], true, stand[NIP].at);
	for (int i = 1; i < STANDS; i++) stand[i].on = standSpot(1 + (i - 1) / EACH, false, stand[i].at);
	for (auto &q : stand) if (q.on && ground.blocks < 80) ground.block[ground.blocks++] = {q.at.x, q.at.z, .28f, standTop};
}
static void standFill(int i) {
	Stand &q = stand[i]; if (!q.on || q.cut || (q.thing >= 0 && things[q.thing].used) || (i == NIP && turnipFound(storyAt))) return;
	static const u8 ware[REGIONS][3] = {{TK_CABBAGE, TK_MELON, TK_PUMPKIN}, {TK_PUMPKIN, TK_APPLE, TK_HAM}, {TK_CANDLE, TK_CANDLE, TK_PUMPKIN}, {TK_CHEESE, TK_HAM, TK_MELON}, {TK_ORANGE, TK_CHEESE, TK_MELON}, {TK_MELON, TK_ORANGE, TK_CABBAGE}, {TK_HAM, TK_CANDLE, TK_CHEESE}};
	const int kind = i == NIP ? (int)TK_TURNIP : ware[storyAt][i % 3]; const ThingType &K = thingTypes[kind];
	q.thing = thingStand(kind, q.at + v3(0, standTop - K.y0 * K.scale, 0), rotY(i * 1.9f + .4f)); if (q.thing < 0) return;
	const MeshId g = i == NIP ? meshFind("fruit/goldturnip") : -1; if (i != NIP) return;
	Thing &t = things[q.thing]; t.gold = true; if (g >= 0) { MeshId &m = bodies[t.body].mesh[MESH_BODY]; meshFree(m); m = g; } bodies[t.body].juice = {255, 206, 90, 255};
}
/* only this room and the next one are filled, so that there is room for people */
static void standsRoom(int n) {
	if (n < 0) return; for (int i = 1; i < STANDS; i++) { const int r = 1 + (i - 1) / EACH; if (r == n || r == n + 1) standFill(i); else if (stand[i].thing >= 0) { thingGone(stand[i].thing); stand[i].thing = -1; } }
	standFill(NIP);
}
static void standsPlace(int room) { thingsClear(); for (auto &q : stand) q.thing = -1, q.cut = false; if (room >= 0) standsRoom(room); }
static void standCut(const ThingEvent &e) {
	if (e.what != TE_CUT) return; int i = 0; while (i < STANDS && !(stand[i].on && stand[i].thing == e.thing)) i++; if (i == STANDS) return; stand[i].cut = true;
	if (i != NIP) { goldAdd(1); return; }
	if (turnipFound(storyAt)) return;
	C.stars[CH + storyAt] |= CH_TURNIP; goldAdd(50); const int n = turnipsAll(); char b[64]; snprintf(b, sizeof b, n < REGIONS ? "%d of %d. Worth 50 gold" : "All seven! The hat is in the armoury", n, REGIONS);
	SYS_Report("LL story turnip %d of chapter %d\n", n, storyAt); hudBanner("A golden turnip!", b, GOOD, 3.2f); play(S_CHEER_BIG, .8f); if (n == REGIONS) grant(SL_HELM, HELM_TURNIP); profileSave();
}
static bool newRun;                              /* for kin.h: after a fall the dead of this chapter stay dead */
static void place(int room, const char *name) {
	if (S.arena && !strcmp(S.arena, name) && !strcmp(arena.name, name)) {} else { modeArena(name); ambience(arena.sound); }
	S.arena = name; if (arena.rooms) { if (S.doorWall < 0) { standsFind(); S.doorWall = ground.walls; for (int i = 0; i < arena.doors && ground.walls < 48; i++) { const ArenaDoor &d = arena.door[i]; const V3 s = v3(cosf(d.yaw), 0, -sinf(d.yaw)) * (d.w * .5f + .3f); ground.wall[ground.walls++] = {d.p.x - s.x, d.p.z - s.z, d.p.x + s.x, d.p.z + s.z, 4}; } } } else S.doorWall = -1;
	setReset(); bossLeave(); introNone(); for (auto &s : seat_) s = -1; hush(); openFight(game.side[1].pad, S.two ? game.side[0].pad : -1); heartBegin(); kinBegin(newRun); newRun = false; boonsArena(); blessings();
	directorLevel(clampf(.25f + storyAt * .13f + (profile.set.difficulty - 1) * .35f, 0, 2)); if (profile.set.difficulty < 2) for (auto &f : fighters) if (f.player && has(f.c, HEAD)) bodies[f.c.body[HEAD]].tough *= profile.set.difficulty ? 1.6f : 2.5f;
	enter(room); standsPlace(room); for (int i = 0; i < arena.doors; i++) doorSet(i, false, true);
	if (room > 0) { const V3 d = through(room - 1), p = arena.door[room - 1].p; for (int s = 0; s < 2; s++) if (fighters[s].player) { Fighter &f = fighters[s]; whisk(f, placeClamp(p + d * 2.9f + v3(d.z, 0, -d.x) * (s ? 0 : 1.2f), .4f)); f.yaw = yawTo(d); } }
	if (room >= 0) { const V3 d = dirOf(me.yaw), r = v3(-d.z, 0, d.x); comes(GRISTLE, false, placeClamp(me.pos + r * 1.25f + d * .5f, .4f), me.yaw + 1.9f); }
	cameraReset(); lead[0].k = lead[1].k = 0; scene.on = false; S.go = -1; S.rest = 0;
}

/* ------------------------------------------------------------------ film */
static bool eyes[2];
static void eyesOff() { for (int k = 0; k < 2; k++) if (game.side[k].first) { eyes[k] = true; game.side[k].first = false; } }
static void eyesOn() { for (int k = 0; k < 2; k++) if (eyes[k]) { eyes[k] = false; game.side[k].first = true; } }
static void filmOn() { S.film = true; S.skip = false; S.filmT = 0; S.cam = 0; S.speaker = 0; eyesOff(); game.stand = 2; for (auto &f : fighters) if (f.player) { f.locked = false; f.run = 0; } }
static void filmOff() { if (!S.film) return; S.film = false; S.cam = 0; scene.on = false; game.stand = 0; cameraReset(); eyesOn(); hush(); }
static V3 headOf(const Fighter &f) { return v3(f.pos.x, (1.56f - (f.drop > 0 ? f.drop : 0)) * f.c.size, f.pos.z); }
/* whoever speaks is seen from the front, a little from the side, the others from where he looks */
static void closeUp(const Fighter &f, float far = 1.75f) {
	const V3 d = dirOf(f.yaw), r = v3(-d.z, 0, d.x) * (S.flip ? 1.f : -1.f), h = headOf(f); S.cam = 2; S.camT = 0; S.fov = 34;
	S.eye = arenaEye(h, h + d * far * f.c.size + r * .62f + v3(0, .03f, 0)); S.look = h + r * -.10f - v3(0, .13f, 0); S.eye1 = lerp(S.eye, h, .12f); S.look1 = S.look; S.flip = !S.flip;
}
static void filmStep(float dt) {
	S.filmT += dt; S.camT += dt; if (!S.cam) { const V3 d = dirOf(me.yaw), r = v3(-d.z, 0, d.x), h = headOf(me); S.cam = 1; S.camT = 0; S.eye = arenaEye(h, me.pos + d * 2.7f + r * 1.5f + v3(0, 1.5f, 0)); S.look = me.pos + r * .4f + v3(0, 1.1f, 0); S.eye1 = S.eye + r * .4f; S.look1 = S.look; S.fov = 44; }
	const float k = clampf(S.camT / 9, 0, 1), e = k * (2 - k); scene = {true, lerp(S.eye, S.eye1, e), lerp(S.look, S.look1, e), S.fov};
	for (auto &f : fighters) if (f.state == ALIVE) { f.safe = fmaxf(f.safe, .4f); if (f.player) { f.status[ST_BLEED] = f.status[ST_BURN] = f.status[ST_POISON] = 0; } }
}

/* ------------------------------------------------------------------ the beats */
static void addPrize(); static bool choiceBeat(const Beat &b, bool first, float dt, const Nav &nav);
static void mend(float blood) {
	for (int s = 0; s < 2; s++) { playerRise(s); Fighter &f = fighters[s]; if (!f.player || f.state != ALIVE) continue; const bool whole = f.arms == 2 && f.legs == 2; playerMend(s); heal(f, blood); if (!whole) say(f, "SEWN ON AGAIN", SAY_GOOD); fx(P_RING, 1, f.pos + v3(0, .05f, 0), v3(0, 0, 0), 0, 1.6f); }
	blessings(); play(S_HEAL, .9f);
}
/* a dark screen, then what happens behind it. false: not yet */
static bool behindDark(bool first) { if (first) { S.darkTo = 1; if (S.dark >= 1) S.wantDark = true; } return S.dark >= 1; }
static bool friendly(int who) { Fighter *f = body(who); const V3 d = dirOf(me.yaw), r = v3(-d.z, 0, d.x); if (f && f->type->brain == NULL) { heal(*f, 1); return true; } const V3 at = f ? f->pos : placeClamp(me.pos - d * .8f + r * (body(BERTA_) || body(SMITH_) ? -1.5f : 1.5f), .4f); return comes(who, true, at, f ? f->yaw : me.yaw) != NULL; }
static bool allowed(int n) { switch (n) { case IF_STRUCK: return S.chose == 1; case IF_SPARED: return S.chose == 2; case IF_KIND: return sparedAll() >= struckAll(); case IF_CRUEL: return sparedAll() < struckAll(); case IF_TWO: return S.two; } return true; }
static bool beat_(const Beat &b, bool first, float dt, const Nav &nav) {
	S.bt = first ? 0 : S.bt + dt;
	switch (b.op) {
	case T_SAVE: {
		if (first) { S.save = 0; for (const Beat *q = chapter().beat; q != &b && q->op != T_END; q++) S.save += q->op == T_SAVE; if (C.spare[storyAt] != S.save + 1) { C.spare[storyAt] = S.save + 1; } }
		if (S.arena && !strcmp(S.arena, b.s) && b.n >= 0) { if (S.room != b.n) { enter(b.n); standsRoom(b.n); profileSave(); } return true; }
		if (!behindDark(first)) return false;
		place(b.n, b.s); profileSave(); S.darkTo = 0; return true; }
	case T_SAY:
		if (!S.film) { if (queued < 8) queue[queued++] = {b.n, b.s, b.key}; return true; }
		if (S.skip) return true;
		/* a boss who talks before the fight stands there already; the fight brings its own one */
		if (first && b.n >= HEADSMAN_ && b.n <= KING_ && !body(b.n) && !arena.doors) { const V3 at = placeClamp(me.pos + dirOf(me.yaw) * 5, .5f); if (comes(b.n, false, at, yawTo(me.pos - at))) S.guest = b.n; }
		if (first) { begin({b.n, b.s, b.key}); if (Fighter *f = body(b.n)) closeUp(*f); }
		if (S.next) { S.next = false; storyHush(); now_ = {}; return true; }
		return !now_.text && pause_ <= 0;
	case T_HUSH: return !talking();
	case T_WAIT: return S.skip || S.bt >= b.f;
	case T_FIGHT: { if (S.rest > 0) { S.rest -= dt; return false; } encounterGroup(b.s, S.two ? 2 : 1, hardness() * b.f, .3f); int used = 0; for (int i = 0; i < MAXF; i++) used += (fighters[i].player || fighters[i].team == TEAM_PLAYER) && fighters[i].state == ALIVE; if (director.crowd > MAXF - used) director.crowd = MAXF - used; return true; }
	case T_CLEAR: if (first) S.rest = 0; if (arenaCount(TEAM_ENEMY) + arenaCount(TEAM_OTHER) > b.n) return false; if (!b.n) event(E_CLEAR, -1, -1, v3(0, 0, 0), 0, S.save); S.rest = b.n ? 0 : .9f; if (!b.n) for (int k = 0; k < 2; k++) { playerRise(k); if (fighters[k].player) heal(fighters[k], .2f); } return true;
	case T_DOOR: doorSet(b.n, b.f > 0); if (b.f > 0) { for (int i = 0; i < 2; i++) if (fighters[i].player) say(fighters[i], "THE WAY IS OPEN", SAY_GOOD); } return true;
	case T_GOTO: {
		S.go = b.n - 1; bool in = false; const V3 d = through(b.n - 1), q = arena.door[b.n - 1].p; for (int s = 0; s < 2; s++) if (fighters[s].player && fighters[s].state == ALIVE) in |= inRoom(b.n, fighters[s].pos, .5f) && dot(fighters[s].pos - q, d) > 1.6f;
		if (!in) return false;
		S.go = -1; int k = 0; for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_PLAYER && dot(f.pos - q, d) < .7f) whisk(f, placeClamp(q + d * 1.7f + v3(d.z, 0, -d.x) * (k++ & 1 ? .8f : -.8f), .3f)); return true; }
	case T_MEND: if (!S.skip && S.bt < .7f) return false; mend(.6f); return true;
	case T_FILM: filmOn(); return true;
	case T_CUT: if (S.guest) { go_(S.guest); S.guest = 0; } filmOff(); return true;
	case T_VIEW: {
		if (S.skip) return true;
		S.cam = 1; S.camT = 0;
		if (b.s) { const ArenaView *v = arenaView(b.s); if (!v) return true; const V3 d = norm(v->at - v->eye); S.eye = v->eye; S.look = v->at; S.eye1 = v->eye + d * .9f; S.look1 = v->at; S.fov = v->fov; }
		else { const V3 d = norm(b.b - b.a), r = norm(cross(d, v3(0, 1, 0))); S.eye = b.a; S.look = b.b; S.eye1 = b.a + d * .7f + r * .5f; S.look1 = b.b + r * .2f; S.fov = b.f; }
		return true; }
	case T_MEET: {
		V3 d = placeHeart - me.pos; d.y = 0; d = S.room >= 0 && len(d) > 2 ? norm(d) : dirOf(me.yaw); const V3 r = v3(-d.z, 0, d.x), at = placeClamp(me.pos + d * b.a.z + r * b.a.x, .4f); comes(b.n, false, at, yawTo(me.pos - at));
		for (int s = 0; s < 2; s++) if (fighters[s].player) fighters[s].yaw = yawTo(at - fighters[s].pos); if (Fighter *g = body(GRISTLE)) { whisk(*g, placeClamp(me.pos + r * 1.2f + d * .2f, .4f)); g->yaw = yawTo(at - g->pos); }
		return true; }
	case T_GONE: go_(b.n); return true;
	case T_FRIEND: {
		if (b.n) { friendly(b.n); return true; }
		static const u8 who[6] = {HEADSMAN_, TWINS_, BONEKING_, COUNT_, MORCANT_, JESTER_}; int k = 0; go_(BERTA_); for (int i = 5; i >= 0 && k < (S.two ? 1 : 2); i--) if (chapterSpared(i)) { friendly(who[i]); k++; } if (!k) friendly(BERTA_); return true; }
	case T_BOSS:
		if (first) { eyesOn(); S.rest = 0; bossStart(b.n, hardness() * (b.n == BOSS_HEADSMAN ? .45f : b.n == BOSS_JESTER ? .62f : b.n == BOSS_MADKING ? .7f : b.n == BOSS_TWINS ? .82f : 1.05f), S.two ? 2 : 1, .5f); return false; }
		bossStep(dt); if (bossAlive() || S.bt < 5) { S.rest = 0; return false; } if ((S.rest += dt) < 2.2f) { arenaDrop(); int k = 0; for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY) { if (f.mods.flags & MF_UNDEAD) kill(f, .15f + .2f * k++, -1, K_BY_OTHER); else mindFlee(f, minds[f.id], 30); } return false; } return !showing();
	case T_CHOICE: return choiceBeat(b, first, dt, nav);
	case T_IF: if (!allowed(b.n)) S.at++; return true;
	case T_CALL: return S.skip || !b.fn || b.fn(dt, first);
	case T_PRIZE: if (!behindDark(first)) return false; addPrize(); S.darkTo = 0; S.phase = P_PRIZE_; S.t = 0; return true;
	case T_END: if (S.list == chapter().beat && storyAt == REGIONS - 1) { S.list = S.chose == 1 ? endCrown : endArm; S.at = -1; return true; } return false;
	}
	return true;
}
/* ---- the endings. The court: whoever was spared stands beside the carpet */
static void court(bool all) {
	static const u8 who[] = {HEADSMAN_, TWINS_, BONEKING_, COUNT_, MORCANT_, JESTER_}; int k = 0; if (all) comes(BERTA_, false, placeClamp(v3(-1.9f, 0, 3.2f), .3f), -M_PI * .5f), k++;
	for (int i = 0; i < 6 && k < (S.two ? 3 : 4); i++) if (chapterSpared(i)) { const float side = k & 1 ? 1 : -1; comes(who[i], false, placeClamp(v3(side * (1.9f + .1f * (k & 2)), 0, 3.2f - 1.15f * (k / 2)), .3f), -side * -M_PI * .5f); k++; }
}
static void stage(V3 mine, float yaw) { place(-1, "throne"); go_(0); for (int s = 0; s < 2; s++) if (fighters[s].player) { whisk(fighters[s], mine + v3(s == me.id ? 0 : -1.1f, 0, 0)); fighters[s].yaw = yaw; } filmOn(); S.cam = 0; S.darkTo = 0; }
bool endCrowned(float, bool first) {
	if (!behindDark(first)) return false;
	stage(v3(0, 0, 4.6f), 0); dressCrown(me.c); comes(GRISTLE, false, v3(1.25f, 0, 4.5f), .5f); court(true); closeUp(me, 2.6f); return true;
}
bool endThrone(float, bool first) {
	if (!behindDark(first)) return false;
	stage(v3(.75f, 0, 4.3f), M_PI * .5f); if (Fighter *k = comes(KING_, false, v3(-.85f, 0, 4.4f), -M_PI * .5f)) giveWeapon(*k, W_FIST); if (Fighter *g = comes(GRISTLE, false, v3(.1f, 0, 5.0f), 0)) closeUp(*g, 2.4f); court(false); return true;
}
bool endCut(float, bool) { me.safe = 0; me.busy = 0; cutOff(me, UARM_R, -1, v3(.4f, .5f, -.2f)); me.safe = 3; play(S_THUD, .7f); return true; }
bool endHome(float, bool first) {
	if (!behindDark(first)) return false;
	place(0, "w1"); filmOn(); S.cam = 0; S.darkTo = 0; cutOff(me, UARM_R, -1, v3(0, 0, 0)); arenaDrop(); me.safe = 9; const V3 d = dirOf(me.yaw), r = v3(-d.z, 0, d.x); comes(NAN_, false, placeClamp(me.pos + d * 2.2f - r * .9f, .3f), me.yaw + M_PI);
	comes(VILLAGER_, false, placeClamp(me.pos + d * 3.4f + r * 1.2f, .3f), me.yaw + M_PI); comes(PRIEST_, false, placeClamp(me.pos + d * 3.0f - r * 2.0f, .3f), me.yaw + M_PI); closeUp(me, 2.6f); return true;
}
static void run(float dt, const Nav &nav) {
	for (int k = 0; k < 60; k++) { const bool first = S.first; S.first = false; if (!beat_(S.list[S.at], first, dt, nav)) return; S.at++; S.first = true; dt = 0; if (S.phase != P_PLAY) return; }
}

/* ------------------------------------------------------------------ the choice */
enum { CO_DARK, CO_TALK, CO_ASK, CO_STRUCK, CO_SPARED };
static int kneeler;
static bool choiceBeat(const Beat &b, bool first, float dt, const Nav &nav) {
	S.choiceT += dt; Fighter *f = body(b.n);
	switch (first ? CO_DARK : S.choice) {
	case CO_DARK:
		S.choice = CO_DARK; if (!behindDark(first)) return false;
		{ const char *a = arena.name; static char keep[24]; snprintf(keep, sizeof keep, "%s", a); place(-1, keep); }
		{ const V3 d = dirOf(me.yaw), at = placeClamp(me.pos + d * 1.75f, .5f); kneeler = b.n; Fighter *k = comes(b.n, false, at, me.yaw + M_PI); if (k) { k->team = TEAM_ENEMY; k->begging = 5; k->drop = .43f; k->blood = .12f; k->mods.flags &= ~(u32)MF_NOFINISH; k->stained = .8f; giveWeapon(*k, W_FIST); } me.target = k ? k->id : -1; }
		filmOn(); if (Fighter *k = body(b.n)) closeUp(*k, 2.3f); S.darkTo = 0; S.choice = CO_TALK; S.choiceT = 0; S.chose = 0; return false;
	case CO_TALK:
		if (f) { f->begging = 5; f->safe = .5f; } if (S.choiceT < 1.8f && !S.next && !S.skip) return false;
		S.next = false; filmOff(); S.choice = CO_ASK; S.choiceT = 0; play(U_CARD); return false;
	case CO_ASK:
		if (f) f->begging = 5;
		for (auto &p : fighters) if (p.player) p.safe = .5f;
		if (!f || f->state != ALIVE || f->busy > 0) { S.chose = 1; S.choice = CO_STRUCK; S.choiceT = 0; return false; }
#ifdef LL_MERCY
		if (S.choiceT > 1) { if (LL_MERCY) { S.chose = 2; S.choice = CO_SPARED; } else { kill(*f, 0, 1, K_BY_LIMBS); S.chose = 1; S.choice = CO_STRUCK; } S.choiceT = 0; if (S.chose == 2) { f->begging = 0; f->safe = 9; f->mods.flags |= MF_NOFINISH; f->team = TEAM_PLAYER; } return false; }
#endif
		if (nav.ok && S.choiceT > .7f) { S.chose = 2; S.choice = CO_SPARED; S.choiceT = 0; f->begging = 0; f->safe = 9; f->mods.flags |= MF_NOFINISH; f->team = TEAM_PLAYER; f->blood = .5f; play(U_OK); }
		return false;
	case CO_STRUCK:
		if (S.choiceT < 2.6f || showing()) return false;
		C.stars[CH + storyAt] = (C.stars[CH + storyAt] & CH_DONE) | CH_STRUCK; if (chapter().boon >= 0) { for (int s = 0; s < 2; s++) if (!boonHas(s, chapter().boon)) boonGive(s, chapter().boon); blessings(); hudBanner(boons[chapter().boon].name, chapter().lesson, GOOD, 4.2f); play(U_UNLOCK); } return true;
	case CO_SPARED:
		if (S.choiceT < 1.2f) return false;
		C.stars[CH + storyAt] = (C.stars[CH + storyAt] & CH_DONE) | CH_SPARED; if (storyAt < REGIONS - 1) { hudBanner("Mercy", "The arm is calm. You have more blood in you now", GOOD, 4.2f); play(U_UNLOCK); } return true;
	}
	return false;
}

/* ------------------------------------------------------------------ the end of a chapter */
static void addPrize() {
	const bool was = chapterDone(storyAt); C.stars[CH + storyAt] |= CH_DONE; C.spare[storyAt] = 0; if (storyAt == REGIONS - 1) C.flags |= S.chose == 1 ? 2 : 4;
	const int t = (int)clampf(S.clock / 10, 1, 255); if (!C.best[CH + storyAt] || t < C.best[CH + storyAt]) C.best[CH + storyAt] = t;
	S.before = profile.gold; S.gold = was ? chapter().gold / 3 : chapter().gold; goldAdd(S.gold); const Stage &s = road[chapter().loot]; S.kept = false; if (s.loot.slot >= 0) S.kept = grant(s.loot.slot, s.loot.item);
	if (storyAt == 2) for (int k : {SL_SHOULDERS, SL_ARMS, SL_LEGS}) grant(k, 5); if (storyAt == REGIONS - 1) { grant(SL_WEAPON, wareWeapon(W_KINGSWORD)); grant(SL_SIGN, 7); }
	fallsAt = -1; falls = 0; profile.stats.fights++; for (auto &f : fighters) if (f.player) f.safe = 99; profileSave(); play(S_CHEER_BIG, .6f); hush(); SYS_Report("LL story %d done, %.0f s, %s\n", storyAt, S.clock, S.chose == 2 ? "spared" : "struck");
}

/* ------------------------------------------------------------------ the mode */
int partnerWaits(int own) { for (int i = 0; i < 4; i++) if (pads[i].conn && i != own && i != game.side[1].left) return i; return -1; }
static bool talk(); static float joinT; static int joinPad = -1; static bool joining;
void storyJoin(int pad) {
	if (S.two || S.phase != P_PLAY || talk() || showing() || game.state != R_FIGHT) return;
	if (joinT <= 0 || joinPad != pad) { joinT = 5; joinPad = pad; play(U_OK); hudBanner("A second player?", "Press A again. This part begins anew, for two", GOOD, 4.6f); return; }
	joinT = 0; joining = true; startAt = S.save; inputRecentre(pad); inputRumble(pad, .2f); play(U_READY); menuPartner(pad); SYS_Report("LL story: remote %d joins at part %d\n", pad, S.save); modeStart(story, game.side[1].pad, pad);
}
void storyBegin(int c, int from, int pad, int pad2) { storyAt = c; startAt = from; modeStart(story, pad, pad2); }
static float pitied(float k, float each) { return k * (1 + each * (fallsAt >= 0 ? falls > 8 ? 8 : falls : 0)); }
static void start(int pad, int pad2) {
	const bool on = S.phase == P_LOST || joining; joining = false; joinT = 0; newRun = !on;
	const int from = startAt >= 0 ? startAt : chapterFrom(storyAt), level = profile.set.difficulty; const float clock = on ? S.clock : 0; memset((void *)&S, 0, sizeof S); S.clock = clock; S.two = pad2 >= 0; S.go = -1; S.doorWall = -1; S.dark = 1; S.darkTo = 1; S.first = true; S.wantDark = true; startAt = -1;
	game.side[1].pad = pad; if (pad2 >= 0) game.side[0].pad = pad2; boonsReset();
	for (int s = 0; s < 2; s++) {
		Mods &m = game.side[s].mods; m.health = pitied((level == 0 ? 2.1f : level == 1 ? 1.2f : 1) + .10f * sparedAll(), .12f); m.resist = level == 0 ? .5f : level == 1 ? .75f : 1; m.tough = level == 0 ? 1.7f : level == 1 ? 1.35f : 1; m.breath = level == 0 ? 1.15f : 1; bags[s].base = m;
		for (int r = 0; r < REGIONS - 1; r++) if (r != storyAt && chapterStruck(r) && chapters[r].boon >= 0) boonGive(s, chapters[r].boon);
	}
	S.list = chapter().beat; const Beat *b = saveBeat(from); S.at = b - S.list; S.save = from; S.room = -9; run(0, Nav{-1, 0, 0, false, false, false}); SYS_Report("LL story %d from %d, hard %.2f\n", storyAt, from, hardness());
}
static bool talk() { return S.film || S.phase == P_PRIZE_ || (S.list && S.list[S.at].op == T_CHOICE && S.choice >= CO_TALK) || S.dark > .9f; }
static void lost() { S.phase = P_LOST; S.t = 0; C.deaths++; const int k = storyAt * 16 + S.save; if (fallsAt != k) falls = 0; fallsAt = k; falls++; words = (words + 1 + rand() % 3) % lostN; hush(); filmOff(); }
static bool step(float dt, const Nav &pressed) {
	Nav nav = pressed;
	S.t += dt; joinT -= dt; S.dark = S.darkTo > S.dark ? fminf(1, S.dark + dt * 3.2f) : fmaxf(0, S.dark - dt * 1.9f); sayStep(dt); boonsStep(dt); setStep(dt); thingsStep(dt, standCut); if (stand[NIP].thing >= 0 && !things[stand[NIP].thing].used) standFill(NIP);      /* its body was needed for somebody */
	for (int i = 0; i < arena.doors && i < 6; i++) S.doorK[i] += clampf(S.doorOpen[i] - S.doorK[i], -4 * dt, .9f * dt);
	for (int who = 1; who < ROLES; who++) if (Fighter *f = body(who)) if (f->mods.flags & MF_BYSTANDER && !(who == kneeler && S.choice == CO_ASK && S.list[S.at].op == T_CHOICE)) { f->safe = fmaxf(f->safe, .5f); f->blood = fmaxf(f->blood, .9f); f->stamina = 1; }
	if (S.phase == P_LOST) { if (S.t > 1.5f) { if (nav.ok) { play(U_OK); startAt = S.save; S.t = -9; modeStart(story, game.side[1].pad, S.two ? game.side[0].pad : -1); } else if (nav.back) { play(U_BACK); return false; } } return true; }
	if (S.phase == P_PRIZE_) { game.stand = 2; for (auto &f : fighters) if (f.player) f.safe = 2; return (kinAfter && S.t > 1 && kinAfter(nav, dt)) || !(S.t > 1 && (nav.ok || nav.back)); }
	if (game.state == R_LOST) {
		/* the arm does not accept it the first time: once in every attempt it pulls him up again */
		if (!S.risen && profile.set.difficulty < 2) {
			S.risen = true; for (int s = 0; s < 2; s++) if (playerRise(s)) { Fighter &p = fighters[s]; p.blood *= .6f; p.safe = 2.5f; jolt(p, 1.5f); fx(P_EMBER, 24, p.pos + v3(0, 1.1f, 0), v3(0, 1, 0), 3, 1.2f); inputRumble(game.side[s].pad, .5f); for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY) { V3 d = f.pos - p.pos; d.y = 0; if (len(d) < 3.2f && len(d) > .05f) pushBack(f, norm(d) * 5); } }
			hudBanner("Get up!", "The arm is not done with you", GOOD, 3); play(S_BOOM, .8f); setWave(0, true); return true;
		}
		lost(); return true;
	}
	S.clock += dt; if (S.film) { S.next = nav.ok && S.filmT > .4f; if (nav.back && S.filmT > .3f) { S.skip = true; storyHush(); now_ = {}; pause_ = 0; } }
#ifdef LL_QUICK
	if (S.list[S.at].op == T_CLEAR && S.bt > LL_QUICK) { arenaDrop(); for (auto &f : fighters) if (f.state == ALIVE && f.team != TEAM_PLAYER) kill(f, 0, 1, K_BY_BLOOD); }
	if (S.list[S.at].op == T_BOSS && S.bt > LL_QUICK + 5) { arenaDrop(); for (auto &f : fighters) if (f.state == ALIVE && f.team != TEAM_PLAYER) fighterGone(f.id); }
	if (S.list[S.at].op == T_GOTO && S.bt > 1) { const V3 d = through(S.go < 0 ? 0 : S.go); whisk(me, arena.door[S.go < 0 ? 0 : S.go].p + d * 3); }
#endif
	if (autoKind && S.go >= 0 && me.state == ALIVE) { /* a stand-in finds the way */
		const V3 d = through(S.go), q = arena.door[S.go].p; V3 to = placeWay(me.pos, q + d * 3) - me.pos; to.y = 0; if (len(to) > .05f) { static float held, round_; static V3 from; if ((held += dt) > 2) { if (len(me.pos - from) < 1) round_ = 2; from = me.pos; held = 0; } if ((round_ -= dt) > 0) to = placeHeart - me.pos; to.y = 0; to = placeSteer(me.pos, norm(to), .35f, 1);      /* in a corner: back to the middle first */ whisk(me, placeClamp(me.pos + norm(to) * (3 * dt), .3f)); me.yaw = yawTo(to); }
	}
	/* whoever has slipped behind a closed door, or found a corner where nobody gets at him, is brought back into the room */
	if (S.room >= 0 && arena.rooms && !S.film) for (auto &f : fighters) {
		static float lost_[MAXF]; float &t = lost_[f.id]; if (f.state != ALIVE || f.team != TEAM_ENEMY || f.busy > 0 || inRoom(S.room, f.pos, -.6f)) { t = 0; continue; }
		if ((t += dt) < 6) continue; t = 0; const V3 d = placeHeart - f.pos; whisk(f, placeClamp(placeHeart - norm(v3(d.x, 0, d.z)) * fminf(3.5f, len(d)), .4f)); f.safe = .5f;
	}
	run(dt, nav); if (S.film) filmStep(dt); return true;
}

/* ------------------------------------------------------------------ pictures */
static void solid() {
	static MeshId bars = -1; static V3 lo, hi; if (arena.doors) bars = meshFind("prop/portcullis"); if (bars >= 0) meshBounds(bars, lo, hi);
	for (int i = 0; i < arena.doors && i < 6; i++) if (bars >= 0 && S.doorK[i] < .99f) { const ArenaDoor &d = arena.door[i]; const float kx = (d.w + .5f) / (hi.x - lo.x), ky = 2.7f / (hi.y - lo.y); meshDrawScaled(bars, {rotY(d.yaw), d.p + v3(0, -lo.y * ky - 2.75f * S.doorK[i], 0)}, v3(kx, ky, 1.2f)); }
	if (S.room >= 0 && barrel >= 0) { V3 lo, hi; meshBounds(barrel, lo, hi); for (auto &q : stand) if (q.on) meshDraw(barrel, {rotY(q.at.x * 3), q.at - v3(0, lo.y, 0)}); }
	setDraw();
}
/* the way on: arrows of light that run through the open door */
void boonsShine(int slot) __attribute__((weak));
static void shine(int slot) {
	if (boonsShine) boonsShine(slot);
	if (S.room >= 0 && stand[NIP].on && !S.film && !turnipFound(storyAt)) { const V3 p = stand[NIP].at + v3(0, standTop + .15f, 0); glow(p, .42f + .05f * sinf(game.clock * 2.1f), {255, 190, 70, 34}); if (rnd() < .03f) fx(P_GOLD, 1, p, v3(0, .5f, 0), .4f, .8f); }
	 if (S.go < 0 || S.go >= arena.doors || S.film) return; const ArenaDoor &d = arena.door[S.go]; const V3 f = through(S.go), r = v3(f.z, 0, -f.x); gfxBlend(B_ADD, false);
	for (int i = 0; i < 5; i++) { float u = game.clock * .8f + i * .2f; u -= (int)u; const u8 a = (u8)(190 * sinf(u * M_PI)); const V3 p = d.p + f * (-2.6f + 4.4f * u) + v3(0, .06f, 0); const Col c = {255, 190, 80, a}, z = {255, 150, 40, 0};
		quad4(p + f * .55f, c, p + r * .75f, c, p + r * .75f - f * .4f, z, p + f * .15f, z); quad4(p + f * .55f, c, p - r * .75f, c, p - r * .75f - f * .4f, z, p + f * .15f, z); }
	glow(d.p + v3(0, 1.2f, 0), 1.6f + .15f * sinf(game.clock * 3), {255, 170, 70, 60});
}
static void bar(float x, float y, float w, const char *name, float v) { rect(x, y + 22, w, 9, {20, 10, 14, 170}); rect(x + 1, y + 23, (w - 2) * clampf(v, 0, 1), 7, v > .35f ? Col{120, 190, 96, 255} : BAD); text(F_TEXT, x, y, 18, WHITE, -1, "%s", name); }
static void draw(int slot, float, float) {
	if (S.phase != P_PLAY || S.film) return; if (S.go >= 0) hudInfo(slot, S.goT > 0 ? "" : "Go on");
	int k = 0; for (int who = 1; who < ROLES; who++) if (Fighter *f = body(who)) if (!(f->mods.flags & MF_BYSTANDER)) bar(uiRight() - 134, 12 + 36 * k++, 130, f->name, f->blood);
}
static void subtitle() {
	if (!now_.text || S.phase != P_PLAY || S.dark > .5f) return; const float a = clampf(lineT * 6, 0, 1) * clampf((lineAll - lineT) * 6 + .3f, 0, 1); const u8 c = (u8)(255 * a); const bool who = now_.who != NOBODY_; const Portrait &p = speakers[now_.who];
	if (S.film) { if (who) text(F_TITLE, 320, 404, 21, {255, 206, 120, c}, 0, "%s", p.name); uiWrapMid(F_TEXT, 320, 455, 20, 560, {246, 236, 222, c}, 0, now_.text); return; }
	const float w = who ? 460 : 420, x = 320 - w / 2, y = 356; uiNine("panel", x, y, w, 64, 18, {255, 255, 255, (u8)(205 * a)});
	if (who) { rect(x + 8, y + 7, 50, 50, {104, 74, 56, c}); if (a > .5f) stageFace(p, x + 33, y + 32, 50, true); text(F_TITLE, x + 68, y + 6, 17, {255, 206, 120, c}, -1, "%s", p.name); uiWrap(F_TEXT, x + 68, y + 25, 17, w - 82, {246, 236, 222, c}, -1, now_.text, 1); }
	else uiWrapMid(F_TEXT, 320, y + 32, 19, w - 30, {246, 236, 222, c}, 0, now_.text);
}
void signOf(int id, float x, float y, float size, float a = 1);
static void ask() {
	const float a = clampf(S.choiceT * 3, 0, 1); const u8 c = (u8)(255 * a); const float y = 318 + (1 - a) * 20, w = 262; const Chapter &q = chapter();
	for (int i = 0; i < 2; i++) {
		const float x = i ? 330 : 48; uiNine("panel", x, y, w, 112, 22, {255, 255, 255, (u8)(235 * a)}); uiPicMid(i ? "buttons" : "icons", i ? "a" : "swords", x + 30, y + 32, 38, 38, {255, 255, 255, c}); text(F_TITLE, x + 56, y + 14, 27, i ? Col{170, 220, 150, c} : Col{255, 130, 104, c}, -1, i ? "Spare" : "Strike"); uiWrap(F_TEXT, x + 18, y + 54, 19, w - 34, {246, 236, 222, c}, -1, i ? q.spare : q.strike);
		if (storyAt < REGIONS - 1) fitText(F_TEXT, x + 18, y + 86, 16, w - 34, {255, 206, 120, c}, -1, i ? "He will remember it" : "The arm will learn from it");
	}
}
static void prize() {
	const float a = clampf(S.t * 2.5f, 0, 1), y = 60 + (1 - a) * 20; char b[96]; const bool last = storyAt == REGIONS - 1; rect(-120, 0, 880, 480, {14, 6, 10, (u8)(150 * a)}); uiNine("paper", 80, y, 480, 340, 32);
	text(F_TITLE, 320, y + 20, 40, INKRED, 0, "%s", last ? "The end" : chapter().name); snprintf(b, sizeof b, "%d:%02d  -  %s", (int)S.clock / 60, (int)S.clock % 60, regions[storyAt].name); text(F_TEXT, 320, y + 68, 21, INK, 0, "%s", b);
	if (last) snprintf(b, sizeof b, S.chose == 1 ? "You kept the arm, and the crown." : "You gave the arm back."); else if (S.chose == 1 && chapter().boon >= 0) snprintf(b, sizeof b, "The arm learned: %s", boons[chapter().boon].name); else snprintf(b, sizeof b, "Somebody owes you a life"); text(F_TITLE, 320, y + 104, 24, INK, 0, "%s", b);
	uiPic("things", "coin", 250, y + 146, 34, 34); text(F_TITLE, 292, y + 144, 32, INK, -1, "+%d", (int)(S.gold * clampf(S.t - .5f, 0, 1)));
	const Stage &s = road[chapter().loot]; if (s.loot.slot >= 0) { const Ware w = wareOf(s.loot.slot, s.loot.item); const bool weapon = !strcmp(w.atlas, "weapons"); if (w.pic) uiPicMid(w.atlas, w.pic, 320, y + 224, weapon ? 130 : 70, weapon ? 65 : 70, s.loot.slot == SL_COLOUR ? signColour(s.loot.item) : WHITE); fitText(F_TEXT, 320, y + 264, 22, 440, INK, 0, w.name); }
	if (last) { snprintf(b, sizeof b, "%d of 6 bosses spared. There is another ending.", sparedAll()); if (endingSeen() == 3) snprintf(b, sizeof b, "You have seen both endings."); fitText(F_TEXT, 320, y + 296, 20, 440, INKRED, 0, b); }
	if (S.t > 1) uiKeys("a Go on", 412);
}
static void screen() {
	if (S.phase == P_PRIZE_ && kinPage && kinPage()) return;
	if (S.phase == P_PLAY && S.film) { showBars(clampf(S.filmT * 3, 0, 1)); showSkip(0); if (S.filmT > .6f) { const float x = uiRight() - 150; uiKeys(NULL, -50); uiPic("buttons", "b", x + 74, 12, 24, 24, {255, 255, 255, 150}); text(F_TEXT, x + 102, 14, 18, {235, 222, 206, 150}, -1, "Skip"); } }
	if (S.phase == P_PLAY && !showing()) subtitle(); if (S.phase == P_PLAY && S.list[S.at].op == T_CHOICE && S.choice == CO_ASK) ask();
	if (S.phase == P_PRIZE_) prize();
	if (S.phase == P_LOST && S.t > 1.5f) {
		const float a = clampf((S.t - 1.5f) * 3, 0, 1); rect(-120, 0, 880, 480, {14, 6, 10, (u8)(110 * a)}); text(F_TITLE, 320, 84, 62, BAD, 0, "You fell"); const float L = uiLeft() + 30, W = uiRight() - uiLeft() - 60; rect(-120, 418, 880, 62, {14, 6, 10, 255}); uiNine("paper", L, 306, W, 124, 26, {255, 255, 255, (u8)(255 * a)});
		rect(L + 12, 314, 108, 108, INK); rect(L + 14, 316, 104, 104, {104, 74, 56, 255}); stageFace(speakers[GRISTLE], L + 66, 368, 104, S.t < 4); text(F_TITLE, L + 134, 319, 23, INKRED, -1, "%s", speakers[GRISTLE].name); uiWrap(F_TEXT, L + 134, 348, 22, W - 160, INK, -1, lostWords[words]); uiKeys("a From this door again   b To the map", 444);
	}
	if (S.dark > 0) rect(-140, 0, 920, 480, {8, 4, 7, (u8)(255 * clampf(S.dark, 0, 1))});
}
static void leave() { hush(); armGuard[0] = armGuard[1] = 0; eyesOn(); game.stand = 0; bossLeave(); setReset(); thingsClear(); for (auto &q : stand) q.on = false; boonsReset(); placeHeart = v3(0, 0, 0); gatesOpen = 0; scene.on = false; lead[0].k = lead[1].k = 0; if (S.phase != P_PRIZE_) profileSave(); S.phase = P_PLAY; S.arena = NULL; }
static void paused() {
	if (!S.two && partnerWaits(game.side[1].pad) >= 0) uiKeys("Second player:   go on, then   a   on the other remote", 403);
	const float w = 640 <= uiRight() - uiLeft() - 160 ? 250 : 0; if (!w) return; const float x = 500, y = 96; char b[96]; uiNine("panel", x, y, uiRight() - x - 8, 226, 24); const float iw = uiRight() - x - 36; const int all = chapterRooms(storyAt);
	fitText(F_TITLE, x + 16, y + 12, 24, iw, GOOD, -1, chapter().name); uiWrap(F_TEXT, x + 16, y + 42, 18, iw, DIM, -1, chapter().what); snprintf(b, sizeof b, "Part %d of %d", S.save + 1, all); text(F_TEXT, x + 16, y + 92, 19, WHITE, -1, "%s", b); text(F_TEXT, x + 16, y + 114, 17, turnipFound(storyAt) ? GOOD : DIM, -1, turnipFound(storyAt) ? "Golden turnip: found" : "Golden turnip: not yet");
	int n = 0; for (int r = 0; r < REGIONS - 1; r++) if (chapterStruck(r) && chapters[r].boon >= 0) signOf(chapters[r].boon, x + 30 + 34 * n++, y + 156, 28, 1); if (n) text(F_TEXT, x + 16, y + 178, 17, DIM, -1, "What the arm has learned"); if (sparedAll()) { snprintf(b, sizeof b, "Spared: %d", sparedAll()); text(F_TEXT, x + 16, y + 198, 17, DIM, -1, "%s", b); }
}
int storySave() { return S.save; }      /* tests */
V3 storyTurnip(int i) { return stand[i % STANDS].at; }
const Mode story = {"The Road to the Crown", start, step, NULL, draw, screen, leave, true, solid, shine, talk, paused};
