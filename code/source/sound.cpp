/* The mixer and all that decides what is heard.
 *
 * Every sound is a file assets/out/snd/<name>_<n>.snd (n = 0, 1, 2...: versions of the same thing), made by tools/assets/snd_*.py.
 *   .snd, big endian: 'LLSN', u16 rate, u8 kind (0 pcm16, 1 ima adpcm), u8 flags (bit 0: loop, the rest: half decibels to turn it down),
 *   u32 samples; pcm: s16 samples; adpcm: s16 the sample before the first, u8 step index, u8 0, then four bits a sample, low half first.
 * They stay packed in memory and are unpacked while they play, so 5 MB of files need 5 MB, not 20.
 *
 * Mixing is done by the CPU, 200 times a second in a thread above all others, straight into the audio DMA: that gives low-pass filters
 * (far away, slow motion), an echo for each arena, a limiter instead of clipping, and volumes that glide. A new sound is heard within
 * 10 ms. A block is mixed in one go, so for the rest of the game it is like an interrupt: LOCK keeps it out while a voice is changed.
 * On a PC nothing plays by itself: tools/soundtest.cpp calls soundRender() and writes what comes out to a file. */
#include "sound.h"
#include <string.h>
#include <stdio.h>
#ifndef LL_SOUNDTEST
#include "assets.h"
#else                                            /* tools/soundtest.cpp: the files straight from the folder */
#include <gctypes.h>
#define SYS_Report printf
bool assetHas(const char *name); const u8 *assetData(const char *name, u32 &size);
#endif
#ifdef GEKKO
#include <gccore.h>
#include <malloc.h>
#include <ogc/lwp_watchdog.h>
#include <wiiuse/wpad.h>
#define LOCK u32 lock_ = IRQ_Disable()
#define UNLOCK IRQ_Restore(lock_)
#define FENCE asm volatile("" ::: "memory")
#else
#define LOCK
#define UNLOCK
#endif

constexpr int OUT = 48000, BLOCK = 240, SUB = BLOCK / 2, CHANS = 28, FULL = 22, TAKES = 12;   /* FULL: voices at once; the rest is for those that are fading out */
static const float TICK = BLOCK / (float)OUT;    /* 5 ms */
SoundSet soundSet = {1, 1, 1, 1, false};

