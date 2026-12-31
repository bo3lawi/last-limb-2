/* Waves and groups, see encounter.h */
#include "rules.h"
#include "dress.h"
#include "encounter.h"
#include <string.h>

const Theme themes[THEMES] = {
	{"The Village", "Clubs, forks and a lot of beer", {"pit", "yard"}}, {"The Bandits", "Knives, bombs and your purse", {"forest", "bridge"}}, {"The Dead", "They have been here before", {"crypt", "snow"}},
	{"The Army", "Shields in front, points behind", {"yard", "bridge"}}, {"The Arena", "Everyone here kills for a living", {"colosseum", "forge"}}, {"The Court", "Black steel and fine manners", {"throne", "colosseum"}},
	{"All sorts", "Whoever was still alive", {"colosseum", "snow"}}};

/* ------------------------------------------------------------------ copies that stay */
static Foe kept[64]; static int keptN;
const Foe *foeKeep(const Foe &f) { /* the next place whose man is not in the arena any more */
	for (int i = 0; i < 64; i++) { Foe &k = kept[keptN++ & 63]; bool used = false; for (auto &o : fighters) used |= o.state != DOWN && o.type == &k; if (!used) { k = f; return &k; } }
	return &(kept[0] = f);
}
Foe foeHard(const Foe &b, float hard) {
	Foe f = b; f.health *= .45f + .55f * hard; f.might *= .4f + .6f * hard; f.wind *= clampf(1.25f - .25f * hard, .72f, 1.3f); f.skill = clampf(f.skill * (.6f + .4f * hard), 0, .92f); f.speed *= clampf(.92f + .08f * hard, .9f, 1.1f); return f;
}

