/* The gauntlet, see gauntlet.h: the order of a run, waves, what lies between them, gold, renown. No drawing here (gauntlet_ui.cpp), so that tools/sim can play it. */
#include "cleaner.h"
#include "gauntlet.h"
#include "kin.h"
#include "bosses.h"
#include "encounter.h"
#include "fx.h"
#include "heart.h"
#include "hud.h"
#include "intro.h"
#include "profile.h"
#include "rules.h"
#include "style.h"
#include <stdio.h>
#include <string.h>
#include <wiiuse/wpad.h>

Run run; float autoWait = 3; int autoPick = -1, gauntletFrom = 1; static u32 seen; static Style styleKept[2]; static Fury furyKept[2]; static int lastArena[2] = {-1, -1};
int players() { return run.pad[1] >= 0 ? 2 : 1; }
static Player &who(int s) { return run.each[s & 1]; }
/* the first player, then the second if there is one */
#define EACH(s) for (int s = 1; s > 1 - players(); s--)

/* ------------------------------------------------------------------ for good */
const Upgrade upgrades[UPGRADES] = {
	{"Thick Skin", "heart", "8% more health in every run.", 4, {8, 16, 30, 50}},
	{"Strong Arm", "fist", "6% more damage in every run.", 3, {12, 25, 45}},
	{"Good Surgeon", "potion", "You heal 6% more after each wave.", 3, {10, 20, 40}},
	{"Second Thoughts", "scroll", "One more time new cards in every run.", 3, {8, 18, 35}},
	{"Full Purse", "coin", "You begin with 40 more gold.", 3, {6, 14, 25}},
	{"Old Armour", "cuirass", "You begin in leather, then in mail, then in plate.", 3, {10, 24, 45}},
	{"Weapon Rack", "swords", "More weapons to begin with.", 4, {5, 10, 18, 28}},
	{"Old Books", "star", "One more family of boons can be found.", 4, {6, 12, 20, 30}},
	{"Keen Eye", "eye", "You find better boons.", 3, {14, 28, 50}},
	{"First Gift", "clover", "You choose a boon before the first wave.", 1, {25}},
	{"Duets", "lightning", "Two families together can give a duet.", 1, {15}},
	{"Stubborn", "bull", "Once in every run you get up again.", 1, {80}},
};
static GauntletSave &kept() { return profile.gauntlet; }
int upgradeLevel(int id) { return kept().upgrades[id] > upgrades[id].most ? upgrades[id].most : kept().upgrades[id]; }
int upgradePrice(int id) { int l = upgradeLevel(id); return l >= upgrades[id].most ? 0 : upgrades[id].cost[l]; }
bool upgradeBuy(int id) {
	const int p = upgradePrice(id); if (!p || kept().renown < p) return false;
	kept().renown -= p; kept().upgrades[id]++; profileSave(); return true;
}
bool weaponOpen(int w) {
	static const u8 from[WEAPONS] = {0, 0, 0, 1, 0, 2, 3, 4, 4, 2, 2, 1, 3, 3, 1, 3, 4};      /* level of the rack */
	if (w >= W_KATANA && choosable(w)) return upgradeLevel(UP_RACK) >= 4 || profile.armoury.weapons >> (WEAPONS + 5 + w - W_KATANA) & 1;      /* their place in the list of armoury.cpp, behind the fish and the four famous ones */
	return w >= 0 && w < WEAPONS && (upgradeLevel(UP_RACK) >= from[w] || profile.armoury.weapons >> w & 1);
}
u32 familiesOpen() {
	static const u8 book[4] = {FA_THUNDER, FA_CROWD, FA_THROW, FA_BONE}; u32 m = (1 << FAMILIES) - 1;
	for (int i = upgradeLevel(UP_BOOKS); i < 4; i++) m &= ~(1u << book[i]);
	return m;
}

/* ------------------------------------------------------------------ names */
const GiftInfo giftInfo[GIFTS] = {{"A strong boon", "star", {255, 190, 178, 255}}, {"A heavy purse", "coin", {255, 206, 76, 255}}, {"Meat and a surgeon", "heart", {238, 90, 84, 255}}, {"A fine weapon", "swords", {200, 220, 240, 255}},
	{"Armour", "cuirass", {180, 200, 224, 255}}, {"Renown", "crown", {255, 230, 150, 255}}, {"A second heart", "heart", {255, 150, 200, 255}}};
const ArenaInfo arenaInfo[9] = {{"pit", "The Village Pit"}, {"yard", "The Training Yard"}, {"forest", "The Bandit Camp"}, {"bridge", "The Long Bridge"}, {"crypt", "The Crypt"}, {"snow", "The Frozen Ruin"}, {"colosseum", "The Grand Arena"}, {"forge", "The Foundry"}, {"throne", "The King's Hall"}};
const char *arenaTitle(const char *n) { for (auto &a : arenaInfo) if (n && !strcmp(a.name, n)) return a.title; return ""; }
const TwistInfo twistInfo[TWISTS] = {{"Quick feet", "They all move faster"}, {"Fed on meat", "They all have more blood"}, {"Gifted", "Many blades glow"}, {"Last word", "The dead explode"},
	{"Thunderstorm", "Watch the ground. Lightning strikes"}, {"Drunken surgeon", "You heal only half"}, {"Archers", "Somebody always shoots"}, {"No manners", "More of them strike at once"}};
void dareText(const Dare &d, char *to, int size) {
	static const char *const t[DARES] = {"", "Take %d heads", "Lose no more than %d%% health", "Be done in %d seconds", "Kill %d in a row, quickly", "Cut off %d limbs", "Kick them down %d times"};
	snprintf(to, size, t[d.kind], d.need);
}
static const char *const fxWord[FXS] = {"", "Burning ", "Frozen ", "Poisoned ", "Thirsty ", "Thunder ", "Holy "};
void wareText(const PedWare &w, char *name, char *text, int size) {
	static const char *const n[] = {"", "Bandage", "Roast and wine", "", "", "Sealed scroll", "Loaded dice", "Throwing knives", "Bombs", "A jar with a heart"};
	static const char *const t[] = {"", "Heals 35% at once.", "Heals everything, limbs too.", "", "", "Three rare boons, choose one.", "One more time new cards.", "Six of them. Z or 2 throws.", "Three of them. Z or 2 throws. Step back.", "It still beats. You get up once more."};
	if (w.kind == WA_WEAPON) { snprintf(name, size, "%s%s", fxWord[w.fx], weapons[w.id].name); snprintf(text, size, "%s", weapons[w.id].desc); return; }
	if (w.kind == WA_ARMOR) { static const char *const part[ARMORS] = {"helmet", "breastplate", "shoulders", "sleeves", "leggings"}; const char *s = armorSets[w.fx].name; snprintf(name, size, "%s %s", s, part[w.id]); if (*name >= 'a') *name -= 32; snprintf(text, size, "Holds back blows until it falls off."); return; }
	snprintf(name, size, "%s", n[w.kind]); snprintf(text, size, "%s", t[w.kind]);
}

