/* The boons of the gauntlet, see boons.h: the table, the numbers they make, what they do when something happens. */
#include "rules.h"
#include "boons.h"
#include "encounter.h"
#include "fx.h"
#include "style.h"
#include <stdio.h>
#include <string.h>

const FamilyInfo families[FA_COUNT] = {
	{"Fire", "flame", {255, 148, 66, 255}}, {"Frost", "frost", {164, 220, 255, 255}}, {"Blood", "drop", {238, 74, 70, 255}}, {"Thunder", "lightning", {196, 170, 255, 255}},
	{"Holy", "sun", {255, 232, 150, 255}}, {"Bone", "bone", {232, 222, 196, 255}}, {"Wind", "wind", {170, 236, 200, 255}}, {"Gold", "coin", {255, 206, 76, 255}},
	{"Shield", "shield", {160, 188, 224, 255}}, {"Throwing", "dagger", {216, 176, 132, 255}}, {"Fists", "fist", {232, 142, 96, 255}}, {"Crowd", "crown", {240, 156, 204, 255}},
	{"Duet", "swords", {255, 214, 120, 255}}, {"Curse", "skull", {214, 96, 160, 255}}};

#define CO R_COMMON
#define RA R_RARE
#define EP R_EPIC
#define LE R_LEGENDARY
const Boon boons[BOONS] = {
	{"Ember Edge", "flame", FA_FIRE, 0, CO, 3, 3, 1.5f, "Your cuts set people on fire for # seconds."},
	{"Wildfire", "sun", FA_FIRE, 0, RA, 2, 0, 0, "Fire jumps from one burning enemy to the next."},
	{"Pyre", "bomb", FA_FIRE, 0, RA, 3, 25, 15, "Who dies burning bursts into flames: #% damage all round."},
	{"Hot Heel", "boot", FA_FIRE, 0, CO, 3, 30, 20, "Your kicks set on fire and hit #% harder."},
	{"Burning Shadow", "raven", FA_FIRE, 0, EP, 2, 0, 0, "A quick step leaves a burning shadow behind."},
	{"Dragon Breath", "fangs", FA_FIRE, 0, LE, 1, 0, 0, "A heavy blow breathes a cone of fire."},

	{"Cold Steel", "frost", FA_FROST, 0, CO, 3, 2, 1, "Your cuts freeze people for # seconds."},
	{"Brittle", "shield_broken", FA_FROST, 0, RA, 3, 30, 20, "Frozen enemies take #% more damage."},
	{"Winter Guard", "helmet", FA_FROST, 0, EP, 2, 0, 0, "Your parry freezes him and all near him."},
	{"Shatter", "star", FA_FROST, 0, RA, 3, 25, 15, "Who dies frozen bursts: #% damage all round."},
	{"Ice Step", "paw", FA_FROST, 0, CO, 3, 3, 1, "A quick step leaves ice for # seconds. It freezes."},
	{"Deep Winter", "moon", FA_FROST, 0, LE, 1, 12, 0, "Every # seconds all enemies near you freeze."},

	{"Leech", "fangs", FA_BLOOD, 0, CO, 3, 6, 3, "#% of the damage you do heals you."},
	{"Deep Wounds", "drop", FA_BLOOD, 0, CO, 3, 5, 2, "Your cuts bleed for # seconds."},
	{"Red Harvest", "arm", FA_BLOOD, 0, RA, 3, 2, 1, "Every limb and head you take heals #%."},
	{"Blood Rage", "bull", FA_BLOOD, 0, EP, 2, 70, 40, "The less health you have, the harder you hit: up to #%."},
	{"Open Veins", "snake", FA_BLOOD, 0, RA, 2, 0, 0, "Bleeding enemies lose three times the blood."},
	{"Second Heart", "heart", FA_BLOOD, 0, LE, 1, 0, 0, "Once in this run you get up again."},

	{"Spark", "lightning", FA_THUNDER, 0, CO, 3, 1, 1, "Your cuts jump to # more."},
	{"Storm Blow", "hammer", FA_THUNDER, 0, RA, 3, 30, 15, "A heavy blow calls lightning: #% damage all round."},
	{"Static", "boot", FA_THUNDER, 0, CO, 3, 20, 12, "Walk a little: your next cut gives a shock of #%."},
	{"Thunderclap", "fist", FA_THUNDER, 0, EP, 2, 0, 0, "A parry or a perfect step stuns all near you."},
	{"Quicksilver", "wolf", FA_THUNDER, 0, CO, 3, 12, 8, "You move #% faster."},
	{"Stormcaller", "eye", FA_THUNDER, 0, LE, 1, 5, 0, "Every # seconds lightning finds an enemy."},

	{"Blessed Blade", "sun", FA_HOLY, 0, CO, 3, 12, 8, "#% more damage. Three times that to the dead."},
	{"Dawn", "candle", FA_HOLY, 0, CO, 3, 12, 8, "After each wave you heal #% more."},
	{"Halo", "star", FA_HOLY, 0, RA, 2, 25, 15, "Above half your health #% of your blows are lucky."},
	{"Holy Ground", "thorn", FA_HOLY, 0, EP, 2, 0, 0, "Where you kill, the ground heals you for a while."},
	{"Judgement", "scroll", FA_HOLY, 0, RA, 3, 25, 10, "Whom you cut below #% health loses his head."},
	{"Guardian Angel", "feather", FA_HOLY, 0, LE, 1, 20, 0, "Takes a wound for you, every # seconds."},

	{"Bone Breaker", "bone", FA_BONE, 0, CO, 3, 14, 10, "Your blows cut and crush #% deeper."},
	{"Headhunter", "skull", FA_BONE, 0, RA, 3, 2, 1, "Every head you take: #% more damage in this run."},
	{"Splinters", "arrows", FA_BONE, 0, RA, 3, 12, 8, "Lost limbs burst into splinters: #% damage."},
	{"Loose Heads", "bomb", FA_BONE, 0, EP, 2, 0, 0, "Heads you cut off explode."},
	{"Club of Flesh", "arm", FA_BONE, 0, RA, 2, 150, 100, "Limbs and heads as weapons hit #% harder."},
	{"Raise the Dead", "grave", FA_BONE, 0, LE, 1, 8, 0, "Every #th enemy you kill gets up and fights for you."},

	{"Gale", "wind", FA_WIND, 0, EP, 3, 0, 0, "Every third swing sends out a cutting wind."},
	{"Light Feet", "feather", FA_WIND, 0, CO, 3, 20, 12, "Your quick steps go #% further."},
	{"Long Breath", "lungs", FA_WIND, 0, CO, 3, 22, 16, "Your breath comes back #% faster."},
	{"Gust", "wind", FA_WIND, 0, CO, 2, 0, 0, "Your kicks blow back all in front of you."},
	{"Dancer", "paw", FA_WIND, 0, RA, 3, 45, 25, "After a quick step your next blows hit #% harder."},
	{"Eye of the Storm", "hourglass", FA_WIND, 0, LE, 1, 0, 0, "A perfect step stops time and readies a heavy blow."},

	{"Greed", "coin", FA_GOLD, 0, CO, 3, 35, 25, "You find #% more gold."},
	{"Lucky Charm", "clover", FA_GOLD, 0, CO, 3, 10, 7, "#% of your blows are lucky ones."},
	{"Midas", "crown", FA_GOLD, 0, RA, 2, 8, 5, "#% more damage for every 50 gold in your purse."},
	{"Golden Veins", "drop", FA_GOLD, 0, EP, 2, 1, 1, "Every clean hit brings # gold."},
	{"Old Friends", "key", FA_GOLD, 0, CO, 2, 25, 15, "The pedlar asks #% less."},
	{"King's Favour", "scroll", FA_GOLD, 0, LE, 1, 0, 0, "All boons you are offered are better ones."},

	{"Iron Wall", "shield", FA_SHIELD, 0, CO, 3, 25, 15, "Blocking costs #% less breath."},
	{"Thorns", "thorn", FA_SHIELD, 0, RA, 3, 40, 30, "Who hits you or your guard feels #% of it."},
	{"Battering Ram", "bull", FA_SHIELD, 0, CO, 3, 12, 8, "Your bash throws them down: #% damage."},
	{"Answer", "swords", FA_SHIELD, 0, RA, 3, 60, 40, "After a parry your blow hits #% harder."},
	{"Steady Hand", "anvil", FA_SHIELD, 0, EP, 1, 0, 0, "Every block at the last moment is a parry."},
	{"Fortress", "cuirass", FA_SHIELD, 0, LE, 1, 40, 0, "#% more health. Nothing throws you down."},

	{"Knife Belt", "dagger", FA_THROW, 0, CO, 3, 4, 2, "# throwing knives for every wave."},
	{"Heavy Hand", "anvil", FA_THROW, 0, CO, 3, 40, 30, "What you throw hits #% harder."},
	{"Fan of Knives", "arrows", FA_THROW, 0, RA, 2, 3, 2, "One knife leaves your hand, # arrive."},
	{"Return to Sender", "target", FA_THROW, 0, RA, 1, 0, 0, "All you strike from the air flies back, and harder."},
	{"Faithful Steel", "raven", FA_THROW, 0, EP, 1, 0, 0, "What you throw comes back to your hand."},
	{"Loud Delivery", "bomb", FA_THROW, 0, EP, 2, 0, 0, "What you throw explodes where it hits."},

	{"Heavy Boots", "boot", FA_FISTS, 0, CO, 3, 50, 35, "Your kicks hit #% harder."},
	{"Iron Fists", "fist", FA_FISTS, 0, RA, 2, 200, 150, "Bare hands, stones and bottles hit #% harder."},
	{"Sweep", "wolf", FA_FISTS, 0, EP, 1, 0, 0, "Your kicks always throw down, even two at once."},
	{"No Mercy", "axe", FA_FISTS, 0, CO, 3, 40, 30, "#% more damage to people on the ground."},
	{"Open Hand", "sword_broken", FA_FISTS, 0, RA, 2, 50, 50, "#% of your kicks take the weapon from his hand."},
	{"Titan", "sword", FA_FISTS, 0, LE, 1, 0, 0, "A sword as long as a man. Only you can lift it."},

	{"Picnic", "apple", FA_CROWD, 0, CO, 3, 8, -2, "Every #th kill the crowd throws you food."},
	{"Showman", "swords", FA_CROWD, 0, RA, 3, 9, 6, "Kill after kill: #% more damage each, up to five."},
	{"Encore", "star", FA_CROWD, 0, RA, 2, 4, 3, "A head or a half: full breath, and # quick seconds."},
	{"War Cry", "bull", FA_CROWD, 0, EP, 2, 30, -12, "Badly hurt you roar and all fall down. Every # seconds."},
	{"Volunteer", "helmet", FA_CROWD, 0, EP, 1, 1, 0, "Somebody from the crowd fights beside you in every wave."},
	{"Ovation", "crown", FA_CROWD, 0, LE, 1, 10, 0, "Every #th kill time slows, you heal, your heavy blow is ready."},

	{"Scalding Steam", "wind", FA_DUO, 1, LE, 1, 0, 0, "Fire on ice or ice on fire bursts into steam."},
	{"Holy Fire", "candle", FA_DUO, 0, LE, 1, 0, 0, "You heal as long as enemies burn."},
	{"Storm Wall", "shield", FA_DUO, 0, LE, 1, 0, 0, "Every blow you block sends lightning back."},
	{"Red Ice", "frost", FA_DUO, 0, LE, 1, 0, 0, "Frozen enemies bleed. Their death heals you."},
	{"Cannonball", "skull", FA_DUO, 0, LE, 1, 0, 0, "Kick a head or a limb: it flies like a cannonball."},
	{"Tempest", "wind", FA_DUO, 0, LE, 1, 0, 0, "What you throw cuts on through the next three."},
	{"Jackpot", "coin", FA_DUO, 0, LE, 1, 5, 0, "Every #th kill the crowd throws you a purse."},
	{"Mirror Blade", "swords", FA_DUO, 0, LE, 1, 0, 0, "A ghost repeats each of your cuts a moment later."},

	{"Glass Blade", "sword_broken", FA_CURSE, 0, EP, 1, 0, 0, "70% more damage.\nHalf your health."},
	{"Butcher's Oath", "axe", FA_CURSE, 0, EP, 1, 0, 0, "Every kill heals you 5%.\nThe surgeon no longer does."},
	{"Black Hunger", "fangs", FA_CURSE, 0, EP, 1, 0, 0, "50% more damage, and it heals.\nYou slowly lose blood."},
	{"Blood Money", "coin", FA_CURSE, 0, EP, 1, 0, 0, "Twice the gold.\nEnemies hit 25% harder."},
	{"Lead Boots", "boot", FA_CURSE, 0, EP, 1, 0, 0, "40% more health, 20% more force.\nNo quick steps."},
	{"Devil's Purse", "moon", FA_CURSE, 0, EP, 1, 0, 0, "A legendary boon at once.\nA quarter less health."},
	{"Borrowed Time", "hourglass", FA_CURSE, 0, EP, 1, 0, 0, "You are 30% faster.\nSo are they, a little."},
	{"Haunted", "grave", FA_CURSE, 0, EP, 1, 0, 0, "Every wave a dead knight for you.\nAnd one against you."},
};
#undef CO
#undef RA
#undef EP
#undef LE
/* the two families of each duet */
const u8 duetPairs[8][2] = {{FA_FIRE, FA_FROST}, {FA_FIRE, FA_HOLY}, {FA_THUNDER, FA_SHIELD}, {FA_FROST, FA_BLOOD}, {FA_BONE, FA_FISTS}, {FA_WIND, FA_THROW}, {FA_GOLD, FA_CROWD}, {FA_HOLY, FA_WIND}};

