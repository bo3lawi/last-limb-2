/* The inner life of the enemies, see heart.h. Nerve is worked out anew in every frame from what there is to see, plus a shock that fades. */
#include "rules.h"
#include "heart.h"
#include "kin.h"
#include "style.h"
#include "fx.h"
#include "fire.h"
#include "items.h"
#include "place.h"
#include <string.h>

static u8 ownBook[16]; u8 *heartBook = ownBook; float autoMercy = .5f; HeartCount heartCount;
static struct Heart {
	bool on, firm, knew, asked, tired, chose;         /* firm: never gives up; chose: his one chance to give up is used; knew: the player let him go once before; asked: has said his word */
	u8 ch, st, home; s8 pal, role; u8 rec[4];  /* rec: as he goes into the book; pal: whom he helps; role: what he does when he comes back, -1 */
	int seed; float nerve, base, shock, t, decide, rest, all, warm, swing, speed; bool shame, decreed; V3 to, was; float jam;
	bool dying; u8 want; s16 goal; s8 last;    /* crawls until it is over; WANT_..., the thing or the body it is about; whose blow it was */
} H[MAXF];
enum { WANT_GATE, WANT_ARMS, WANT_FRIEND, WANT_YOU };
static bool allowed; static u32 seen; static float hushT, backT, giveT, crawlT;      /* giveT, crawlT: so long nobody gives up or crawls: it has to stay something that happens now and then */
static const Foe &kindOf(const Fighter &A) { static const Foe none; return A.type ? *A.type : none; }
static bool mine(int id) { return id >= 0 && id < MAXF && H[id].on && !fighters[id].player; }
static bool lives(int id) { return mine(id) && fighters[id].state == ALIVE; }
static bool out(int st) { return st == HE_KNEEL || st == HE_RUN || st == HE_DRAG || st == HE_DEAD || st == HE_FREE; }
int heartSeed(int id) { return mine(id) ? H[id].seed : 0; }
bool heartOn() { return allowed; }
bool heartCrawls(int id) { return lives(id) && H[id].st == HE_DRAG; }
bool heartKneels(int id) { return lives(id) && H[id].st == HE_KNEEL; }
bool heartSpared(int id) { return mine(id) && H[id].st == HE_FREE; }
bool heartShame(int id) { return mine(id) && H[id].shame; }
bool heartHides(int id) { return mine(id) && (H[id].st == HE_FREE || H[id].st == HE_DEAD); }
bool heartRests(int id) { return lives(id) && out(H[id].st); }
int heartState(int id) { return mine(id) ? H[id].st : HE_FIGHT; }
float heartNerve(int id) { return mine(id) ? H[id].nerve : 1; }
bool heartLetGo(const Fighter &f) { return lives(f.id) && out(H[f.id].st) && (H[f.id].seed >> 7) % 100 < autoMercy * 100; }
void heartBegin() { allowed = true; seen = eventN; for (auto &h : H) h.on = false; hushT = 0; backT = 25; giveT = 12; crawlT = 0; }
void heartEnd() { allowed = false; for (auto &h : H) h.on = false; }