/* ------------------------------------------------------------------ small things */
static void banner(const char *big, const char *small, float t = 2.6f) { snprintf(run.text, sizeof run.text, "%s", big); snprintf(run.small, sizeof run.small, "%s", small ? small : ""); run.banner = t; hudBanner(big, small, run.boss >= 0 ? Col{255, 150, 130, 255} : Col{255, 214, 120, 255}, t); }
static void phase(Phase p) { run.phase = p; run.t = 0; }
static int gold(int s, float x) { x *= boonsGold(s); const int was = bags[s].gold; bags[s].gold += x; run.gold += (int)x; return (int)bags[s].gold - was; }
static float level() { return run.wave + (run.danger - 1) * 1.2f; }
float runHard() {
	const float w = level(); static const float set[3] = {.84f, 1, 1.18f};
	const float over = fmaxf(0, w - LAST);
	return (.56f + .023f * w + .0024f * w * w + .13f * over + .012f * over * over) * (players() == 2 ? 1.08f + .03f * w : 1) * set[profile.set.difficulty > 2 ? 1 : profile.set.difficulty];
}
static float luck() { return .5f * upgradeLevel(UP_EYE) + fminf(run.wave * .07f, 2) + (run.danger - 1) * .4f; }
/* who waits at the end of an arena; the first time only a big fellow and his friends */
static int waiting() {
	static const u8 order[5][2] = {{0, 0}, {BOSS_HEADSMAN, BOSS_TWINS}, {BOSS_MORCANT, BOSS_JESTER}, {BOSS_BONEKING, BOSS_BONEKING}, {BOSS_MADKING, BOSS_MADKING}};
	const int st = run.wave / STAGE + 1; return st == 1 ? -1 : st <= 5 ? order[st - 1][rand() & 1] : rand() % BOSSES;
}
static int inStage() { return (run.wave - 1) % STAGE + 1; }
static bool stands(int s) { return fighters[s].player && fighters[s].state == ALIVE; }
/* health that comes back between waves, share of all. Limbs grow too, but that costs half of it */
static bool wholeBody(const Fighter &f) { return f.arms == 2 && f.legs == 2 && !f.broken; }
static void keepKit(int s) {                       /* what he has now is what he is built with next time */
	Fighter &f = fighters[s]; Kit &k = game.side[s].kit; if (choosable(f.weapon) || f.weapon == W_TITAN || f.weapon == W_FISH) { k.weapon = f.weapon; k.fx = f.kit.fx; }
	k.off = f.kit.off; k.offN = f.knives; k.shield = false;
}
static void patch(int s) {                         /* armour that fell off is gone; limbs are sewn on */
	Fighter &f = fighters[s]; Kit &k = game.side[s].kit; if (!stands(s)) return;
	bool lost[ARMORS] = {}, left[ARMORS] = {}; for (int b = 0; b < HELMET; b++) if (slotOf[b] >= 0 && k.armor[slotOf[b]] == f.kit.armor[slotOf[b]]) (f.armor[b] > 0 ? left : lost)[slotOf[b]] = true;
	bool worse = false; for (int i = 0; i < ARMORS; i++) { if (lost[i] && !left[i]) { k.armor[i] = AR_NONE; worse = true; } worse |= k.armor[i] != f.kit.armor[i]; } k.helmet = k.armor[A_HELM]; k.plate = k.armor[A_CHEST] >= AR_PLATE;
	keepKit(s); boonsApply(s); if (!wholeBody(f) || worse) { playerMend(s); boonsApply(s); }
}
bool gauntletRise(int s, float blood) {
	if (!playerRise(s)) return false;
	Fighter &f = fighters[s]; boonsApply(s); f.blood = blood; f.safe = 2.6f; who(s).rise = who(s).help = 0; return true;
}
static void heart(int s) {                         /* the second life */
	if (!gauntletRise(s, .6f)) return;
	Fighter &f = fighters[s]; event(E_SECOND, s, -1, f.pos); say(f, "NOT YET", SAY_GOOD); play(S_BOOM); play(S_CHEER_BIG); announce(SAY_GET_UP, 2); slowMotion(.4f, .8f);
	for (auto &o : fighters) if (o.state == ALIVE && hostile(o, f) && flat(o.pos - f.pos) < 4) knockDown(o, norm(o.pos - f.pos) * 4 + v3(0, 2, 0), 1.3f, s);
}

/* ------------------------------------------------------------------ doors and arenas */
static Door makeDoor(int not_) {
	Door d = {}; for (int k = 0; k < 40; k++) {
		d.theme = rand() % THEMES; const char *a = themes[d.theme].arena[rand() & 1]; int n = 0; for (int i = 0; i < 9; i++) if (!strcmp(arenaInfo[i].name, a)) n = i;
		d.arena = arenaInfo[n].name; if (n != not_ && n != lastArena[0] && n != lastArena[1]) break;
	}
	d.danger = 1 + (rnd() < .45f) + (rnd() < .2f + .03f * run.stage); const u32 open = familiesOpen(); do d.patron = rand() % FAMILIES; while (!(open >> d.patron & 1));
	static const u8 often[3][8] = {{GI_GOLD, GI_FEAST, GI_WEAPON, GI_ARMOR, GI_BOON, GI_GOLD, GI_FEAST, GI_RENOWN}, {GI_BOON, GI_BOON, GI_WEAPON, GI_ARMOR, GI_RENOWN, GI_GOLD, GI_FEAST, GI_BOON}, {GI_BOON, GI_HEART, GI_BOON, GI_RENOWN, GI_BOON, GI_HEART, GI_BOON, GI_FEAST}};
	d.gift = often[d.danger - 1][rand() & 7]; return d;
}
static int arenaNumber(const char *a) { for (int i = 0; i < 9; i++) if (!strcmp(arenaInfo[i].name, a)) return i; return -1; }
static void twist() {                              /* one more, a new one */
	for (int k = 0; k < 40; k++) { int t = rand() % TWISTS; if (run.twists >> t & 1) continue; run.twists |= 1u << t; run.newTwist = t; return; }
}
static void arrive() {                             /* behind the dark screen */
	const Door &d = run.next; float blood[2] = {1, 1}; const bool first = run.wave == 0;
	if (!first) EACH(s) { if (fighters[s].state == ALIVE) { keepKit(s); blood[s] = fighters[s].blood; } styleKept[s] = styles[s]; furyKept[s] = furies[s]; }
	run.arena = d.arena; run.theme = d.theme; run.patron = d.patron; run.danger = d.danger; lastArena[1] = lastArena[0]; lastArena[0] = arenaNumber(d.arena); run.stage = run.wave / STAGE + 1; run.waits = waiting();
	EACH(s) boonsApply(s);
	bossLeave(); run.boss = -1; run.chest = Chest(); modeArena(d.arena); { char t[64]; snprintf(t, sizeof t, first ? "How far do you get?" : "%s. %s", themes[d.theme].name, d.danger == 3 ? "Few come back" : d.danger == 2 ? "It gets rough" : "A quiet corner"); introWish(arenaTitle(d.arena), t); } openFight(run.pad[0], run.pad[1]); heartBegin(); kinBegin(first); boonsArena(); seen = eventN;
	if (!first) EACH(s) { fighters[s].blood = blood[s]; styles[s] = styleKept[s]; furies[s] = furyKept[s]; }
	static const u8 things[] = {W_ROCK, W_BOTTLE, W_KNIFE, W_BOMB, W_CLUB, W_AXE, W_SPEAR, W_HATCHET, W_FLAIL, W_TORCH}; u8 lie[7]; for (auto &w : lie) w = things[rand() % 10]; itemsScatter(lie, 7);
	run.title = 3.2f; run.dark = 1; run.fighting = false; run.rest = 3; SYS_Report("LL gauntlet: %s, theme %d, danger %d, wave %d next\n", d.arena, d.theme, d.danger, run.wave + 1);
	if (first) return;
	/* what the door promised */
	const int n = d.danger; EACH(s) {
		Fighter &f = fighters[s]; switch (d.gift) {
		case GI_GOLD: gold(s, 40 + 25 * n + 5 * run.stage); play(S_COINS); break;
		case GI_FEAST: f.blood = 1; play(S_HEAL); break;
		case GI_RENOWN: who(s).renown += s == 1 ? 3 + 3 * n : 0; break;
		case GI_HEART: bags[s].hearts++; play(S_HEART); break;
		case GI_WEAPON: { static const u8 good[] = {W_GREAT, W_HALBERD, W_FALX, W_SCIMITAR, W_SCYTHE, W_HAMMER, W_RAPIER, W_SWORD, W_DUAL, W_KATANA, W_STAR, W_SICKLES, W_FLAMBERGE, W_STORM}; V3 p = f.pos + facing(f) * 1.4f + rightOf(f) * .4f + v3(0, 1.2f, 0); int i = itemNew(good[rand() % sizeof good], p, rotY(rnd() * 6), v3(0, 1, 0)); if (i >= 0) items[i].fx = 1 + rand() % (FXS - 1); break; }
		case GI_ARMOR: { Kit &k = game.side[s].kit; const int set = run.stage < 3 ? AR_MAIL : AR_PLATE; int done = 0; for (int i = 0; i < ARMORS && done < 2; i++) { int a = (i + rand() % 2) % ARMORS; if (k.armor[a] < set) { k.armor[a] = set; done++; } } k.helmet = k.armor[A_HELM]; keepKit(s); playerMend(s); boonsApply(s); break; }
		default: break; }
	}
	if (run.wave >= LAST) twist();
}