/* ---------------------------------------------------------------- what there is */
struct Take { const u8 *p; u32 n; u16 rate; u8 kind; bool loop; float gain; };
struct Set { Take *t; u8 n, was[4]; };           /* all versions of one sound */
enum Bus { B_ARENA, B_VOICE, B_AIR, B_SAY, B_MENU };
/* prio: who gives way when all voices are busy. range: metres until it is half as loud. copies: how many of it at once. vary: pitch, in thousandths */
struct Kind { Snd id; const char *file; u8 prio; float range; u8 copies; u8 vary; Bus bus; };
static constexpr Kind kinds[S_COUNT] = {
	{S_WHOOSH, "whoosh", 4, 5, 3, 50, B_ARENA}, {S_SLICE, "slice", 7, 8, 3, 40, B_ARENA}, {S_CLANG, "clang", 7, 9, 3, 35, B_ARENA}, {S_THUD, "thud", 5, 6, 3, 60, B_ARENA},
	{S_SPLAT, "splat", 4, 5, 3, 60, B_ARENA}, {S_CHEER, "cheer", 6, 99, 2, 30, B_AIR}, {S_BOOM, "boom", 8, 99, 1, 15, B_ARENA}, {S_CROWD, "amb/crowd_small", 1, 99, 1, 0, B_AIR},
	{S_BONK, "bonk", 5, 6, 3, 50, B_ARENA}, {S_GRUNT, "voice/man1_effort", 5, 6, 2, 40, B_VOICE}, {S_FALL, "fall", 6, 7, 3, 50, B_ARENA}, {S_STEP, "step_sand", 2, 4, 4, 70, B_ARENA},
	{S_GASP, "gasp", 6, 99, 1, 30, B_AIR}, {S_DRUM, "drum", 8, 99, 2, 10, B_ARENA},
	{S_WHOOSH_BIG, "whoosh_big", 4, 6, 3, 40, B_ARENA}, {S_WHOOSH_FAST, "whoosh_fast", 4, 4, 3, 60, B_ARENA}, {S_THROW, "throw", 5, 6, 2, 40, B_ARENA}, {S_SPIN, "spin", 5, 5, 3, 0, B_ARENA},
	{S_DASH, "dash", 4, 5, 2, 50, B_ARENA}, {S_DRAW, "draw", 5, 5, 2, 30, B_ARENA}, {S_PICKUP, "pickup", 5, 5, 2, 40, B_ARENA}, {S_DROP, "drop", 5, 7, 3, 50, B_ARENA},
	{S_PARRY, "parry", 9, 12, 2, 20, B_ARENA}, {S_BLOCK, "block", 7, 8, 3, 40, B_ARENA}, {S_SCRAPE, "scrape", 5, 6, 2, 40, B_ARENA}, {S_PLATE, "plate", 7, 8, 3, 40, B_ARENA},
	{S_MAIL, "mail", 6, 7, 3, 50, B_ARENA}, {S_WOOD, "wood", 6, 7, 3, 50, B_ARENA}, {S_STONE, "stone", 6, 7, 3, 50, B_ARENA}, {S_HELMET, "helmet", 7, 9, 2, 40, B_ARENA},
	{S_ARMOR_OFF, "armor_off", 6, 7, 2, 40, B_ARENA}, {S_SHIELD_BREAK, "shield_break", 8, 9, 2, 30, B_ARENA}, {S_STICK, "stick", 7, 8, 3, 40, B_ARENA}, {S_BREAK, "break", 6, 8, 3, 50, B_ARENA},
	{S_SEVER, "sever", 9, 10, 3, 30, B_ARENA}, {S_BONE, "bone", 7, 7, 3, 50, B_ARENA}, {S_STAB, "stab", 7, 7, 3, 40, B_ARENA}, {S_PULL, "pull", 5, 5, 2, 50, B_ARENA},
	{S_SPRAY, "spray", 4, 5, 3, 50, B_ARENA}, {S_DRIP, "drip", 1, 3, 3, 120, B_ARENA}, {S_HEAD_DROP, "head_drop", 7, 7, 2, 40, B_ARENA}, {S_CRUSH, "crush", 9, 10, 2, 30, B_ARENA},
	{S_KICK, "kick", 7, 7, 2, 40, B_ARENA}, {S_PUNCH, "punch", 6, 6, 3, 60, B_ARENA}, {S_PUNCH_FACE, "punch_face", 6, 6, 3, 60, B_ARENA}, {S_PUNCH_MAIL, "punch_mail", 6, 6, 3, 60, B_ARENA}, {S_PUNCH_PLATE, "punch_plate", 6, 7, 3, 60, B_ARENA}, {S_WHOOSH_FIST, "whoosh_fist", 4, 4, 3, 70, B_ARENA},
	{S_CLOTH, "cloth", 2, 3, 3, 60, B_ARENA},
	{S_STEP_STONE, "step_stone", 2, 4, 4, 60, B_ARENA}, {S_STEP_SNOW, "step_snow", 2, 4, 4, 60, B_ARENA}, {S_STEP_WOOD, "step_wood", 2, 4, 4, 60, B_ARENA}, {S_STEP_GRASS, "step_grass", 2, 4, 4, 60, B_ARENA},
	{S_STEP_BONE, "step_bone", 2, 4, 4, 60, B_ARENA}, {S_LAND, "land", 5, 6, 3, 50, B_ARENA},
	{S_BOW, "bow", 6, 7, 3, 40, B_ARENA}, {S_ARROW_FLY, "arrow_fly", 5, 4, 3, 40, B_ARENA}, {S_ARROW_HIT, "arrow_hit", 7, 7, 3, 40, B_ARENA}, {S_ARROW_OFF, "arrow_off", 7, 8, 2, 40, B_ARENA},
	{S_FUSE, "fuse", 6, 5, 3, 0, B_ARENA}, {S_BOMB, "bomb", 9, 16, 2, 30, B_ARENA}, {S_FIRE, "fire", 3, 4, 3, 0, B_ARENA}, {S_IGNITE, "ignite", 6, 7, 2, 40, B_ARENA},
	{S_FREEZE, "freeze", 6, 7, 2, 40, B_ARENA}, {S_FROST, "frost", 8, 9, 2, 40, B_ARENA}, {S_THUNDER, "thunder", 9, 20, 2, 30, B_ARENA}, {S_POISON, "poison", 5, 6, 2, 40, B_ARENA}, {S_HEAL, "heal", 6, 6, 2, 10, B_ARENA},
	{S_SPIKES, "spikes", 8, 9, 3, 40, B_ARENA}, {S_SAW, "saw", 5, 6, 3, 40, B_ARENA},
	{S_GATE, "gate", 6, 12, 2, 20, B_ARENA}, {S_GATE_SHUT, "gate_shut", 7, 12, 2, 20, B_ARENA}, {S_CHAIN, "chain", 4, 5, 2, 50, B_ARENA}, {S_HORN, "horn", 8, 99, 1, 0, B_ARENA},
	{S_COIN, "coin", 4, 5, 4, 60, B_ARENA}, {S_COINS, "coins", 5, 5, 2, 40, B_ARENA}, {S_DRINK, "drink", 5, 5, 2, 30, B_ARENA}, {S_BONES, "bones", 6, 7, 2, 50, B_ARENA}, {S_MELON, "melon", 7, 9, 3, 50, B_ARENA},
	{S_CHEER_BIG, "cheer_big", 7, 99, 1, 20, B_AIR}, {S_APPLAUSE, "applause", 5, 99, 1, 20, B_AIR}, {S_BOO, "boo", 6, 99, 1, 25, B_AIR}, {S_LAUGH, "laugh", 6, 99, 1, 25, B_AIR}, {S_CHANT, "chant", 5, 99, 1, 0, B_AIR},
	{S_GLINT, "glint", 9, 14, 2, 0, B_ARENA}, {S_HEART, "heart", 8, 99, 1, 0, B_MENU}, {S_SLOW_IN, "slow_in", 8, 99, 1, 0, B_MENU}, {S_SLOW_OUT, "slow_out", 8, 99, 1, 0, B_MENU},
	{S_STAMP, "stamp", 9, 99, 2, 20, B_MENU}, {S_COMBO, "combo", 7, 99, 2, 0, B_MENU},
	{U_MOVE, "ui_move", 6, 99, 2, 15, B_MENU}, {U_OK, "ui_ok", 8, 99, 2, 0, B_MENU}, {U_BACK, "ui_back", 8, 99, 2, 0, B_MENU}, {U_BUY, "ui_buy", 8, 99, 2, 0, B_MENU}, {U_DENIED, "ui_denied", 8, 99, 1, 0, B_MENU},
	{U_CARD, "ui_card", 8, 99, 3, 25, B_MENU}, {U_UNLOCK, "ui_unlock", 9, 99, 1, 0, B_MENU}, {U_READY, "ui_ready", 8, 99, 2, 0, B_MENU},
};
constexpr bool inOrder() { for (int i = 0; i < S_COUNT; i++) if (kinds[i].id != i) return false; return true; }
static_assert(inOrder(), "kinds[] must follow the order of enum Snd");
static const char *const lineFile[SAY_COUNT] = {
	"", "welcome", "fight", "begin", "round1", "round2", "round3", "round4", "round5", "final_round",
	"wave1", "wave2", "wave3", "wave4", "wave5", "wave6", "wave7", "wave8", "wave9", "wave10", "next_wave", "last_wave", "they_come",
	"decapitated", "head_off", "dismembered", "disarmed", "legless", "clean_cut", "cut_in_half", "impaled",
	"double_kill", "triple_kill", "massacre", "butcher", "flawless", "finish_him", "perfect_parry", "untouchable", "brutal",
	"crowd_loves", "crowd_more", "crowd_bored", "dead", "victory", "champion", "last_standing", "red_wins", "blue_wins", "white_wins", "draw",
	"headsman", "twins", "morcant", "jester", "bone_king", "mad_king", "enters", "enter",
	"new_weapon", "choose_weapon", "boon", "challenge_done", "challenge_failed", "record", "time_up", "get_up"};
enum { MEN = 4, ANY = MEN + TH_COUNT - 1, SETS };          /* ANY: what sounds the same out of every mouth, only higher or lower */
static const char *const setFile[SETS] = {"man0", "man1", "man2", "man3", "skeleton", "brute", "jester", "king", "woman", "any"};
static const float setPitch[SETS] = {.84f, .96f, 1.06f, 1.2f, 1, 1, 1, 1, 1.25f, 1};     /* the men from deep to high */
static const char *const voiceFile[V_COUNT] = {"hit", "effort", "effort_big", "death", "scream", "choke", "breath", "laugh", "taunt", "mercy", "please", "my_arm", "my_leg", "armless", "agony", "sob", "weak", "last"};
static const u8 voiceRank[V_COUNT] = {2, 1, 1, 5, 4, 5, 0, 1, 1, 3, 3, 3, 3, 3, 2, 2, 2, 5};  /* what may cut off what */
static bool pain(Voice v) { return v == V_AGONY || v == V_SOB || v == V_WEAK; }