Bag bags[2]; Zone zones[16]; Gust gusts[8]; Shade shades[8]; u32 boonUsed[BOONS];
/* things that happen a moment later */
enum { L_NONE, L_MIRROR, L_HEAD, L_RAISE };
static struct Later { u8 what; s8 by, whom; s16 bone; float t, power; V3 at, dir, n; const Foe *type; } laters[16];
static Foe friends[8]; static int friendN; static float beat;
static u32 seen, ownFrom, ownTo; static bool ice[MAXF], fire[MAXF];

static const V3 UP = {0, 1, 0}, STILL = {0, 0, 0};
static float val(int s, int id) { return boonValue(id, bags[s].level[id]); }
static float pct(int s, int id) { return val(s, id) * .01f; }
static void used(int id) { boonUsed[id]++; }
static bool has_(int s, int id) { return bags[s].level[id]; }
static V3 middle(const Fighter &f) { int n = f.c.body[CHEST]; return n >= 0 && bodies[n].used ? bodies[n].pos : f.pos + v3(0, 1.1f, 0); }

void boonText(char *to, int size, int id, int level) {
	const Boon &b = boons[id]; const char *p = strchr(b.text, '#'); if (level < 1) level = 1;
	if (!p) { snprintf(to, size, "%s", b.text); return; }
	const float x = boonValue(id, level); char n[12]; if (fabsf(x - (int)(x + .5f)) > .05f) snprintf(n, sizeof n, "%.1f", (double)x); else snprintf(n, sizeof n, "%d", (int)(x + .5f));
	snprintf(to, size, "%.*s%s%s", (int)(p - b.text), b.text, n, p + 1);
}
int boonCount(int s, int family) { int n = 0; for (int i = 0; i < D_STEAM; i++) n += boons[i].family == family && bags[s & 1].level[i]; return n; }

