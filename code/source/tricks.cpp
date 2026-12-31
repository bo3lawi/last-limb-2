/* What enemies can do besides striking with what they hold: shouting, signs on the ground, bones that come together again,
 * grabbing, stealing, throwing each other. The special brains that use it are in foes.cpp and bosses.cpp. See mind.h */
#include "rules.h"
#include "kin.h"
#include "fx.h"
#include <string.h>

static const V3 UP = {0, 1, 0};
static const Foe &kindOf(const Fighter &A) { static const Foe none; return A.type ? *A.type : none; }

/* ------------------------------------------------------------------ voices */
Shout shouts[MAXF];
float pitchOf(const Fighter &f) {
	if (f.type && f.type->pitch > 0) return f.type->pitch;
	if (int t = throatOf(f); t == TH_WOMAN) return 1.25f; else if (t != TH_MAN) return clampf(1.12f / f.c.size, .85f, 1.15f);
	u32 h = (u32)(f.id * 2654435761u) ^ (u32)((f.type ? f.type->name[0] * 31 + f.type->name[1] : 7) * 40503u); return clampf((.86f + .34f * ((h >> 8 & 255) / 255.f)) / (.5f + .5f * f.c.size), .7f, 1.25f);
}
int throatOf(const Fighter &f) { if (int t = kindOf(f).throat; t > 1) return t - 1; return f.c.set == SET_SKELETON ? TH_SKELETON : f.c.set == SET_BRUTE ? TH_BRUTE : kindOf(f).tribe == TR_FOOL ? TH_JESTER : f.c.set == SET_WOMAN ? TH_WOMAN : TH_MAN; }
static float hush;                                   /* until this clock everybody else keeps quiet */
void shout(const Fighter &f, const char *text, float t, int v) {
	shouts[f.id] = {text, t}; hush = game.clock + .9f; minds[f.id].talk = 3.5f + 3 * rnd(); event(E_SHOUT, f.id, f.target, f.pos + v3(0, 1.75f * f.c.size, 0), 0, v == -2);
	if (v != -2) voice(pitchOf(f), v < 0 ? V_TAUNT : (Voice)v, f.pos + v3(0, 1.6f * f.c.size, 0), f.id, (Throat)throatOf(f));
}
/* who: 0 young man, 1 old man, 2 rough man, 3 woman, 4 the one voice of his kind. The key is the recording, snd/story/<key>: what stands over the head is what is heard */
struct Say { s8 who; const char *key, *text; };
#define L(...) {__VA_ARGS__}
static const Say lines[TR_NONE][SHOUTS][8] = {
	{ /* village */
		L({2, "t001", "That's him!"}, {0, "t002", "For my goat!"}, {0, "t003", "I brought a stick!"}, {0, "t004", "Mother said no. I came!"}, {2, "t005", "Get him, lads!"}, {3, "t006", "Somebody hold my basket!"}, {1, "t007", "Mind the turnips!"}), L({2, "t008", "You owe me money!"}, {0, "t009", "My gran hits harder!"}, {2, "t010", "Come on then!"}, {0, "t011", "I was braver at home!"}, {3, "t012", "I've got bread in the oven!"}, {1, "t013", "I've had worse from geese!"}), L({3, "t014", "Have this!"}, {0, "t015", "Now me!"}, {2, "t016", "Oi!"}, {1, "t017", "Take that!"}),
		L({1, "t018", "Behind you!"}, {0, "t019", "Boo!"}, {3, "t020", "Over here!"}), L({1, "t021", "Not my hip!"}, {2, "t022", "That's my good shirt!"}, {3, "t023", "No more!"}, {0, "t024", "Ow! Why?"}), L({1, "t025", "Help me!"}, {2, "t026", "No! No! No!"}, {0, "t027", "I want my mother!"}, {3, "t028", "Help! Somebody!"}),
		L({0, "t029", "No! Not him!"}, {1, "t030", "Oh no... no..."}, {3, "t031", "They got him!"}, {2, "t032", "Is that his head?"}), L({1, "t033", "Home! Home!"}, {2, "t034", "I'm not paid for this!"}, {0, "t035", "Mummy!"}, {3, "t036", "I'm off!"}), L({2, "t037", "Please! I have goats!"}, {1, "t038", "Mercy!"}, {0, "t039", "I was just passing!"}, {3, "t040", "Please! I've got children!"}),
		L({0, "t041", "We did it? We did it!"}, {1, "t042", "Is he dead?"}, {2, "t043", "Drinks!"}, {3, "t044", "Serves you right!"}), L({0, "t045", "Catch!"}, {2, "t046", "Mind your head!"}, {3, "t047", "Duck!"}), L({1, "t048", "Ooh, a proper one!"}, {2, "t049", "Mine now!"}, {3, "t050", "That'll do nicely!"})},
	{ /* bandits */
		L({2, "t051", "Your purse, please!"}, {2, "t052", "Fresh meat!"}, {2, "t053", "Round him, lads!"}, {3, "t054", "Lost, are we?"}, {0, "t055", "Dibs on the shoes!"}), L({3, "t056", "Nice boots. I want them."}, {2, "t057", "We split the gold. And you."}, {2, "t058", "Don't run. It's no fun."}, {0, "t059", "You don't look rich!"}), L({2, "t060", "Now!"}, {3, "t061", "Hold still!"}, {0, "t062", "Give!"}),
		L({0, "t063", "Look behind you!"}, {3, "t064", "Too slow!"}, {2, "t065", "Surprise!"}), L({2, "t066", "You'll pay!"}, {3, "t067", "You'll pay for that!"}, {0, "t068", "That's coming off your bill!"}), L({2, "t069", "Help me, you dogs!"}, {3, "t070", "Get him off me!"}),
		L({2, "t071", "More gold for me!"}, {0, "t072", "He cheated anyway!"}, {3, "t073", "Take his boots!"}), L({2, "t074", "Every man for himself!"}, {3, "t075", "Run!"}, {0, "t076", "Not worth it!"}), L({2, "t077", "Take my share!"}, {0, "t078", "I have a family! Somewhere!"}, {3, "t079", "Wait! I can pay!"}),
		L({2, "t080", "Check his pockets!"}, {3, "t081", "I want the boots!"}), L({2, "t082", "A present!"}, {3, "t083", "Here, hold this!"}), L({0, "t084", "Finders keepers!"}, {3, "t085", "Shiny!"})},
	{ /* army */
		L({1, "t086", "Form up!"}, {2, "t087", "Shields! Forward!"}, {1, "t088", "There! By the book!"}, {0, "t089", "Is this the right arena?"}), L({1, "t090", "Hold the line!"}, {2, "t091", "Stand still, citizen!"}, {0, "t092", "I get paid by the hour!"}), L({2, "t093", "Strike!"}, {1, "t094", "Thrust!"}, {2, "t095", "Hah!"}),
		L({2, "t096", "Flank him!"}, {0, "t097", "He's open!"}, {1, "t098", "From the side!"}), L({0, "t099", "I'm hit!"}, {1, "t100", "Steady!"}, {2, "t101", "Just a dent!"}), L({2, "t102", "Man down!"}, {0, "t103", "Surgeon!"}),
		L({1, "t104", "Close the gap!"}, {2, "t105", "Avenge the corporal!"}, {0, "t106", "Who has his ration?"}), L({2, "t107", "Fall back!"}, {1, "t108", "Tactical retreat!"}, {0, "t109", "New plan!"}), L({1, "t110", "I surrender!"}, {0, "t111", "I know the password!"}),
		L({1, "t112", "Victory! Write it down!"}, {2, "t113", "At ease!"}), L({2, "t114", "Loose!"}, {0, "t115", "Incoming!"}), L({2, "t116", "Army property!"}, {0, "t117", "Signed for!"})},
	{ /* arena */
		L({2, "t118", "Welcome to my house!"}, {2, "t119", "They came to see you die!"}, {3, "t120", "Smile! They're watching!"}), L({3, "t121", "Dance for them!"}, {2, "t122", "Is that all?"}, {0, "t123", "I can't hear them!"}), L({0, "t124", "Watch this!"}, {2, "t125", "For the crowd!"}, {3, "t126", "Next trick!"}),
		L({2, "t127", "Eyes back here!"}, {3, "t128", "The other side!"}), L({2, "t129", "Good hit!"}, {3, "t130", "Not the face!"}), L({2, "t131", "No! Not like this!"}, {3, "t132", "Finish it!"}),
		L({2, "t133", "He was slow!"}, {1, "t134", "He always dropped his guard!"}, {3, "t135", "Next!"}), L({2, "t136", "I need a moment!"}, {3, "t137", "Water!"}), L({0, "t138", "Thumbs up? Please?"}, {2, "t139", "Mercy! I have fans!"}),
		L({2, "t140", "Cheer for me!"}, {3, "t141", "Who wants a finger?"}), L({2, "t142", "Fetch!"}, {3, "t143", "Head up!"}), L({2, "t144", "Better!"}, {3, "t145", "This will do!"})},
	{ /* court */
		L({1, "t146", "You are not on the list."}, {1, "t147", "The king sends regrets."}, {3, "t148", "Do wipe your feet."}), L({3, "t149", "How very common."}, {1, "t150", "Is that a sword? How sweet."}, {1, "t151", "Stand up straight."}), L({1, "t152", "Allow me."}, {0, "t153", "En garde!"}, {1, "t154", "If I may!"}),
		L({3, "t155", "Manners! Turn round!"}, {1, "t156", "Pardon me!"}), L({3, "t157", "How rude!"}, {1, "t158", "I am bleeding!"}), L({1, "t159", "Guards! Help me!"}),
		L({3, "t160", "He'll be missed at dinner."}, {1, "t161", "He never folded his napkin."}), L({1, "t162", "I have an appointment!"}, {0, "t163", "Excuse me!"}), L({1, "t164", "I can offer you a title!"}, {0, "t165", "Spare me! I'm rich!"}),
		L({3, "t166", "Somebody clean this up."}, {1, "t167", "Bow!"}), L({1, "t168", "Special delivery!"}, {0, "t169", "Catch, peasant!"}), L({0, "t170", "Borrowed!"}, {1, "t171", "Acceptable."})},
	{ /* the dead */
		L({4, "t172", "Cold... so cold..."}, {4, "t173", "Join us..."}, {4, "t174", "New bones..."}), L({4, "t175", "Rattle, rattle."}, {4, "t176", "We have time."}, {4, "t177", "You look warm..."}), L({4, "t178", "Closer..."}, {4, "t179", "Yes... still..."}),
		L({4, "t180", "At... your back..."}, {4, "t181", "Turn... round..."}), L({4, "t182", "Tickles."}, {4, "t183", "Felt... nothing..."}), L({4, "t184", "I had two..."}, {4, "t185", "Not again..."}),
		L({4, "t186", "He'll be back."}, {4, "t187", "Again... already?"}), L({4, "t188", "Later..."}), L({4, "t189", "Bury me..."}),
		L({4, "t190", "One... of us..."}, {4, "t191", "Welcome..."}), L({4, "t192", "Catch... it..."}), L({4, "t193", "Mine... once..."}, {4, "t194", "I know this one..."})},
	{ /* brutes */
		L({4, "t195", "SMASH!"}, {4, "t196", "HUNGRY!"}, {4, "t197", "ME FIRST!"}), L({4, "t198", "YOU SMALL!"}, {4, "t199", "YOU BREAK EASY!"}, {4, "t200", "HOLD STILL, SNACK!"}), L({4, "t201", "SQUASH!"}, {4, "t202", "DOWN!"}),
		L({4, "t203", "HERE!"}, {4, "t204", "TURN ROUND, SNACK!"}), L({4, "t205", "OW!"}, {4, "t206", "THAT HURT!"}), L({4, "t207", "HURTS! HURTS!"}),
		L({4, "t208", "OOPS!"}, {4, "t209", "HE TASTY?"}), L({4, "t210", "NO MORE FIGHT!"}), L({4, "t211", "SORRY!"}),
		L({4, "t212", "BORING NOW!"}, {4, "t213", "AGAIN! AGAIN!"}), L({4, "t214", "FLY!"}), L({4, "t215", "PRETTY!"})},
	{ /* fools */
		L({4, "t216", "Surprise, surprise!"}, {4, "t217", "Knock knock!"}, {4, "t218", "Tickets, please!"}), L({4, "t219", "Ding ding!"}, {4, "t220", "Why so serious a face?"}, {4, "t221", "I practised this!"}), L({4, "t222", "Ta-da!"}, {4, "t223", "Pick a card!"}, {4, "t224", "Boing!"}),
		L({4, "t225", "He's behind you!"}, {4, "t226", "Peekaboo!"}), L({4, "t227", "Encore!"}, {4, "t228", "Tough crowd!"}), L({4, "t229", "You're quite disarming!"}, {4, "t230", "Look, no hands!"}),
		L({4, "t231", "And the crowd goes mild!"}, {4, "t232", "He never got the joke!"}), L({4, "t233", "Exit, stage left!"}), L({4, "t234", "I'm only the warm-up!"}),
		L({4, "t235", "Thank you! Good night!"}), L({4, "t236", "Catch, catch!"}, {4, "t237", "It's a gift!"}), L({4, "t238", "Oh, a prop!"})},
};
#undef L
static u16 heardAt[TR_NONE][SHOUTS][8], heardN;
/* the one that fits his voice and was not heard for the longest time; a man takes the line of another man before he says his own again */
static const Say *lineFor(const Fighter &f, int tr, int what) {
	const Kin *k = kinOf(f.id); const int own = k ? k->voice - KV_MAN1 : throatOf(f) == TH_WOMAN ? 3 : (f.id * 7 + bodies[f.c.body[PELVIS] < 0 ? 0 : f.c.body[PELVIS]].serial) % 3; int best = -1; float most = 0;
	for (int i = 0; i < 8 && lines[tr][what][i].text; i++) {
		const int w = lines[tr][what][i].who; if (w < 4 && (w == 3) != (own == 3)) continue; const u16 h = heardAt[tr][what][i];
		const float q = (h ? fminf((u16)(heardN - h), 60) : 60) + (w == own ? 25 : 0) + 20 * rnd(); if (q > most) { most = q; best = i; }
	}
	if (best < 0) return NULL; if (!++heardN) heardN = 1; heardAt[tr][what][best] = heardN; return &lines[tr][what][best];
}
bool shoutAt(const Fighter &f, int what, float chance) {
	const Mind &m = minds[f.id]; const int tr = kindOf(f).tribe; if (f.player || tr >= TR_NONE || f.state != ALIVE || game.mode != G_OPEN || kinQuiet()) return false;
	const bool dead = tr == TR_DEAD, fool = tr == TR_FOOL, hurt = what == SH_LIMB;
	if (f.arms + f.legs < 4 && !dead && !fool && !hurt && what != SH_BEG && what != SH_FLEE) return false;      /* whoever has lost a limb screams (audio.cpp) and has no words left */
	chance *= hurt && !dead ? fool ? .55f : .14f : what == SH_TAUNT ? .7f : 1;
	const bool strong = what == SH_LIMB || what == SH_BEG || what == SH_FLEE; if ((!strong && m.talk > 0) || (game.clock < hush && hush < game.clock + 5) || rnd() >= chance) return false;
	const Say *l = lineFor(f, tr, what); if (!l) return false;
	static const s8 with[SHOUTS] = {-1, -1, V_EFFORT_BIG, -1, V_HIT, V_MY_ARM, -1, V_PLEASE, V_MERCY, V_LAUGH, V_EFFORT, -1}; int v = with[what]; if (hurt && f.legs < 2) v = V_MY_LEG;
	const char *text = l->text, *key = l->key; if (hurt && !dead && !fool) { if (rand() % 2 && tr != TR_BEAST) { text = f.legs < 2 ? "My leg!" : "Not my arm!"; key = NULL; } }
	const float t = what == SH_TURN || what == SH_HURT ? 1.1f : 1.7f, s = key ? voiceLine(key, f.pos + v3(0, 1.6f * f.c.size, 0), f.id, .97f + .06f * (f.id * 5 % 7) / 6.f) : 0;
	shout(f, text, fmaxf(t, s + .2f), s > 0 ? -2 : v); return true;
}