/* ------------------------------------------------------------------ what they say */
enum { T_YIELD, T_PURSE, T_RUN, T_HELP, T_STAND, T_RAGE, T_FREE, T_STAB, T_QUIT, T_GIFT, T_WARN, T_GRUDGE, T_SHOCK, T_CAUGHT, T_DRAG, TALKS };
/* who: 0 young, 1 old, 2 rough, 3 woman. The more there are of a kind, the longer none comes back */
static const struct { u8 what, who; const char *key, *text; } words[] = {
	{T_YIELD, 0, "h01", "Stop. Please. I'm done."}, {T_YIELD, 0, "h19", "Enough! I give up!"}, {T_YIELD, 0, "h20", "Don't. Please don't."}, {T_YIELD, 0, "h21", "You're better. All right? You're better."}, {T_YIELD, 0, "h22", "I never wanted to come here."}, {T_YIELD, 1, "h02", "I yield. Mind my knees."}, {T_YIELD, 1, "h23", "That's it. I've nothing left."}, {T_YIELD, 1, "h24", "Let an old man sit down."}, {T_YIELD, 1, "h25", "You've won. Let it be enough."}, {T_YIELD, 1, "h26", "I'm finished. Truly."}, {T_YIELD, 2, "h03", "All right! All right. You win."}, {T_YIELD, 2, "h27", "Fine. I'm beaten."}, {T_YIELD, 2, "h28", "Put it down. I've had enough."}, {T_YIELD, 2, "h29", "Not worth dying for, this."}, {T_YIELD, 2, "h30", "You've made your point."}, {T_YIELD, 3, "h04", "I put it down. Look. Empty."}, {T_YIELD, 3, "h31", "That's enough. I'm stopping."}, {T_YIELD, 3, "h32", "Please. I want to see tomorrow."}, {T_YIELD, 3, "h33", "I'm not fighting you any more."}, {T_YIELD, 3, "h34", "Look at me. I'm done."},
	{T_PURSE, 0, "h35", "My purse. There's a button in it."}, {T_PURSE, 1, "h36", "Take my purse. I was saving it."}, {T_PURSE, 2, "h05", "Take the purse. It's mostly buttons."}, {T_PURSE, 3, "h37", "Take the purse. Leave me the ring."},
	{T_RUN, 0, "h06", "I left the oven on!"}, {T_RUN, 0, "h38", "I can't do this! I can't!"}, {T_RUN, 1, "h39", "I'm too old for this!"}, {T_RUN, 1, "h40", "Out of my way! Out of my way!"}, {T_RUN, 2, "h41", "Not paid enough!"}, {T_RUN, 2, "h42", "Keep the money!"}, {T_RUN, 3, "h43", "Find somebody else!"}, {T_RUN, 3, "h44", "I'm going home!"},
	{T_HELP, 0, "h45", "Get up! Come on!"}, {T_HELP, 1, "h46", "Up you come, son."}, {T_HELP, 2, "h47", "On your feet!"}, {T_HELP, 3, "h07", "Up. Up! Lean on me."},
	{T_STAND, 0, "h08", "You go through me first."}, {T_STAND, 1, "h48", "Leave him be."}, {T_STAND, 2, "h49", "Try that with me."}, {T_STAND, 3, "h50", "You don't touch him."},
	{T_RAGE, 0, "h51", "He was my friend!"}, {T_RAGE, 1, "h52", "I knew his mother!"}, {T_RAGE, 2, "h09", "He shared his bread with me!"}, {T_RAGE, 3, "h53", "You'll answer for him!"},
	{T_FREE, 0, "h12", "Thank you. I mean it."}, {T_FREE, 0, "h54", "Really? I can go?"}, {T_FREE, 0, "h55", "I won't forget this."}, {T_FREE, 1, "h10", "Nobody ever let me go before."}, {T_FREE, 1, "h56", "You're kinder than you look."}, {T_FREE, 1, "h57", "I'll plant you a tree."}, {T_FREE, 2, "h58", "Well. Thanks."}, {T_FREE, 2, "h59", "Huh. Didn't expect that."}, {T_FREE, 2, "h60", "I owe you a drink."}, {T_FREE, 3, "h11", "I'll be home for supper."}, {T_FREE, 3, "h61", "My boys will thank you."}, {T_FREE, 3, "h62", "Good. Somebody had to stop."},
	{T_STAB, 0, "h63", "Sorry! Not sorry!"}, {T_STAB, 1, "h64", "Old trick. Still works."}, {T_STAB, 2, "h13", "You looked away."}, {T_STAB, 3, "h65", "Never trust empty hands."},
	{T_QUIT, 0, "h66", "You? Oh no. Goodbye."}, {T_QUIT, 1, "h14", "You again. No, thank you."}, {T_QUIT, 2, "h67", "You again? I quit."}, {T_QUIT, 3, "h68", "Not twice. I'm going."},
	{T_GIFT, 0, "h69", "Here. For last time."}, {T_GIFT, 1, "h70", "You'll need this, child."}, {T_GIFT, 2, "h71", "Catch. We're even."}, {T_GIFT, 3, "h15", "Here. Now we're even."},
	{T_WARN, 0, "h16", "Behind you! Look out!"}, {T_WARN, 1, "h72", "Mind your back!"}, {T_WARN, 2, "h73", "Turn round! Now!"}, {T_WARN, 3, "h74", "Watch your back!"},
	{T_GRUDGE, 0, "h75", "Remember me?"}, {T_GRUDGE, 1, "h76", "I should have stayed home."}, {T_GRUDGE, 2, "h17", "My knees remember you."}, {T_GRUDGE, 3, "h77", "You should have looked closer."},
	{T_SHOCK, 0, "h78", "He'd given up. He'd given up."}, {T_SHOCK, 1, "h18", "He had nothing in his hands."}, {T_SHOCK, 2, "h79", "He was on his knees!"}, {T_SHOCK, 3, "h80", "His hands were empty."},
	{T_CAUGHT, 0, "h81", "Ow! All right, I'm alive!"}, {T_CAUGHT, 1, "h82", "I was only resting."}, {T_CAUGHT, 2, "h83", "Ow! Do you mind?"}, {T_CAUGHT, 3, "h84", "Ow! It nearly worked."},
	{T_DRAG, 0, "h85", "I'm going. I'm going."}, {T_DRAG, 1, "h86", "Let me crawl. It's not far."}, {T_DRAG, 2, "h87", "Leave it. I'm finished."}, {T_DRAG, 3, "h88", "Just let me get to the gate."}};
static u8 heardAt[sizeof words / sizeof *words], heardN;
static void speak(const Fighter &A, int what, Voice v) {
	const Heart &h = H[A.id]; const Kin *k = kinOf(A.id); const int who = k ? k->voice - KV_MAN1 : (h.rec[3] & 64) ? 3 : (h.seed >> 3) % 3; int at = 0, old = -1; const int off = (int)(rnd() * 97); for (int i = 0, n = sizeof words / sizeof *words; i < n; i++) { const int k = (i + off) % n, age = heardAt[k] ? (u8)(heardN - heardAt[k]) : 256; if (words[k].what == what && words[k].who == who && age > old) { old = age; at = k; } }      /* the one that was not heard for the longest time */
	if (!++heardN) heardN = 1; heardAt[at] = heardN; const auto &l = words[at]; const float s = l.key ? voiceLine(l.key, A.pos + v3(0, 1.6f, 0), A.id) : 0;
	shout(A, l.text, fmaxf(s + .3f, 2.1f), s > 0 ? -2 : (int)v);
}