/* ------------------------------------------------------------------ waves */
/* a wave comes in several groups: the next one as soon as only one or two are left. The first wave of an arena is a short one */
static int groupsOf(int wave) { return wave < 2 ? 1 : (wave < 11 ? 2 : 3) - (inStage() == 1); }
static void moreOfThem() {
	run.more--; const float hard = runHard(); encounterWave((int)fmaxf(1, (run.wave + run.danger - 1) * .7f), run.theme, players(), hard, .5f); play(S_HORN, .7f, .85f); if (!run.more) announce(SAY_THEY_COME, 1);
}
static void begin() {
	run.wave++; run.fighting = true; run.combo = 0; const float w = level(), hard = runHard(); directorLevel(clampf(.30f + w * .07f, 0, 2)); if (run.twists >> TW_BOLD & 1) { director.atOnce++; director.gap *= .7f; }
	event(E_WAVE, -1, -1, v3(0, 0, 0), 0, run.wave); run.boss = -1; run.more = 0;
	if (inStage() == STAGE) {
		const int st = run.stage;
		if (st == 1) { /* no real boss yet: a big one and his friends */
			static const u8 big[4] = {FOE_BRUTE, FOE_EXECUTIONER, FOE_FATBRUTE, FOE_BRUTE}; static const u8 crew[THEMES] = {FOE_PEASANT, FOE_CUTTHROAT, FOE_SKELETON, FOE_SPEARMAN, FOE_GLADIATOR, FOE_FOOL, FOE_PEASANT};
			const Foe *f = foeKeep(foeHard(foes[big[rand() & 3]], hard)); spawn(*f, .8f); if (players() == 2) spawn(*f, 4); for (int i = 0; i < 2 * players(); i++) spawn(*foeKeep(foeHard(foes[crew[run.theme]], hard)), 5 + i * 5.f);
			banner(f->name, f->hint, 3); announce(SAY_THEY_COME, 2);
		} else {
			run.boss = run.waits < 0 ? BOSS_HEADSMAN : run.waits; bossStart(run.boss, (.72f + .09f * st + .024f * st * st + (st > 5 ? .2f * (st - 5) : 0)) * (players() == 2 ? 1.2f : 1), players(), 1);
		}
	} else {
		const Encounter e = encounterWave(run.wave + run.danger - 1, run.theme, players(), hard, .6f); run.more = groupsOf(run.wave) - 1;
		if (run.twists >> TW_ARCHERS & 1) spawn(*foeKeep(foeHard(foes[FOE_ARCHER], hard)), 4);
		if (run.newTwist >= 0) { banner(twistInfo[run.newTwist].name, twistInfo[run.newTwist].text, 4); run.newTwist = -1; } else if (e.name) banner(e.name, e.text, 3);
	}
	if (run.dare.kind) { run.dare.on = true; run.dare.have = 0; run.dare.failed = false; if (run.dare.kind == DA_QUICK) run.dare.left = run.dare.need; else run.dare.left = 0; }
	boonsWave(run.wave); EACH(s) who(s).hurt = fighters[s].blood; SYS_Report("LL gauntlet wave %d begins, blood %.2f %.2f, gold %.0f\n", run.wave, me.blood, foe.player ? foe.blood : 0, bags[1].gold);
}
static void add(int p) { if (run.todoN < 6) run.todo[run.todoN++] = p; }
static void dareEnds() {
	Dare &d = run.dare; if (!d.on) return;
	const bool good = !d.failed && (d.kind == DA_UNHURT || d.kind == DA_QUICK || d.have >= d.need); d.on = false; d.kind = DA_NONE;
	if (good) { run.dares++; run.least = R_RARE; banner("The crowd is yours", "Better boons for you", 3); announce(SAY_CHALLENGE_DONE, 2); play(S_CHEER_BIG); EACH(s) { hudGain(s, GAIN_GOLD, gold(s, 20 + run.wave * 2), fighters[s].pos + v3(0, 1.8f, 0)); if (run.dares <= 3 || run.dares % 2) who(1).renown += s; } }
	else { banner("They wanted more", NULL, 2); announce(SAY_CHALLENGE_FAILED, 2); play(S_BOO); }
}
static void cleared() {
	const int k = inStage(); run.fighting = false; event(E_CLEAR, -1, -1, v3(0, 0, 0), 0, run.wave); run.todoN = 0; run.least = R_COMMON; run.chest = Chest();
	EACH(s) if (!stands(s)) gauntletRise(s, .25f);
	EACH(s) { /* gold for all, and the surgeon */
		Fighter &f = fighters[s]; gold(s, 6 + run.wave * .8f + (k == STAGE ? 25 + 10 * run.stage : 0)); if (boonHas(s, C_OATH)) continue;
		float h = .24f + .06f * upgradeLevel(UP_SURGEON) + boonsCleared(s) + (k == STAGE ? .25f : 0); if (run.twists >> TW_SURGEON & 1) h *= .5f; if (!wholeBody(f)) { h *= .6f; say(f, "THE SURGEON SEWS IT ON", SAY_GOOD); } f.blood = fminf(1, f.blood + h); heal(f, .001f);
	}
	char t[48]; snprintf(t, sizeof t, "Wave %d", run.wave); banner(k == STAGE ? "Arena cleared" : t, k == STAGE ? NULL : "cleared", 2);
	if (k == STAGE - 1) { char q[48]; snprintf(q, sizeof q, "%s", run.waits >= 0 ? bosses[run.waits].name : "Something big"); snprintf(t, sizeof t, "%s is next", q); if (run.waits == BOSS_TWINS) snprintf(t, sizeof t, "%s are next", q); banner("Cleared", t, 3); }
	if (k == STAGE) { run.bosses += run.boss >= 0; who(1).renown += run.boss >= 0 ? 5 : 2; run.least = run.boss >= 0 ? R_EPIC : R_RARE; announce(SAY_VICTORY, 2); }
	dareEnds();
	if (run.wave == LAST) { run.won = true; who(1).renown += 20; if (kept().upgrades[UP_CROWNS] < 255) kept().upgrades[UP_CROWNS]++; run.score += 5000; add(GP_CROWN); }
	add(GP_CARDS);
	switch (k) {
	case 1: if (run.wave > 1 || rnd() < .4f) add(GP_DARE); break;
	case 2: if (rnd() < .6f) run.chest.on = true; else if (run.wave > 3) add(GP_CURSE); break;
	case 3: if (rnd() < .3f && run.wave > 3) add(GP_CURSE); add(GP_PEDLAR); break;
	case 4: if (run.stage > 1) run.chest.on = true; add(GP_DOORS); break;
	}
	phase(GP_CLEAR); if (run.chest.on) { V3 p = placeClamp(placeMid + v3(rnd2(), 0, rnd2()) * 1.5f, .6f); for (int i = 0; i < 8 && placeHazard(p, .6f) >= 0; i++) p = placeClamp(placeMid + v3(rnd2(), 0, rnd2()) * 3, .6f); run.chest.p = p; run.chest.y = 7; run.chest.yaw = rnd() * 6.28f; run.chest.kind = rand() % 4; }
	SYS_Report("LL gauntlet wave %d cleared after %.0f s, blood %.2f\n", run.wave, run.time, me.blood);
}

