/* The armoury: what there is, what it costs, wearing it, and the screen with the turning knight. */
#include "armoury.h"
#include "arena.h"
#include "dress.h"
#include "info.h"
#include "input.h"
#include "mind.h"
#include "mode.h"
#include "place.h"
#include "sound.h"
#include "stage.h"
#include "ui.h"
#include "hud.h"
#include "intro.h"
#include <stdio.h>
#include <string.h>
#include <wiiuse/wpad.h>

/* ------------------------------------------------------------------ what there is */
const char *const slotNames[SLOTS] = {"Weapon", "Blade gift", "Left hand", "Shield", "Head", "Chest", "Shoulders", "Arms", "Legs", "Build", "Clothes", "Colours", "Face", "Sign"};
static const char *const slotIcon[SLOTS] = {"swords", "flame", "target", "shield", "helmet", "cuirass", "anvil", "arm", "boot", "bull", "feather", "drop", "eye", "crown"};
static constexpr u8 weaponList[] = {W_SWORD, W_AXE, W_MACE, W_SPEAR, W_DAGGER, W_DUAL, W_GREAT, W_HALBERD, W_HAMMER, W_FLAIL, W_RAPIER, W_SCIMITAR, W_FALX, W_CLEAVER, W_CLUB, W_TORCH, W_SCYTHE, W_FISH, W_EMBER, W_FROSTBRAND, W_KINGSWORD, W_BONESAW, W_KATANA, W_PICK, W_STAR, W_TRIDENT, W_SICKLES, W_ANCHOR, W_PAN, W_FLAMBERGE, W_THIRST, W_STORM};
static_assert(sizeof weaponList <= 32, "one bit each in the save");
static_assert(weaponList[WEAPONS + 5] == W_KATANA, "weaponOpen in gauntlet.cpp counts on it");
enum { ARMS_N = sizeof weaponList };
static const Ware gifts[FXS] = {{"None", "Plain steel. It has always been enough.", NULL, 0, "icons", "swords"}, {"Fire", "What you cut may burn.", NULL, 320, "icons", "flame"}, {"Frost", "Wounds slow them down.", NULL, 320, "icons", "frost"}, {"Poison", "They go on dying while you rest.", NULL, 260, "icons", "poison"},
	{"Leech", "A little of their blood becomes yours.", NULL, 420, "icons", "fangs"}, {"Thunder", "Now and then a blow stuns.", NULL, 420, "icons", "lightning"}, {"Holy light", "Hurts the dead most of all.", NULL, 280, "icons", "sun"}};
static const struct { Ware w; u8 id, n; } offs[] = {{{"Nothing", "An open hand.", NULL, 0, "icons", "fist"}, 0, 0}, {{"Bottles", "Four of them, all empty. Sadly.", NULL, 25, "things", "bottle"}, W_BOTTLE, 4}, {{"Rocks", "Three. The country is full of them.", NULL, 15, "things", "rock"}, W_ROCK, 3},
	{{"Knives", "Five throwing knives. Z or 2 throws.", NULL, 90, "weapons", "throwknife"}, W_KNIFE, 5}, {{"Throwing axes", "Three. They take limbs along.", NULL, 160, "weapons", "throwaxe"}, W_HATCHET, 3}, {{"Bombs", "Two. Count to three, but not aloud.", NULL, 240, "things", "bomb"}, W_BOMB, 2}};
static const Ware shields_[SHIELDS - 1] = {{"Round shield", "All-round. Best to throw.", NULL, 0, "things", "round"}, {"Buckler", "Small: parries, quick feet, quick bash.", NULL, 25, "things", "buckler"}, {"Heater", "All-round. Best to throw.", NULL, 50, "things", "heater"}, {"Kite shield", "Large: covers a lot, slow feet, hard bash.", NULL, 70, "things", "kite"},
	{"Tower shield", "Large: covers a lot, slow feet, hard bash.", NULL, 90, "things", "tower"}, {"Pavise", "Large: covers a lot, slow feet, hard bash.", NULL, 90, "things", "pavise"}, {"Spiked shield", "All-round. Its bash wounds.", "Win The wall in the campaign", 0, "things", "spiked"}};