/* ------------------------------------------------------------------ what may be offered */
static bool any(int s, std::initializer_list<int> l) { for (int i : l) if (has_(s, i)) return true; return false; }
bool boonFits(int s, int id) {
	const Boon &b = boons[id]; s &= 1; if (bags[s].level[id] >= b.most) return false;
	if (id >= D_STEAM && id <= D_MIRROR) { const u8 *p = duetPairs[id - D_STEAM]; if (!boonCount(s, p[0]) || !boonCount(s, p[1])) return false; }
	switch (id) { /* some are of no use without others */
	case B_WILDFIRE: case B_PYRE: case D_HOLYFIRE: return any(s, {B_EMBER, B_HOTHEEL, B_SHADOW, B_DRAGON});
	case B_BRITTLE: case B_SHATTER: case D_REDICE: return any(s, {B_COLD, B_WINTERGUARD, B_ICESTEP, B_WINTER});
	case D_STEAM: return any(s, {B_EMBER, B_HOTHEEL, B_SHADOW, B_DRAGON}) && any(s, {B_COLD, B_WINTERGUARD, B_ICESTEP, B_WINTER});
	case B_VEINS: return any(s, {B_WOUNDS}) || weapons[fighters[s].weapon].flags & WF_BLEED || (has_(s, D_REDICE));
	case B_FAN: return any(s, {B_BELT}) || fighters[s].knives > 0;
	case D_TEMPEST: return any(s, {B_BELT, B_FAITHFUL}) || fighters[s].knives > 0;
	case B_SHADOW: case B_ICESTEP: case B_FEET: case B_DANCER: case B_EYE: return !has_(s, C_LEAD);
	case C_LEAD: return !any(s, {B_SHADOW, B_ICESTEP, B_DANCER, B_EYE});
	case B_DAWN: return !has_(s, C_OATH);
	case C_GLASS: return !has_(s, C_DEVIL);
	case C_DEVIL: return !has_(s, C_GLASS);
	}
	return true;
}
int boonOffer(int s, int *to, int n, u32 open, int patron, float luck, int least) {
	s &= 1; const Bag &B = bags[s]; if (B.level[B_FAVOUR]) { luck += 2; used(B_FAVOUR); }
	luck = clampf(luck, 0, 6); int got = 0; const float rankW[4] = {fmaxf(8, 62 - 11 * luck), 28 + luck, 9 + 4.5f * luck, 2 + 2.4f * luck};
	auto weight = [&](int i) {
		const Boon &b = boons[i]; if (b.family >= FAMILIES || !(open >> b.family & 1) || !boonFits(s, i)) return 0.f;
		for (int k = 0; k < got; k++) if (to[k] == i) return 0.f;
		const int mine = boonCount(s, b.family); float w = 1 + .8f * fminf(mine, 3); if (b.family == patron) w *= 2.2f;
		if (B.level[i]) w *= 1.25f;
		for (int k = 0; k < got; k++) if (boons[to[k]].family == b.family) w *= .45f;      /* three different ones are more of a choice */
		return w;
	};
	while (got < n) {
		int pick = -1;
		if (least <= R_LEGENDARY && rnd() < .20f + .05f * luck) { /* a duet, when there is one */
			int k = 0; bool had = false; for (int j = 0; j < got; j++) had |= boons[to[j]].family == FA_DUO;
			if (!had) for (int i = D_STEAM; i <= D_MIRROR; i++) if (open >> duetPairs[i - D_STEAM][0] & 1 && open >> duetPairs[i - D_STEAM][1] & 1 && boonFits(s, i) && rand() % ++k == 0) pick = i;
		}
		for (int tries = 0; pick < 0 && tries < 12; tries++) {
			float all = 0; for (int r = least; r < 4; r++) all += rankW[r];
			float x = rnd() * all; int rank = least; for (; rank < 3; rank++) if ((x -= rankW[rank]) <= 0) break;
			float sum = 0; for (int i = 0; i < D_STEAM; i++) if (boons[i].rank == rank) sum += weight(i);
			if (sum <= 0) continue;
			x = rnd() * sum; for (int i = 0; i < D_STEAM; i++) if (boons[i].rank == rank) { float w = weight(i); if (w > 0) { pick = i; if ((x -= w) <= 0) break; } }
		}
		if (pick < 0) for (int i = 0, k = 0; i < D_STEAM; i++) if (weight(i) > 0 && rand() % ++k == 0) pick = i;       /* whatever is left */
		if (pick < 0) break;
		to[got++] = pick;
	}
	return got;
}
int boonCurse(int s) { int pick = -1, k = 0; for (int i = C_GLASS; i <= C_HAUNTED; i++) if (boonFits(s, i) && rand() % ++k == 0) pick = i; return pick; }