/* ------------------------------------------------------------------ the chest: it falls from the stands and wants to be broken open */
static void chestOpen() {
	Chest &c = run.chest; c.open = true; c.t = 0; const V3 p = c.p + v3(0, .6f, 0); play(S_BREAK); play(S_COINS); fx(P_GOLD, 50, p, v3(0, 3, 0), 2, 1.3f); fx(P_WOOD, 20, p, v3(0, 2, 0), 2.4f); fxLight(p, 5, v3(1.8f, 1.3f, .5f), .6f); game.excite = 1; play(S_CHEER, .8f);
	auto out = [&](int w, int fx = 0) { int i = itemNew(w, p + v3(rnd2() * .2f, .2f, rnd2() * .2f), rotY(rnd() * 6), v3(rnd2() * 1.8f, 3.2f, rnd2() * 1.8f), v3(rnd2(), rnd2(), rnd2()) * 5); if (i >= 0) items[i].fx = fx; return i; };
	EACH(s) hudGain(s, GAIN_GOLD, gold(s, 20 + run.wave * 1.5f), p);
	static const u8 good[] = {W_GREAT, W_HALBERD, W_HAMMER, W_SCIMITAR, W_SCYTHE, W_FALX, W_RAPIER, W_SWORD, W_AXE, W_DUAL, W_FLAIL, W_KATANA, W_PICK, W_STAR, W_TRIDENT, W_ANCHOR, W_FLAMBERGE, W_THIRST, W_STORM};
	switch (c.kind) {
	case 0: out(good[rand() % 11], 1 + rand() % (FXS - 1)); out(W_COINS); break;
	case 1: out(W_COINS); out(W_COINS); out(W_COINS); break;
	case 2: out(W_MEAT); out(W_BREAD); out(W_POTION); break;
	case 3: { int i = out(W_KNIFE); if (i >= 0) items[i].count = 5; i = out(W_BOMB); if (i >= 0) items[i].count = 3; out(W_POTION); break; }
	}
}
static bool chestStep(float dt) {                  /* true: there is still something to wait for */
	Chest &c = run.chest; if (!c.on) return false;
	c.t += dt; if (c.open) return c.t < 4.5f;
	if (c.y > 0 || c.vy != 0) { c.vy -= 11 * dt; c.y += c.vy * dt; if (c.y <= 0) { c.y = 0; dust(c.p + v3(0, .1f, 0), 10, 1.4f); play(S_BONK, 1, .6f); c.vy = c.vy < -2.5f ? c.vy * -.3f : 0; EACH(s) jolt(fighters[s], .5f); } }
	if (c.t < 1) return true;
	const V3 a = c.p + v3(0, .05f, 0), b = c.p + v3(0, .55f, 0); bool near = false;
	EACH(s) if (stands(s)) {
		Fighter &f = fighters[s]; const Weapon &W = weapons[f.weapon]; float u, v; V3 g, d = rot(f.q, v3(0, 0, -1)); near |= flat(f.pos - c.p) < 1.0f;
		if (len(f.w) > 6 && apart(f.hand, f.hand + d * fmaxf(W.z1, .3f), a, b, u, v, g) < .42f) { buzz(f, .2f); jolt(f, .8f); chestOpen(); return true; }
		if (f.kicked && f.kick >= 0 && flat(f.pos + facing(f) * .6f - c.p) < .8f) { chestOpen(); return true; }
	}
	c.near = near ? c.near + dt : 0; if (c.near > 1.5f || c.t > 16 || (autoKind && c.t > 2)) chestOpen();      /* who only stands there gets it too */
	return true;
}