static const struct { Ware w; u8 kind; } helms_[HELMS] = {{{"Bare head", "You see more, and so do they.", NULL, 0, "icons", "eye"}, 0}, {{"Great helm", "A bucket with a blessing.", NULL, 210, "icons", "helmet"}, AR_PLATE}, {{"Bascinet", "Smooth, so that blades slide off.", NULL, 170, "icons", "helmet"}, AR_PLATE},
	{{"Nasal helm", "Keeps the nose. The rest is up to you.", NULL, 45, "icons", "helmet"}, AR_LEATHER}, {{"Kettle hat", "Good against rain and arrows.", NULL, 80, "icons", "helmet"}, AR_MAIL}, {{"Barbute", "A frown made of steel.", NULL, 140, "icons", "helmet"}, AR_PLATE}, {{"Sallet", "Elegant. Your last picture will be, too.", NULL, 160, "icons", "helmet"}, AR_PLATE},
	{{"Horned helm", "No northman ever wore one. Nobody dares to say it.", NULL, 120, "icons", "bull"}, AR_MAIL}, {{"The Crown", "Heavier than it looks.", "Beat the king", 0, "icons", "crown"}, AR_GOLD}, {{"Fool's cap", "The bells give you away.", "Beat the Jester", 0, "icons", "star"}, AR_LEATHER}, {{"Hood", "They will remember the hood.", NULL, 20, "icons", "raven"}, AR_LEATHER},
	{{"Headsman's hood", "Still warm.", "Beat the Headsman", 0, "icons", "skull"}, AR_LEATHER}, {{"Laurel", "For somebody who has nothing to prove.", "Collect 40 stars", 0, "icons", "clover"}, AR_GOLD}, {{"Pumpkin", "Autumn has come for them.", "Win The turnip war", 0, "things", "pumpkin"}, AR_LEATHER}, {{"Bucket", "It was cleaner this morning.", NULL, 5, "icons", "helmet"}, AR_LEATHER},
	{{"Golden turnip", "Worth a village. Smells like one.", "Cut the seven golden turnips of the story", 0, "icons", "clover"}, AR_GOLD}};
static const Ware suits[ARMOR_SETS] = {{"Bare", "Light feet, long breath, short life.", NULL, 0, "icons", "feather"}, {"Leather", "Better than skin. It used to be skin.", NULL, 40, "icons", "cuirass"}, {"Mail", "Stops an edge. Not a hammer.", NULL, 110, "icons", "chain"}, {"Plate", "Nothing cuts it. It has to be knocked off.", NULL, 230, "icons", "cuirass"},
	{"Gold", "The finest there is. Everybody will want it.", NULL, 520, "icons", "crown"}, {"Bone", "Light and loud. They were soldiers, too.", "Beat the Bone King", 0, "icons", "bone"}};
static const Ware builds_[3] = {{"Light", "Quick feet, long breath. Heavy weapons drag.", NULL, 0, "icons", "feather"}, {"Medium", "No weakness, no gift.", NULL, 0, "icons", "swords"}, {"Heavy", "Hard to shake, strong with axe and hammer.", NULL, 0, "icons", "bull"}};
static const Ware styles[5] = {{"Plain", "As the smith made it.", NULL, 0, "icons", "cuirass"}, {"Dark steel", "Blackened. Nobody asks twice.", "Beat the Black Knight", 0, "icons", "moon"}, {"Gladiator", "More belt than armour.", NULL, 90, "icons", "arm"}, {"Rags", "Honest rags. Seen where no armour is.", NULL, 0, "icons", "feather"}, {"Gambeson", "Quilted, warm, itching. Seen where no armour is.", NULL, 30, "icons", "cuirass"}};
static const struct { Ware w; Col cloth, trim, trousers; } dyes[] = {
	{{"Mud", "The colour of home.", NULL, 0}, {134, 112, 88, 255}, {92, 70, 52, 255}, {112, 92, 78, 255}}, {{"Steel grey", "Says nothing, means it.", NULL, 0}, {124, 130, 146, 255}, {176, 44, 48, 255}, {92, 96, 110, 255}}, {{"Crimson", "Saves washing.", NULL, 0}, {168, 40, 42, 255}, {236, 206, 140, 255}, {96, 40, 42, 255}}, {{"Royal blue", "Blue costs more than bread.", NULL, 0}, {44, 86, 160, 255}, {236, 224, 190, 255}, {50, 58, 92, 255}},
	{{"Forest", "They never see you leave.", NULL, 30}, {62, 104, 62, 255}, {190, 160, 86, 255}, {74, 70, 52, 255}}, {{"Mustard", "Brave.", NULL, 30}, {206, 156, 48, 255}, {96, 44, 36, 255}, {104, 76, 50, 255}}, {{"Night", "For deeds that need no light.", NULL, 40}, {52, 48, 66, 255}, {132, 140, 170, 255}, {40, 38, 50, 255}}, {{"Violet", "Snails died for this.", NULL, 60}, {114, 66, 142, 255}, {226, 196, 120, 255}, {66, 48, 82, 255}},
	{{"Sea", "He has never seen it. Nobody here has.", NULL, 40}, {58, 134, 134, 255}, {240, 230, 206, 255}, {60, 82, 86, 255}}, {{"Bone white", "Clean for about a minute.", NULL, 50}, {222, 212, 190, 255}, {150, 36, 40, 255}, {168, 156, 134, 255}}, {{"Rose", "Say something. Go on.", NULL, 50}, {204, 104, 126, 255}, {250, 226, 206, 255}, {112, 62, 76, 255}}, {{"King's gold", "You wear his colours now.", "Win The doorman in the castle", 0}, {214, 168, 66, 255}, {120, 26, 34, 255}, {96, 30, 38, 255}}};