/* ------------------------------------------------------------------ who he is */
static const float pick_[TRIBES][HEART_CHARS] = {{1, 4, 2, 1, 3, 1}, {2, 2, 1.5f, 3, 1.5f, 1.5f}, {4, 1, 3, .6f, 1.5f, 1.5f}, {5, .5f, .5f, 1, .7f, 2}, {8, .1f, 3, 0, .3f, 1}, {0}, {0}, {0, 2, 0, 2, 1, 0}, {0}};
static const float calm[TRIBES] = {.62f, .74f, .88f, 1.0f, 1.25f, 1, 1, .7f, 1}, stays[TRIBES] = {.20f, .42f, .55f, .68f, .95f, 1, 1, .45f, 1};
static const float more[HEART_CHARS] = {.25f, -.14f, .06f, -.05f, -.10f, .12f}, holds_[HEART_CHARS] = {.25f, -.25f, .05f, -.15f, -.30f, .15f};
static u8 markOf(const Foe &t) { u32 h = 5381; for (const char *s = t.name; *s; s++) h = h * 33 + (u8)*s; return 1 + h % 255; }       /* a kind of enemy in one byte */
/* the colours of foeLook(), by number */
static const u32 hairs[6] = {0x5a3820, 0x342828, 0x8a5a2c, 0x9a4a26, 0xb0a498, 0x201818}, skins[4] = {0xe8b894, 0xd8a07a, 0xb07c56, 0xc88e68};
static int nearest(Col c, const u32 *of, int n) { int b = 0, d0 = 1 << 30; for (int i = 0; i < n; i++) { const int r = c.r - (int)(of[i] >> 16), g = c.g - (int)(of[i] >> 8 & 255), l = c.b - (int)(of[i] & 255), d = r * r + g * g + l * l; if (d < d0) { d0 = d; b = i; } } return b; }
static Col hex(u32 c) { return {(u8)(c >> 16), (u8)(c >> 8), (u8)c, 255}; }
/* the book: four people of four bytes: kind · head and hair · beard, skin, colour of the hair · character + 1 */
static void bookPut(const u8 *r) { memmove(heartBook + 4, heartBook, 12); memcpy(heartBook, r, 4); backT = 25; }
bool heartKnew(int id) { return H[id].on && H[id].knew; }
/* what he looks like in the end, kept in case he is let go. Bit 64: a woman */
void heartFace(int id, const Look &l) { Heart &h = H[id]; if (h.on) { h.rec[1] = l.head | l.hair << 4; h.rec[2] = l.beard | nearest(l.skin, skins, 4) << 3 | nearest(l.hairC, hairs, 6) << 5; h.rec[3] = (h.ch + 1) | (l.set == SET_WOMAN ? 64 : 0); } }
void heartBorn(int id, const Foe &t, int team, Look &l) {
	Heart &h = H[id]; h = Heart(); h.pal = h.role = -1; h.nerve = 1; h.swing = h.speed = 1;
	if (!allowed || game.mode != G_OPEN || team != TEAM_ENEMY || t.flags & FB_BOSS || t.mods.flags & (MF_BYSTANDER | MF_UNDEAD | MF_BLOODLESS) || t.points >= 200 || t.refuse || l.set == SET_SKELETON || l.set == SET_BRUTE) return;
	float sum = 0; for (float x : pick_[t.tribe]) sum += x; if (sum <= 0) return;
	h.on = true; h.seed = 1 + (rand() & 0x7fffff); heartCount.born++; float r = (h.seed % 1000) * .001f * sum; while (h.ch < HEART_CHARS - 1 && (r -= pick_[t.tribe][h.ch]) > 0) h.ch++;
	h.base = calm[t.tribe] + more[h.ch] + .22f * (rnd() - .5f) + (t.flags & FB_LEADER ? .3f : 0) + (t.flags & FB_COWARD ? -.05f : 0); h.firm = rnd() < stays[t.tribe] + holds_[h.ch];
	const u8 mark = markOf(t); h.rec[0] = mark;
	/* somebody you let go? The same face, and he knows you */
	if (backT <= 0) for (int i = 0; i < 4; i++) { u8 *b = heartBook + 4 * i; const int ch = b[3] & 63; if (b[0] != mark || ch < 1 || ch > HEART_CHARS || rnd() > .35f) continue;
		h.knew = true; h.ch = ch - 1; if (t.vary & 1) { l.set = b[3] & 64 ? SET_WOMAN : SET_MAN; l.head = b[1] & 15; l.hair = b[1] >> 4; l.beard = b[2] & 7; l.skin = hex(skins[b[2] >> 3 & 3]); l.hairC = hex(hairs[(b[2] >> 5) % 6]); }
		memmove(b, b + 4, 12 - 4 * i); memset(heartBook + 12, 0, 4); backT = 60; heartCount.back++; h.role = h.ch == HC_SLY ? 3 : h.seed % 3; if (h.role == 3) h.firm = true; else { h.st = HE_HELLO; h.t = 0; } break; }
}