/* ------------------------------------------------------------------ cards */
static void deal(int s, int least) { Player &p = who(s); p.n = boonOffer(s, p.offer, 3, familiesOpen(), run.patron, luck(), least); p.at = p.n > 1 ? 1 : 0; p.got = -1; p.done = p.n == 0; p.doneT = 0; for (int i = 0; i < p.n; i++) kept().known[p.offer[i] >> 5] |= 1u << (p.offer[i] & 31); play(U_CARD, .7f); }
/* duets have to be learned first */
static void deck(int s, int least) {
	deal(s, least); Player &p = who(s); if (upgradeLevel(UP_DUETS)) return;
	for (int k = 0; k < 6; k++) { bool duo = false; for (int i = 0; i < p.n; i++) duo |= boons[p.offer[i]].family == FA_DUO; if (!duo) return; deal(s, least); }
}
/* the buttons of one player; alone every remote counts */
static Nav hands(int s, const Nav &nav, float dt, u32 &down) {
	if (players() == 1) { down = 0; for (auto &p : pads) if (p.conn) down |= p.down; return nav; }
	static struct { int x, y; float wait; } h[2]; auto &H = h[s & 1]; Nav n = {game.side[s].pad, 0, 0, false, false, false}; const Pad &p = pads[game.side[s].pad]; down = 0; if (!p.conn) return n;
	down = p.down; n.ok = p.down & WPAD_BUTTON_A; n.back = p.down & WPAD_BUTTON_B; int x = 0, y = 0; const float lim = H.x || H.y ? .35f : .6f;
	if (fabsf(p.ny) > lim && fabsf(p.ny) >= fabsf(p.nx)) y = p.ny > 0 ? -1 : 1; else if (fabsf(p.nx) > lim) x = p.nx > 0 ? 1 : -1;
	if (p.held & WPAD_BUTTON_UP) y = -1; else if (p.held & WPAD_BUTTON_DOWN) y = 1; else if (p.held & WPAD_BUTTON_LEFT) x = -1; else if (p.held & WPAD_BUTTON_RIGHT) x = 1;
	if (x != H.x || y != H.y) { H = {x, y, .42f}; n.dx = x; n.dy = y; } else if ((x || y) && (H.wait -= dt) < 0) { H.wait = .16f; n.dx = x; n.dy = y; }
	return n;
}
/* a stand-in who thinks: rare ones first, more of what he has */
static int wise(int s) {
	const Player &p = who(s); int best = 0; float most = -1; for (int i = 0; i < p.n; i++) { const Boon &b = boons[p.offer[i]]; const float x = b.rank * 1.2f + .5f * fminf(3, boonCount(s, b.family)) + boonHas(s, p.offer[i]) * .4f + rnd(); if (x > most) { most = x; best = i; } }
	return best;
}
static void next();
static bool allDone() { bool d = true; EACH(s) d &= who(s).done && who(s).doneT > .55f && !who(s).look; return d; }
static void cards(float dt, const Nav &nav) {
	EACH(s) {
		Player &p = who(s); u32 down; Nav n = hands(s, nav, dt, down); if (p.done) { p.doneT += dt; continue; }
		if (autoKind && run.t > autoWait) { n = {-1, 0, 0, false, false, false}; int k = autoPick == -2 ? wise(s) : rand() % p.n; if (autoPick >= 0) for (int i = 0; i < p.n; i++) if (p.offer[i] == autoPick) k = i; p.at = k; n.ok = true; }
		if (run.t < .35f && !autoKind) continue;
		if (n.dx) { p.at = (p.at + n.dx + p.n) % p.n; play(U_MOVE, .6f); }
		if (down & WPAD_BUTTON_MINUS) { if (p.rerolls > 0) { p.rerolls--; deck(s, p.sealed ? fmaxf(run.least, R_RARE) : run.least); run.t = 0; } else play(U_DENIED, .6f); }
		if (n.ok) { p.done = true; p.got = p.offer[p.at]; boonGive(s, p.got); play(U_OK); play(S_STAMP, .5f, 1.2f); if (human(fighters[s])) inputRumble(fighters[s].pad, .15f); SYS_Report("LL boon %d for %d\n", p.got, s); }
	}
	if (!allDone()) return;
	bool again = false; EACH(s) if (who(s).sealed) { who(s).sealed = false; again = true; } if (again) { phase(GP_PEDLAR); EACH(s) who(s).done = true, who(s).doneT = 0; EACH(s) who(s).done = false; return; }
	next();
}
static void curse(float dt, const Nav &nav) {
	EACH(s) {
		Player &p = who(s); u32 down; Nav n = hands(s, nav, dt, down); if (p.done) { p.doneT += dt; if (p.doneT > 8 || autoKind || (p.doneT > 1 && n.ok)) p.look = false; continue; }
		if (autoKind && run.t > autoWait) { n.ok = rand() & 1; n.back = !n.ok; }
		if (run.t < .5f && !autoKind) continue;
		if (n.back) { p.done = true; p.got = -1; play(U_BACK); }
		if (n.ok) {
			p.done = true; p.got = p.curse; boonGive(s, p.curse); play(U_OK); play(S_LAUGH, .7f, .7f);
			if (p.curse == C_DEVIL) { int x; if (boonOffer(s, &x, 1, familiesOpen(), -1, 6, R_LEGENDARY)) { p.extra = x; p.look = true; boonGive(s, x); play(U_UNLOCK); } }
		}
	}
	if (allDone()) next();
}

/* ------------------------------------------------------------------ the pedlar */
static void stock(int s) {
	Player &p = who(s); p.wares = p.bought = 0; p.at = 0; const float k = boonsPrice(s) * (1 + .04f * run.wave); Fighter &f = fighters[s]; const Kit &K = game.side[s].kit;
	auto put = [&](int kind, float price, int id = 0, int fx = 0) { if (p.wares < 6) p.ware[p.wares++] = {(u8)kind, (u8)id, (u8)fx, false, (int)(price * k + .5f)}; };
	if (f.blood < .6f || !wholeBody(f)) put(WA_FEAST, 45); else put(WA_BANDAGE, 22);
	put(WA_SCROLL, 60 * (1 + .55f * p.scrolls));
	{ int w; do w = armAt(rand() % ARMS); while (w == f.weapon || w == W_TORCH || w == W_CLUB); const int fx = rnd() < .65f ? 1 + rand() % (FXS - 1) : 0; put(WA_WEAPON, 26 + weapons[w].price * .08f + (fx ? 18 : 0), w, fx); }
	{ int a = rand() % ARMORS, best = -1; for (int i = 0; i < ARMORS && best < 0; i++) { int j = (a + i) % ARMORS; if (K.armor[j] < AR_PLATE) best = j; } const int set = best < 0 ? 0 : K.armor[best] < AR_LEATHER && run.wave < 5 ? AR_LEATHER : K.armor[best] < AR_MAIL ? AR_MAIL : AR_PLATE; if (best >= 0) put(WA_ARMOR, 16 + 12 * set, best, set); }
	if (rnd() < .5f) put(WA_REROLL, 18); else put(WA_KNIVES, 20);
	if (bags[s].hearts == 0 && run.wave > 6 && rnd() < .4f) put(WA_HEART, 150); else if (rnd() < .5f) put(WA_BOMBS, 22);
	static const char *const hello[] = {"Dead men pay badly. You look alive.", "Everything fell off a cart. Honest.", "No refunds for lost fingers.", "Fresh from the last hero.", "Buy now. You may not come back."};
	snprintf(p.word, sizeof p.word, "%s", hello[rand() % 5]); p.wordT = 0; p.done = false; p.doneT = 0;
}
static void buy(int s, int i) {
	Player &p = who(s); Fighter &f = fighters[s]; auto talk = [&](const char *w) { snprintf(p.word, sizeof p.word, "%s", w); p.wordT = 0; }; if (i >= p.wares) return;
	PedWare &w = p.ware[i]; if (w.sold) { play(U_DENIED); talk("That one is gone."); return; }
	if (bags[s].gold < w.price) { play(U_DENIED); talk("Come back with more gold."); return; }
	if ((w.kind == WA_BANDAGE || w.kind == WA_FEAST) && f.blood > .98f && wholeBody(f)) { play(U_DENIED); talk("You look healthy enough."); return; }
	bags[s].gold -= w.price; w.sold = true; p.bought++; play(U_BUY); play(S_COINS, .7f); static const char *const thanks[] = {"A fine choice.", "It hardly smells.", "Pleasure.", "The last owner cried too."}; talk(thanks[rand() & 3]); Kit &k = game.side[s].kit;
	switch (w.kind) {
	case WA_BANDAGE: f.blood = fminf(1, f.blood + .35f); play(S_HEAL); break;
	case WA_FEAST: f.blood = 1; if (!wholeBody(f)) { keepKit(s); playerMend(s); } boonsApply(s); play(S_DRINK); break;
	case WA_WEAPON: giveWeapon(f, w.id, w.fx); if (w.fx == 0) f.kit.fx = weapons[w.id].fx; keepKit(s); play(S_DRAW); break;
	case WA_ARMOR: k.armor[w.id] = w.fx; k.helmet = k.armor[A_HELM]; k.plate = k.armor[A_CHEST] >= AR_PLATE; keepKit(s); playerMend(s); boonsApply(s); play(S_PLATE); break;
	case WA_REROLL: p.rerolls++; break;
	case WA_KNIVES: f.kit.off = W_KNIFE; f.knives = 6; break;
	case WA_BOMBS: f.kit.off = W_BOMB; f.knives = 3; break;
	case WA_HEART: bags[s].hearts++; play(S_HEART); break;
	case WA_SCROLL: p.sealed = true; w.sold = false; w.price = (int)(60 * boonsPrice(s) * (1 + .04f * run.wave) * (1 + .55f * ++p.scrolls)); break;      /* there is always another one, dearer */
	}
}
static void pedlar(float dt, const Nav &nav) {
	bool scroll = false;
	EACH(s) {
		Player &p = who(s); u32 down; Nav n = hands(s, nav, dt, down); p.wordT += dt; if (p.done) { p.doneT += dt; continue; }
		if (autoKind && run.t > autoWait) { for (int k = 0; k < 6; k++) { int i = rand() % p.wares; if (autoPick == -2) { i = k ? (k + 4) % 6 : 0; if (i >= p.wares) continue; } if (!p.ware[i].sold && bags[s].gold >= p.ware[i].price) { buy(s, i); if (p.sealed) break; } } if (!p.sealed) p.done = true; }
		if (n.dy) { p.at = (p.at + n.dy + p.wares + 1) % (p.wares + 1); play(U_MOVE, .6f); }
		if (n.back || (n.ok && p.at == p.wares)) { p.done = true; play(U_BACK); continue; }
		if (n.ok) buy(s, p.at);
		if (p.sealed) scroll = true;
	}
	if (scroll) { /* the seal is broken at once */ EACH(s) if (who(s).sealed) deck(s, R_RARE); else { who(s).n = 0; who(s).done = true; who(s).doneT = 1; } phase(GP_CARDS); return; }
	if (allDone()) next();
}