/* ------------------------------------------------------------------ numbers */
void boonsReset() {
	memset(zones, 0, sizeof zones); memset(gusts, 0, sizeof gusts); memset(shades, 0, sizeof shades); memset(laters, 0, sizeof laters); seen = ownFrom = ownTo = eventN;
	for (auto &b : bags) { b = Bag(); b.angel = b.cry = b.mirrorRest = 0; }
}
static Mods numbers(int s) {
	const Bag &B = bags[s]; Mods m = B.base; auto p = [&](int id) { return pct(s, id); }; float hit = 1 + p(B_BLESSED) + p(B_HEADS) * fminf(B.heads, 25), force = 1 + p(B_BREAKER);
	if (has_(s, C_GLASS)) { hit += .7f; m.health *= .5f; } if (has_(s, C_HUNGER)) { hit += .5f; m.leech += .12f; } if (has_(s, C_LEAD)) { force += .2f; m.health *= 1.4f; m.dodge = 0; } if (has_(s, C_DEVIL)) m.health *= .75f;
	if (has_(s, C_HASTE)) { m.speed *= 1.3f; m.breath *= 1.3f; m.chargeTime *= .75f; }
	m.damage *= hit; m.power *= force * (1 + (hit - 1) * .5f); m.speed *= 1 + p(B_QUICK); m.breath *= 1 + p(B_LUNGS); m.dodge *= 1 + p(B_FEET); m.cost *= 1 - .3f * p(B_FEET);
	if (has_(s, B_FORTRESS)) { m.health *= 1.4f; m.tough *= 1.4f; m.steady *= .6f; m.flags |= MF_STEADY; }
	m.guard *= 1 - p(B_WALL); m.steady *= 1 - .5f * p(B_WALL); m.riposte *= 1 + p(B_ANSWER); m.thorns += p(B_THORNS); m.leech += p(B_LEECH); m.crit += p(B_CLOVER);
	m.kick *= 1 + p(B_HOTHEEL) + p(B_BOOTS); m.thrown *= 1 + p(B_HEAVY); if (has_(s, B_SENDER)) { m.flags |= MF_RETURN; m.thrown *= 1.25f; }
	if (has_(s, B_STEADY)) { m.flags |= MF_PARRY_ALL; m.guard *= .85f; } if (has_(s, B_FAITHFUL)) m.flags |= MF_THROW_STAY; if (has_(s, B_SWEEP)) m.flags |= MF_KICK_KNOCK;
	if (has_(s, B_EYE)) { m.flags |= MF_DODGE_STRIKE; m.slowmo *= 4.5f; } if (has_(s, B_TITAN)) m.flags |= MF_KEEP;
	/* the glow: the strongest gift on the blade, unless the weapon has one of its own */
	static const u8 glow[4][2] = {{B_EMBER, FX_FIRE}, {B_COLD, FX_FROST}, {B_SPARK, FX_THUNDER}, {B_BLESSED, FX_HOLY}}; int best = 0;
	for (auto &g : glow) if (B.level[g[0]] > best) { best = B.level[g[0]]; m.fx = g[1]; }
	return m;
}
/* and what changes from moment to moment: his wounds, his purse, whom he faces */
static void moment(int s, float dt) {
	Fighter &A = fighters[s]; Bag &B = bags[s]; Mods m = numbers(s); float hit = 1;
	if (has_(s, B_RAGE)) hit += pct(s, B_RAGE) * clampf((1 - A.blood) / .75f, 0, 1);
	if (has_(s, B_MIDAS)) hit += pct(s, B_MIDAS) * fminf((int)(B.gold / 50), 6);
	if (B.streakT > 0) hit += pct(s, B_SHOWMAN) * fminf(B.streak, 5);
	if (B.dance > 0) hit += pct(s, B_DANCER);
	const Fighter *D = targetOf(A); if (!D || flat(D->pos - A.pos) > 3) { int n = nearestEnemy(A, 3); D = n >= 0 ? &fighters[n] : NULL; }
	if (D && D->state == ALIVE) {
		if (D->status[ST_SLOW] > 0 && has_(s, B_BRITTLE)) { hit += pct(s, B_BRITTLE); used(B_BRITTLE); }
		if ((D->fallen > 0 || D->rising > 0) && has_(s, B_NOMERCY)) { hit += pct(s, B_NOMERCY); used(B_NOMERCY); }
		if (D->mods.flags & MF_UNDEAD) hit += 2 * pct(s, B_BLESSED);
	}
	const int w = A.weapon; if (w == W_LIMB || w == W_HEAD || w == W_FISH) hit *= 1 + pct(s, B_CLUBS); if (w == W_FIST || w == W_ROCK || w == W_BOTTLE) hit *= 1 + pct(s, B_KNUCKLES);
	if (A.blood > .5f && has_(s, B_HALO)) { m.crit += pct(s, B_HALO); used(B_HALO); }
	if (B.encore > 0) { m.speed *= 1.3f; m.breath *= 2; m.chargeTime *= .5f; }
	m.damage *= hit; m.power *= 1 + (hit - 1) * .5f; if (A.kit.fx || weapons[w].fx) m.fx = FX_NONE;
	m.flags |= A.mods.flags & MF_SECOND_LIFE; A.mods = m; (void)dt;
}
void boonsApply(int s) { s &= 1; game.side[s].mods = numbers(s); if (fighters[s].player && fighters[s].state == ALIVE) moment(s, 0); }
void boonGive(int s, int id) {
	s &= 1; Bag &B = bags[s]; if (B.level[id] >= boons[id].most) return;
	if (!B.level[id]++) B.order[B.n++] = id;
	if (id == B_HEART) B.hearts++;
	boonsApply(s); Fighter &f = fighters[s]; if (id == B_TITAN && f.player && f.state == ALIVE && f.arms) giveWeapon(f, W_TITAN);
}
float boonsGold(int s) { return (1 + pct(s & 1, B_GREED)) * (has_(s & 1, C_BLOODMONEY) ? 2 : 1); }
float boonsPrice(int s) { return 1 - pct(s & 1, B_HAGGLE); }
void boonsFoe(Foe &f) {
	for (int s = 0; s < 2; s++) if (s == 1 || game.coop) { if (has_(s, C_BLOODMONEY)) f.might *= 1.25f; if (has_(s, C_HASTE)) { f.speed *= 1.15f; f.wind *= .9f; } }
}

/* ------------------------------------------------------------------ tools of the gifts */
static void bite(int s, Fighter &D, float blood, int how = K_BY_OTHER) { wound(D, blood, s, how); }
static void ring(V3 at, float r, Col c) { fx(P_RING, 1, v3(at.x, .04f, at.z), STILL, 0, r, &c); }
template <class F> static int around(int s, V3 at, float r, F f, int skip = -1) {
	int n = 0; for (auto &D : fighters) if (D.state == ALIVE && D.id != skip && hostile(fighters[s], D) && flat(D.pos - at) < r) { f(D, 1 - flat(D.pos - at) / r); n++; }
	return n;
}
static Fighter *nextTo(int s, V3 at, float r, u32 done) {
	Fighter *best = NULL; for (auto &D : fighters) if (D.state == ALIVE && !(done >> D.id & 1) && hostile(fighters[s], D)) { float d = flat(D.pos - at); if (d < r) { r = d; best = &D; } }
	return best;
}
/* lightning from one place to another */
static void bolt(V3 a, V3 b) {
	const int n = 5 + (int)(len(b - a) * 3); V3 off = STILL; static const Col c = {206, 190, 255, 255};
	for (int i = 0; i <= n; i++) { float t = i / (float)n; off = (off + v3(rnd2(), rnd2(), rnd2()) * .16f) * .8f; V3 p = lerp(a, b, t) + off * (4 * t * (1 - t)); fx(P_BOLT, 2, p, STILL, .5f, 1.5f); fx(P_GLOW, 1, p, STILL, 0, .5f, &c); }
	fxLight(b, 5, v3(1.1f, 1.1f, 2.2f), .25f); sparks(b, 8);
}
static void zap(int s, V3 from, Fighter &D, float blood, float stunned) {
	bolt(from, middle(D)); playAt(S_THUNDER, D.pos, .45f, 1.3f + rnd() * .3f); addStatus(D, ST_STUN, stunned, s); bite(s, D, blood);
}
enum { BU_FIRE, BU_ICE, BU_BONE, BU_STEAM, BU_AIR };
static void burst(int s, V3 at, float r, float blood, int kind, int skip = -1) {
	static const Col col[] = {{255, 160, 70, 255}, {170, 224, 255, 255}, {236, 226, 200, 255}, {236, 240, 244, 220}, {190, 240, 214, 255}}; const V3 low = v3(at.x, .1f, at.z);
	switch (kind) {
	case BU_FIRE: event(E_BOOM, s, -1, at, r, 2); playAt(S_BOMB, at, .8f, 1.15f); break;
	case BU_ICE: fx(P_ICE, 40, at, UP, 3.4f, 1.4f); fx(P_FROST, 16, at, STILL, 1.4f, 1.6f); playAt(S_FROST, at, 1); fxLight(at, 4, v3(.5f, .9f, 1.6f), .3f); break;
	case BU_BONE: fx(P_BONE, 26, at, UP, 3.6f, 1.1f); playAt(S_BONE, at, 1, 1.2f); break;
	case BU_STEAM: fx(P_SMOKE, 26, at, UP * .8f, 2.2f, 1.8f, &col[3]); playAt(S_IGNITE, at, 1, 1.5f); break;
	case BU_AIR: fx(P_DUST, 18, low, UP * .4f, 3, 1.3f); playAt(S_WHOOSH_BIG, at, 1, .7f); break;
	}
	ring(at, r * .8f, col[kind]);
	around(s, at, r, [&](Fighter &D, float k) {
		V3 d = D.pos - at; d.y = 0; bite(s, D, blood * (.55f + .45f * k)); if (D.state != ALIVE) return;
		if (kind == BU_FIRE) addStatus(D, ST_BURN, 3, s);
		if (kind == BU_ICE) addStatus(D, ST_SLOW, 2.2f, s);
		if (k > .35f && kind != BU_BONE) knockDown(D, norm(d) * (2 + 2 * k) + v3(0, 1.4f, 0), 1, s); else { pushBack(D, norm(d) * 3); stagger(D, .6f); }
	}, skip);
}
/* a cut without a hand behind it: the full rules of a blow, armour and all */
static void cutAt(int s, Fighter &D, int bone, float power, V3 dir, V3 n) {
	if (D.state != ALIVE || D.safe > 0) return;
	if (bone == HEAD && has(D.c, HELMET)) bone = HELMET;
	if (bone < 0 || bone >= BONES || !has(D.c, bone)) bone = CHEST;
	if (!has(D.c, bone)) return;
	const int id = D.c.body[bone]; const Body &b = bodies[id]; const bool steel = bone == HELMET || (bone < HELMET && slotOf[bone] >= 0 && D.armor[bone] > 0);
	Blow w = {s, &weapons[W_SWORD], power * fighters[s].mods.power, b.pos, dir * 8, n, true, false, false, true, 1, 1, 0, 1, 8, FX_NONE, 1, 0, 0}; hurt(w, &D, id, steel ? M_STEEL : M_FLESH);
}
static void zone(int kind, int s, V3 at, float r, float t, int level) {
	Zone *z = &zones[0]; for (auto &q : zones) { if (!q.kind) { z = &q; break; } if (q.t < z->t) z = &q; }
	*z = {(u8)kind, (s8)s, r, t, t, v3(at.x, 0, at.z), level};
}
static void later(int what, int by, int whom, float t, V3 at, float power = 0, int bone = -1, V3 dir = {0, 0, 0}, V3 n = {0, 1, 0}, const Foe *type = NULL) {
	for (auto &l : laters) if (!l.what) { l = {(u8)what, (s8)by, (s8)whom, (s16)bone, t, power, at, dir, n, type}; return; }
}
/* somebody who fights for the players */
static bool befriend(int s, const Foe &t, const char *name, bool dead, V3 at, bool here) {
	int n = 0; for (auto &f : fighters) n += f.state == ALIVE && !f.player && f.team == TEAM_PLAYER; if (n >= 3) return false;
	int free = 0; for (int i = game.coop ? 2 : 0; i < MAXF; i++) free += fighters[i].state == DOWN; if (here && !free) return false;
	Foe &f = friends[friendN++ & 7]; f = t; f.name = name; f.mercy = 0; f.flags = (f.flags & ~(FB_COWARD | FB_GREEDY | FB_BOSS)) | FB_EAGER; f.health = fmaxf(f.health, .9f) * 1.3f; f.might = fmaxf(f.might, .8f); f.skill = fmaxf(f.skill, .45f);
	if (!dead) { f.health = .75f; f.might = .5f; f.skill = .3f; }      /* brave, but only somebody from the stands */
	if (dead) { f.look.skin = {150, 176, 170, 255}; f.mods.flags |= MF_BLOODLESS | MF_UNDEAD; }
	f.look.trim = {255, 214, 120, 255}; Spawn p; p.type = &f; p.team = TEAM_PLAYER; p.placed = here; p.at = placeClamp(at, .4f); p.yaw = fighters[s].yaw; p.delay = here ? 0 : .3f; spawn(p);
	if (here) { static const Col c = {150, 255, 210, 255}; fx(P_POISON, 30, at + v3(0, .5f, 0), UP * 1.2f, .7f, 1.4f); ring(at, 1.6f, c); fxLight(at + UP, 5, v3(.4f, 1.4f, .9f), .7f); playAt(S_BONES, at, 1, .8f); }
	return true;
}