/* ------------------------------------------------------------------ helpers */
static Fighter *player(const Fighter &A) { Fighter *p = NULL; float b = 1e9f; for (int s = 0; s < 2; s++) if (fighters[s].player && fighters[s].state == ALIVE) { const float d = flat(fighters[s].pos - A.pos); if (d < b) { b = d; p = &fighters[s]; } } return p; }
static int friends(const Fighter &A, float far = 99) { int n = 0; for (auto &o : fighters) n += o.id != A.id && o.state == ALIVE && o.team == A.team && !(mine(o.id) && out(H[o.id].st)) && flat(o.pos - A.pos) < far; return n; }
static bool swings(const Fighter &P) { return len(P.w) > 5.5f || P.kick >= 0 || P.bash >= 0 || (P.id < 2 && P.busy > 0); }
static bool lowered(const Fighter &P) { return P.weapon == W_FIST || rot(P.q, v3(0, 0, -1)).y < -.38f; }
/* the nearest gate that is open; -1 none he could reach */
static int gateFor(const Fighter &A, V3 &at, float far = 40) {
	int best = -1; for (int i = 0; i < placeGates(); i++) if (!gatesOpen || gatesOpen >> i & 1) { float y; const V3 q = placeClamp(placeGate(i, y), .4f), way = placeWay(A.pos, q); const float d = flat(way - A.pos) + flat(q - way); if (d < far) { far = d; best = i; at = q; } } return best;
}
static void turnAway(Fighter &A, Wish &w, V3 d) { d.y = 0; float a = atan2f(-d.x, -d.z) - A.yaw; while (a > M_PI) a -= 2 * M_PI; while (a < -M_PI) a += 2 * M_PI; w.face = false; w.yaw = clampf(a * 6, -7, 7); }
static void warm(Heart &h, Fighter &A, float swing, float speed) { A.mods.swing *= swing / h.swing; A.mods.speed *= speed / h.speed; h.swing = swing; h.speed = speed; }
static void to(Fighter &A, int st) {
	Heart &h = H[A.id]; Mind &m = minds[A.id]; if (out(st) && !out(h.st)) h.all = 0; h.st = st; h.t = h.decide = h.jam = 0; h.was = A.pos; if (st != HE_RAGE) warm(h, A, 1, 1);
	if (st == HE_FIGHT) { m.cool = fmaxf(m.cool, .3f); return; }
	m.st = M_GUARD; m.t = 0; m.token = false; m.flee = m.fear = m.enter = 0; m.now = -1; m.act = 0; m.want = -1;
}
static void lets(Fighter &A) { /* empty hands */
	if (A.weapon != W_FIST || A.held >= 0) dropWeapon(A, rightOf(A) * .8f + v3(rnd2() * .4f, 1.2f, rnd2() * .4f)); if (A.hasShield) dropShield(A); A.knives = 0; minds[A.id].list = NULL; A.stagger = 0; A.charge = 0; clearStatus(A); A.status[ST_BLEED] = 0;
}
static bool kneels(Fighter &A) {
	Heart &h = H[A.id]; const bool sly = h.ch == HC_SLY && A.arms > 0 && !h.tired; lets(A); A.blood = fmaxf(A.blood, .06f); A.safe = fmaxf(A.safe, .8f);
	if (A.legs < 1) { to(A, HE_DRAG); heartCount.drag++; speak(A, T_DRAG, V_WEAK); event(E_YIELD, A.id, A.target, A.pos, 0, HE_DRAG); return true; }
	giveT = 45 + 30 * rnd(); to(A, HE_KNEEL); A.begging = 7; heartCount.kneel++; heartCount.sly += sly; const bool purse = !sly && (h.ch == HC_BRAVE || h.ch == HC_FURIOUS || h.ch == HC_LOYAL || kindOf(A).tribe == TR_BANDIT) && h.seed >> 5 & 1; h.role = purse ? 9 : h.role; heartCount.purse += purse;
	speak(A, purse ? T_PURSE : T_YIELD, V_MERCY); play(S_GASP, .7f, 1.1f); event(E_YIELD, A.id, A.target, A.pos, 0, HE_KNEEL);
	static u8 told; if (Fighter *P = player(A)) if (told < 3 && human(*P)) { told++; say(*P, kindOf(A).look.set == SET_WOMAN ? "Lower your sword to spare her" : "Lower your sword to spare him", SAY_GOOD); game.side[P->id].msgT = 2.8f; } SYS_Report("LL %d kneels, character %d\n", A.id, h.ch); return true;
}
/* Few give up. Once in his life everybody decides, and most fight on to the end. The last one of all decides sooner, for then the stands look at nobody else */
static bool gives(Fighter &A) {
	Heart &h = H[A.id]; if (h.chose) return false; h.chose = true; const bool last = arenaCount(TEAM_ENEMY) == 1;
	if (giveT > (last ? 30 : 0) || rnd() > (last ? .60f : .40f)) { h.firm = true; return false; } return true;
}
static bool runs(Fighter &A) { Heart &h = H[A.id]; if (A.legs < 2 || gateFor(A, h.to, 16) < 0) return false; lets(A); to(A, HE_RUN); heartCount.run++; giveT = 45 + 30 * rnd(); speak(A, T_RUN, V_PLEASE); event(E_YIELD, A.id, A.target, A.pos, 0, HE_RUN); return true; }
/* out of the fight: he goes home, and the wave does not wait for him. how: 1 the player let him go, 0 he got away */
static void goes(Fighter &A, bool spared) {
	Heart &h = H[A.id]; Fighter *P = player(A); const bool sly = h.ch == HC_SLY; heartCount.longest = fmaxf(heartCount.longest, h.all); heartCount.out += h.all; (spared ? heartCount.spared : heartCount.gone)++;
	event(E_SPARE, P ? P->id : -1, A.id, A.pos + v3(0, 1.2f, 0), h.all, spared); bookPut(h.rec);
	if (spared && P && h.st != HE_HELLO) { say(*P, "Spared", SAY_GOOD); speak(A, T_FREE, sly ? V_LAUGH : V_BREATH);
		if (h.role == 9) { const int i = itemNew(W_COINS, A.pos + v3(0, .9f, 0), QID, norm(P->pos - A.pos) * 1.4f + v3(0, 1.6f, 0)); (void)i; } }
	to(A, HE_FREE); A.begging = 0; A.team = TEAM_PLAYER; A.target = -1; A.mods.flags |= MF_BYSTANDER | MF_NOFINISH; A.safe = 1; h.home = gateFor(A, h.to) >= 0; h.role = -1;
	for (auto &o : fighters) if (o.target == A.id) o.target = -1;
	/* who stood before him has nothing left to fight for */
	for (auto &o : fighters) if (lives(o.id) && H[o.id].st == HE_STAND && H[o.id].pal == A.id) { to(o, HE_FIGHT); if (spared) { H[o.id].shock += .35f; H[o.id].firm = false; } }
}
/* He has lost too much, but not all at once: he goes down on his belly and drags himself on, to a weapon, to a friend, to the gate or to whoever did it. It is over in a few seconds, whatever he reaches */
static bool crawls(Fighter &A) {
	Heart &h = H[A.id]; if (rnd() > (A.legs < 1 ? .75f : A.legs < 2 ? .45f : .12f)) return false; int crowd = 0; for (auto &o : H) crowd += o.on && o.st == HE_DRAG; if (crowd || crawlT > 0) return false; crawlT = 14 + 14 * rnd();
	lets(A); A.blood = .05f; A.safe = fmaxf(A.safe, .5f); to(A, HE_DRAG); h.tired = h.dying = h.decreed = true; h.want = WANT_GATE; heartCount.crawl++; h.last = A.lastBy; float best = 5.5f;
	if (h.ch == HC_BRAVE || h.ch == HC_FURIOUS) for (int i = 0; i < MAXITEM; i++) if (const Item &t = items[i]; t.mode == IT_LIES && choosable(t.weapon) && flat(t.pos - A.pos) < best && flat(t.pos - A.pos) > .7f) { best = flat(t.pos - A.pos); h.want = WANT_ARMS; h.goal = i; h.to = t.pos; }
	if (h.want == WANT_GATE && (h.ch == HC_LOYAL || h.seed >> 6 & 1)) for (int i = 0; i < MAXBODY; i++) if (const Body &b = bodies[i]; b.used && b.owner == OWN_LOOSE && !b.hidden && b.bone == CHEST && b.fade <= 0 && flat(b.pos - A.pos) < best && flat(b.pos - A.pos) > .8f) { best = flat(b.pos - A.pos); h.want = WANT_FRIEND; h.goal = i; h.to = b.pos; }
	if (h.want == WANT_GATE && (h.ch == HC_FURIOUS || h.ch == HC_BRAVE) && player(A)) h.want = WANT_YOU; else if (h.want == WANT_GATE) gateFor(A, h.to);
	speak(A, T_DRAG, V_WEAK); return true;
}
bool heartYields(Fighter &f) {
	if (lives(f.id) && H[f.id].st == HE_DRAG && H[f.id].dying) return false;
	if (!lives(f.id) || f.arms < 1 || f.fallen > 0 || f.busy > 0) return false; Heart &h = H[f.id]; if (h.st != HE_FREE && !out(h.st) && crawls(f)) return true; if (h.st == HE_FREE) { f.blood = .1f; return true; } if (h.firm || h.tired || out(h.st) || !gives(f)) return false;
	h.tired = true; f.blood = .06f; const bool sly = h.ch == HC_SLY; if (sly && rnd() < .5f) h.ch = HC_BROKEN; return kneels(f);
}