/* ------------------------------------------------------------------ dares and doors: one choice for both */
static void makeDare() {
	Dare &d = run.dare; d = Dare(); d.kind = 1 + rand() % (DARES - 1); const int n = players(); const int w = run.wave;
	d.need = d.kind == DA_HEADS ? 1 + n + w / 12 : d.kind == DA_UNHURT ? 25 : d.kind == DA_QUICK ? 40 + w : d.kind == DA_STREAK ? 3 : d.kind == DA_LIMBS ? 2 + n + w / 8 : 2 + n;
}
static void dare(const Nav &n) {
	bool ok = n.ok, no = n.back; if (autoKind && run.t > autoWait) ok = true;
	if (run.t < .5f && !autoKind) return;
	if (ok) { play(U_OK); play(S_CHEER, .8f); next(); } else if (no) { run.dare.kind = DA_NONE; play(U_BACK); play(S_BOO, .6f); next(); }
}
static void doors(const Nav &n) {
	if (run.doorPick >= 0) { if (run.t > .8f) { run.next = run.door[run.doorPick]; phase(GP_DARK); } return; }
	bool ok = n.ok; if (autoKind && run.t > autoWait) { run.doorAt = rand() & 1; ok = true; }
	if (run.t < .4f && !autoKind) return;
	if (n.dx) { run.doorAt ^= 1; play(U_MOVE, .6f); }
	if (ok) { run.doorPick = run.doorAt; run.t = 0; play(U_OK); play(S_GATE, .9f); }
}
/* the last boss is dead: home with the crown, or on */
static void next();
static void bill();
static void crown(const Nav &n) {
	if (autoKind ? run.t > autoWait : run.t > 1.4f && n.ok) { play(U_OK); play(S_HORN); next(); }
	else if (!autoKind && run.t > 1.4f && n.back) { run.home = true; play(U_OK); play(S_CHEER_BIG); bill(); phase(GP_BILL); }
}
/* what comes next: one after the other from the list, then the fight goes on */
static void next() {
	if (!run.todoN) { phase(GP_FIGHT); run.rest = 1.6f; return; }
	const int p = run.todo[0]; for (int i = 1; i < run.todoN; i++) run.todo[i - 1] = run.todo[i];
	run.todoN--; EACH(s) { patch(s); who(s).done = false; who(s).doneT = 0; who(s).got = who(s).extra = -1; who(s).look = false; }
	switch (p) {
	case GP_CARDS: EACH(s) deck(s, run.least); if (run.wave <= 1) announce(SAY_BOON, 1); break;
	case GP_CURSE: { bool any = false; EACH(s) { who(s).curse = boonCurse(s); if (who(s).curse < 0) who(s).done = true; else { any = true; kept().known[who(s).curse >> 5] |= 1u << (who(s).curse & 31); } } if (!any) { next(); return; } play(S_LAUGH, .5f, .6f); break; }
	case GP_CROWN: play(S_CHEER_BIG); play(S_STAMP); announce(SAY_CHAMPION, 3); break;
	case GP_PEDLAR: EACH(s) stock(s); play(S_COIN); break;
	case GP_DARE: makeDare(); play(S_HORN, .6f); announce(SAY_CROWD_MORE, 1); break;
	case GP_DOORS: run.doorPick = -1; run.doorAt = 0; run.door[0] = makeDoor(-1); run.door[1] = makeDoor(arenaNumber(run.door[0].arena)); for (int k = 0; k < 20 && (run.door[1].gift == run.door[0].gift || run.door[1].theme == run.door[0].theme); k++) run.door[1] = makeDoor(arenaNumber(run.door[0].arena)); play(S_CHAIN, .7f); break;
	}
	phase((Phase)p);
}