enum { DYES = sizeof dyes / sizeof dyes[0] };
static const struct { Ware w; u8 head, hair, beard, set; Col skin, hairC; } faces[] = {
	{{"Wat", "Everybody's cousin.", NULL, 0}, 0, 1, 2, SET_MAN, {226, 176, 140, 255}, {84, 52, 36, 255}}, {{"Odo", "Slept in a barn, looks it.", NULL, 0}, 1, 3, 0, SET_MAN, {198, 140, 102, 255}, {52, 40, 40, 255}}, {{"Berta", "Broke a mill once.", NULL, 0}, 5, 6, 0, SET_WOMAN, {244, 200, 168, 255}, {150, 74, 38, 255}}, {{"Mara", "Does not blink.", NULL, 0}, 6, 6, 0, SET_WOMAN, {146, 96, 70, 255}, {40, 32, 32, 255}},
	{{"Hob", "The beard is the older one.", NULL, 0}, 2, 0, 4, SET_MAN, {236, 184, 146, 255}, {176, 122, 62, 255}}, {{"Jory", "Too young. He says eighteen.", NULL, 0}, 3, 2, 0, SET_MAN, {236, 190, 156, 255}, {196, 160, 96, 255}}, {{"Kofi", "Came with a circus. The circus left.", NULL, 0}, 4, 1, 1, SET_MAN, {112, 74, 56, 255}, {36, 30, 32, 255}}, {{"Ansel", "Was a monk. Was asked to leave.", NULL, 0}, 7, 0, 3, SET_MAN, {238, 196, 164, 255}, {150, 146, 144, 255}},
	{{"Isolde", "Hair by nobody.", NULL, 0}, 6, 4, 0, SET_WOMAN, {238, 190, 154, 255}, {222, 190, 120, 255}}, {{"Tilda", "Cooks. Mostly for revenge.", NULL, 0}, 5, 2, 0, SET_WOMAN, {198, 140, 102, 255}, {110, 52, 40, 255}}};
enum { FACES = sizeof faces / sizeof faces[0] };
static const struct { Ware w; const char *name; } signs_[8] = {{{"Lion", "Roars on wood only.", NULL, 0}, "lion"}, {{"Boar", "Charges, regrets nothing.", NULL, 0}, "boar"}, {{"Lily", "Peaceful. Nobody believes it.", NULL, 0}, "lily"}, {{"Tower", "Stands about. Like you.", NULL, 0}, "tower"}, {{"Stag", "Ten points and a bad temper.", "Collect 10 stars", 0}, "stag"},
	{{"Eagle", "Sees the end coming.", "Collect 20 stars", 0}, "eagle"}, {{"Dragon", "There are none left. Guess why.", "Collect 55 stars", 0}, "dragon"}, {{"Arm and sword", "Your own sign. It suits you.", "Beat the king", 0}, "armsword"}};
const char *signName(int i) { return signs_[i & 7].name; }
Col signColour(int c) { return dyes[c < DYES ? c : 0].cloth; }