/* ------------------------------------------------------------------ what happens around him */
static void rages(Fighter &A) { Heart &h = H[A.id]; to(A, HE_RAGE); warm(h, A, 1.22f, 1.18f); minds[A.id].cool = 0; minds[A.id].sinceToken += 4; A.stamina = 1; h.shock = 0; heartCount.rage++; speak(A, T_RAGE, V_EFFORT_BIG); }
static void numb(Fighter &A) { to(A, HE_NUMB); heartCount.numb++; }
static void falls(const Event &e) {
	const int d = e.whom; if (d < 0 || fighters[d].player) return; const Fighter &dead = fighters[d]; const bool brutal = e.n == K_BY_HEAD || e.n == K_BY_HALF || e.n == K_BY_BLAST || e.n == K_BY_LIMBS, chief = kindOf(dead).flags & FB_LEADER;
	bool shame = mine(d) && (H[d].st == HE_KNEEL || H[d].st == HE_DRAG); if (mine(d)) { Heart &h = H[d]; if (out(h.st)) { heartCount.longest = fmaxf(heartCount.longest, h.all); heartCount.out += h.all; heartCount.killed++; } shame = shame && e.who >= 0 && fighters[e.who].player && !(h.ch == HC_SLY && h.asked) && !h.decreed; h.shame = shame; }
	if (shame) { hushT = 2.4f; if (e.who < 2) styles[e.who].favour = fmaxf(0, styles[e.who].favour - .10f); }
	bool said = false;
	for (auto &o : fighters) {
		if (!lives(o.id) || o.id == d || o.team != TEAM_ENEMY || out(H[o.id].st)) continue; Heart &h = H[o.id]; const float far = flat(o.pos - dead.pos); if (far > 9) continue;
		h.shock += (brutal ? .15f : .09f) + (chief ? .30f : 0) + (shame ? .12f : 0); if (h.st == HE_STAND && h.pal == d) h.st = HE_FIGHT;
		if (!upright(o) || h.st == HE_RAGE || h.st == HE_HELLO || o.busy > 0 || minds[o.id].st != M_GUARD) continue;
		if (shame) { const float r = rnd(); if (r < .45f) { numb(o); if (!said) { said = true; speak(o, T_SHOCK, V_BREATH); } } else if (r < .72f && !said) { said = true; rages(o); } }
		else if (!said && far < 5 && !h.asked && rnd() < (h.ch == HC_FURIOUS ? .34f : h.ch == HC_LOYAL ? .16f : 0)) { said = h.asked = true; rages(o); }
	}
}
/* he is hurt or thrown down */
static void struck_(const Event &e) {
	const int d = e.whom; if (!lives(d) || d == e.who) return; Heart &h = H[d]; Fighter &A = fighters[d];
	if (h.st == HE_DEAD) { h.tired = true; A.fallen = fminf(A.fallen, .3f); A.mods.flags &= ~MF_NOFINISH; heartCount.caught++; h.role = -2; speak(A, T_CAUGHT, V_HIT); h.st = HE_FIGHT; h.shock += 2; h.firm = false; }
	else if (h.st == HE_HELP || h.st == HE_NUMB || h.st == HE_HELLO) to(A, HE_FIGHT);
}
/* knocked over and frightened: some stay where they are */
static void down(const Event &e) {
	const int d = e.whom; if (!lives(d)) return; Heart &h = H[d]; Fighter &A = fighters[d]; if (h.st != HE_FIGHT || h.tired || A.legs < 2 || !(h.ch == HC_SLY || h.ch == HC_COWARD || h.ch == HC_BROKEN) || h.nerve > .60f || !friends(A) || giveT > 0 || rnd() > .40f) return; giveT = 25 + 20 * rnd();
	h.tired = true; to(A, HE_DEAD); A.fallen = 9; A.mods.flags |= MF_NOFINISH; lets(A); heartCount.play++;
}
static void nerves(Fighter &A, float dt) {
	Heart &h = H[A.id]; const Fighter *P = player(A); h.shock = fmaxf(0, h.shock - .010f * dt); const int near_ = friends(A, 7); bool led = false; for (auto &o : fighters) led |= o.state == ALIVE && o.id != A.id && o.team == A.team && kindOf(o).flags & FB_LEADER;
	float n = h.base - .55f * (1 - A.blood) - .24f * (2 - A.arms) - .28f * (2 - A.legs) - (A.weapon == W_FIST && A.held < 0 && !(kindOf(A).flags & FB_BARE) ? .18f : 0) - h.shock + .05f * fminf(near_, 3) - (friends(A) ? 0 : .20f) + (led ? .18f : 0);
	if (P) { n += .22f * (1 - P->blood) - .10f; if (P->id < 2 && furies[P->id].on) n -= .22f; } if (h.st == HE_RAGE) n += .6f; h.nerve = clampf(n, 0, 1.5f);
}
static void kneeling(Fighter &A, Fighter *P, float dt) {
	Heart &h = H[A.id]; const bool sly = h.ch == HC_SLY && !h.tired && A.arms > 0; A.begging = h.t < 1.3f ? 7 : 5; A.drop = fmaxf(A.drop, 0);
	if (!P) { goes(A, false); return; } const float d = flat(P->pos - A.pos);
	/* the liar: his hand has been behind his back for a while. Turn away or stand too close, and it comes out */
	if (sly && h.t > 1.7f && A.stagger <= 0 && upright(*P) && d < 2.7f && (aside(*P, A.pos) > .75f || d < 1.05f) && !swings(*P)) {
		static const Attack stab[] = {{"Stab", SW_THRUST, .5f, .9f, 1.2f, 0, 0, 1.15f, 1.3f, 1, AT_PLAIN, -1, CHEST}};
		h.asked = h.tired = h.firm = true; to(A, HE_FIGHT); A.begging = 0; giveWeapon(A, W_DAGGER); Mind &m = minds[A.id]; m.list = stab; m.n = 1; m.token = true; A.target = P->id; mindStrike(A, *P, m, stab[0]); play(S_GLINT, .9f); heartCount.stab++; speak(A, T_STAB, V_LAUGH); return;
	}
	/* spared by a lowered blade, by a few steps back, or by nothing at all. A swing only makes him wait */
	const bool wild = swings(*P) && d < 3.2f; h.decide += dt * (h.t < .8f || wild ? 0 : lowered(*P) ? 1.9f : d > 3 ? 1.5f : 1); const float need = sly ? 4.4f : 3.6f;
	if (h.decide > need || h.t > 8 || (h.t > 1.5f && h.all > 14)) { goes(A, true); }      /* also after a flight that led nowhere */
}
void heartStep(float dt) {
	if (!allowed) return; backT -= dt; giveT -= dt; crawlT -= dt; if (hushT > 0) { hushT -= dt; game.excite = 0; }
	if (eventN - seen > 200) seen = eventN - MAXEVENT; while (const Event *e = eventNext(seen)) switch (e->type) { case E_KILL: falls(*e); break; case E_HIT: case E_KICK: struck_(*e); break; case E_KNOCK: down(*e); break; default: break; }
	for (auto &A : fighters) {
		if (!lives(A.id)) continue; Heart &h = H[A.id]; Fighter *P = player(A); h.t += dt; h.all += dt; h.rest -= dt; nerves(A, dt); if (A.busy > 0) continue;
		if (h.role == 3 && h.st == HE_FIGHT) { if (h.t > 1.2f) { h.role = -1; A.hard *= 1.12f; A.might *= 1.15f; A.mods.health *= 1.35f; speak(A, T_GRUDGE, V_LAUGH); } }
		switch (h.st) {
		case HE_KNEEL: kneeling(A, P, dt); break;
		case HE_RAGE: if (h.t > 6.5f) to(A, HE_FIGHT); break;
		case HE_DEAD: { /* lies there until nobody looks */
			A.fallen = 1; const bool alone = !friends(A), clear = P && h.t > 1.6f && (flat(P->pos - A.pos) > 3.4f || aside(*P, A.pos) > 1); if (h.t < 4.2f && !clear && !(alone && h.t > 1)) break;
			A.fallen = .05f; A.mods.flags &= ~MF_NOFINISH; const float all = h.all; if (alone || !runs(A)) { h.st = HE_FIGHT; h.shock += 2; h.firm = false; } h.all = all; break; }
		case HE_DRAG: { const float d = P ? flat(P->pos - A.pos) : 9; if (flat(A.vel) > .1f && rnd() < dt * 5) bleed(A.pos + v3(0, .12f, 0) - facing(A) * .35f, v3(0, -.5f, 0), 2, .25f, .4f);
			if (h.dying) { const bool there = flat(h.to - A.pos) < .62f;
				if (h.want == WANT_ARMS && there && items[h.goal].mode == IT_LIES && A.arms > 0) { const int w = items[h.goal].weapon, fx = items[h.goal].fx; itemFree(h.goal); giveWeapon(A, weapons[w].twoHanded ? W_DAGGER : w, fx); h.firm = true; h.dying = false; A.blood = .10f; A.begging = 0; heartCount.armed++; to(A, HE_FIGHT); speak(A, T_RAGE, V_EFFORT); break; }
				if (h.want == WANT_FRIEND && there && !h.asked) { h.asked = true; heartCount.mourned++; h.t = fmaxf(h.t, 5.5f); shout(A, h.seed & 4 ? "I'm here. I'm here." : "Move over.", 2.2f, V_WEAK); }
				if (h.t > 9 || (h.asked && h.t > 8.4f)) { h.decreed = true; A.safe = 0; kill(A, .2f, h.last, K_BY_BLOOD); }
				break; } if (h.t > .8f && !(P && swings(*P) && d < 3)) h.decide += dt; if (h.decide > 3 || h.t > 7) goes(A, true); break; }
		case HE_RUN: if (flat(A.pos - h.to) < .75f) { goes(A, false); fighterGone(A.id); h.on = false; } else if (h.t > 5.4f || (h.jam > .7f)) { const float all = h.all; kneels(A); h.all = all; } break;
		case HE_FREE: { /* not in anybody's way for long */
			A.safe = 1; A.blood = fmaxf(A.blood, .1f); A.stagger = 0; const bool there = h.home && flat(A.pos - h.to) < .75f; bool unseen = true; for (int s = 0; s < 2; s++) if (fighters[s].player && fighters[s].state == ALIVE && (aside(fighters[s], A.pos) < 1.1f && flat(fighters[s].pos - A.pos) < 14)) unseen = false;
			if (there || (h.t > 9 && unseen) || h.t > 20) { dust(A.pos, 3, .5f); fighterGone(A.id); h.on = false; } break; }
		default: break;
		}
	}
}