/* ------------------------------------------------------------------ what happened in the fight */
static float quiet; static void overTheWall(float dt);
static void listen() {
	Dare &d = run.dare;
	while (const Event *q = eventNext(seen)) {
		if (q->type == E_HIT || q->type == E_KILL || q->type == E_SPAWN || q->type == E_WAVE) quiet = 0;
		const Event e = *q; const int s = e.who; const bool mine = s >= 0 && s < 2 && fighters[s].player, foe_ = e.whom >= 0 && fighters[e.whom].team == TEAM_ENEMY;
		switch (e.type) {
		case E_KILL: if (!foe_) break;
			if (mine) { const Foe *t = fighters[e.whom].type; const int pts = t ? t->points : 10; run.kills++; who(s).kills++; run.score += pts * (2 + styles[s].rank); hudGain(s, GAIN_GOLD, gold(s, 1 + pts * .11f), e.at); fx(P_GOLD, 4 + pts / 6, e.at, v3(0, 2, 0), 1.4f); if (run.wave) play(S_COIN, .35f, .95f + rnd() * .2f);
				if (d.on && d.kind == DA_STREAK) { d.have = d.left > 0 && d.have < d.need ? d.have + 1 : d.have >= d.need ? d.have : 1; d.left = 5; } }
			if (run.twists >> TW_BURST & 1) blast(e.at + v3(0, -.4f, 0), 1.6f, 5, -1);
			break;
		case E_SPARE: if (mine) { const Foe *t = fighters[e.whom].type; const int pts = t ? t->points : 10; quiet = 0; run.score += pts * (2 + styles[s].rank); hudGain(s, GAIN_GOLD, gold(s, 1 + pts * .11f), e.at); fx(P_GOLD, 3, e.at, v3(0, 2, 0), 1.2f); if (run.wave) play(S_COIN, .35f, .9f); } break;
		case E_HEAD: if (mine && foe_) { run.heads++; who(s).heads++; if (d.on && d.kind == DA_HEADS) d.have++; } break;
		case E_LIMB: if (mine && foe_) { run.limbs++; who(s).limbs++; if (d.on && d.kind == DA_LIMBS) d.have++; } break;
		case E_KNOCK: if (mine && foe_ && d.on && d.kind == DA_KICKS) d.have++; break;
		case E_PARRY: if (e.whom >= 0 && e.whom < 2) who(e.whom).parries++; break;
		case E_PERFECT: if (mine) who(s).perfect++; break;
		case E_GOOD: if (mine && e.n == W_COINS) hudGain(s, GAIN_GOLD, gold(s, e.power > 1 ? e.power : 25), e.at); break;
		case E_SPAWN: if (s >= 0 && fighters[s].team == TEAM_ENEMY && fighters[s].state == ALIVE) { /* curses and twists */
				Fighter &f = fighters[s]; const Foe was = f.type ? *f.type : foes[0]; Foe t = was; boonsFoe(t); f.might *= t.might / was.might; f.mods.speed *= t.speed / was.speed; f.mods.swing *= was.wind / t.wind;
				if (run.twists >> TW_FAST & 1) { f.mods.speed *= 1.22f; f.mods.swing *= 1.1f; } if (run.twists >> TW_HARD & 1) f.mods.health *= 1.4f;
				if (run.twists >> TW_GIFTS & 1 && rnd() < .4f && !f.kit.fx) f.kit.fx = 1 + rand() % FX_THUNDER;
			} break;
		default: break;
		}
	}
}
static void storm(float dt) {                      /* a twist: a sign on the ground, then lightning */
	static float t; static V3 at; static bool shown; if (!(run.twists >> TW_STORM & 1) || !run.fighting) return;
	t += dt; if (t > 3.6f && !shown) { shown = true; Fighter &f = fighters[players() == 2 && rnd() < .5f ? 0 : 1]; at = placeClamp(f.pos + f.vel * .5f + v3(rnd2(), 0, rnd2()) * .8f, .3f); }
	if (shown) { static const Col c = {200, 180, 255, 255}; fxStream(P_RING, 7, dt, v3(at.x, .05f, at.z), v3(0, 0, 0), 0, 1.3f, &c); fxStream(P_BOLT, 30, dt, at + v3(rnd2() * .6f, rnd() * .5f, rnd2() * .6f)); }
	if (t < 4.8f) return;
	t = 0; shown = false; for (int i = 0; i < 24; i++) fx(P_BOLT, 2, at + v3(rnd2() * .15f, i * .25f, rnd2() * .15f), v3(0, 0, 0), .4f, 1.6f); fxLight(at + v3(0, 1, 0), 8, v3(1.4f, 1.3f, 2.4f), .35f); playAt(S_THUNDER, at); fx(P_DUST, 14, at, v3(0, 1, 0), 2);
	for (auto &f : fighters) if (f.state == ALIVE && f.dodge <= 0 && flat(f.pos - at) < 1.3f) { addStatus(f, ST_STUN, .6f, -1); wound(f, f.player ? .12f : .4f, f.player ? -1 : 1, K_BY_OTHER); jolt(f, 1); }
}
static void fighting(float dt) {
	Dare &d = run.dare;
	/* somebody lies there: a second life, or his friend kneels beside him */
	EACH(s) {
		Fighter &f = fighters[s]; Player &p = who(s); if (f.state == ALIVE) { p.rise = p.help = 0; continue; }
		if (f.state == DOWN && (p.rise += dt) > .9f && boonsDead(s)) { heart(s); continue; }
		if (players() == 2 && f.state == DOWN && stands(1 - s)) { Fighter &o = fighters[1 - s]; const bool near = flat(o.pos - f.pos) < 1.3f && o.fallen <= 0; p.help = near ? p.help + dt / (2.2f + .5f * fminf(p.falls, 6)) : fmaxf(0, p.help - dt * .5f); if (near) fxStream(P_HOLY, 14, dt, f.pos + v3(rnd2() * .4f, .1f, rnd2() * .4f), v3(0, .8f, 0)); if (p.help >= 1 && gauntletRise(s, .35f)) { p.falls++; say(o, "ON YOUR FEET", SAY_GOOD); say(f, "BACK IN THE FIGHT", SAY_GOOD); play(S_CHEER, .8f); announce(SAY_GET_UP, 1); } }
	}
	if (game.state != R_FIGHT) return;
	if (run.fighting) run.time += dt;
	if (d.on && !d.failed) {
		if (d.kind == DA_QUICK && (d.left -= dt) <= 0) d.failed = true;
		if (d.kind == DA_STREAK && d.left > 0 && (d.left -= dt) <= 0 && d.have < d.need) d.have = 0;
		if (d.kind == DA_UNHURT) { float lost = 0; EACH(s) { Player &p = who(s); const float b = fighters[s].state == ALIVE ? fighters[s].blood : 0; if (b < p.hurt) p.lost += p.hurt - b; p.hurt = b; lost += p.lost; } d.have = (int)(lost * 100); if (d.have > d.need) d.failed = true; } else EACH(s) who(s).lost = 0;
		if (d.failed) play(S_BOO, .8f);
	}
	/* between waves nobody bleeds or burns to death */
	if (run.phase == GP_CLEAR || (run.phase == GP_FIGHT && !run.fighting)) EACH(s) if (stands(s)) { clearStatus(fighters[s]); fighters[s].safe = fmaxf(fighters[s].safe, .3f); }
	overTheWall(dt * game.slow); storm(dt * game.slow); if (run.boss >= 0) bossStep(dt * game.slow);
	if (run.phase != GP_FIGHT) return;
	cleanerWanted();
	if (!run.fighting) { if (!(cleanerHolds() && run.rest < 1) && (run.rest -= dt) <= 0) begin(); } else if (run.more > 0 && arenaCount(TEAM_ENEMY) <= players()) moreOfThem(); else if (arenaClear() && !(run.boss >= 0 && bossAlive())) cleared();
}

/* nobody has touched anybody for half a minute: a wall stands between them. Then they climb over it */
static void overTheWall(float dt) {
	if (!run.fighting || (quiet += dt) < 28) return;
	quiet = 14; int n = 0; for (auto &f : fighters) if (f.state == ALIVE && f.team == TEAM_ENEMY && f.fallen <= 0 && !f.busy) {
		const Fighter &to = fighters[stands(1) ? 1 : 0]; if (flat(f.pos - to.pos) < 1.6f) continue;
		V3 p = f.pos; for (int k = 0; k < 24; k++) { const float a = rnd() * 6.283f; const V3 q = placeClamp(to.pos + v3(sinf(a), 0, cosf(a)) * 1.9f, .4f); if (flat(q - to.pos) > 1.2f && placeHazard(q, .4f) < 0) { p = q; break; } }
		dust(f.pos + v3(0, .2f, 0), 12, 1.6f); whisk(f, p); dust(p + v3(0, .2f, 0), 12, 1.6f); n++;
	}
	if (n) SYS_Report("LL %d climb over a wall in %s\n", n, run.arena);
}