static Set sounds[S_COUNT], lines[SAY_COUNT], voices[SETS][V_COUNT], bits, beds[2], hot;
static unsigned dice = 1;
static float roll() { dice = dice * 1664525 + 1013904223; return (dice >> 8) * (1 / 16777216.f); }
static int be16(const u8 *p) { return (s16)(p[0] << 8 | p[1]); }
static int bytes, files;
#ifdef LL_SNDLOG   /* tests: what is heard how often; a list every minute of the arena's time */
#include <gccore.h>
static struct { const u8 *p; char name[24]; int n; } heard_[1100]; static int heardN; static float heardT;
static void heardName(const u8 *p, const char *file) { if (heardN < 1100) { heard_[heardN].p = p; const char *a = file + 4; snprintf(heard_[heardN++].name, 24, "%s", a); } }
static void heardAdd(const u8 *p) { for (int i = 0; i < heardN; i++) if (heard_[i].p == p) { heard_[i].n++; return; } }
void heardStep(float dt) { if ((heardT += dt) < 60) return; heardT = 0; char b[200]; for (int k = 0; k < 90; k += 6) { int l = 0; for (int j = 0; j < 6; j++) { int m = 0; for (int i = 1; i < heardN; i++) if (heard_[i].n > heard_[m].n) m = i; if (!heard_[m].n) break; l += snprintf(b + l, sizeof b - l, "%s=%d ", heard_[m].name, heard_[m].n); heard_[m].n = 0; } if (l) SYS_Report("LL heard %s\n", b); } for (int i = 0; i < heardN; i++) heard_[i].n = 0; SYS_Report("LL heard minute over\n"); }
#endif
static Set load(const char *name) {
	Take t[TAKES]; Set s = {}; char file[80];
	for (int i = 0; i < TAKES; i++) {
		snprintf(file, sizeof file, "snd/%s_%d.snd", name, i); u32 size; if (!assetHas(file)) break;
		const u8 *p = assetData(file, size); if (!p || size < 16 || memcmp(p, "LLSN", 4)) break;
		u32 n = (u32)p[8] << 24 | p[9] << 16 | p[10] << 8 | p[11], have = p[6] ? (size - 16) * 2 : (size - 12) / 2; if (n > have) n = have;
		t[s.n++] = {p + 12, n, (u16)be16(p + 4), p[6], (p[7] & 1) != 0, powf(10, -(p[7] >> 1) / 40.f)}; bytes += size; files++;
#ifdef LL_SNDLOG
		heardName(p + 12, file);
#endif
	}
	if (s.n) { s.t = (Take *)malloc(sizeof(Take) * s.n); memcpy(s.t, t, sizeof(Take) * s.n); }
	memset(s.was, 255, sizeof s.was); return s;
}
/* any version but the last one; the more there are, the longer none comes back: with eight not before four others were heard */
static const Take *pick(Set &s) {
	if (!s.n) return NULL;
	const int rest = s.n < 2 ? 0 : s.n < 4 ? 1 : s.n < 6 ? 2 : s.n < 8 ? 3 : 4; int free[TAKES], m = 0;
	for (int k = 0; k < s.n; k++) { bool fresh = true; for (int i = 0; i < rest; i++) fresh &= s.was[i] != k; if (fresh) free[m++] = k; }
	const int k = free[(int)(roll() * m) % m];
	memmove(s.was + 1, s.was, sizeof s.was - 1); s.was[0] = k; return &s.t[k];
}