/* ------------------------------------------------------------------ without the weapon */
bool foeTouch(Fighter &A, Fighter &D, float reach) {
	if (D.state != ALIVE || D.safe > 0 || D.busy > 0 || D.fallen > 0 || A.state != ALIVE) return false;
	V3 d = D.pos - A.pos; d.y = 0; if (len(d) > reach * (.4f + .6f * A.c.size) || aside(A, D.pos) > .5f) return false;
	if (D.dodge > 0) { if (D.player && !D.perfect) perfectDodge(D, A.id); return false; }
	d = norm(d); V3 at = D.pos + v3(0, 1.25f, 0) - d * .25f;
	if (human(D) && dot(facing(D), d) < -.4f && shieldAt(D, at)) {
		event(E_SHIELD, A.id, D.id, at, 7, 0, d); play(S_BONK, .9f, .7f); say(D, "BLOCKED", SAY_GOOD); D.stamina = fmaxf(.05f, D.stamina - .10f); pushBack(D, d * 2.5f); stagger(A, .7f); buzz(D, .15f); return false;
	}
	return true;
}
void foeHit(Fighter &A, Fighter &D, float blood, float push, bool knock, const char *what) {
	V3 d = D.pos - A.pos; d.y = 0; d = norm(d); V3 at = D.pos + v3(0, 1.3f, 0) - d * .15f; event(E_HIT, A.id, D.id, at, 8, CHEST, d); minds[A.id].news |= NW_HIT;
	wound(D, blood * A.might, A.id, K_BY_CRUSH); jolt(D, 1.1f); buzz(D, .25f); play(S_THUD, 1, .8f); game.hitstop = .05f; if (what) say(D, what, SAY_BAD); if (D.state != ALIVE) return;
	wobble(D.c, HEAD, at + v3(0, .3f, 0), d * 6); if (knock) knockDown(D, d * push + v3(0, .5f, 0), 1, A.id); else { pushBack(D, d * push); stagger(D, .5f); }
}