/* ------------------------------------------------------------------ the end */
static void bill() {
	GauntletSave &g = kept(); const int t = players() - 1, w = run.fighting ? run.wave - 1 : run.wave; EACH(s) run.score += styles[s].score; run.score += w * 100;
	run.earned = who(1).renown + who(0).renown + w + run.kills / 20 + 2; run.newWave = run.wave > g.bestWave[t]; run.newScore = run.score > g.bestScore[t]; if (run.newWave) { g.bestWave[t] = run.wave; run.earned += 3; } if (run.newScore) g.bestScore[t] = run.score;
	g.renown = (u16)fminf(60000, g.renown + run.earned); g.runs++; g.kills += run.kills; profile.stats.fights++; profile.stats.kills += run.kills; profile.stats.heads += run.heads; profile.stats.limbs += run.limbs; profile.stats.seconds += (u32)run.time;
	run.place = -1; auto points = [&](const u8 *q) { return (u32)q[0] << 24 | q[1] << 16 | q[2] << 8 | q[3]; };
	for (int i = 0; i < 3; i++) if (run.score > points(g.top[t][i])) { for (int k = 2; k > i; k--) memcpy(g.top[t][k], g.top[t][k - 1], 8); const u32 p = run.score; const u8 q[8] = {(u8)(p >> 24), (u8)(p >> 16), (u8)(p >> 8), (u8)p, (u8)fminf(255, run.wave), kept().upgrades[UP_WEAPON + 1], (u8)fminf(255, run.time / 60), (u8)fminf(255, run.kills / 4)}; memcpy(g.top[t][i], q, 8); run.place = i; break; }
	profileSave(); SYS_Report("LL gauntlet over: wave %d, %.0f s, %d kills, score %u, renown %d\n", run.wave, run.time, run.kills, (unsigned)run.score, run.earned);
}
/* what he wears and holds when a run begins */
Kit gauntletKit(int s, int build) {
	Kit k = {}; k.build = build > 2 ? 1 : build; const int w = kept().upgrades[UP_WEAPON + s], a = upgradeLevel(UP_ARMOR); k.weapon = weaponOpen(w) ? w : W_SWORD; k.helmet = true;
	static const u8 set[4] = {0, AR_LEATHER, AR_MAIL, AR_PLATE}; if (a) k.armor[A_CHEST] = set[a]; if (a > 1) k.armor[A_SHOULDERS] = AR_LEATHER; if (a > 2) k.armor[A_ARMS] = AR_LEATHER;
	return k;
}
/* test pictures, asked for in the list of walk.cpp: 1 all pages, 2 the bill, 3 the bill with the crown, 100 + n: begins with wave n */
#ifdef LL_WALK
extern int walkPlay;
static void pages() {
	static const u8 some[] = {B_EMBER, B_EMBER, B_SPARK, B_LEECH, B_BREAKER, B_FEET, D_JACKPOT, B_BOOTS, B_GREED}; if (!walkPlay) return;
	EACH(s) { for (int id : some) boonGive(s, id); bags[s].gold = 187; bags[s].hearts = 1; boonsApply(s); if (walkPlay < 100) fighters[s].blood = .55f; }
	run.rest = .5f; run.todoN = 0; if (walkPlay >= 100) return;
	run.wave = 7; for (int p : {GP_CARDS, GP_CURSE, GP_PEDLAR, GP_DARE, GP_CROWN, GP_DOORS}) add(p);
	run.least = R_RARE; profile.gauntlet.upgrades[UP_DUETS] = 1; run.kills = 64; run.heads = 11; run.limbs = 23; run.bosses = 1; run.dares = 2; run.gold = 412; run.time = 431; run.score = 9270; if (walkPlay == 1) return;
	run.wave = walkPlay == 3 ? LAST : 7; run.won = run.home = walkPlay == 3; run.waits = walkPlay == 3 ? BOSS_MADKING : BOSS_HEADSMAN; bill(); phase(GP_BILL);
}
#else
static void pages() {}
#endif
static void gauntletStart(int pad, int pad2) {
	if (run.wave > 1 && run.phase != GP_BILL) bill();              /* "start over" of the pause menu: what he has earned stays his */
	run = Run(); run.pad[0] = pad; run.pad[1] = pad2; run.boss = run.newTwist = -1; run.doorPick = -1; run.wave = gauntletFrom - 1;
#ifdef LL_WALK
	extern int walkPlay; if (walkPlay >= 100) run.wave = walkPlay - 101;
#endif
	 boonsReset(); game.coop = pad2 >= 0; foe.player = false;
	EACH(s) {
		Bag &B = bags[s]; Player &p = who(s); Mods &m = B.base; m.health = 1 + .08f * upgradeLevel(UP_SKIN); m.damage = 1 + .06f * upgradeLevel(UP_ARM); m.power = 1 + .03f * upgradeLevel(UP_ARM); B.gold = 40 * upgradeLevel(UP_PURSE); B.hearts = upgradeLevel(UP_HEART); p.rerolls = 1 + upgradeLevel(UP_REROLL);
		game.side[s].kit = gauntletKit(s, game.side[s].kit.build); styles[s] = Style();
	}
	static const Door begin_[4] = {{THEME_VILLAGE, 0, FA_FIRE, 1, "pit"}, {THEME_BANDITS, 0, FA_BLOOD, 1, "forest"}, {THEME_ARENA, 0, FA_HOLY, 1, "colosseum"}, {THEME_VILLAGE, 0, FA_WIND, 1, "yard"}};
	const int f = kept().runs ? rand() & 3 : 0; run.next = begin_[f]; do run.next.patron = rand() % FAMILIES; while (!(familiesOpen() >> run.next.patron & 1));
	if (upgradeLevel(UP_GIFT)) add(GP_CARDS);
	arrive(); if (run.todoN) run.rest = 1.2f;
	pages();
}
static bool gauntletStep(float dt, const Nav &pressed) {
	Nav nav = pressed;
	if (run.phase != GP_DARK) run.dark = fmaxf(0, run.dark - dt * 1.4f);
	if (showing()) { if (run.boss >= 0) bossStep(dt * game.slow); boonsStep(0); return true; }                    /* a look round, a boss comes in: everything waits */
	run.t += dt; if (run.banner > 0) run.banner -= dt;
	switch (run.phase) {
	case GP_DARK: run.dark = fminf(1, run.dark + dt * 2.6f); if (run.t > .55f) { arrive(); phase(GP_FIGHT); } return true;
	case GP_CARDS: cards(dt, nav); return true;
	case GP_CURSE: curse(dt, nav); return true;
	case GP_PEDLAR: pedlar(dt, nav); return true;
	case GP_DARE: dare(nav); return true;
	case GP_DOORS: doors(nav); return true;
	case GP_CROWN: crown(nav); return true;
	case GP_BILL:
		if (run.t > 1.2f && kinAfter && kinAfter(nav, dt)) return true;
		if (run.t > 1.2f && nav.back) return false;
		if (run.t > 1.2f && nav.ok) gauntletStart(run.pad[0], run.pad[1]);
		return true;
	default: break;
	}
	boonsStep(dt); listen(); fighting(dt);
	if (run.phase == GP_CLEAR) { const bool wait = chestStep(dt * game.slow); if (run.t > 2.2f && !wait) next(); }
	else if (run.phase == GP_FIGHT && !run.fighting && run.todoN && run.rest < 1) next();         /* the gift before the first wave */
	if (run.phase == GP_FIGHT || run.phase == GP_CLEAR) { bool hope = false; EACH(s) hope |= bags[s].hearts > 0; if (game.state == R_LOST && !hope) { phase(GP_DEAD); announce(SAY_DEAD, 3); play(S_GASP); } }
	if (run.phase == GP_DEAD && run.t > 2.6f) { bill(); phase(GP_BILL); }
	return true;
}
static bool gauntletBusy() { return run.phase == GP_DARK || (run.phase >= GP_CARDS && run.phase <= GP_CROWN) || run.phase == GP_BILL; }
static void gauntletLeave() { if (run.phase != GP_BILL && run.wave > 0) { bill(); run.phase = GP_BILL; } bossLeave(); EACH(s) game.side[s].mods = Mods(); boonsReset(); profileSave(); }
const Mode gauntlet = {"Gauntlet", gauntletStart, gauntletStep, gauntletBusy, gauntletHud, gauntletScreen, gauntletLeave, true, gauntletSolid, gauntletShine};