static const Look &deadWeight() { static Look l; return l; }
static ArmourySave &A = profile.armoury; static u32 serial = 1;
u32 armourySerial() { return serial; }
int wareWeapon(int id) { for (int i = 0; i < ARMS_N; i++) if (weaponList[i] == id) return i; return -1; }
int wareCount(int s) { static const u8 n[SLOTS] = {ARMS_N, FXS, sizeof offs / sizeof offs[0], SHIELDS, HELMS, ARMOR_SETS, ARMOR_SETS, ARMOR_SETS, ARMOR_SETS, 3, 5, DYES, FACES, 8}; return n[s]; }
Ware wareOf(int s, int i) {
	switch (s) {
	case SL_WEAPON: {
		const int id = weaponList[i]; const Weapon &W = weapons[id]; Ware w = {W.name, W.desc, NULL, W.price, "weapons", weaponPicture(id)};
		if (id == W_FISH) w.deed = "Win The fish market"; if (id == W_EMBER) w.deed = "Win The foundry"; if (id == W_FROSTBRAND) w.deed = "Beat the Cold Count"; if (id == W_KINGSWORD) w.deed = "Beat the king"; if (id == W_BONESAW) w.deed = "Win Feeding time in the crypt"; return w; }
	case SL_FX: return gifts[i];
	case SL_OFF: return offs[i].w;
	case SL_SHIELD: { static const Ware none = {"No shield", "Nothing to hide behind. Nothing to carry.", NULL, 0, "icons", "fist"}; return i < SHIELDS - 1 ? shields_[i] : none; }      /* the last one: Look::NO_SHIELD */
	case SL_HELM: return helms_[i].w;
	case SL_CHEST: return suits[i];
	case SL_SHOULDERS: case SL_ARMS: { Ware w = suits[i]; w.price = w.price * 45 / 100; w.price -= w.price % 5; return w; }
	case SL_LEGS: { Ware w = suits[i]; w.price = w.price * 60 / 100; w.price -= w.price % 5; return w; }
	case SL_BUILD: return builds_[i];
	case SL_STYLE: return styles[i];
	case SL_COLOUR: { Ware w = dyes[i].w; w.atlas = "icons"; w.pic = "drop"; return w; }
	case SL_FACE: { Ware w = faces[i].w; w.atlas = "icons"; w.pic = "eye"; return w; }
	default: { Ware w = signs_[i].w; w.atlas = "signs"; w.pic = signs_[i].name; return w; }
	}
}
/* which word and which bit remembers it */
static u32 *bitOf(int s, int i, u32 &bit) {
	bit = 1u << i;
	switch (s) {
	case SL_WEAPON: return &A.weapons; case SL_FX: return &A.fxOwned; case SL_OFF: return &A.offs; case SL_SHIELD: return &A.shields; case SL_HELM: return &A.helms; case SL_COLOUR: return &A.colours; case SL_SIGN: return &A.signs;
	case SL_STYLE: bit = 1u << (8 + i); return &A.offs;
	case SL_CHEST: case SL_SHOULDERS: case SL_ARMS: case SL_LEGS: bit = 1u << ((s - SL_CHEST) * ARMOR_SETS + i); return &A.armorOwned;
	}
	return NULL;
}
bool wareOwned(int s, int i) { const Ware w = wareOf(s, i); if (!w.price && !w.deed) return true; u32 bit, *p = bitOf(s, i, bit); return !p || (*p & bit); }
bool grant(int s, int i) { if (i < 0 || wareOwned(s, i)) return false; u32 bit, *p = bitOf(s, i, bit); if (!p) return false; *p |= bit; serial++; return true; }
int wareWorn(const Worn &w, int s) {
	switch (s) {
	case SL_WEAPON: { int k = wareWeapon(w.weapon); return k < 0 ? 0 : k; } case SL_FX: return w.fx; case SL_OFF: return w.off; case SL_SHIELD: return w.shieldKind; case SL_HELM: return w.helm; case SL_BUILD: return w.build; case SL_STYLE: return w.wear; case SL_COLOUR: return w.colour; case SL_FACE: return w.face; case SL_SIGN: return w.sign;
	default: return w.armor[A_CHEST + s - SL_CHEST];
	}
}
void warePut(Worn &w, int s, int i) {
	switch (s) {
	case SL_WEAPON: w.weapon = weaponList[i]; break; case SL_FX: w.fx = i; break; case SL_OFF: w.off = i; break; case SL_SHIELD: w.shieldKind = i; break; case SL_HELM: w.helm = i; w.armor[A_HELM] = helms_[i].kind; break; case SL_BUILD: w.build = i; break;
	case SL_STYLE: w.wear = i; break; case SL_COLOUR: w.colour = i; break; case SL_FACE: w.face = i; break; case SL_SIGN: w.sign = i; break; default: w.armor[A_CHEST + s - SL_CHEST] = i;
	}
}
void goldAdd(int g) { profile.gold = (u32)clampf((float)profile.gold + g, 0, 999999); if (g > 0) profile.earned += g; }