/* ------------------------------------------------------------------ signs on the ground */
static struct Omen { bool on; u8 kind; V3 at; float r, wait, all, stay, bite, power; s8 by; } omens[26];
static const struct { s8 kind; Col col; V3 light; float stay; } omenKinds[OM_KINDS] = {
	{P_BOLT, {170, 180, 255, 255}, {.6f, .7f, 1.8f}, 0}, {P_FIRE, {255, 130, 40, 255}, {1.6f, .7f, .2f}, 3.2f}, {P_FROST, {130, 200, 255, 255}, {.3f, .7f, 1.5f}, 0}, {P_POISON, {130, 230, 60, 255}, {.4f, 1.1f, .2f}, 4}, {P_BONE, {230, 214, 180, 255}, {.8f, .3f, .9f}, 0},
	{P_STONE, {255, 176, 96, 255}, {1.2f, .6f, .2f}, 0}, {P_SPARK, {255, 236, 170, 255}, {1.4f, 1.2f, .6f}, 0}};
int omenAt(V3 p, V3 &away) { for (int i = 0; i < 26; i++) { const Omen &o = omens[i]; V3 d = p - o.at; d.y = 0; if (o.on && o.wait > -o.stay && len(d) < o.r + .35f) { away = len(d) > .05f ? norm(d) : v3(1, 0, 0); return i; } } return -1; }
void omensClear() { for (auto &o : omens) o.on = false; }
void omen(int kind, V3 at, float r, float wait, int by, float power) {
	Omen *o = &omens[0]; for (auto &q : omens) if (!q.on) { o = &q; break; }
	at.y = 0; *o = {true, (u8)kind, at, r, wait, fmaxf(wait, .01f), omenKinds[kind].stay, 0, power, (s8)by}; fx(P_RING, 1, at + UP * .03f, {0, 0, 0}, 0, r * .9f, &omenKinds[kind].col); fxLight(at + UP * .4f, r * 2, omenKinds[kind].light, wait);
}
static void strikes(Omen &o, bool first) {
	const V3 at = o.at;
	if (first) switch (o.kind) {
	case OM_BOLT: playAt(S_THUNDER, at, 1, .95f + .1f * rnd()); for (int i = 0; i < 30; i++) fx(P_BOLT, 1, at + v3(rnd2() * .12f, i * .13f, rnd2() * .12f), v3(rnd2() * 3, -6, rnd2() * 3), .6f, 2.2f); fx(P_SPARK, 20, at + UP * .1f, UP * 2, 3); fx(P_GLOW, 1, at + UP * .6f, {0, 0, 0}, 0, 5); fxLight(at + UP, 9, v3(1.6f, 1.8f, 3.2f), .3f); fxMark(K_SCORCH, at, UP, o.r * .6f); break;
	case OM_FIRE: playAt(S_IGNITE, at); fx(P_FIRE, 24, at + UP * .1f, UP * 1.6f, 1.3f * o.r, 1.7f); fx(P_EMBER, 20, at, UP * 2, 1.4f); fxLight(at + UP * .6f, 5, v3(2, 1, .3f), .6f); fxMark(K_SCORCH, at, UP, o.r * .8f); break;
	case OM_FROST: playAt(S_FREEZE, at); fx(P_ICE, 40, at + UP * .1f, UP * 2, 1.8f * o.r, 1.6f); fx(P_FROST, 16, at + UP * .3f, UP * .3f, 1.4f * o.r, 2.4f); fxLight(at + UP * .5f, 5, v3(.4f, .9f, 2), .5f); break;
	case OM_POISON: playAt(S_POISON, at); fx(P_POISON, 40, at + UP * .2f, UP * .6f, 1.2f * o.r, 1.6f); break;
	case OM_BONES: playAt(S_SPIKES, at, 1, .8f); fx(P_BONE, 34, at, UP * 5, 1.2f * o.r, 2.6f); fx(P_STONE, 16, at, UP * 3.5f, 1.4f * o.r, 1.6f); fx(P_DUST, 9, at + UP * .1f, UP * .8f, 1.3f, 1.4f); break;
	case OM_QUAKE: playAt(S_BOOM, at, .8f, .8f + .2f * rnd()); fx(P_STONE, 26, at, UP * 5, 1.4f * o.r, 2.6f); fx(P_DUST, 14, at + UP * .1f, UP * 1.1f, 1.6f, 2); fx(P_EMBER, 10, at, UP * 3, 1); fxLight(at + UP * .3f, 4, v3(1.6f, .8f, .3f), .35f); fxMark(K_SCORCH, at, UP, o.r * .9f); break;
	case OM_SWORD: playAt(S_CLANG, at, .9f, .7f + .3f * rnd()); fx(P_SPARK, 22, at + UP * .05f, UP * 3, 2); fx(P_DUST, 6, at + UP * .1f, UP * .5f, 1, 1.2f); fxLight(at + UP * .5f, 4, v3(1.8f, 1.5f, .8f), .3f); break;
	}
	for (auto &f : fighters) {
		if (f.state != ALIVE || f.id == o.by || f.safe > 0 || f.busy > 0 || flat(f.pos - at) > o.r + .12f || (f.type && f.type->flags & FB_BOSS && !f.player)) continue;
		if (f.dodge > 0) { if (f.player && first && !f.perfect) perfectDodge(f, -1); continue; }
		const float k = o.power * (f.player ? 1 : 2); V3 d = f.pos - at; d.y = 0; d = norm(d); if (first && f.player) { jolt(f, 1.2f); buzz(f, .3f); }
		switch (o.kind) {
		case OM_BOLT: wound(f, .11f * k, o.by, K_BY_OTHER); addStatus(f, ST_STUN, .55f, o.by); say(f, "STRUCK BY LIGHTNING", SAY_BAD); break;
		case OM_FIRE: addStatus(f, ST_BURN, 1.1f * k, o.by); break;
		case OM_FROST: wound(f, .06f * k, o.by, K_BY_OTHER); addStatus(f, ST_SLOW, 2.6f, o.by); say(f, "FROZEN", SAY_BAD); break;
		case OM_POISON: addStatus(f, ST_POISON, 2.5f * k, o.by, .8f); break;
		case OM_QUAKE: wound(f, .11f * k, o.by, K_BY_CRUSH); if (f.state == ALIVE) knockDown(f, d * 2.4f + v3(0, 2.2f, 0), .7f, o.by); say(f, "THE GROUND THROWS YOU", SAY_BAD); break;
		case OM_SWORD: wound(f, .13f * k, o.by, K_BY_IMPALE); if (f.state == ALIVE) { addStatus(f, ST_BLEED, 2, o.by); stagger(f, .5f); pushBack(f, d * 3); } say(f, "SWORDS FROM THE SKY", SAY_BAD); break;
		case OM_BONES: wound(f, .14f * k, o.by, K_BY_SPIKES); if (f.state == ALIVE) knockDown(f, d * 1.8f + v3(0, 2.4f, 0), .8f, o.by); break;
		}
	}
}
static void omenStep(float dt) {
	for (auto &o : omens) {
		if (!o.on) continue;
		const auto &K = omenKinds[o.kind]; const bool waits = o.wait > 0;
		if (waits) { /* the rim, and a second ring that closes in on the middle */
			const float left = clampf(o.wait / o.all, 0, 1); for (int i = 0; i < 4; i++) { float a = rnd() * 6.283f, r = i < 2 ? o.r : o.r * left; if (dt > 0) fx(P_EMBER, 1, o.at + v3(sinf(a) * r, .04f, cosf(a) * r), v3(0, .25f, 0), .05f, i < 2 ? 1.5f : 1.1f, &K.col); }
			if ((int)(o.wait / .3f) != (int)((o.wait - dt) / .3f)) fx(P_RING, 1, o.at + UP * .03f, {0, 0, 0}, 0, o.r * .55f, &K.col);
			if ((o.wait -= dt) <= 0) { strikes(o, true); o.bite = .4f; if (o.stay <= 0) o.on = false; }
			continue;
		}
		if ((o.stay -= dt) <= 0) { o.on = false; continue; }
		if (o.kind == OM_FIRE) for (int i = 0; i < 3; i++) { float a = i * 2.1f + o.r; fxFlame(o.at + v3(sinf(a) * o.r * .55f, .05f, cosf(a) * o.r * .55f), .12f * clampf(o.stay, .3f, 1), dt); }
		else { float a = rnd() * 6.283f, r = o.r * rnd(); fxStream(K.kind, 40, dt, o.at + v3(sinf(a) * r, .1f, cosf(a) * r), UP * .5f, .4f, 1.5f); fxStream(P_HAZE, 3, dt, o.at + UP * .4f, UP * .1f, .5f * o.r, .7f, &K.col); }
		if ((o.bite -= dt) <= 0) { strikes(o, false); o.bite = .4f; }
	}
}