/* ------------------------------------------------------------------ who belongs to whom */
/* job: what he is good for in a mixed group */
enum { J_MASS, J_FIGHT, J_FRONT, J_FAR, J_TRICK, J_HEAVY, JOBS };
struct Entry { u8 foe, from, job; float often; };          /* from: first wave in which he may come */
static const Entry village[] = {{FOE_PEASANT, 1, J_MASS, 3}, {FOE_FORKMAN, 1, J_MASS, 1.6f}, {FOE_STONER, 2, J_FAR, 1.4f}, {FOE_DRUNK, 2, J_TRICK, 1}, {FOE_WAT, 3, J_FIGHT, .6f}, {FOE_TORCHMAN, 4, J_FIGHT, 1}, {FOE_AXEMAN, 5, J_FIGHT, .8f}, {FOE_THIEF, 5, J_TRICK, .5f}, {FOE_SHIELDMAN, 6, J_FRONT, .8f}, {FOE_FATBRUTE, 7, J_HEAVY, 1}, {FOE_SERGEANT, 9, J_HEAVY, .6f}};
static const Entry bandits[] = {{FOE_PEASANT, 1, J_MASS, 1.5f}, {FOE_TORCHMAN, 1, J_MASS, 1.4f}, {FOE_CUTTHROAT, 2, J_FIGHT, 1.4f}, {FOE_THROWER, 2, J_FAR, 1.2f}, {FOE_THIEF, 3, J_TRICK, 1.2f}, {FOE_AXEMAN, 3, J_FIGHT, 1.3f}, {FOE_ARCHER, 4, J_FAR, 1}, {FOE_BOMBER, 4, J_FAR, 1}, {FOE_ODO, 4, J_FIGHT, .5f}, {FOE_TWINBLADE, 5, J_HEAVY, 1.2f}, {FOE_SHIELDMAN, 6, J_FRONT, .8f}, {FOE_GRIM, 6, J_FIGHT, .6f}, {FOE_BRUTE, 8, J_HEAVY, .8f}};
static const Entry dead[] = {{FOE_SKELETON, 1, J_MASS, 3}, {FOE_GHOUL, 2, J_TRICK, 1.6f}, {FOE_BONEARCHER, 3, J_FAR, 1.3f}, {FOE_DEADKNIGHT, 5, J_HEAVY, 1.2f}, {FOE_EXECUTIONER, 8, J_HEAVY, .5f}};
static const Entry army[] = {{FOE_FORKMAN, 1, J_MASS, 1.6f}, {FOE_SWORDSMAN, 1, J_FIGHT, 2}, {FOE_SPEARMAN, 2, J_FIGHT, 1.6f}, {FOE_SHIELDMAN, 3, J_FRONT, 1.8f}, {FOE_ARCHER, 3, J_FAR, 1.3f}, {FOE_HALBERDIER, 4, J_FIGHT, 1}, {FOE_SERGEANT, 5, J_HEAVY, 1.2f}, {FOE_CROSSBOW, 5, J_FAR, .8f}, {FOE_ROLAND, 7, J_HEAVY, .6f}, {FOE_BERTA, 5, J_FRONT, .5f}};
static const Entry arena_[] = {{FOE_TORCHMAN, 1, J_MASS, 1}, {FOE_CUTTHROAT, 1, J_MASS, 1.2f}, {FOE_GLADIATOR, 2, J_FRONT, 1.6f}, {FOE_DUELLIST, 3, J_FIGHT, 1.4f}, {FOE_BERSERKER, 3, J_FIGHT, 1.4f}, {FOE_TWINBLADE, 4, J_FIGHT, 1.2f}, {FOE_EXECUTIONER, 5, J_HEAVY, 1.2f}, {FOE_FATBRUTE, 6, J_HEAVY, .7f}, {FOE_BRUTE, 7, J_HEAVY, .8f}, {FOE_ARCHER, 4, J_FAR, .8f}, {FOE_FOOL, 3, J_TRICK, .8f}, {FOE_CHAMPION, 9, J_HEAVY, .5f}};
static const Entry court[] = {{FOE_SWORDSMAN, 1, J_MASS, 2}, {FOE_FOOL, 1, J_TRICK, 1.4f}, {FOE_DUELLIST, 2, J_FIGHT, 1.4f}, {FOE_WARDEN, 3, J_FRONT, 1.2f}, {FOE_LANCER, 3, J_FIGHT, 1.2f}, {FOE_CROSSBOW, 4, J_FAR, 1}, {FOE_BLACKGUARD, 5, J_HEAVY, 1.4f}, {FOE_EXECUTIONER, 6, J_HEAVY, .8f}, {FOE_CHAMPION, 9, J_HEAVY, .5f}};
static const struct { const Entry *e; int n; } people[THEMES - 1] = {{village, sizeof village / sizeof *village}, {bandits, sizeof bandits / sizeof *bandits}, {dead, sizeof dead / sizeof *dead}, {army, sizeof army / sizeof *army}, {arena_, sizeof arena_ / sizeof *arena_}, {court, sizeof court / sizeof *court}};

/* Each wave has a character: how much of the purse goes to whom. most: at most so many of a job */
static const struct Mix { const char *name; float job[JOBS]; float often; u8 from; } mixes[] = {
	/*            mass  fight front far  trick heavy */
	{"balanced", {1.0f, 1.0f, .8f, .7f, .6f, .5f}, 3, 1}, {"crowd", {4, .4f, .2f, .3f, .3f, 0}, 1.4f, 1}, {"wall", {.2f, .8f, 2.4f, 1.6f, 0, .4f}, 1, 3}, {"barrage", {.6f, .3f, 1.2f, 2.4f, .4f, 0}, .7f, 4}, {"giants", {.8f, 0, 0, .3f, .3f, 3}, .9f, 5}, {"tricks", {.5f, .6f, 0, .8f, 3, .3f}, .8f, 3}, {"best men", {0, 2.4f, .7f, .4f, .4f, 1.6f}, 1, 5}};