/* ------------------------------------------------------------------ wearing it */
void armouryBegin() {
	memset(&A, 0, sizeof A); A.weapons = 1;
	A.worn[0].weapon = A.worn[1].weapon = W_SWORD; A.worn[0].build = A.worn[1].build = 1; A.worn[0].wear = A.worn[1].wear = WEAR_RAGS; A.worn[1].colour = 3; A.worn[1].face = 2; A.worn[1].sign = 3;
}
void wornKit(const Worn &w, Kit &k, Look &l) {
	memset(&k, 0, sizeof k); k.weapon = w.weapon < W_ALL ? w.weapon : 0; k.build = w.build < 3 ? w.build : 1; for (int i = 0; i < ARMORS; i++) k.armor[i] = w.armor[i] < ARMOR_SETS ? w.armor[i] : 0;
	k.helmet = k.armor[A_HELM]; k.plate = k.armor[A_CHEST] >= AR_PLATE; k.fx = weapons[k.weapon].fx ? weapons[k.weapon].fx : w.fx < FXS ? w.fx : 0; const auto &o = offs[w.off < wareCount(SL_OFF) ? w.off : 0]; k.off = o.id; k.offN = o.n;
	const auto &f = faces[w.face < FACES ? w.face : 0]; const auto &d = dyes[w.colour < DYES ? w.colour : 0];
	l = Look(); l.skin = f.skin; l.hairC = f.hairC; l.head = f.head; l.hair = f.hair; l.beard = f.beard; l.set = f.set; l.cloth = d.cloth; l.trim = d.trim; l.trousers = d.trousers; l.boots = {78, 58, 48, 255}; l.face = f.beard ? 3 : 0; l.build = k.build;
	l.helm = w.helm < HELMS ? w.helm : 0; l.shieldKind = w.shieldKind + 1; l.wear = w.wear;
}
void armouryKit(Kit &k, Look &l, int player) { wornKit(A.worn[player & 1], k, l); }
void armouryWear(bool two) {
	for (int p = 0; p < 2; p++) {
		Side &d = game.side[1 - p]; armouryKit(d.kit, d.look, p); d.dressed = true; d.mods = Mods();
		if (two) { d.look.cloth = p ? Col{44, 86, 160, 255} : Col{166, 42, 42, 255}; d.look.trousers = p ? Col{50, 58, 92, 255} : Col{92, 42, 44, 255}; }
	}
}
void wareTraits(const Worn &w, float b[7]) {
	Kit k; Look l; wornKit(w, k, l); const Weapon &W = weapons[k.weapon]; const Build &B = builds[k.build]; for (int i = 0; i < 4; i++) b[i] = W.show[i] * .1f;
	float load = 0, hard = 0; for (int i = 0; i < ARMORS; i++) { const ArmorSet &s = armorSets[k.armor[i]]; const float part = i == A_CHEST ? 1 : i == A_HELM ? .8f : .45f; hard += s.tough * part; if (i != A_HELM) load += s.weight * (i == A_CHEST ? 1 : .35f); }
	b[4] = clampf(hard / 100 + (B.tough - .85f) * .5f + .04f, 0, 1); b[5] = clampf((B.speed * (1 - load) * (k.armor[A_HELM] ? 1 : 1.03f) - .62f) * 1.75f, 0, 1); b[6] = clampf(W.show[4] * .05f + (B.stamina * (1 - 1.75f * load) - .5f) * .7f, 0, 1);
}

static int whose;      /* who is dressed here: 0 the player, 1 a friend who plays along */
/* ------------------------------------------------------------------ trying it out */
static void stillBrain(Fighter &F, Fighter *D, Mind &m, Wish &w, float dt) { if (mindBusy(F, D, m, w, dt) || !D) return; mindGuard(F, *D, m, w); w.f = norm(v3(.25f, .2f, -1)); w.ix = w.iy = 0; }
static Foe straw; static float gone;
static void tryStart(int pad, int) {
	introNone(); armouryKit(game.side[1].kit, game.side[1].look, whose); openFight(pad); straw = Foe(); straw.name = "Volunteer"; straw.hint = ""; straw.look.skin = {226, 176, 140, 255}; straw.look.cloth = {170, 150, 110, 255}; straw.look.trousers = {112, 92, 78, 255}; straw.look.boots = {78, 52, 42, 255}; straw.look.trim = {120, 84, 60, 255}; straw.look.helm = HELM_BUCKET; straw.look.wear = WEAR_GAMBESON;
	straw.kit.build = 1; straw.kit.weapon = W_CLUB; straw.kit.armor[A_HELM] = AR_LEATHER; straw.brain = stillBrain; straw.health = 1.2f; straw.points = 0; gone = 9;
}
static bool tryStep(float dt, const Nav &) {
	if (arenaClear() && (gone += dt) > 1.6f) { gone = 0; Spawn s; s.type = &straw; s.placed = true; float yaw; V3 p = me.pos + rot(rotY(me.yaw), v3(0, 0, -2.0f)); (void)yaw; s.at = placeClamp(p, .5f); s.yaw = me.yaw + (float)M_PI; spawn(s); dust(s.at, 8, 1); }
	if (me.blood < 1) heal(me, dt); return true;
}
static void tryHud(int slot, float, float) { hudInfo(slot, "Volunteer", "1  Back to the armoury"); }
static const Mode tryOut = {"Try it out", tryStart, tryStep, NULL, tryHud, NULL, NULL, true};