/* ------------------------------------------------------------------ bones that come together again */
static struct Heap { bool on; Joint kept[BONES + 3]; int n; float tough[BONES], t; } heaps[MAXF];
bool isApart(const Fighter &f) { return heaps[f.id].on; }
void fallApart(Fighter &f, V3 push, float seconds) {
	Heap &h = heaps[f.id]; if (h.on || f.state != ALIVE) return;
	f.mods.flags |= MF_NOFINISH; if (f.hasShield) dropShield(f);
	if (has(f.c, HELMET)) takeArmor(f, HEAD, push + v3(0, 3, 0), f.lastBy);
	tumble(f.c, push); h.n = 0; h.on = true; h.t = seconds;
	for (auto &j : joints) if (j.used && bodies[j.a].owner == f.id && bodies[j.b].owner == f.id && h.n < BONES + 3) { h.kept[h.n++] = j; j.used = false; }
	for (int i = 0; i < BONES; i++) if (has(f.c, i)) {
		Body &b = bodies[f.c.body[i]]; h.tough[i] = b.tough; if (i != HEAD) b.tough = 400; else b.dmg = 0; b.v += v3(rnd2() * 1.3f, 1.2f + rnd() * 1.4f, rnd2() * 1.3f); b.w = v3(rnd2(), rnd2(), rnd2()) * 7;
	}
	f.fallen = seconds; f.rising = 0; f.dodge = 0; f.push = v3(0, 0, 0); f.stagger = 0; f.kick = f.bash = -1; f.safe = .30f; f.status[ST_DOWN] = seconds; f.dose[ST_DOWN] = 1; f.statusBy[ST_DOWN] = f.lastBy;
	Mind &m = minds[f.id]; m.st = M_STAGGER; m.t = 0; m.token = false; playAt(S_BONES, f.pos); chips(f.pos + v3(0, 1, 0), UP, 14, {230, 220, 194, 255}); event(E_KNOCK, f.lastBy, f.id, f.pos, 3, 0, UP);
}
static void together(Fighter &f) {
	Heap &h = heaps[f.id]; h.on = false; if (f.state != ALIVE) return;
	for (int i = 0; i < h.n; i++) { const Joint &k = h.kept[i]; if (!bodies[k.a].used || !bodies[k.b].used || bodies[k.a].owner != f.id || bodies[k.b].owner != f.id) continue; for (auto &j : joints) if (!j.used) { j = k; j.used = true; break; } }
	for (int i = 0; i < BONES; i++) if (has(f.c, i)) bodies[f.c.body[i]].tough = h.tough[i];
	f.mods.flags &= ~MF_NOFINISH; if (f.type) f.mods.flags |= f.type->mods.flags & MF_NOFINISH; detach(f.c, v3(0, 0, 0)); countLimbs(f); playAt(S_BONES, f.pos, .8f, 1.25f);
}
static void heapStep(float dt) {
	for (auto &f : fighters) {
		Heap &h = heaps[f.id]; if (!h.on) continue;
		if (f.state != ALIVE) { h.on = false; continue; }
		h.t -= dt; Mind &m = minds[f.id];
		/* a good blow on the skull is the end; the event of this frame says where he was hit */
		if (m.news & NW_HURT) for (u32 k = eventN > 24 ? eventN - 24 : 0; k < eventN; k++) { const Event &e = events[k % MAXEVENT]; if (e.type == E_HIT && e.whom == f.id && e.n == HEAD && e.power > 2.5f && game.clock - e.t < .05f) {
			const Event b = e; chips(b.at, UP, 24, {236, 226, 200, 255}); play(S_BONK, 1, .5f); if (b.who >= 0) say(fighters[b.who], "SKULL SMASHED", SAY_GOOD); kill(f, .1f, b.who, K_BY_HEAD); event(E_HEAD, b.who, f.id, b.at, b.power, HEAD);
			if (f.state == ALIVE) { h.t = f.fallen = 1.1f; f.safe = 1.1f; }      /* a king of bones has more than one life */
			break; } }
		if (f.state != ALIVE) { h.on = false; continue; }
		if (h.t < .9f) for (int i = 0; i < BONES; i++) if (has(f.c, i)) { /* they rattle, and crawl to each other */
			Body &b = bodies[f.c.body[i]]; b.asleep = false; b.still = 0; V3 to = f.pos - b.pos; to.y = 0; b.v += to * (3 * dt) + v3(0, rnd() < 6 * dt ? 1.1f : 0, 0); if (rnd() < 10 * dt) b.w += v3(rnd2(), rnd2(), rnd2()) * 5; fxStream(P_HOLY, 7, dt, b.pos, UP * .4f, .15f, .8f);
		}
		if (f.fallen <= dt * 1.5f && h.t <= dt * 1.5f) together(f);
	}
}