/* ------------------------------------------------------------------ arenas and waves */
void boonsArena() {
	memset(zones, 0, sizeof zones); memset(gusts, 0, sizeof gusts); memset(shades, 0, sizeof shades); memset(laters, 0, sizeof laters);
	for (int s = 0; s < 2; s++) { Fighter &f = fighters[s]; if (!f.player) continue; bags[s].was = f.pos; bags[s].angelBlood = f.blood; if (has_(s, B_TITAN)) giveWeapon(f, W_TITAN); boonsApply(s); }
}
void boonsWave(int wave) {
	for (int s = 0; s < 2; s++) {
		Fighter &f = fighters[s]; Bag &B = bags[s]; if (!f.player || f.state != ALIVE) continue;
		B.angel = 0; B.streak = 0; B.angelBlood = f.blood;
		if (has_(s, B_BELT) && (f.knives == 0 || f.kit.off == W_KNIFE)) { f.kit.off = W_KNIFE; f.knives = (u8)fmaxf(f.knives, val(s, B_BELT)); used(B_BELT); }
		static const u8 who[3] = {FOE_SPEARMAN, FOE_SWORDSMAN, FOE_SHIELDMAN};
		for (int i = 0; i < (int)val(s, B_VOLUNTEER); i++) { used(B_VOLUNTEER); befriend(s, foeHard(foes[who[(i + wave) % 3]], 1 + .03f * wave), "Volunteer", false, f.pos, false); }
		if (has_(s, C_HAUNTED)) { used(C_HAUNTED); befriend(s, foeHard(foes[FOE_DEADKNIGHT], 1 + .03f * wave), "Your ghost", true, f.pos + rightOf(f) * 1.2f, true); spawn(*foeKeep(foeHard(foes[FOE_DEADKNIGHT], 1 + .02f * wave)), 2); }
	}
}
float boonsCleared(int s) { return pct(s & 1, B_DAWN); }
bool boonsDead(int s) {
	Bag &B = bags[s & 1]; if (B.hearts <= 0) return false;
	B.hearts--; used(B_HEART); return true;
}