/* ------------------------------------------------------------------ the screen */
static int slot, item, top[2]; static bool inside, tried;      /* tried: comes back from trying it out, to the same shelf */ static Worn show; static u32 shownSerial; static float turn, turnTo, said, gold_, close_; static const char *word; static Col wordC;
static V3 spot; static float spotYaw;
static void tellHere(const char *s, Col c) { word = s; wordC = c; said = 1.8f; }
static void dressShow() {
	Kit k; Look l; wornKit(show, k, l); if (slot == SL_FACE && inside) k.armor[A_HELM] = 0, k.helmet = false;
	k.shield = slot == SL_SHIELD && inside && weapons[k.weapon].shield > 0; if (slot == SL_SHIELD && inside && !k.shield) { k.weapon = W_SWORD; k.shield = true; } if (l.shieldKind == Look::NO_SHIELD) k.shield = false;
	stageCast(0, l, k, spot, spotYaw + turn, slot == SL_SHIELD && inside ? ST_GUARD : ST_REST); shownSerial = serial;
}
/* camera: the knight stands to the right, the part that is chosen fills the free space above the text */
static void look(float dt) {
	static const float focus[SLOTS][2] = {{1.0f, 2.05f}, {1.1f, 1.75f}, {1.0f, 1.5f}, {1.1f, 1.35f}, {1.67f, .66f}, {1.24f, 1.0f}, {1.36f, .86f}, {1.1f, 1.0f}, {.52f, 1.2f}, {.93f, 2.0f}, {.93f, 2.0f}, {.93f, 2.0f}, {1.63f, .56f}, {.93f, 2.0f}};
	static float y = 1, h = 2; const float *f = inside ? focus[slot] : focus[SL_BUILD]; if (menuFresh()) { y = f[0]; h = f[1]; close_ = 1; } y = lerpf(y, f[0], fminf(1, 6 * dt)); h = lerpf(h, f[1], fminf(1, 6 * dt));
	V3 eye, at; float fov; stageView("menu", 0, eye, at, fov); fov = 40; const float T = tanf(fov * .5f * M_PI / 180), far = h / (2 * T * .46f); V3 F = at - eye; F.y = 0; F = norm(F); V3 R = norm(cross(F, v3(0, 1, 0)));
	V3 mid = spot + v3(0, y, 0) - R * (far * T * .60f) - v3(0, far * T * .40f, 0); stageDraw(dt, mid - F * far + v3(0, .10f * far, 0), mid, fov); gfx2D();
}
static void begin_() {  modeArena("forge"); V3 eye, at; float fov; stageView("menu", 0, eye, at, fov); spot = stageSpot(eye, at, 4.6f, .3f, &spotYaw); turn = turnTo = -.35f; }
static void coinAt(float x, float y, float s) { uiPicMid("things", "coin", x, y, s, s); }
static void traits(float x, float y, float w) {
	static const char *const name[7] = {"Reach", "Speed", "Power", "Guard", "Armour", "Feet", "Breath"}; float a[7], b[7]; wareTraits(A.worn[whose], a); wareTraits(show, b); const bool gear = slot >= SL_HELM; const int from = gear ? 4 : 0, n = gear ? 3 : 4;
	if (slot == SL_SHIELD) {      /* cover, breath, bash, throw: beside those of the shield he has now */
		InfoBar p[5], q[5]; const int is = A.worn[whose].shieldKind, will = show.shieldKind; if (will >= SHIELDS - 1) return; shieldBars(is >= SHIELDS - 1 ? 0 : is + 1, p); shieldBars(will + 1, q);
		for (int i = 0; i < 4; i++) { const float X = x + (i & 1) * w * .5f, Y = y + 4 + (i >> 1) * 18, bw = w * .5f - 74, lo = fminf(p[i].is, q[i].is), hi = fmaxf(p[i].is, q[i].is); text(F_TEXT, X, Y - 4, 18, DIM, -1, "%s", q[i].name); rect(X + 64, Y + 2, bw, 10, {10, 5, 8, 220}); rect(X + 65, Y + 3, (bw - 2) * lo, 8, {236, 186, 92, 255}); if (hi - lo > .004f) rect(X + 65 + (bw - 2) * lo, Y + 3, (bw - 2) * (hi - lo), 8, q[i].is > p[i].is ? Col{120, 220, 110, 255} : Col{214, 60, 52, 255}); }
		return;
	}
	if (slot >= SL_STYLE || slot == SL_FX || slot == SL_OFF) return;
	for (int i = 0; i < n; i++) {
		const int k = from + i; const float X = x + (i & 1) * w * .5f, Y = y + (i >> 1) * 20, bw = w * .5f - 74; text(F_TEXT, X, Y - 4, 19, DIM, -1, "%s", name[k]);
		rect(X + 64, Y + 2, bw, 10, {10, 5, 8, 220}); const float lo = fminf(a[k], b[k]), hi = fmaxf(a[k], b[k]); rect(X + 65, Y + 3, (bw - 2) * lo, 8, {236, 186, 92, 255}); if (hi - lo > .004f) rect(X + 65 + (bw - 2) * lo, Y + 3, (bw - 2) * (hi - lo), 8, b[k] > a[k] ? Col{120, 220, 110, 255} : Col{214, 60, 52, 255});
	}
}
static void act(int pad) {
	Worn &w = A.worn[whose]; const Ware q = wareOf(slot, item);
	if (wareOwned(slot, item)) { if (wareWorn(w, slot) == item) { play(U_BACK); inside = false; return; } warePut(w, slot, item); serial++; play(slot == SL_WEAPON ? S_DRAW : slot <= SL_LEGS && slot >= SL_SHIELD ? S_MAIL : U_OK, .8f); inputRumble(pad, .12f); return; }
	if (q.deed) { play(U_DENIED); tellHere(q.deed, BAD); return; }
	if ((int)profile.gold < q.price) { static char s[40]; snprintf(s, sizeof s, "You need %d more gold", q.price - (int)profile.gold); play(U_DENIED); tellHere(s, BAD); return; }
	profile.gold -= q.price; grant(slot, item); warePut(w, slot, item); serial++; play(U_BUY); play(S_COINS, .6f); inputRumble(pad, .2f); tellHere("Bought, and in use", GREEN);
}
bool armouryMenu(const Nav &nav, float dt) {
	if (menuFresh()) { begin_(); show = A.worn[whose]; inside = inside && tried; tried = false; gold_ = profile.gold; dressShow(); }
	const int n = inside ? wareCount(slot) : SLOTS; int &at = inside ? item : slot; const int was = at; menuMove(at, n, nav); if (at != was) said = 0;
	if (nav.dx) { turnTo += nav.dx * .8f; play(U_MOVE, .5f, 1.3f); }
	for (auto &p : pads) if (p.conn && p.mp) { const float roll = rot(p.q, v3(1, 0, 0)).y; if (fabsf(roll) > .35f && fabsf(roll) < 1.1f) turnTo -= roll * dt * 2.6f; break; }    /* tilting the remote turns him too */
	turn = lerpf(turn, turnTo, fminf(1, 7 * dt)); stageTurn(0, spotYaw + turn);
	bool back = false;
	if (nav.ok) { if (inside) act(nav.pad); else { play(U_OK); inside = true; item = wareWorn(A.worn[whose], slot); top[1] = 0; } } else if (nav.back) { if (inside) { play(U_BACK); inside = false; said = 0; } else back = true; }
	for (int i = 0; i < 4; i++) if (pads[i].conn && (pads[i].down & WPAD_BUTTON_PLUS) && !back) { play(U_READY); tried = true; modeStart(tryOut, i); }
	for (int i = 0; i < 4; i++) if (pads[i].conn && (pads[i].down & WPAD_BUTTON_MINUS) && !back) { whose ^= 1; play(U_CARD); inside = false; said = 0; turnTo = turn + 6.283f; dressShow(); }
	Worn w = A.worn[whose]; if (inside) warePut(w, slot, item); static int ds; static bool di; if (memcmp(&w, &show, sizeof w) || ds != slot || di != inside || shownSerial != serial) { show = w; ds = slot; di = inside; dressShow(); }
	look(dt);
	/* the list */
	const float L = uiLeft(), R = uiRight(); text(F_TITLE, L + 6, 6, 44, GOOD, -1, "%s", inside ? slotNames[slot] : whose ? "Your friend" : "Armoury");
	gold_ = fabsf(gold_ - profile.gold) < 1 ? (float)profile.gold : lerpf(gold_, profile.gold, fminf(1, 8 * dt)); coinAt(R - 18, 28, 32); char purse[12]; snprintf(purse, sizeof purse, "%d", (int)(gold_ + .5f)); text(F_TITLE, R - 38, 14, 28, GOOD, 1, "%s", purse); uiCrest(R - 38 - fmaxf(textW(F_TITLE, 28, purse), textW(F_TITLE, 28, "000")) - 58, 6, 44, A.worn[whose].sign, signColour(A.worn[whose].colour));
	const int shown = inside ? 8 : 10; const float h = inside ? 42 : 34; int &t = top[inside]; const int cur = inside ? item : slot, cnt = inside ? wareCount(slot) : SLOTS; if (cur < t) t = cur; if (cur >= t + shown) t = cur - shown + 1; if (t > cnt - shown) t = cnt > shown ? cnt - shown : 0;
	uiNine("panel", L, 56, 300, 360, 26); const bool more = cnt > shown; const float rw = more ? 266 : 278, rr = L + rw + 2;      /* the bar has its own place beside the rows */
	for (int i = 0; i < shown && t + i < cnt; i++) {
		const int k = t + i; const float y = 65 + i * h; const bool on = k == cur; if (on) { rect(L + 11, y, rw, h - 2, {150, 36, 38, 200}); rect(L + 11, y, 4, h - 2, GOOD); }
		if (!inside) {
			const Ware q = wareOf(k, wareWorn(A.worn[whose], k)); uiPicMid("icons", slotIcon[k], L + 32, y + 16, 24, 24, on ? GOOD : Col{255, 236, 210, 160}); text(F_TEXT, L + 50, y + 4, 22, on ? GOOD : DIM, -1, "%s", slotNames[k]);
			const float room = rr - L - 58 - textW(F_TEXT, 22, slotNames[k]) - 6; fitText(F_TITLE, rr, y + 4, 23, room, WHITE, 1, q.name);
		} else {
			const Ware q = wareOf(slot, k); const bool own = wareOwned(slot, k), worn = wareWorn(A.worn[whose], slot) == k; const Col c = on ? GOOD : own ? WHITE : DIM; float x = L + 58;
			if (slot == SL_WEAPON) { uiWeapon(weaponList[k], L + 16, y + 3, 68, {255, 255, 255, (u8)(own ? 255 : 150)}); x = L + 90; }
			else if (slot == SL_COLOUR) { rect(L + 20, y + 8, 14, 24, dyes[k].cloth); rect(L + 34, y + 8, 8, 24, dyes[k].trim); rect(L + 42, y + 8, 8, 24, dyes[k].trousers); }
			else if (slot == SL_FACE) { rect(L + 20, y + 8, 20, 24, faces[k].skin); rect(L + 40, y + 8, 10, 24, faces[k].hairC); }
			else if (q.pic) uiPicMid(q.atlas, q.pic, L + 35, y + 20, !strcmp(q.atlas, "weapons") ? 44 : 32, !strcmp(q.atlas, "weapons") ? 22 : 32, slot == SL_SIGN ? c : Col{255, 255, 255, (u8)(own ? 255 : 150)});
			float r = rr; if (worn) { uiPicMid("buttons", "done", r - 12, y + 20, 28, 28); r -= 30; } else if (!own && q.deed) { uiPicMid("buttons", "lock", r - 12, y + 20, 26, 26); r -= 30; } else if (!own) { char s[12]; snprintf(s, sizeof s, "%d", q.price); coinAt(r - 11, y + 20, 22); text(F_TEXT, r - 25, y + 8, 22, (int)profile.gold >= q.price ? GOOD : BAD, 1, "%s", s); r -= 30 + textW(F_TEXT, 22, s); }
			fitText(F_TITLE, x, y + 6, 25, r - x - 4, c, -1, q.name);
		}
	}
	if (more) { rect(L + 282, 66, 5, 338, {10, 5, 8, 200}); rect(L + 282, 66 + 338.f * t / cnt, 5, 338.f * shown / cnt, {214, 164, 72, 230}); }
	/* what it is */
	const float X = L + 306, W = R - X; const Ware q = wareOf(slot, inside ? item : wareWorn(A.worn[whose], slot)); const bool own = !inside || wareOwned(slot, item), worn = !inside || wareWorn(A.worn[whose], slot) == item, rich = (int)profile.gold >= q.price;
	uiNine("panel", X, 254, W, 162, 24); fitText(F_TITLE, X + 20, 263, 28, W - 40, GOOD, -1, q.name);
	/* whose it is, or what it takes: a small picture and a few words */
	if (inside) {
		char b[72]; const char *atlas = "things", *pic = "coin"; Col c = GOOD;
		if (worn) { snprintf(b, sizeof b, "In use"); atlas = "buttons"; pic = "done"; c = GREEN; } else if (own) { snprintf(b, sizeof b, "Yours"); pic = NULL; c = WHITE; } else if (q.deed) { snprintf(b, sizeof b, "Locked. %s", q.deed); atlas = "buttons"; pic = "lock"; c = BAD; }
		else if (rich) snprintf(b, sizeof b, "%d gold", q.price); else { snprintf(b, sizeof b, "%d gold. You have %d", q.price, (int)profile.gold); c = BAD; }
		if (said > 0) { said -= dt; snprintf(b, sizeof b, "%s", word); c = wordC; }
		if (pic) uiPicMid(atlas, pic, X + 30, 304, 20, 20); fitText(F_TEXT, X + (pic ? 45 : 20), 293, 21, W - (pic ? 65 : 40), c, -1, b);
	}
	uiWrap(F_TEXT, X + 20, inside ? 319 : 297, 20, W - 38, WHITE, -1, q.text, 1.0f);
	const Weapon &held = weapons[A.worn[whose].weapon < W_ALL ? A.worn[whose].weapon : 0]; char note[72] = "";
	if (slot == SL_SHIELD) snprintf(note, sizeof note, held.shield > 0 ? (inside ? item : wareWorn(A.worn[whose], slot)) == SHIELDS - 1 ? "" : "" : "No shield with this weapon: %s", held.name); else if (slot == SL_FX && held.fx) snprintf(note, sizeof note, "%s always keeps its own gift.", held.name);
	if (*note) fitText(F_TEXT, X + 20, 374, 19, W - 40, slot == SL_SHIELD && held.shield > 0 ? DIM : BAD, -1, note);
	traits(X + 20, 369, W - 36);
	infoWare(slot, inside ? item : wareWorn(A.worn[whose], slot));
	menuFoot(!inside ? whose ? "stick_any Choose  a Change  plus Try it out  minus For you  b Back" : "stick_any Choose  a Change  plus Try it out  minus For your friend  b Back" : worn ? "stick_any Choose  a Done  pad_sides Turn  plus Try it out  b Back" : own ? "stick_any Choose  a Wear  pad_sides Turn  plus Try it out  b Back" : q.deed || !rich ? "stick_any Choose  pad_sides Turn  b Back" : "stick_any Choose  a Buy  pad_sides Turn  b Back");
	return !back;
}