/* ------------------------------------------------------------------ people who fly */
static struct Flying { s8 who, by; float t; } flying[4];
void foeHurl(Fighter &A, Fighter &V, V3 v) {     /* A throws V */
	V.busy = V.safe = 0; const u32 steady = V.mods.flags & MF_STEADY; V.mods.flags &= ~MF_STEADY; knockDown(V, v3(0, 1, 0), 1.7f, A.id); V.mods.flags |= steady;
	for (auto &b : bodies) if (b.used && b.owner == V.id) { b.v = v; b.w = v3(rnd2(), rnd2(), rnd2()) * 2; b.pos.y += .25f; }
	for (auto &f : flying) if (f.t <= 0) { f = {(s8)V.id, (s8)A.id, 1.1f}; break; }
	event(E_THROW, A.id, V.id, V.pos + UP, len(v), W_LIMB, norm(v)); play(S_WHOOSH, 1, .5f);
}
static void flyStep(float dt) {
	for (auto &f : flying) {
		if (f.t <= 0) continue;
		f.t -= dt; Fighter &V = fighters[f.who], &A = fighters[f.by]; int b = V.c.body[CHEST]; if (V.state == DOWN || b < 0 || !bodies[b].used) { f.t = 0; continue; }
		const V3 p = bodies[b].pos, v = bodies[b].v; if (len(v) < 2) continue;
		for (auto &D : fighters) {
			if (D.state != ALIVE || D.id == V.id || !hostile(A, D) || flat(D.pos - p) > .75f || p.y > 2.1f * D.c.size) continue;
			if (D.dodge > 0) { if (D.player && !D.perfect) perfectDodge(D, f.by); continue; }
			if (D.fallen > 0 || D.safe > 0) continue;
			event(E_THROWN, f.by, D.id, p, 10, W_LIMB, norm(v)); wound(D, .12f, f.by, K_BY_CRUSH); knockDown(D, v3(v.x, 1, v.z) * .5f, 1, f.by); jolt(D, 1.4f); buzz(D, .3f); play(S_THUD, 1, .7f); wound(V, .35f, f.by, K_BY_CRUSH); say(D, "HIT BY A FLYING MAN", SAY_BAD); f.t = 0; break;
		}
	}
}
void foesStep(float dt) {
	heapStep(dt); omenStep(dt); flyStep(dt);
	for (auto &f : fighters) if (f.state == ALIVE && !f.player && f.type && f.type->each) f.type->each(f, minds[f.id], dt);
}
void tricksReset(int id) { heaps[id].on = false; shouts[id].t = 0; for (auto &f : flying) if (f.who == id || f.by == id) f.t = 0; }