/* ------------------------------------------------------------------ putting it into the arena */
struct Bill { Encounter e; float delay, hard; int players; };
static int put(Bill &b, const Foe &f, float gap, bool elite = false, int team = TEAM_ENEMY) {
	Spawn s; s.type = foeKeep(foeHard(f, b.hard)); s.team = team; s.delay = b.delay; spawn(s); b.delay += gap; b.e.foes++; b.e.cost += f.cost; b.e.elites += elite; return f.cost;
}
/* bones that lie there already and get up */
static void graveEach(Fighter &f, Mind &m, float) { if (m.mem[5] == 0) { m.mem[5] = 1; dust(f.pos + v3(0, .1f, 0), 10, 1.2f); fallApart(f, v3(0, 0, 0), 1.1f + rnd()); } }
static void putGrave(Bill &b, int foe, float gap) {
	Foe f = foeHard(foes[foe], b.hard); if (f.look.set == SET_SKELETON) f.each = graveEach; Spawn s; s.placed = true; const V3 mid = len(placeHeart) > .1f ? placeHeart : placeMid; const float placeR = len(placeHeart) > .1f ? 5 : ::placeR; V3 p = mid; for (int k = 0; k < 12; k++) { float a = rnd() * 6.283f, r = placeR * (.3f + .55f * rnd()); p = placeClamp(mid + v3(sinf(a) * r, 0, cosf(a) * r), .5f); if (flat(p - fighters[SLOT_RED].pos) > 2.2f && placeHazard(p, .6f) < 0) break; }
	s.at = p; s.yaw = atan2f(-(me.pos.x - p.x), -(me.pos.z - p.z)); s.type = foeKeep(f); s.delay = b.delay; spawn(s); b.delay += gap; b.e.foes++; b.e.cost += f.cost;
}
/* two families who hate each other more than you, until few are left */
static void feudEach(Fighter &f, Mind &, float) { if (f.team == TEAM_OTHER && arenaCount(TEAM_ENEMY) <= 1) { bool first = true; for (auto &o : fighters) if (o.state == ALIVE && o.team == TEAM_OTHER) { o.team = TEAM_ENEMY; o.target = -1; if (first) shout(o, "Truce! Get the other one!", 2); first = false; } } }
static const char *const runner[] = {"The Tax Collector"};
static void goldEach(Fighter &f, Mind &m, float dt) { /* runs and runs; loses his wind now and then */
	Fighter *D = targetOf(f); m.fear = 0; m.fled = 0; if (!D) return;
	if ((m.mem[0] -= dt) <= 0) m.mem[0] = 6;
	if (m.mem[0] > 1.8f && flat(D->pos - f.pos) < 5) { if (m.flee < .2f) m.flee = .4f; } else if (m.mem[0] <= 1.8f && m.mem[0] + dt > 1.8f) { m.flee = 0; shout(f, "Puff... puff...", 1.6f, V_BREATH); stagger(f, 1.4f); }
}
static bool rare(Bill &b, int ev, int wave) {
	const int more = wave / 5 + (b.players > 1 ? 1 : 0); Encounter &e = b.e; e.event = ev;
	switch (ev) {
	case EV_DRUNKS: e.name = "Drinking party"; e.text = "They were like this when they came"; for (int i = 0; i < 4 + more; i++) put(b, foes[FOE_DRUNK], .4f); break;
	case EV_THIEVES: e.name = "Thieves' market"; e.text = "Hold on to your sword"; for (int i = 0; i < 3 + more; i++) put(b, foes[i % 3 == 2 ? FOE_CUTTHROAT : FOE_THIEF], .8f); break;
	case EV_DUEL: { e.name = "A matter of honour"; e.text = "One man. He has asked for you"; static const u8 k[] = {FOE_DUELLIST, FOE_BLACKGUARD, FOE_TWINBLADE, FOE_EXECUTIONER}; Foe f = foes[k[rand() % 4]]; f.health *= 1.7f + .06f * wave; f.tough *= 1.4f; f.skill = clampf(f.skill + .12f, 0, .92f); f.flags = (f.flags | FB_EAGER) & ~FB_COWARD; put(b, f, 0, true); if (b.players > 1) put(b, f, 0, true); break; }
	case EV_BRUTES: e.name = "Family visit"; e.text = "Bertram has brought his little brothers"; put(b, foes[FOE_FATBRUTE], .5f); if (wave > 9) put(b, foes[FOE_BRUTE], .5f); for (int i = 0; i < 4 + more; i++) put(b, foes[FOE_PEASANT], .5f); break;
	case EV_FEUD: { e.name = "Family feud"; e.text = "They hate each other more than you"; for (int i = 0; i < 6 + more; i++) { Foe f = foes[i & 1 ? (i % 3 ? FOE_TORCHMAN : FOE_AXEMAN) : (i % 4 ? FOE_FORKMAN : FOE_PEASANT)]; f.flags &= ~FB_COWARD; f.each = feudEach; put(b, f, .15f, false, i & 1 ? TEAM_OTHER : TEAM_ENEMY); } break; }
	case EV_BOMBS: e.name = "Fireworks"; e.text = "Mind the sparks"; for (int i = 0; i < 3 + more; i++) put(b, foes[i % 3 == 1 ? FOE_FOOL : FOE_BOMBER], .7f); break;
	case EV_GRAVES: e.name = "The ground moves"; e.text = "Somebody was buried here"; for (int i = 0; i < 5 + more; i++) putGrave(b, i % 4 == 3 ? FOE_GHOUL : i % 5 == 4 ? FOE_BONEARCHER : FOE_SKELETON, .5f); break;
	case EV_HUNT: e.name = "The hunt"; e.text = "They have done this before"; for (int i = 0; i < 3 + more; i++) put(b, foes[FOE_CUTTHROAT], .4f); put(b, foes[FOE_ARCHER], .4f); break;
	case EV_GOLDEN: { e.name = runner[0]; e.text = "He runs. He is worth it"; Foe f = foes[FOE_PEASANT]; f.name = runner[0]; f.hint = "Throw something at his legs"; f.kit.weapon = W_CLUB; f.kit.build = 2; f.vary = 0; f.look.wear = WEAR_USUAL; f.look.helm = HELM_LAUREL; for (auto &a : f.kit.armor) a = AR_GOLD; f.look.cloth = {90, 31, 106, 255}; f.look.trim = {240, 210, 120, 255}; f.health = 1.2f; f.points = 250; f.tribe = TR_COURT; f.mods.speed = 1.2f; f.flags = 0; f.mercy = .5f; f.each = goldEach; put(b, f, .5f, true); for (int i = 0; i < 2 + more; i++) put(b, foes[FOE_SWORDSMAN], .6f); break; }
	case EV_GUARDS: e.name = "Royal visit"; e.text = "One shields, one strikes. Part them"; for (int i = 0; i < 1 + (wave > 7) + (b.players > 1); i++) { put(b, foes[FOE_WARDEN], .2f); put(b, foes[FOE_LANCER], 1); } break;
	default: return false;
	}
	return true;
}
/* which events suit a theme, bits by EV_ */
static u32 suits(int theme) {
	auto b = [](std::initializer_list<int> l) { u32 x = 0; for (int i : l) x |= 1u << i; return x; };
	switch (theme) {
	case THEME_VILLAGE: return b({EV_DRUNKS, EV_BRUTES, EV_FEUD, EV_GOLDEN}); case THEME_BANDITS: return b({EV_THIEVES, EV_BOMBS, EV_HUNT, EV_FEUD, EV_GOLDEN}); case THEME_DEAD: return b({EV_GRAVES, EV_DUEL});
	case THEME_ARMY: return b({EV_GOLDEN, EV_DUEL, EV_DRUNKS}); case THEME_ARENA: return b({EV_DUEL, EV_BRUTES, EV_HUNT, EV_FEUD}); case THEME_COURT: return b({EV_GUARDS, EV_DUEL, EV_BOMBS, EV_GOLDEN}); default: return ~1u;
	}
}
Encounter encounterWave(int wave, int theme, int players, float hard, float delay) {
	static int lastMix = -1, lastEvent, since = 3; if (wave < 1) wave = 1; if (theme < 0 || theme >= THEMES) theme = THEME_MIXED;
	Bill b = {{}, delay, hard, players}; director.crowd = (int)clampf(3.5f + wave * .35f, 3, 6) + (players > 1); since++;
	/* now and then something else altogether */
	if (wave >= 3 && since > 2 && rnd() < .16f) { const u32 may = suits(theme); for (int k = 0; k < 20; k++) { int ev = 1 + rand() % (EVENTS - 1); if (!(may >> ev & 1) || ev == lastEvent || (wave < 5 && (ev == EV_BRUTES || ev == EV_GUARDS || ev == EV_BOMBS))) continue; if (rare(b, ev, wave)) { lastEvent = ev; since = 0; return b.e; } } }
	int from[2] = {theme, -1}; if (theme == THEME_MIXED) { from[0] = rand() % (THEMES - 1); from[1] = (from[0] + 1 + rand() % (THEMES - 2)) % (THEMES - 1); }
	float purse = (2.95f + wave * 1.1f + (wave > 12 ? (wave - 12) * .5f : 0)) * (players > 1 ? 1.55f : 1); const float men = fminf(3 + wave * .55f, 13) * (players > 1 ? 1.35f : 1);
	/* a champion with a gift: sometimes from wave 6 on, later nearly always */
	if (wave >= 6 && rnd() < .15f + .05f * (wave - 5)) {
		for (int n = 0; n < (wave > 16 ? 2 : 1); n++) { int k = FOE_FIRE + rand() % 4; if (theme == THEME_DEAD) k = -1; Foe f = k >= 0 ? foes[k] : foeGift(foes[FOE_DEADKNIGHT], rand() & 1 ? FX_FROST : FX_POISON); if (f.cost > purse * .7f) break; purse -= put(b, f, 1.2f, true); }
	}
	float sum = 0; for (int i = 0; i < 7; i++) if (mixes[i].from <= wave && i != lastMix) sum += mixes[i].often;
	int mix = 0; float r = rnd() * sum; for (int i = 0; i < 7; i++) if (mixes[i].from <= wave && i != lastMix) { mix = i; if ((r -= mixes[i].often) <= 0) break; } lastMix = mix;
	int many[JOBS] = {}, of[FOES] = {}; const int first = b.e.foes;
	for (int tries = 0; purse >= 1 && tries < 80 && b.e.foes < 20; tries++) {
		const float fair = purse / fmaxf(men - b.e.foes, 1); float w[2][16], all = 0;         /* what one more man may cost so that neither ten beggars nor two lords come */
		for (int t = 0; t < 2; t++) for (int i = 0; i < 16; i++) {
			w[t][i] = 0; if (from[t] < 0 || i >= people[from[t]].n) continue;
			const Entry &e = people[from[t]].e[i]; const int c = foes[e.foe].cost; if (e.from > wave || c > purse + .01f) continue;
			if ((e.job == J_FAR && many[J_FAR] >= 2 + wave / 8) || (e.job == J_HEAVY && many[J_HEAVY] >= 1 + wave / 7) || (e.foe == FOE_THIEF && of[FOE_THIEF] >= 1 + players)) continue;
			w[t][i] = e.often * mixes[mix].job[e.job] * expf(-.35f * fabsf(c - fair)) / (1 + .6f * of[e.foe]); all += w[t][i];
		}
		if (all <= 0) { mix = 0; if (tries > 40) break; continue; }
		float q = rnd() * all; int k = FOE_PEASANT, j = J_MASS; for (int t = 0; t < 2; t++) for (int i = 0; i < 16; i++) if (w[t][i] > 0 && q > 0) { k = people[from[t]].e[i].foe; j = people[from[t]].e[i].job; q -= w[t][i]; }
		/* the royal guard comes in pairs */
		if ((k == FOE_WARDEN || k == FOE_LANCER) && purse >= foes[FOE_WARDEN].cost + foes[FOE_LANCER].cost) { purse -= put(b, foes[FOE_WARDEN], .2f); purse -= put(b, foes[FOE_LANCER], 1.2f); of[FOE_WARDEN]++; of[FOE_LANCER]++; many[J_FRONT]++; continue; }
		many[j]++; of[k]++; purse -= put(b, foes[k], b.e.foes - first < 3 ? .3f : 1.3f);
	}
	return b.e;
}