/* ------------------------------------------------------------------ something has happened */
static bool player(int s) { return s >= 0 && s < 2 && fighters[s].player; }
static bool clean(const Event &e) { return e.power > 2; }
static void parryNear(int s, V3 at) {
	if (has_(s, B_WINTERGUARD)) { used(B_WINTERGUARD); const float r = 1.8f + .8f * bags[s].level[B_WINTERGUARD]; around(s, at, r, [&](Fighter &D, float) { addStatus(D, ST_SLOW, 3.5f, s); stagger(D, 1); }); ring(at, r * .8f, {170, 224, 255, 255}); fx(P_FROST, 20, v3(at.x, .6f, at.z), STILL, 1.8f, 1.6f); playAt(S_FREEZE, at, 1); }
}
static void clap(int s) {
	if (!has_(s, B_CLAP)) return;
	const V3 at = fighters[s].pos; const int l = bags[s].level[B_CLAP]; used(B_CLAP); around(s, at, 2.6f + .8f * l, [&](Fighter &D, float) { addStatus(D, ST_STUN, .9f + .4f * l, s); bite(s, D, .05f + .05f * l); });
	ring(at, 2.4f + .7f * l, {206, 190, 255, 255}); for (int i = 0; i < 6; i++) { float a = i * 1.047f; V3 p = at + v3(sinf(a), 1.2f, cosf(a)) * 1.0f; bolt(at + v3(0, 1.2f, 0), p + v3(sinf(a), -.8f, cosf(a)) * 1.4f); } playAt(S_THUNDER, at, .9f, .9f);
}
static void hit(int s, const Event &e) {                             /* a blow of his own has landed */
	Fighter &A = fighters[s], &D = fighters[e.whom]; Bag &B = bags[s]; if (D.state != ALIVE) return;
	const float k = clampf(e.power / 8, .5f, 1.3f);
	if (has_(s, B_EMBER)) { used(B_EMBER); addStatus(D, ST_BURN, val(s, B_EMBER), s, 1 + .35f * (B.level[B_EMBER] - 1)); }
	if (has_(s, B_COLD)) { used(B_COLD); addStatus(D, ST_SLOW, val(s, B_COLD), s); }
	if (has_(s, B_WOUNDS)) { used(B_WOUNDS); addStatus(D, ST_BLEED, val(s, B_WOUNDS), s, 1 + .3f * (B.level[B_WOUNDS] - 1)); }
	if (has_(s, B_STATIC) && B.walked > 7) { used(B_STATIC); B.walked = 0; zap(s, A.hand, D, pct(s, B_STATIC), .5f); }
	if (has_(s, B_SPARK)) {
		u32 done = 1u << D.id; V3 from = middle(D); for (int i = 0; i < (int)val(s, B_SPARK); i++) { Fighter *N = nextTo(s, from, 3.4f, done); if (!N) break; used(B_SPARK); done |= 1u << N->id; zap(s, from, *N, (.07f + .02f * B.level[B_SPARK]) * k, .45f); from = middle(*N); }
	}
	if (has_(s, B_GOLDVEIN) && clean(e)) { used(B_GOLDVEIN); B.gold += val(s, B_GOLDVEIN); fx(P_GOLD, 5, e.at, UP * 1.4f, 1.2f); play(S_COIN, .3f, 1 + rnd() * .3f); }
	if (has_(s, D_MIRROR) && clean(e) && B.mirrorRest <= 0) { B.mirrorRest = .12f; later(L_MIRROR, s, D.id, .45f, e.at, e.power * .6f, e.n, e.dir, norm(cross(rot(A.q, v3(0, 0, -1)), e.dir))); }
	if (D.state == ALIVE && has_(s, B_JUDGE) && D.blood < pct(s, B_JUDGE) && !(D.type && D.type->flags & FB_BOSS)) {
		used(B_JUDGE); V3 p = middle(D); fx(P_HOLY, 24, p, UP, 1.2f, 1.4f); fxLight(p, 5, v3(1.6f, 1.3f, .6f), .4f); playAt(S_BOOM, p, .6f, 1.4f); if (!cutOff(D, HEAD, s, e.dir)) kill(D, .2f, s, K_BY_OTHER);
	}
}
static void killed(int s, const Event &e) {
	Fighter &A = fighters[s], &D = fighters[e.whom]; Bag &B = bags[s]; const V3 at = D.pos + v3(0, 1, 0);
	if (e.whom == s || !hostile(A, D)) return;
	B.kills++; B.streak = B.streakT > 0 ? B.streak + 1 : 1; B.streakT = 5; if (has_(s, B_SHOWMAN) && B.streak > 1) used(B_SHOWMAN);
	if (has_(s, B_PYRE) && (D.status[ST_BURN] > 0 || e.n == K_BY_FIRE)) { used(B_PYRE); burst(s, at, 2.0f + .25f * B.level[B_PYRE], pct(s, B_PYRE), BU_FIRE, D.id); }
	if (D.status[ST_SLOW] > 0) {
		if (has_(s, B_SHATTER)) { used(B_SHATTER); burst(s, at, 2.0f + .25f * B.level[B_SHATTER], pct(s, B_SHATTER), BU_ICE, D.id); }
		if (has_(s, D_REDICE)) { used(D_REDICE); heal(A, .04f); fx(P_LEECH, 14, at, (A.pos + UP - at) * 1.5f, .5f); }
	}
	if (has_(s, B_GROUND)) { used(B_GROUND); zone(Z_HOLY, s, D.pos, 1.5f, 5 + 2 * B.level[B_GROUND], B.level[B_GROUND]); }
	if (has_(s, C_OATH)) { used(C_OATH); heal(A, .05f); }
	auto every = [&](int id) { return has_(s, id) && B.kills % (int)val(s, id) == 0; };
	if (every(B_PICNIC)) { used(B_PICNIC); static const u8 food[4] = {W_APPLE, W_BREAD, W_BREAD, W_MEAT}; crowdThrow(food[rand() & 3], placeClamp(A.pos + facing(A) * 1.2f, .5f)); }
	if (every(D_JACKPOT)) { used(D_JACKPOT); crowdThrow(W_COINS, placeClamp(A.pos + facing(A) * 1.2f + rightOf(A) * rnd2(), .5f)); play(S_CHEER, .8f, 1.1f); }
	if (every(B_OVATION)) { used(B_OVATION); heal(A, .10f); slowMotion(.4f, 1.6f); A.charged = true; A.charge = 1; A.keep = 4; say(A, "OVATION", SAY_GOOD); play(S_CHEER_BIG, 1); fx(P_GOLD, 40, A.pos + UP * 2, UP, 2, 1.3f); }
	if (every(B_RAISE) && D.type && !(D.type->flags & FB_BOSS)) later(L_RAISE, s, D.id, 1.3f, D.pos, 0, -1, STILL, UP, D.type);
}
static void one(const Event &e, bool own) {
	const int s = e.who, d = e.whom;
	if (player(s)) {
		Fighter &A = fighters[s]; Bag &B = bags[s]; const bool foe_ = d >= 0 && hostile(A, fighters[d]);
		switch (e.type) {
		case E_HIT: if (!own && foe_ && e.power > 1.2f) hit(s, e); break;
		case E_CRIT: if (e.n == C_CHARGED && foe_ && has_(s, B_STORMBLOW)) { used(B_STORMBLOW); V3 p = middle(fighters[d]); bolt(p + v3(.4f, 5, 0), p); burst(s, p, 1.9f + .3f * B.level[B_STORMBLOW], pct(s, B_STORMBLOW), BU_AIR); playAt(S_THUNDER, p, 1); }
			if (e.n == C_RIPOSTE && has_(s, B_ANSWER)) used(B_ANSWER);
			break;
		case E_KILL: if (d >= 0) killed(s, e); break;
		case E_HEAD: if (!foe_) break;
			B.heads++; if (has_(s, B_HEADS)) { used(B_HEADS); boonsApply(s); } if (has_(s, B_LOOSE)) later(L_HEAD, s, d, .5f, e.at); [[fallthrough]];
		case E_HALF: case E_LIMB: if (!foe_) break;
			if (e.type != E_LIMB && has_(s, B_ENCORE)) { used(B_ENCORE); A.stamina = 1; B.encore = val(s, B_ENCORE); }
			if (has_(s, B_HARVEST)) { used(B_HARVEST); heal(A, pct(s, B_HARVEST)); fx(P_LEECH, 10, e.at, (A.pos + UP - e.at) * 1.5f, .5f); }
			if (e.type == E_LIMB && has_(s, B_SPLINTER)) { used(B_SPLINTER); burst(s, e.at, 2.1f, pct(s, B_SPLINTER), BU_BONE, d); }
			break;
		case E_SWING: if (A.rush > 1.05f) break;
			if (has_(s, B_GALE) && ++B.cuts % 3 == 0) for (auto &g : gusts) if (g.t <= 0) { used(B_GALE); g = {.75f, (s8)s, A.pos + v3(0, 1.15f, 0), facing(A), 4.4f + 1.5f * B.level[B_GALE], 0}; play(S_WHOOSH_BIG, .9f, .8f); break; }
			if (B.wasHeavy && has_(s, B_DRAGON)) {
				used(B_DRAGON); V3 f = facing(A), from = A.pos + v3(0, 1.2f, 0) + f * .5f; for (int i = 0; i < 5; i++) fx(P_FIRE, 14, from + f * (i * .5f), rot(rotY(rnd2() * .3f), f) * 6.5f, .5f + i * .25f, 1.6f + .3f * i);
				fxLight(from + f * 2, 7, v3(2.2f, 1.1f, .4f), .6f); play(S_IGNITE, 1, .8f);
				around(s, A.pos, 5, [&](Fighter &D, float) { if (aside(A, D.pos) > .35f) return; addStatus(D, ST_BURN, 5, s, 1.8f); bite(s, D, .16f, K_BY_FIRE); stagger(D, .7f); });
			}
			break;
		case E_DODGE:
			if (has_(s, B_SHADOW)) { used(B_SHADOW); zone(Z_FIRE, s, e.at, 1.2f, 2 + .7f * B.level[B_SHADOW], B.level[B_SHADOW]); playAt(S_IGNITE, e.at, .7f); }
			if (has_(s, B_ICESTEP)) { used(B_ICESTEP); zone(Z_ICE, s, e.at, 1.3f, val(s, B_ICESTEP), B.level[B_ICESTEP]); playAt(S_FREEZE, e.at, .5f, 1.2f); }
			if (has_(s, B_DANCER)) { used(B_DANCER); B.dance = 2.2f; } break;
		case E_PERFECT: clap(s); if (has_(s, B_EYE)) used(B_EYE); break;
		case E_KICK: {
			if (foe_ && has_(s, B_HOTHEEL)) { used(B_HOTHEEL); addStatus(fighters[d], ST_BURN, 3 + B.level[B_HOTHEEL], s); }
			if (foe_ && has_(s, B_OPENHAND) && rnd() < pct(s, B_OPENHAND) && disarm(fighters[d], v3(rnd2(), 3, rnd2()), s)) used(B_OPENHAND);
			if (has_(s, B_GUST)) { used(B_GUST); const float r = 2.6f + .8f * B.level[B_GUST]; V3 f = facing(A); fx(P_DUST, 16, A.pos + f * .6f + v3(0, .5f, 0), f * 7, 1.2f, 1.4f); play(S_WHOOSH_BIG, .8f, .6f);
				around(s, A.pos, r, [&](Fighter &D, float k) { if (aside(A, D.pos) > .55f) return; pushBack(D, norm(D.pos - A.pos) * (3.5f + 3 * k)); stagger(D, .6f); bite(s, D, .04f * B.level[B_GUST]); if (B.level[B_GUST] > 1 && k > .3f) knockDown(D, norm(D.pos - A.pos) * 3 + UP, .9f, s); }); }
			if (has_(s, D_CANNON)) { /* the nearest head or limb that lies before him */
				int best = -1; float b0 = 1.5f; V3 from = A.pos + facing(A) * .6f;
				for (int i = 0; i < MAXBODY; i++) { const Body &b = bodies[i]; if (!b.used || !b.dyn || b.owner != OWN_LOOSE || b.hidden || b.fade > 0 || b.bone < HEAD || b.bone > SHIN_R || b.pos.y > 1.2f) continue;
					bool tied = false; for (auto &j : joints) tied |= j.used && (j.a == i || j.b == i); float l = flat(b.pos - from); if (!tied && l < b0) { b0 = l; best = i; } }
				if (best >= 0) { V3 p = bodies[best].pos + v3(0, .3f, 0); Fighter *D = nextTo(s, A.pos + facing(A) * 3, 6, 0); V3 v = D ? aimThrow(p, middle(*D), D->vel, 15, 9.8f) : facing(A) * 13 + UP * 2;
					if (itemThrow(A, bodies[best].bone == HEAD ? W_HEAD : W_LIMB, p, v, 13 * A.mods.thrown, best) >= 0) { used(D_CANNON); play(S_BOOM, .5f, 1.8f); fx(P_SMOKE, 6, p, STILL, .6f); } } }
			break; }
		case E_BASH: case E_SHOVE: if (foe_ && has_(s, B_RAM)) { used(B_RAM); Fighter &D = fighters[d]; bite(s, D, pct(s, B_RAM)); knockDown(D, norm(D.pos - A.pos) * 3 + UP, 1.1f, s); } break;
		case E_THROW: if (!own && has_(s, B_FAN) && e.n == A.kit.off && (e.n == W_KNIFE || e.n == W_HATCHET)) { used(B_FAN); const int n = (int)val(s, B_FAN) - 1; for (int i = 0; i < n; i++) { float a = (i / 2 + 1) * (i & 1 ? -.13f : .13f); itemThrow(A, e.n, e.at, rot(rotY(a), e.dir * e.power), weapons[e.n].fly * A.mods.thrown); } } break;
		case E_THROWN: { if (!foe_) break;
			Fighter &D = fighters[d]; const V3 at = e.at;
			if (has_(s, D_CANNON) && (e.n == W_HEAD || e.n == W_LIMB)) burst(s, at, 1.8f, .22f, BU_BONE);
			if (has_(s, B_LOUD)) { used(B_LOUD); burst(s, at, 1.4f + .3f * B.level[B_LOUD], .12f + .10f * B.level[B_LOUD], BU_FIRE); }
			if (has_(s, D_TEMPEST) && !own) { u32 done = 1u << d; V3 from = middle(D); for (int i = 0; i < 3; i++) { Fighter *N = nextTo(s, from, 4.5f, done); if (!N) break; used(D_TEMPEST); done |= 1u << N->id; V3 to = middle(*N), dir = norm(to - from); for (int k = 0; k < 4; k++) fx(P_SLASH, 1, lerp(from, to, k / 4.f), dir * 9, 0, 1.4f); static const u8 where[4] = {CHEST, UARM_L, UARM_R, HEAD}; cutAt(s, *N, where[rand() & 3], e.power * .7f, dir, norm(v3(rnd2() * .5f, 1, rnd2() * .5f))); from = to; } playAt(S_WHOOSH_BIG, at, 1, 1.2f); }
			break; }
		case E_RETURN: if (has_(s, B_SENDER)) used(B_SENDER); break;
		case E_STATUS: if (!foe_) break;
			if (e.n == ST_SLOW && has_(s, D_REDICE)) addStatus(fighters[d], ST_BLEED, 5, s, 1.5f);
			if (has_(s, D_STEAM) && ((e.n == ST_BURN && ice[d]) || (e.n == ST_SLOW && fire[d]))) { used(D_STEAM); burst(s, middle(fighters[d]), 2.4f, .30f, BU_STEAM); }
			break;
		default: break;
		}
	}
	if (player(d) && s >= 0 && s < MAXF && hostile(fighters[s], fighters[d])) {
		Fighter &A = fighters[s];
		switch (e.type) {
		case E_PARRY: parryNear(d, A.pos); clap(d); break;
		case E_BLOCK: case E_SHIELD: if (A.state != ALIVE || e.power < 2) break;
			if (has_(d, B_THORNS)) { used(B_THORNS); bite(d, A, .10f * pct(d, B_THORNS)); }
			if (has_(d, D_STORMWALL)) { used(D_STORMWALL); zap(d, e.at, A, .16f, .8f); } break;
		default: break;
		}
	}
}