/* ------------------------------------------------------------------ what he does */
/* walks there by the way there is, looking where he goes */
static void go(Fighter &A, Mind &m, Wish &w, V3 at, float speed, float run) {
	const V3 way = placeWay(A.pos, at); mindWalk(A, m, w, way, speed); w.run = run; turnAway(A, w, way - A.pos);
}
static bool settled(const Fighter &A, const Mind &m) { return A.stagger <= 0 && upright(A) && A.busy <= 0 && m.st == M_GUARD && m.enter <= 0 && A.grab <= 0 && A.dodge <= 0; }
/* his nerve is gone. What comes of it depends on who he is */
static bool breaks(Fighter &A, Fighter *D) {
	Heart &h = H[A.id]; h.tired = h.ch != HC_SLY; if (A.arms < 1) return false; heartCount.shaken++;
	const bool alone = !friends(A); if (A.legs < 2) return kneels(A);
	switch (h.ch) { case HC_COWARD: if (rnd() < .75f && runs(A)) return true; break; case HC_BROKEN: if (rnd() < .25f && runs(A)) return true; break; case HC_LOYAL: if (!alone && rnd() < .5f) { h.shock = 0; h.base += .2f; h.tired = false; return false; } break; default: if (rnd() < .12f && runs(A)) return true; }
	return kneels(A);
}
bool heartThink(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {
	if (!lives(A.id)) return false; Heart &h = H[A.id]; Fighter *P = player(A);
	switch (h.st) {
	case HE_KNEEL: { w.f = norm(v3(0, .6f, -1)); w.ix = w.iy = 0; Act &X = acts[A.id]; const bool sly = h.ch == HC_SLY && !h.tired && h.t > 1.1f; X.nod = lerpf(X.nod, sly ? .12f : .34f + .05f * sinf(h.t * 5), .15f); if (sly) X.look = lerpf(X.look, sinf(h.t * 1.7f) > .2f ? .5f : 0, .2f); return true; }
	case HE_RUN: { if (A.stagger > 0) return false; if (flat(A.pos - h.was) < .4f * dt) h.jam += dt; h.was = A.pos; go(A, m, w, h.to, 1.15f, 1); w.f = norm(v3(.3f, -.5f, -.6f)); return true; }
	case HE_DRAG: { const float pull = .55f + .75f * fmaxf(0, sinf(A.walk * 2.6f + h.t * 3.4f)); w.f = norm(v3(.2f, -.4f, -1)); if (h.dying) { if (h.want == WANT_YOU && P) h.to = P->pos; if (h.asked || flat(h.to - A.pos) < .4f) { w.ix = w.iy = 0; w.face = false; w.yaw = 0; return true; } go(A, m, w, h.to, 2.4f * pull, 0); return true; }
		const V3 away = gateFor(A, h.to) >= 0 ? h.to : P ? A.pos * 2 - P->pos : A.pos; go(A, m, w, away, 2.2f * pull, 0); return true; }
	case HE_FREE: { m.st = M_GUARD; w.f = norm(v3(.25f, -.85f, -.4f)); w.e = v3(1, 0, 0); if (h.t < 1.5f && P) { w.ix = w.iy = 0; turnAway(A, w, P->pos - A.pos); return true; } if (!h.home) { w.ix = w.iy = 0; w.face = false; w.yaw = 0; return true; } const bool low = A.legs < 2; go(A, m, w, h.to, low ? 2.2f : .95f, low ? 0 : .35f); acts[A.id].nod = lerpf(acts[A.id].nod, .18f, .1f); return true; }
	case HE_NUMB: { w.f = norm(v3(.3f, -.7f, -.7f)); w.ix = 0; w.iy = -.25f; acts[A.id].nod = lerpf(acts[A.id].nod, .3f, .1f); if (h.t > 1.5f) { to(A, HE_FIGHT); h.shock += .1f; } return true; }
	case HE_HELLO: { /* you have met before */
		if (A.stagger > 0 || !P) return false; m.enter = 0; m.token = false; const float d = flat(P->pos - A.pos); w.f = norm(v3(.3f, -.6f, -.7f)); if (d > 3.6f && h.t < 3.5f) { mindWalk(A, m, w, placeWay(A.pos, P->pos), .95f); return true; }
		w.ix = w.iy = 0; if (!h.asked) { h.asked = true; h.t = 4; lets(A); speak(A, h.role == 1 ? T_GIFT : h.role == 2 ? T_WARN : T_QUIT, V_BREATH);
			if (h.role == 1) itemNew(h.seed & 1 ? W_POTION : W_MEAT, A.pos + v3(0, 1.2f, 0) + facing(A) * .3f, QID, norm(P->pos - A.pos) * fminf(d, 2.6f) + v3(0, 2.4f, 0));
			if (h.role == 2) for (auto &o : fighters) if (o.state == ALIVE && o.id != A.id && hostile(o, *P) && aside(*P, o.pos) > .9f && flat(o.pos - P->pos) < 4) stagger(o, .8f); }
		if (h.t > 5) { h.all = 1; goes(A, true); } return true; }
	case HE_HELP: { Fighter &o = fighters[(int)h.pal]; const float d = flat(o.pos - A.pos); if (A.stagger > 0 || o.state != ALIVE || o.fallen <= .1f || h.t > 3) { to(A, HE_FIGHT); return false; }
		go(A, m, w, o.pos, 1.2f, .6f); if (d < .95f) { o.fallen = .05f; heal(o, .08f); H[o.id].shock = fmaxf(0, H[o.id].shock - .2f); A.grab = .5f; speak(A, T_HELP, V_EFFORT); heartCount.help++; to(A, HE_FIGHT); } return true; }
	case HE_STAND: { Fighter &o = fighters[(int)h.pal]; if (!P || !heartKneels(h.pal) || h.t > 7 || m.st != M_GUARD || A.stagger > 0) { if (!heartKneels(h.pal) || h.t > 7) to(A, HE_FIGHT); return false; }
		if (mindDist(A, *P) < 1.7f && h.t > 1) return false; V3 d = P->pos - o.pos; d.y = 0; mindSee(A, *P, m, dt); mindGuard(A, *P, m, w); mindWalk(A, m, w, o.pos + norm(d) * 1.0f, 1.2f); return true; }
	}
	if (firePanic(A, m, w, dt)) return true;
	if (!settled(A, m)) return false;
	/* a friend who kneels or lies there */
	if (h.rest <= 0 && h.st == HE_FIGHT && P && !m.token && (h.ch == HC_LOYAL || h.ch == HC_BRAVE)) {
		h.rest = .5f; for (auto &o : fighters) { if (!lives(o.id) || o.id == A.id || flat(o.pos - A.pos) > 5) continue;
			if (o.fallen > .8f && H[o.id].st != HE_DEAD && flat(o.pos - A.pos) < flat(P->pos - A.pos) + 1.5f && rnd() < (h.ch == HC_LOYAL ? .8f : .15f)) { to(A, HE_HELP); h.pal = o.id; h.rest = 9; return heartThink(A, D, m, w, dt); }
			if (H[o.id].st == HE_KNEEL && H[o.id].ch != HC_SLY && h.ch == HC_LOYAL && rnd() < .7f) { bool taken = false; for (auto &q : H) taken |= q.on && q.st == HE_STAND; if (taken) continue; to(A, HE_STAND); h.pal = o.id; h.rest = 12; heartCount.stand++; speak(A, T_STAND, V_EFFORT); return heartThink(A, D, m, w, dt); } }
	}
	if ((h.nerve <= 0 && !h.firm || (!h.chose && A.blood < .42f && arenaCount(TEAM_ENEMY) == 1)) && !h.tired && P && h.st == HE_FIGHT) return gives(A) && breaks(A, D) && heartThink(A, D, m, w, dt);
	return false;
}
/* fear shows before anything happens: the guard shakes, he gives ground, looks round for the way out, drags a bad leg */
void heartShow(Fighter &A, Fighter *D, Mind &m, Wish &w, float dt) {
	if (!lives(A.id) || !D || m.enter > 0) return; Heart &h = H[A.id]; Act &X = acts[A.id]; const float fear = h.st == HE_RAGE ? 0 : clampf(1 - h.nerve / .5f, 0, 1);
	float leg = 0; for (int b : {THIGH_L, SHIN_L, THIGH_R, SHIN_R}) if (has(A.c, b)) { const Body &o = bodies[A.c.body[b]]; const float k = o.dmg / fmaxf(o.tough, .1f); if (k > fabsf(leg)) leg = b == THIGH_L || b == SHIN_L ? k : -k; }
	if (A.legs == 2 && fabsf(leg) > .35f && upright(A)) { X.roll = lerpf(X.roll, (leg > 0 ? .16f : -.16f) * fmaxf(0, sinf(A.walk)) * X.stride, .3f); if (m.st == M_GUARD) { w.ix *= .85f; w.iy *= .85f; w.run *= .4f; } }
	if (fear < .1f || m.st != M_GUARD || !upright(A)) return;
	const float t = game.clock * (1 + .1f * (A.id & 3)); w.f = norm(w.f + v3(sinf(t * 31) + .6f * sinf(t * 19.3f), sinf(t * 27.1f), 0) * (.055f * fear));
	if (!m.token) { w.iy = clampf(w.iy - .45f * fear, -1, 1); if (fmodf(t * .45f + h.seed % 7, 1) < .28f) { float y; V3 g = placeMid; if (placeGates()) g = placeGate(h.seed % placeGates(), y); const V3 l = g - A.pos; X.look = lerpf(X.look, clampf(-dot(norm(l), rightOf(A)) * 1.4f, -1, 1), fminf(1, 9 * dt)); X.clutch = A.blood < .6f && X.clutch < .3f ? .5f : X.clutch; if (A.blood < .6f && X.clutch <= .5f && X.limb == 0) X.limb = CHEST; } }
}
void heartHand(const Fighter &f, V3 &r, V3 &l) {
	if (!heartKneels(f.id)) return; const Heart &h = H[f.id]; const float tired = clampf(h.t * .25f, 0, 1) * .10f; r.y -= tired; l.y -= tired;
	if (h.ch == HC_SLY && !h.tired && h.t > 1.1f) { const float k = clampf((h.t - 1.1f) * 2.2f, 0, 1); r = lerp(r, v3(.10f, .98f, .24f), k); }       /* the sign: one hand up, the other behind his back */
	if (h.role == 9) l = v3(-.10f, 1.18f + .02f * sinf(h.t * 9), -.52f);
}
bool heartScare(int id, float much) {
	if (!lives(id) || out(H[id].st)) return false; Heart &h = H[id]; Fighter &A = fighters[id];
	if ((h.ch == HC_FURIOUS || h.ch == HC_LOYAL) && h.st != HE_RAGE && upright(A) && A.busy <= 0 && minds[id].st == M_GUARD && rnd() < .6f) { rages(A); return true; }
	h.shock += much; if (h.ch != HC_BRAVE) h.firm = h.firm && rnd() < .5f; if (h.st == HE_FIGHT && upright(A) && A.busy <= 0 && minds[id].st == M_GUARD) numb(A); return false;
}
void heartWait(int id) { if (!lives(id)) return; Heart &h = H[id]; if (h.st != HE_KNEEL && h.st != HE_DRAG) return; h.decide = fminf(h.decide, .5f); h.t = fminf(h.t, h.st == HE_DRAG ? 3.f : 4.f); }
void heartDecree(int id, bool death) { if (lives(id)) H[id].decreed = death; }
/* for tests and pictures */
void heartTry(int id, int ch, int st) {
	if (!lives(id)) return; Heart &h = H[id]; Fighter &A = fighters[id]; h.ch = ch; h.rec[3] = ch + 1; h.tired = h.firm = false; h.role = -1; A.stagger = 0;
	switch (st) { case HE_KNEEL: h.seed &= ~32; kneels(A); break; case HE_RUN: runs(A); break; case HE_RAGE: rages(A); break; case HE_NUMB: numb(A); break; case HE_DEAD: knockDown(A, v3(0, 1, 0), 1, -1); h.tired = true; to(A, HE_DEAD); A.fallen = 9; lets(A); break; default: to(A, st); }
}