/* ------------------------------------------------------------------ named groups */
struct Part { u8 foe, n; float gap; };                      /* so many of them, gap seconds between them */
static const struct Group { const char *key, *name, *text; Part p[6]; u8 crowd; bool graves; } groups[] = {
	/* the village */
	{"village1", "Two neighbours", "They only wanted to look", {{FOE_PEASANT, 2, .6f}}, 3, false},
	{"village2", "The neighbours", "Now they have told the others", {{FOE_PEASANT, 3, .5f}, {FOE_FORKMAN, 1, .5f}}, 4, false},
	{"village3", "After church", "Forks, stones and strong opinions", {{FOE_FORKMAN, 2, .5f}, {FOE_STONER, 2, .5f}, {FOE_PEASANT, 3, 1}}, 5, false},
	{"tavern", "Closing time", "Nobody wants to go home", {{FOE_DRUNK, 3, .5f}, {FOE_PEASANT, 2, .5f}}, 5, false},
	{"mob", "The whole village", "Somebody rang the bell", {{FOE_PEASANT, 5, .4f}, {FOE_STONER, 2, .5f}, {FOE_FORKMAN, 3, .8f}, {FOE_DRUNK, 1, 1}, {FOE_WAT, 1, 1}}, 6, false},
	{"bertram", "Bertram", "He throws whoever stands next to him", {{FOE_FATBRUTE, 1, .5f}, {FOE_PEASANT, 4, .7f}}, 5, false},
	/* the road and the forest */
	{"bandits1", "Toll road", "Your purse, please", {{FOE_TORCHMAN, 1, .3f}, {FOE_CUTTHROAT, 1, .5f}, {FOE_PEASANT, 1, .4f}}, 3, false},
	{"bandits2", "The camp", "Everybody is up already", {{FOE_AXEMAN, 1, .4f}, {FOE_CUTTHROAT, 2, .5f}, {FOE_THROWER, 1, .5f}, {FOE_TORCHMAN, 1, 1}}, 4, false},
	{"bandits3", "Fire in the camp", "Send the bombs back", {{FOE_BOMBER, 2, .8f}, {FOE_AXEMAN, 1, .5f}, {FOE_TORCHMAN, 2, .8f}, {FOE_THIEF, 1, 1}}, 5, false},
	{"bandits4", "The captain", "Five cuts, then he is out of breath", {{FOE_TWINBLADE, 1, .5f}, {FOE_CUTTHROAT, 2, .8f}, {FOE_ARCHER, 1, .5f}, {FOE_AXEMAN, 1, 1}}, 5, false},
	{"ambush", "Ambush", "They have done this before", {{FOE_CUTTHROAT, 3, .3f}, {FOE_ARCHER, 1, .3f}}, 4, false},
	{"thieves", "Thieves' market", "Hold on to your sword", {{FOE_THIEF, 2, .8f}, {FOE_CUTTHROAT, 2, .6f}, {FOE_THROWER, 1, 1}}, 5, false},
	/* soldiers */
	{"army1", "The patrol", "Papers, please", {{FOE_SWORDSMAN, 2, .5f}, {FOE_SPEARMAN, 1, .5f}}, 3, false},
	{"army2", "Shield and spear", "The wall walks", {{FOE_SHIELDMAN, 2, .3f}, {FOE_SPEARMAN, 2, .4f}, {FOE_SWORDSMAN, 1, 1}}, 5, false},
	{"army3", "The sergeant", "Take him first, or listen to him all day", {{FOE_SERGEANT, 1, .3f}, {FOE_SWORDSMAN, 2, .5f}, {FOE_SHIELDMAN, 1, .5f}, {FOE_HALBERDIER, 1, 1}, {FOE_SPEARMAN, 2, 1}}, 5, false},
	{"archers", "The wall", "Arrows can be struck out of the air", {{FOE_ARCHER, 3, .4f}, {FOE_SHIELDMAN, 2, .5f}}, 5, false},
	{"siege", "The last wall", "Everybody who can hold a spear", {{FOE_SERGEANT, 1, .3f}, {FOE_SHIELDMAN, 2, .4f}, {FOE_CROSSBOW, 1, .5f}, {FOE_HALBERDIER, 1, 1}, {FOE_SPEARMAN, 2, 1}, {FOE_SWORDSMAN, 3, 1}}, 4, false},
	/* the arena */
	{"arena1", "First on the bill", "The crowd has not decided yet", {{FOE_GLADIATOR, 1, .5f}, {FOE_CUTTHROAT, 1, .5f}}, 3, false},
	{"arena2", "The favourites", "One dances, one bleeds", {{FOE_DUELLIST, 1, .5f}, {FOE_BERSERKER, 1, .5f}}, 3, false},
	{"arena3", "Main event", "Bring your own coffin", {{FOE_GLADIATOR, 1, .4f}, {FOE_DUELLIST, 1, .4f}, {FOE_TWINBLADE, 1, .6f}, {FOE_BERSERKER, 1, 1.5f}, {FOE_EXECUTIONER, 1, 2}}, 3, false},
	{"brute", "The big one", "Never try to block him", {{FOE_BRUTE, 1, .5f}}, 3, false},
	{"executioners", "The night shift", "When the blade is red, step aside", {{FOE_EXECUTIONER, 2, 1.5f}, {FOE_TORCHMAN, 2, .5f}}, 4, false},
	/* the dead */
	{"dead1", "Old bones", "Smash the skull, or they stand up again", {{FOE_SKELETON, 3, .5f}}, 4, true},
	{"dead2", "The night watch", "Still on duty", {{FOE_SKELETON, 3, .4f}, {FOE_BONEARCHER, 2, .5f}, {FOE_GHOUL, 1, 1}}, 5, true},
	{"dead3", "Feeding time", "When they hold you, kick", {{FOE_GHOUL, 5, .7f}, {FOE_SKELETON, 2, 1}}, 5, false},
	{"dead4", "The old guard", "Nothing stops their swing", {{FOE_DEADKNIGHT, 2, 1}, {FOE_BONEARCHER, 1, .5f}, {FOE_SKELETON, 3, 1}}, 5, false},
	/* the court */
	{"court1", "The doorman", "You are not on the list", {{FOE_BLACKGUARD, 1, .5f}}, 3, false},
	{"court2", "Royal guard", "One shields, one strikes. Part them", {{FOE_WARDEN, 1, .2f}, {FOE_LANCER, 1, .5f}}, 3, false},
	{"court3", "The masque", "They laugh a lot here", {{FOE_FOOL, 3, .4f}, {FOE_DUELLIST, 2, .8f}}, 5, false},
	{"court4", "The inner ring", "The best steel money can buy", {{FOE_WARDEN, 1, .2f}, {FOE_LANCER, 1, .4f}, {FOE_BLACKGUARD, 1, .8f}, {FOE_FOOL, 1, 1}, {FOE_BLACKGUARD, 1, 3}}, 3, false},
	/* champions, one gift each */
	{"ember", "The Ember champion", "Get off the burning ground", {{FOE_FIRE, 1, .5f}, {FOE_TORCHMAN, 2, 1}}, 4, false},
	{"frost", "The Frost champion", "Leave the ring before it closes", {{FOE_FROST, 1, .5f}, {FOE_SWORDSMAN, 2, 1}}, 4, false},
	{"plague", "The Plague champion", "Do not breathe in the clouds", {{FOE_POISON, 1, .5f}, {FOE_GHOUL, 2, 1}}, 4, false},
	{"storm", "The Storm champion", "Never stand still when the ground glows", {{FOE_THUNDER, 1, .5f}, {FOE_SHIELDMAN, 1, 1}}, 4, false},
};
static const int GROUPS = sizeof groups / sizeof *groups;
static struct Names { const char *n[GROUPS]; Names() { for (int i = 0; i < GROUPS; i++) n[i] = groups[i].key; } } nameList;
const char *const *const encounterNames = nameList.n; const int encounterN = GROUPS;
Encounter encounterGroup(const char *key, int players, float hard, float delay) {
	Bill b = {{}, delay, hard, players};
	for (auto &g : groups) if (!strcmp(g.key, key)) {
		director.crowd = g.crowd + (players > 1); b.e.name = g.name; b.e.text = g.text;
		for (auto &p : g.p) { int n = p.n ? players > 1 ? p.n + (p.n + 1) / 2 : p.n : 0; for (int i = 0; i < n; i++) if (g.graves) putGrave(b, p.foe, p.gap); else put(b, foes[p.foe], p.gap, p.foe >= FOE_FIRE); }
		return b.e;
	}
	SYS_Report("LL no group is called %s\n", key); return b.e;
}