/* ------------------------------------------------------------------ one frame */
static void zonesStep(float dt) {
	for (auto &z : zones) {
		if (!z.kind) continue;
		if ((z.t -= dt) <= 0) { if (z.kind == Z_FIRE && z.level > 1) burst(z.by, z.p + UP, 1.8f, .15f, BU_FIRE); z.kind = Z_NONE; continue; }
		const float a = rnd() * 6.283f, r = z.r * sqrtf(rnd()); const V3 p = z.p + v3(sinf(a) * r, .05f, cosf(a) * r);
		if (z.kind == Z_FIRE) { fxStream(P_EMBER, 12, dt, p, UP * .8f, .3f); around(z.by, z.p, z.r, [&](Fighter &D, float) { if (D.status[ST_BURN] < 1) addStatus(D, ST_BURN, 2.5f, z.by, 1.3f); }); }
		if (z.kind == Z_ICE) { fxStream(P_FROST, 10, dt, p, UP * .1f, .2f, 1.4f); around(z.by, z.p, z.r, [&](Fighter &D, float) { if (D.status[ST_SLOW] < .6f) addStatus(D, ST_SLOW, 1.6f, z.by); }); }
		if (z.kind == Z_HOLY) { fxStream(P_HOLY, 14, dt, p, UP * .7f, .1f, .9f); for (int s = 0; s < 2; s++) if (player(s) && fighters[s].state == ALIVE && flat(fighters[s].pos - z.p) < z.r) heal(fighters[s], (.012f + .008f * z.level) * dt); }
	}
	for (auto &g : gusts) {
		if (g.t <= 0) continue;
		g.t -= dt; g.p += g.dir * (9.5f * dt); V3 side = cross(g.dir, UP); for (int i = -2; i <= 2; i++) { V3 p = g.p + side * (i * .28f) - g.dir * (abs(i) * .14f); fxStream(P_DUST, 26, dt, v3(p.x, .1f, p.z), g.dir * 3 + UP * .4f, .4f, .9f); }
		for (auto &D : fighters) if (D.state == ALIVE && !(g.hit >> D.id & 1) && hostile(fighters[g.by], D) && flat(D.pos - g.p) < .85f) {
			g.hit |= 1 << D.id; static const u8 where[6] = {CHEST, CHEST, UARM_L, UARM_R, HEAD, PELVIS}; pushBack(D, g.dir * 3); cutAt(g.by, D, D.fallen > 0 ? CHEST : where[rand() % 6], g.power, g.dir, norm(UP + side * rnd2() * .3f)); fx(P_SLASH, 2, middle(D), side * 6, .6f, 1.6f);
		}
	}
	for (auto &h : shades) if (h.t > 0) h.t -= dt;
}
static void latersStep(float dt) {
	for (auto &l : laters) {
		if (!l.what || (l.t -= dt) > 0) continue;
		const int what = l.what, s = l.by; l.what = L_NONE; if (!player(s)) continue;
		switch (what) {
		case L_MIRROR: { Fighter &D = fighters[l.whom]; if (D.state != ALIVE) break;
			used(D_MIRROR); for (auto &h : shades) if (h.t <= 0) { h = {.3f, (s8)s, middle(D), l.dir}; break; }
			V3 p = middle(D); fx(P_SLASH, 2, p - l.dir * .5f, l.dir * 10, .3f, 2.2f); fx(P_HOLY, 8, p, l.dir, .6f); playAt(S_WHOOSH_FAST, p, .8f, 1.3f); cutAt(s, D, l.bone, l.power, l.dir, l.n); break; }
		case L_HEAD: { V3 at = l.at; float best = 3.5f; for (auto &b : bodies) if (b.used && b.owner == OWN_LOOSE && b.bone == HEAD && b.fade <= 0) { float d = len(b.pos - l.at); if (d < best) { best = d; at = b.pos; } }
			used(B_LOOSE); at.y = fmaxf(at.y, .3f); burst(s, at, 1.8f + .4f * bags[s].level[B_LOOSE], .16f + .12f * bags[s].level[B_LOOSE], BU_FIRE); fx(P_MIST, 14, at, UP, 1.4f, 1.6f); break; }
		case L_RAISE: if (befriend(s, *l.type, "Your dead", true, l.at, true)) used(B_RAISE); else bags[s].kills--; break;    /* no room: the next one */
		}
	}
}
static void playerStep(int s, float dt) {
	Fighter &A = fighters[s]; Bag &B = bags[s]; const float hz = dt; auto down = [&](float &t) { if (t > 0) t = fmaxf(0, t - hz); };
	down(B.streakT); down(B.dance); down(B.encore); down(B.cry); down(B.angel); down(B.mirrorRest); if (B.streakT <= 0) B.streak = 0;
	if (A.state != ALIVE) return;
	const float go = flat(A.pos - B.was); if (go < 1) B.walked += go; B.was = A.pos; B.wasHeavy = A.charged;
	if (has_(s, B_STATIC) && B.walked > 7) fxStream(P_BOLT, 12, dt, A.pos + v3(rnd2() * .3f, rnd() * 1.6f, rnd2() * .3f), STILL, .6f);
	/* the angel looks for wounds that came at once, not for slow ones */
	if (has_(s, B_ANGEL)) { if (B.angel <= 0 && A.blood < B.angelBlood - .02f) { used(B_ANGEL); A.blood = B.angelBlood; A.safe = fmaxf(A.safe, .7f); B.angel = val(s, B_ANGEL); say(A, "YOUR ANGEL", SAY_GOOD); fx(P_HOLY, 40, middle(A), UP, 1.4f, 1.4f); ring(A.pos, 1.6f, {255, 236, 170, 255}); play(S_HEAL, 1); around(s, A.pos, 2, [&](Fighter &D, float) { pushBack(D, norm(D.pos - A.pos) * 4); stagger(D, .8f); }); } }
	B.angelBlood = A.blood;
	if (has_(s, B_WARCRY) && A.blood < .4f && B.cry <= 0 && nearestEnemy(A, 3.5f) >= 0) { used(B_WARCRY); B.cry = val(s, B_WARCRY); say(A, "WAR CRY", SAY_GOOD); burst(s, A.pos + UP, 4, .08f, BU_AIR); play(S_HORN, .8f, 1.2f); heal(A, .06f); jolt(A, 1); }
	const bool foes_ = nearestEnemy(A, 9) >= 0;
	if (has_(s, B_WINTER) && foes_ && (B.winter += dt) > val(s, B_WINTER)) { used(B_WINTER); B.winter = 0; around(s, A.pos, 5, [&](Fighter &D, float) { addStatus(D, ST_SLOW, 3, s); }); ring(A.pos, 4, {170, 224, 255, 255}); fx(P_FROST, 40, A.pos + v3(0, .7f, 0), STILL, 4, 1.8f); play(S_FREEZE, 1, .8f); }
	if (has_(s, B_STORM) && foes_ && (B.storm += dt) > val(s, B_STORM)) {
		int n = -1, k = 0; for (auto &D : fighters) if (D.state == ALIVE && hostile(A, D) && flat(D.pos - A.pos) < 9 && rand() % ++k == 0) n = D.id;
		if (n >= 0) { used(B_STORM); B.storm = 0; Fighter &D = fighters[n]; V3 p = middle(D); zap(s, p + v3(rnd2() * .6f, 6, rnd2() * .6f), D, .30f, .8f); burst(s, p, 1.3f, .08f, BU_AIR, n); playAt(S_THUNDER, p, 1); }
	}
	if (has_(s, D_HOLYFIRE)) { int n = 0; for (auto &D : fighters) n += D.state == ALIVE && hostile(A, D) && D.status[ST_BURN] > 0; if (n) { used(D_HOLYFIRE); heal(A, .010f * fminf(n, 3) * dt); } }
	if (has_(s, C_HUNGER) && A.blood > .12f && foes_) A.blood -= .008f * dt;
}
void boonsStep(float dt) {
	const u32 end = eventN; while (seen != end) { const Event *e = eventNext(seen); if (!e) break; Event c = *e; one(c, seen - 1 >= ownFrom && seen - 1 < ownTo); if (seen > end) break; }
	const float w = dt * game.slow; if (game.state == R_FIGHT) {
		for (int s = 0; s < 2; s++) if (player(s)) playerStep(s, w);
		beat += w; if (beat > .5f) { /* twice a second is often enough for these */
			beat -= .5f;
			for (int s = 0; s < 2; s++) if (player(s)) {
				if (has_(s, B_VEINS)) for (auto &D : fighters) if (D.state == ALIVE && hostile(fighters[s], D) && D.status[ST_BLEED] > 0) { used(B_VEINS); bite(s, D, statusKinds[ST_BLEED].drain * D.dose[ST_BLEED] * (.5f + .5f * bags[s].level[B_VEINS]), K_BY_BLOOD); }
				if (has_(s, B_WILDFIRE)) { Fighter *from = NULL; for (auto &D : fighters) if (D.state == ALIVE && hostile(fighters[s], D) && D.status[ST_BURN] > .4f) from = &D;
					if (from) around(s, from->pos, 1.5f + .7f * bags[s].level[B_WILDFIRE], [&](Fighter &D, float) { if (D.status[ST_BURN] <= 0) { used(B_WILDFIRE); addStatus(D, ST_BURN, 3 + bags[s].level[B_WILDFIRE], s); } }, from->id); }
			}
		}
		zonesStep(w); latersStep(w);
	}
	for (int s = 0; s < 2; s++) if (player(s) && fighters[s].state == ALIVE) moment(s, w);
	for (int i = 0; i < MAXF; i++) { ice[i] = fighters[i].status[ST_SLOW] > 0; fire[i] = fighters[i].status[ST_BURN] > 0; }
	ownFrom = end; ownTo = eventN;
}