/* ---------------------------------------------------------------- unpacking: for each step index and four bits the change and the next index */
static s32 change[89][16];
static void tables() {
	static const s8 turn[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
	static const u16 step[89] = {7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408,
		449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
		12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
	for (int i = 0; i < 89; i++) for (int b = 0; b < 16; b++) {
		int s = step[i], d = s >> 3; if (b & 1) d += s >> 2; if (b & 2) d += s >> 1; if (b & 4) d += s;
		int k = i + turn[b & 7]; k = k < 0 ? 0 : k > 88 ? 88 : k; change[i][b] = (b & 8 ? -d : d) * 256 + k;
	}
}

/* ---------------------------------------------------------------- the voices of the mixer */
struct Chan {
	const Take *t; volatile bool on; bool dying, fresh, held, arena, there, listen, pain; u8 prio, rank; Bus bus; s8 who; s16 id; s16 slot;
	u32 at, frac, step; s32 pred, index, last, next;   /* unpacking: next sample, place between two samples (16 bits), speed */
	s32 gl, gr, gv, y1, y2, k; float vol, pitch, fade, fadeTo, fadeBy, range, age, heard, bright; V3 place;
};
static Chan chan[CHANS];
static struct { int n; V3 at[2], right[2]; } ear;
static float slow = 1, slowNow = 1, pauseNow = 1, duck = 1, crowdTo, crowdNow, wallclock, warned, moans = 1; static bool paused;   /* warned: seconds in which a warning must be heard; moans: how loud those in pain are meanwhile */
static void rewind(Chan &c) { c.at = 0; if (c.t->kind) { c.pred = be16(c.t->p); c.index = c.t->p[2]; } }
/* finds a voice: a free one, else the least important; NULL if all others matter more */
static Chan *seat(int prio, float loud) {
	Chan *f = NULL, *worst = NULL; int busy = 0; float w = prio * 10 + loud * 10;
	for (Chan &c : chan) {
		if (!c.on) { f = &c; continue; }
		if (c.dying) continue;
		busy++; if (c.t->loop && c.bus == B_AIR) continue;
		float s = c.prio * 10 + c.heard * 10 - c.age * 4; if (s < w) { w = s; worst = &c; }
	}
	if (f && busy < FULL) return f;
	if (!worst) return NULL;
	if (f) { worst->dying = true; return f; }
	worst->on = false; return worst;
}
static Chan *start(const Take *t, Bus bus, int prio, float vol, float pitch, const V3 *place, float range, int id, float fadeIn = 0) {
	if (!t || vol <= .003f) return NULL;
#ifdef LL_SNDLOG
	heardAdd(t->p);
#endif
	Chan *c = seat(prio, vol * t->gain); if (!c) return NULL;
	c->t = t; c->bus = bus; c->prio = prio; c->vol = vol * t->gain; c->pitch = pitch; c->there = place != NULL; if (place) c->place = *place;
	c->range = range; c->id = id; c->who = -1; c->rank = 0; c->slot = -1; c->dying = c->held = c->pain = false; c->bright = 1; c->fresh = true; c->arena = bus <= B_AIR; c->age = c->heard = 0; c->frac = 0; c->y1 = c->y2 = 0;
	c->fade = fadeIn > 0 ? 0 : 1; c->fadeTo = 1; c->fadeBy = fadeIn > 0 ? TICK / fadeIn : 1;
	rewind(*c); c->on = true; return c;
}
static void fadeOut(Chan &c, float secs) { c.fadeTo = 0; c.fadeBy = TICK / secs; }
static Snd groundStep = S_STEP;
static void begin(Snd s, const V3 *place, float vol, float pitch) {
	if (s == S_STEP) s = groundStep;
	if ((unsigned)s >= S_COUNT || !(vol > 0) || !(pitch > 0)) return;
	const Kind &k = kinds[s]; Chan *old = NULL; int same = 0;
	for (Chan &c : chan) if (c.on && !c.dying && c.id == s) {
		if (c.age < .03f && c.there == (place != NULL) && !c.held) { c.vol = fmaxf(c.vol, vol * c.t->gain); return; }   /* twice in the same moment is once */
		same++; if (!old || c.age > old->age) old = &c;
	}
	if (same >= k.copies) old->dying = true;
	if (s == S_GLINT) warned = .8f;
	Chan *c = start(pick(sounds[s]), k.bus, k.prio, fminf(vol * (1 - .2f * roll()), 2), clampf(pitch * (1 + (roll() * 2 - 1) * k.vary * .001f), .25f, 3), place, k.range, s);
	if (c && k.bus == B_ARENA && k.vary >= 40) { float r = roll(); c->bright = 1 - .62f * r * r; }      /* no two blows and steps are equally bright, mostly only a little */
}
void play(Snd s, float vol, float pitch) { if (!playOld && s <= S_DRUM) return; LOCK; begin(s, NULL, vol, pitch); UNLOCK; }
void playAt(Snd s, V3 place, float vol, float pitch) { LOCK; begin(s, &place, vol, pitch); UNLOCK; }
void loopAt(int id, Snd s, V3 place, float vol, float pitch) {
	if ((unsigned)s >= S_COUNT) return;
	LOCK; Chan *c = NULL;
	for (Chan &o : chan) if (o.on && !o.dying && o.slot == id && o.id == s && o.fadeTo > 0) c = &o;
	if (!c && !paused) { const Kind &k = kinds[s]; c = start(pick(sounds[s]), k.bus, k.prio, fmaxf(vol, .01f), pitch, &place, k.range, s, .08f); if (c) c->slot = id; }
	if (c) { c->place = place; c->vol = vol * c->t->gain; c->pitch = clampf(pitch, .25f, 3); c->listen = true; }
	UNLOCK;
}
void ears(int n, const V3 *eye, const V3 *right) { LOCK; ear.n = n < 0 ? 0 : n > 2 ? 2 : n; for (int i = 0; i < ear.n; i++) { ear.at[i] = eye[i]; ear.right[i] = right[i]; } UNLOCK; }
static float hushed; void soundHush(float s) { hushed = s; }
void soundSlow(float speed) { slow = clampf(speed, .1f, 1); }

enum { A_BED = 1000, A_HOT, A_TALE, A_LINE };
/* ---------------------------------------------------------------- the announcer */
struct Wait { Line l; s8 prio; float left; bool then; };
static Wait queue[4]; static int queued; static float saidAt[SAY_COUNT], quiet; static bool saying;
static void drop(int i) { for (queued--; i < queued; i++) queue[i] = queue[i + 1]; }
void announce(Line l, int priority, Line then) {
	if (l <= SAY_NONE || l >= SAY_COUNT || !lines[l].n || (hushed > 0 && priority < 3)) return;
#ifdef LL_REC   /* films have an announcer of their own */
	return;
#endif
	LOCK;
	bool busy = saying || queued, again = saidAt[l] > 0 && wallclock - saidAt[l] < (priority <= 0 ? 35 : 10);
	for (int i = 0; i < queued; i++) again |= queue[i].l == l;
	if (!((busy && priority <= 0) || (again && priority < 2))) {
		if (priority >= 3) { queued = 0; for (Chan &c : chan) if (c.on && c.bus == B_SAY) fadeOut(c, .05f); }
		else if (priority == 2) { for (int i = queued - 1; i >= 0; i--) if (queue[i].prio < 2) drop(i); }
		else while (queued && queue[queued - 1].prio == 1 && !queue[queued - 1].then) drop(queued - 1);      /* only the newest of the small ones */
		if (queued < 3) { queue[queued++] = {l, (s8)priority, priority >= 2 ? 4 : 1.5f, false}; if (then > SAY_NONE && then < SAY_COUNT) queue[queued++] = {then, (s8)priority, 9, true}; }
	}
	UNLOCK;
}
bool announcing() { return saying || queued; }
static void announcer() {
	saying = false; for (Chan &c : chan) saying |= c.on && c.bus == B_SAY;
	quiet = saying ? 0 : quiet + TICK;
	for (int i = queued - 1; i >= 0; i--) if (!queue[i].then && (queue[i].left -= TICK) < 0) { if (i + 1 < queued && queue[i + 1].then) drop(i + 1); drop(i); }
	if (saying || !queued || paused || quiet < (queue[0].then ? .02f : .12f)) return;
#ifdef LL_TOUR_SOUND
	SYS_Report("LL says %.1f %s\n", wallclock, lineFile[queue[0].l]);
#endif
	Line l = queue[0].l; drop(0); saidAt[l] = wallclock + .001f; saying = start(pick(lines[l]), B_SAY, 10, .86f, 1, NULL, 99, -1) != NULL;
}

/* ---------------------------------------------------------------- the story */
static Take *tales[4]; static int taleAt;
void storyHush() { LOCK; for (Chan &c : chan) if (c.on && c.id == A_TALE) fadeOut(c, .08f); UNLOCK; }
bool storyTalks() { for (Chan &c : chan) if (c.on && !c.dying && c.fadeTo > 0 && c.id == A_TALE) return true; return false; }
float storyVoice(const char *key) {
	char s[48]; snprintf(s, sizeof s, "snd/story/%s_0.snd", key); if (!assetHas(s)) return 0;
	snprintf(s, sizeof s, "story/%s", key); Set t = load(s); if (!t.n) return 0;
	storyHush(); LOCK; for (Chan &c : chan) if (c.on && c.bus == B_SAY && c.id != A_TALE) fadeOut(c, .1f);
	taleAt = (taleAt + 1) & 3; for (Chan &c : chan) if (tales[taleAt] && c.on && c.t == tales[taleAt]) c.on = false;      /* the one from four lines ago */
	free(tales[taleAt]); tales[taleAt] = t.t; start(t.t, B_SAY, 10, .95f, 1, NULL, 99, A_TALE); UNLOCK; return (float)t.t->n / t.t->rate;
}

/* the same lines, but out of the mouth of somebody in the arena. Nobody cuts off anybody else: only his own mouth has to be free of words */
static Take *said[6]; static int saidNow;
float voiceLine(const char *key, V3 place, int who, float pitch, float vol) {
	char s[48]; snprintf(s, sizeof s, "snd/story/%s_0.snd", key); if (!assetHas(s)) return 0;
	snprintf(s, sizeof s, "story/%s", key); Set t = load(s); if (!t.n) return 0;
	LOCK; if (who >= 0) for (Chan &c : chan) if (c.on && !c.dying && c.bus == B_VOICE && c.who == who) fadeOut(c, .05f);
	saidNow = (saidNow + 1) % 6; for (Chan &c : chan) if (said[saidNow] && c.on && c.t == said[saidNow]) c.on = false;
	free(said[saidNow]); said[saidNow] = t.t; Chan *c = start(t.t, B_VOICE, 9, vol, pitch, &place, 12, A_LINE); if (c) { c->who = who; c->rank = 4; } UNLOCK; return (float)t.t->n / t.t->rate / pitch;
}

/* ---------------------------------------------------------------- voices of the fighters */
void voice(float pitch, Voice kind, const V3 *place, int who, Throat throat, float vol) {
	if ((unsigned)kind >= V_COUNT || (unsigned)throat >= TH_COUNT) return;
	int man = 0, set = MEN - 1 + throat; for (int i = 1; i < MEN; i++) if (fabsf(pitch - setPitch[i]) < fabsf(pitch - setPitch[man])) man = i;
	if (throat == TH_MAN) set = man;
	if (!voices[set][kind].n) {
		if (throat == TH_SKELETON) return;
		if (voices[ANY][kind].n) { set = ANY; pitch *= throat == TH_BRUTE ? .8f : throat == TH_KING ? .9f : 1; } else set = man;
	}
	if (kind == V_ARMLESS && !voices[set][kind].n) kind = V_MY_ARM;
	static float lost = -99;                    /* two who cry out for the same limb shortly after each other sound like an echo: the second only screams */
	if (kind == V_MY_ARM || kind == V_MY_LEG || kind == V_ARMLESS) { if (wallclock - lost < 9 && wallclock >= lost && voices[set][V_SCREAM].n) kind = V_SCREAM; else lost = wallclock; }
	LOCK; bool go = true;
	for (Chan &c : chan) if (c.on && !c.dying && who >= 0 && c.who == who && c.bus == B_VOICE) {
		if (c.rank > voiceRank[kind] || (c.rank == voiceRank[kind] && c.age < .3f)) go = false; else fadeOut(c, .03f);
	}
	if (go) {
		static const u8 loud[6] = {2, 5, 6, 8, 8, 8};
		Chan *c = start(pick(voices[set][kind]), B_VOICE, pain(kind) ? 4 : loud[voiceRank[kind]], .85f * vol, clampf(pitch / setPitch[set], .7f, 1.4f) * (.97f + .06f * roll()), place, 9, -1);
		if (c) { c->who = who; c->rank = voiceRank[kind]; c->pain = pain(kind); }
	}
	UNLOCK;
}
void voiceHush(int who) { LOCK; for (Chan &c : chan) if (c.on && !c.dying && c.who == who && c.bus == B_VOICE) fadeOut(c, .06f); UNLOCK; }
bool voiceBusy(int who) { for (Chan &c : chan) if (c.on && !c.dying && c.fadeTo > 0 && c.who == who && c.bus == B_VOICE) return true; return false; }
void voiceStop(int who, float fade) { LOCK; for (Chan &c : chan) if (c.on && c.who == who && c.bus == B_VOICE) fadeOut(c, fmaxf(fade, TICK)); UNLOCK; }

/* ---------------------------------------------------------------- the air of an arena */
/* echo: length in seconds, size of the room, how dull, how loud; first: the first answer of the walls (ms, loudness).
 * crowd: loudness of the stands. bits: single sounds now and then (snd/amb/<name>_bit_<n>), one every so many seconds */
struct Air { const char *name, *bed; float vol; Snd ground; float secs, size, dull, wet, first, slap, crowd, every, bitVol; };
static const Air airs[] = {
	{"", NULL, 0, S_STEP, 1.1f, .8f, .5f, .16f, 38, .20f, 0, 0, 0},
	{"crowd_small", "amb/crowd_small", .8f, S_STEP, .9f, .7f, .55f, .13f, 47, .22f, .7f, 7, .5f},
	{"crowd_big", "amb/crowd_big", 1, S_STEP, 1.7f, 1, .45f, .17f, 88, .30f, 1, 5, .5f},
	{"wind", "amb/wind", 1.7f, S_STEP, .7f, .8f, .7f, .07f, 110, .10f, 0, 0, 0},
	{"crypt", "amb/crypt", 1.6f, S_STEP_STONE, 2.6f, 1, .35f, .30f, 29, .26f, 0, 6, .8f},
	{"forge", "amb/forge", 1.9f, S_STEP_STONE, 1.2f, .7f, .45f, .20f, 24, .24f, 0, 5, .8f},
	{"snow", "amb/snow", 1.7f, S_STEP_SNOW, .5f, .8f, .8f, .06f, 140, .08f, 0, 0, 0},
	{"forest", "amb/forest", 1.5f, S_STEP_GRASS, .8f, 1, .8f, .08f, 120, .10f, 0, 8, .7f},
	{"hall", "amb/hall", 1.5f, S_STEP_STONE, 1.9f, .9f, .4f, .24f, 34, .26f, .15f, 9, .5f},
	{"camp", "amb/camp", 1.7f, S_STEP_GRASS, .5f, .7f, .8f, .06f, 90, .08f, 0, 7, .6f},
	{"yard", "amb/camp", 1.5f, S_STEP_STONE, .8f, .7f, .6f, .10f, 60, .16f, 0, 9, .5f},
	{"gorge", "amb/wind", 1.6f, S_STEP_STONE, .9f, .9f, .7f, .08f, 130, .12f, 0, 0, 0},
};
static const Air *air = &airs[0]; static float bitIn;

static void bedStart(Set &s, float vol, int id, float in) { Chan *c = start(pick(s), B_AIR, 11, fmaxf(vol, .01f), 1, NULL, 99, id, in); if (c) c->arena = true; }
void ambience(const char *name) {
	const Air *a = &airs[0]; for (const Air &o : airs) if (name && !strcmp(o.name, name)) a = &o;
	if (a == air) return;
	static int turn; turn ^= 1; Set was = beds[turn], bed = a->bed ? load(a->bed) : Set(), some = Set();
	if (a->every > 0) { char s[40]; snprintf(s, sizeof s, "%s_bit", a->bed); some = load(s); }
	LOCK;
	for (Chan &c : chan) if (c.on && (c.id == A_BED || c.id == A_HOT)) { if (c.t >= was.t && c.t < was.t + was.n) c.on = false; else fadeOut(c, 1.2f); }
	Take *old = was.t, *oldBits = bits.t; for (Chan &c : chan) if (c.on && c.t >= oldBits && c.t < oldBits + bits.n) c.on = false;
	beds[turn] = bed; bits = some; air = a; groundStep = a->ground; bitIn = 3;
	if (bed.n) bedStart(beds[turn], a->vol, A_BED, 1.2f);
	if (a->crowd > 0 && hot.n) bedStart(hot, 0, A_HOT, 1.2f);
	UNLOCK;
	free(old); free(oldBits);
}
void soundGround(Snd step) { groundStep = step; }
void crowdLevel(float excite) { crowdTo = clampf(excite, 0, 1); }
static void stands() {
	crowdNow += (crowdTo - crowdNow) * (crowdTo > crowdNow ? .02f : .0035f);
	for (Chan &c : chan) if (c.on && c.fadeTo > 0) {
		if (c.id == A_BED && air->crowd > 0) { c.vol = c.t->gain * air->vol * (.55f + .75f * crowdNow); c.pitch = 1 + .05f * crowdNow; }
		if (c.id == A_HOT) { float h = clampf((crowdNow - .25f) / .75f, 0, 1); c.vol = c.t->gain * air->crowd * h; c.pitch = .97f + .06f * h; }
	}
	if (!bits.n || paused || (bitIn -= TICK * (1 + 1.5f * crowdNow * air->crowd)) > 0) return;
	bitIn = air->every * (.4f + 1.2f * roll()); float a = roll() * 6.2832f, d = 9 + 9 * roll(); V3 p = (ear.n ? ear.at[0] : v3(0, 1.6f, 0)) + v3(sinf(a) * d, 1, cosf(a) * d);
	start(pick(bits), B_AIR, 1, air->bitVol * (.5f + .5f * roll()), .94f + .12f * roll(), &p, 14, -1);
}

/* ---------------------------------------------------------------- the echo: first answer of the walls, then four delays that feed each other; at half the rate */
enum { LINE = 4096 };
static float line[4][LINE], early[LINE], low[4], tail[2]; static int head;
static const int lens[4] = {1187, 1601, 2053, 2503};
static void echo(const s32 *in, float *l, float *r) {
	static float wet, first, slap, fb[4], dull; static int len[4]; static const Air *was;
	if (was != air) { was = air; first = air->first * .001f * OUT / 2; for (int i = 0; i < 4; i++) { len[i] = (int)(lens[i] * air->size); fb[i] = .5f * powf(10, -3 * len[i] / (air->secs * OUT / 2)); } dull = 1 - air->dull; }
	wet += (air->wet - wet) * .02f; slap += (air->slap - slap) * .02f; int f = (int)first; float kd = dull, w = wet, s = slap;
	for (int i = 0; i < SUB; i++) {
		float x = (float)in[i] + 1e-9f, e = early[(head - f) & (LINE - 1)], e2 = early[(head - f * 3 / 2) & (LINE - 1)], d[4];
		early[head] = x;
		for (int k = 0; k < 4; k++) { float y = line[k][(head - len[k]) & (LINE - 1)]; low[k] += (y - low[k]) * kd; d[k] = low[k] * fb[k]; }
		float a = d[0] + d[1], b = d[0] - d[1], c = d[2] + d[3], g = d[2] - d[3]; x = x * .5f + e * .3f;
		line[0][head] = x + a + c; line[1][head] = b + g - x; line[2][head] = x + a - c; line[3][head] = b - g + x;
		float L = (d[0] + d[2]) * 2 * w + e * s, R = (d[1] + d[3]) * 2 * w + e2 * s; head = (head + 1) & (LINE - 1);
		l[i * 2] += (tail[0] + L) * .5f; l[i * 2 + 1] += L; r[i * 2] += (tail[1] + R) * .5f; r[i * 2 + 1] += R; tail[0] = L; tail[1] = R;
	}
}

/* ---------------------------------------------------------------- mixing */
static s32 mixL[BLOCK], mixR[BLOCK], mixE[SUB]; static float outL[BLOCK], outR[BLOCK]; static s16 raw[BLOCK * 4 + 8];
static float dullness(float hz) { return 1 - expf(-6.2832f * hz / OUT); }
/* where it is heard: loudness left and right, how dull, how much echo */
static void aim(Chan &c, float &l, float &r, float &hz, float &wet) {
	l = r = .78f; hz = 20000; wet = c.bus == B_MENU ? 0 : c.bus == B_SAY ? .8f : c.bus == B_AIR ? .15f : .35f; float g = 1;
	if (c.there && ear.n) {
		float best = -1;
		for (int i = 0; i < ear.n; i++) {
			V3 d = c.place - ear.at[i]; float m = len(d), v = c.range / (c.range + fmaxf(0, m - 1.5f)); if (v <= best) continue;
			best = v; float side = m > .3f ? dot(d, ear.right[i]) / m * clampf(m / 2.5f, 0, 1) : 0; if (ear.n == 2) side = side * .45f + (i ? .4f : -.4f);
			float a = (side * .8f + 1) * .7854f; l = cosf(a) * 1.1f; r = sinf(a) * 1.1f; hz = 22000 * c.range / (c.range + fmaxf(0, m - 3) * 1.6f); wet = clampf(.2f + m * .05f, 0, 1);
		}
		g = best;
	}
	g *= c.vol * c.fade * soundSet.all * (c.bus == B_AIR ? soundSet.ambience * duck : c.bus == B_VOICE || c.bus == B_SAY ? soundSet.voices : soundSet.effects * (.65f + .35f * duck));
	if (c.held) g *= pauseNow; if (c.pain) g *= moans; if (c.bright < 1) hz *= c.bright;
	if (c.arena) { if (slowNow < .995f && !paused) { g *= .8f + .2f * slowNow; hz = fminf(hz, 700 * powf(28, clampf(slowNow * 1.15f, 0, 1))); } }
	l *= g; r *= g; c.heard = fmaxf(l, r);
}
/* the next n samples of a voice as they are in the file, behind the last one of the block before */
static int unpack(Chan &c, s16 *o, int n) {
	const Take &t = *c.t; int done = 0;
	while (done < n) {
		int k = t.n - c.at; if (k <= 0) { if (!t.loop) break; rewind(c); k = t.n; }
		if (k > n - done) k = n - done;
		if (t.kind) {
			const u8 *p = t.p + 4 + (c.at >> 1); s32 v = c.pred, i = c.index; bool high = c.at & 1;
			for (int j = 0; j < k; j++) {
				int b = high ? *p++ >> 4 : *p & 15; high = !high; s32 d = change[i][b]; v += d >> 8; i = d & 255;
				if (v != (s16)v) v = v < 0 ? -32768 : 32767;
				o[done + j] = v;
			}
			c.pred = v; c.index = i;
		} else { const u8 *p = t.p + c.at * 2; for (int j = 0; j < k; j++, p += 2) o[done + j] = be16(p); }
		c.at += k; done += k;
	}
	return done;
}
static void mix(Chan &c) {
	if (c.held && pauseNow < .01f) return;
	if (c.slot >= 0) { if (c.listen) { c.listen = false; c.age = 0; } else if (c.age > .25f) fadeOut(c, .1f); }
	if (c.fade != c.fadeTo) { c.fade += c.fade < c.fadeTo ? c.fadeBy : -c.fadeBy; if (fabsf(c.fade - c.fadeTo) <= c.fadeBy) c.fade = c.fadeTo; if (c.fade <= 0) c.dying = true; }
	float l, r, hz, wet; aim(c, l, r, hz, wet); if (c.dying) l = r = 0;
	float pitch = c.pitch * (c.arena && slowNow < .995f ? .45f + .55f * sqrtf(slowNow) : 1);
	c.step = (u32)(clampf(pitch * c.t->rate / OUT, .05f, 3.9f) * 65536);
	/* loudness: 12 bits after the point, and 12 more for gliding */
	s32 tl = (s32)(fminf(l, 4) * 16777216), tr = (s32)(fminf(r, 4) * 16777216), tv = (s32)(fminf((l + r) * .5f * wet, 4) * 16777216); s32 k = (s32)(dullness(hz) * 32768);
	if (c.fresh) { s16 a[2] = {}; unpack(c, a, 2); c.last = a[0]; c.next = a[1]; c.gl = tl; c.gr = tr; c.gv = tv; c.k = k; c.fresh = false; }
	s32 gl = c.gl, gr = c.gr, gv = c.gv, dl = (tl - gl) / BLOCK, dr = (tr - gr) / BLOCK, dv = (tv - gv) / SUB; c.k += (k - c.k) / 4; k = c.k;
	u32 f = c.frac, st = c.step; int need = (f + st * BLOCK) >> 16, got;
	raw[0] = c.last; raw[1] = c.next; got = unpack(c, raw + 2, need); bool over = got < need; if (over) memset(raw + 2 + got, 0, (need - got) * 2);
	const s16 *p = raw;
	if (k > 29000) {                             /* near: no filter */
		for (int i = 0; i < BLOCK; i += 2) {
			int a = p[0], v = a + (((p[1] - a) * (s32)(f >> 1)) >> 15); mixL[i] += (v * (gl >> 12)) >> 6; mixR[i] += (v * (gr >> 12)) >> 6; gl += dl; gr += dr; f += st; p += f >> 16; f &= 65535;
			a = p[0]; int w = a + (((p[1] - a) * (s32)(f >> 1)) >> 15); mixL[i + 1] += (w * (gl >> 12)) >> 6; mixR[i + 1] += (w * (gr >> 12)) >> 6; gl += dl; gr += dr; f += st; p += f >> 16; f &= 65535;
			mixE[i >> 1] += ((v + w) >> 1) * (gv >> 12) >> 12; gv += dv;
		}
	} else {
		s32 y1 = c.y1, y2 = c.y2;
		for (int i = 0; i < BLOCK; i += 2) {
			int a = p[0], v = a + (((p[1] - a) * (s32)(f >> 1)) >> 15); y1 += ((v - y1) * k) >> 15; y2 += ((y1 - y2) * k) >> 15;
			mixL[i] += (y2 * (gl >> 12)) >> 6; mixR[i] += (y2 * (gr >> 12)) >> 6; gl += dl; gr += dr; f += st; p += f >> 16; f &= 65535; v = y2;
			a = p[0]; int w = a + (((p[1] - a) * (s32)(f >> 1)) >> 15); y1 += ((w - y1) * k) >> 15; y2 += ((y1 - y2) * k) >> 15;
			mixL[i + 1] += (y2 * (gl >> 12)) >> 6; mixR[i + 1] += (y2 * (gr >> 12)) >> 6; gl += dl; gr += dr; f += st; p += f >> 16; f &= 65535;
			mixE[i >> 1] += ((v + y2) >> 1) * (gv >> 12) >> 12; gv += dv;
		}
		c.y1 = y1; c.y2 = y2;
	}
	c.last = raw[need]; c.next = raw[need + 1]; c.frac = f; c.gl = tl; c.gr = tr; c.gv = tv; c.age += TICK;
	if (c.dying || over) c.on = false;
}
static int heardVoices;
#ifdef LL_TOUR_SOUND   /* tests on a PC (tools/sim/loud.sh): what each bus and each sound adds, and how much the limiter takes away */
s32 busL[6][BLOCK], busR[6][BLOCK]; float soundGain = 1; struct IdLevel { int n; float sum, top; } idLevel[S_COUNT + 2]; static struct { u8 *p; const Take *t; float most; int id; } live[CHANS];
static void tally(int i, const Chan &c, const s32 *l, const s32 *r, bool fresh) {
	float e = 0; for (int k = 0; k < BLOCK; k++) { s32 a = mixL[k] - l[k], b = mixR[k] - r[k]; busL[c.bus][k] += a; busR[c.bus][k] += b; e += (float)a * a + (float)b * b; } const float rms = sqrtf(e / (2 * BLOCK)) / (64 * 32768.f);
	auto &q = live[i]; if (fresh) { if (q.t) { IdLevel &o = idLevel[q.id]; o.n++; o.sum += q.most; o.top = fmaxf(o.top, q.most); } q.t = c.t; q.most = 0; q.id = c.bus == B_SAY ? S_COUNT : c.bus == B_VOICE && c.id < 0 ? S_COUNT + 1 : c.id >= 0 && c.id < S_COUNT ? c.id : 0; if (c.id >= A_BED || (c.id < 0 && c.bus == B_AIR)) q.t = NULL; }
	q.most = fmaxf(q.most, rms);
}
const char *soundName(int i) { return i == S_COUNT ? "(announcer)" : i > S_COUNT ? "(fighters)" : kinds[i].file; }
#endif
/* one block of 5 ms, left and right in turns */
void soundRender(s16 *o, bool rightFirst) {
	static float gain = 1; wallclock += TICK;
	memset(mixL, 0, sizeof mixL); memset(mixR, 0, sizeof mixR); memset(mixE, 0, sizeof mixE); memset(outL, 0, sizeof outL); memset(outR, 0, sizeof outR);
	slowNow += clampf(slow - slowNow, -TICK / .10f, TICK / .16f); pauseNow = clampf(pauseNow + (paused ? -TICK : TICK) / .08f, 0, 1);
	if (hushed > 0) hushed -= TICK; duck += ((hushed > 0 ? .06f : saying ? .42f : 1) - duck) * (hushed > 0 ? .10f : .03f); if (warned > 0) warned -= TICK; moans += ((warned > 0 ? .3f : saying ? .6f : 1) - moans) * (warned > 0 ? .12f : .02f);
	if (!paused && pauseNow >= 1) for (Chan &c : chan) c.held = false;
	announcer(); stands(); heardVoices = 0;
#ifdef LL_TOUR_SOUND
	memset(busL, 0, sizeof busL); memset(busR, 0, sizeof busR); s32 hadL[BLOCK], hadR[BLOCK];
	for (Chan &c : chan) if (c.on) { const bool fresh = c.fresh; memcpy(hadL, mixL, sizeof mixL); memcpy(hadR, mixR, sizeof mixR); mix(c); tally(&c - chan, c, hadL, hadR, fresh); heardVoices++; }
#else
	for (Chan &c : chan) if (c.on) { mix(c); heardVoices++; }
#endif
	echo(mixE, outL, outR);
	float top = 0; for (int i = 0; i < BLOCK; i++) { outL[i] = outL[i] * 64 + (float)mixL[i]; outR[i] = outR[i] * 64 + (float)mixR[i]; top = fmaxf(top, fmaxf(fabsf(outL[i]), fabsf(outR[i]))); }
	/* the limiter: turns the block down before anything can clip and lets go slowly; what is still over in the first millisecond is rounded off */
	const float LIMIT = .92f, UNIT = 1 / (64 * 32768.f); top *= UNIT;
	float want = top > LIMIT ? LIMIT / top : 1, g = gain, to = want < g ? want : g + (want - g) * .012f; int over = want < g ? 48 : BLOCK; float d = (to - g) / over; gain = to;
#ifdef LL_TOUR_SOUND
	soundGain = to;
#endif
	for (int i = 0; i < BLOCK; i++) {
		if (i < over) g += d;
		float v[2] = {outL[i] * g * UNIT, outR[i] * g * UNIT};
		for (int k = 0; k < 2; k++) {
			float a = fabsf(v[k]); if (a > LIMIT) { a = (a - LIMIT) * (1 / (1 - LIMIT)); a = LIMIT + (1 - LIMIT) * a / (1 + a); v[k] = v[k] < 0 ? -a : a; }
			o[i * 2 + (k ^ rightFirst)] = (s16)(v[k] * 32767);
		}
	}
}

/* ---------------------------------------------------------------- pause and stop */
void soundPause(bool on) { LOCK; if (on && !paused) for (Chan &c : chan) if (c.on && c.bus != B_MENU) { c.held = true; if (c.bus == B_SAY) fadeOut(c, .08f); } paused = on; UNLOCK; }
void soundStop() { LOCK; for (Chan &c : chan) if (c.on && c.bus != B_MENU && (c.id < A_BED || c.id == A_TALE)) { if (c.held && paused) c.on = false; else fadeOut(c, c.bus == B_VOICE ? .06f : .25f); } queued = 0; warned = 0; crowdTo = 0; slow = 1; UNLOCK; }

/* ---------------------------------------------------------------- start */
static void loadAll() {
	tables();
	for (int i = 0; i < S_COUNT; i++) if (i != S_CROWD) sounds[i] = load(kinds[i].file);
	char s[64]; for (int i = 1; i < SAY_COUNT; i++) { snprintf(s, sizeof s, "say/%s", lineFile[i]); lines[i] = load(s); }
	for (int i = 0; i < SETS; i++) for (int k = 0; k < V_COUNT; k++) { snprintf(s, sizeof s, "voice/%s_%s", setFile[i], voiceFile[k]); voices[i][k] = load(s); }
	hot = load("amb/crowd_hot");
	for (Set &o : sounds) if (!o.n) for (int i = 0; i < S_COUNT; i++) if (&o == &sounds[i] && i != S_CROWD) SYS_Report("LL sound missing: %s\n", kinds[i].file);
}
#ifdef GEKKO
/* four blocks go round: one plays, one is set as the next, one or two are ready or being mixed */
static s16 ring[4][BLOCK * 2] __attribute__((aligned(32))), silence[BLOCK * 2] __attribute__((aligned(32)));
static volatile int ready, out, late; static int in; static sem_t wake; static lwp_t mixer; static u8 stack[16384] __attribute__((aligned(32)));
static volatile u32 worked, blocks, longest;
static void nextBlock() {                        /* the DMA has begun with the block set before: give it the one after */
	if (ready > 0) { AUDIO_InitDMA((u32)ring[out], sizeof ring[0]); out = (out + 1) & 3; ready = ready - 1; }
	else { AUDIO_InitDMA((u32)silence, sizeof silence); late = late + 1; }
	LWP_SemPost(wake);
}
static void *mixerRun(void *) {
	for (;;) {
		LWP_SemWait(wake);
		while (ready < 1) {
			u64 t = gettime(); soundRender(ring[in], true); DCFlushRange(ring[in], sizeof ring[0]); in = (in + 1) & 3;
			{ LOCK; ready = ready + 1; UNLOCK; }
			u32 us = (u32)ticks_to_microsecs(gettime() - t); worked = worked + us; blocks = blocks + 1; if (us > longest) longest = us;
#ifdef LL_PROF
			static int most; if (heardVoices > most) most = heardVoices;
			if (blocks >= 2000) { SYS_Report("LL mixer: %u us of each 5000, at most %u, %d voices, %d late\n", worked / blocks, longest, most, late); worked = blocks = longest = 0; most = 0; }
#endif
		}
	}
	return NULL;
}
void soundInit() {
	u64 t = gettime(); loadAll(); dice = (u32)t | 1;
	SYS_Report("LL %d sounds, %d KB, ready in %u ms\n", files, bytes / 1024, (u32)ticks_to_millisecs(gettime() - t));
	LWP_SemInit(&wake, 0, 8); LWP_CreateThread(&mixer, mixerRun, NULL, stack, sizeof stack, 110);
	AUDIO_Init(NULL); AUDIO_SetDSPSampleRate(OUT == 48000 ? AI_SAMPLERATE_48KHZ : AI_SAMPLERATE_32KHZ);
	memset(silence, 0, sizeof silence); DCFlushRange(silence, sizeof silence);
	AUDIO_RegisterDMACallback(nextBlock); AUDIO_InitDMA((u32)silence, sizeof silence); AUDIO_StartDMA(); LWP_SemPost(wake);
	atexit([] { AUDIO_StopDMA(); AUDIO_RegisterDMACallback(NULL); });
}
/* The speaker in the remote takes 6000 samples a second of its own kind of adpcm, 20 bytes at a time, over the same radio that brings the
 * tracking: 150 packets a second while it sounds. Never tried with the real remotes, therefore off unless soundSet.remote is set. */
void playRemote(int pad, Snd s, float vol) {
	static u8 on; if (pad < 0 || pad > 3 || (unsigned)s >= S_COUNT) return;
	if (!soundSet.remote) { if (on >> pad & 1) { WPAD_ControlSpeaker(pad, 0); on &= ~(1 << pad); } return; }
	if (!(on >> pad & 1)) { WPAD_ControlSpeaker(pad, 1); on |= 1 << pad; }
	if (WPAD_IsSpeakerEnabled(pad) != WPAD_ERR_NONE || vol < .1f || !sounds[s].n) return;
	static struct { u8 *p; int n; } made[S_COUNT]; auto &m = made[s];
	if (!m.p) {
		const Take &t = sounds[s].t[0]; int n = (int)fminf(t.n * 6000.f / t.rate, 3000) / 40 * 40, src = (int)(n * (float)t.rate / 6000) + 4; if (n < 40) return;
		s16 *a = (s16 *)calloc(src + 8, 2), *b = (s16 *)calloc(n + 2, 2); Chan c = {}; c.t = &t; rewind(c); unpack(c, a, src < (int)t.n ? src : t.n);
		for (int i = 0; i < n; i++) { int x = i * t.rate / 6000, w = t.rate / 6000 + 1, sum = 0; for (int k = 0; k < w && x + k < src; k++) sum += a[x + k]; b[i] = sum / w; }
		m.n = n / 2; m.p = (u8 *)memalign(32, (m.n + 63) & ~31); WPADEncStatus st = {}; WPAD_EncodeData(&st, WPAD_ENC_FIRST, b, n, m.p); free(a); free(b);
	}
	WPAD_SendStreamData(pad, m.p, m.n);
}
#else
void soundInit() { loadAll(); }
void playRemote(int, Snd, float) {}
#endif
