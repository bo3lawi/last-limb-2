/* The weapons: what they can do, and a plain picture of them for as long as there is no model. */
#include "weapons.h"
#include "vec.h"
/* the models (engine); false: there is none, and the plain picture below is drawn */
__attribute__((weak)) bool dressWeapon(int, const Xf &, float, int) { return false; }
__attribute__((weak)) bool dressChain(V3, V3, float) { return false; }

/* The longsword is the measure for everything else: all its factors are 1. */
const Weapon weapons[W_ALL] = {
	{"Longsword", 130, .15f, .97f, 1, 1, 0,             K_EDGE, false, false, false,  1, 1, 0, 1,            1, 1, .27f, 0,           1, 1.78f, 1.22f, 1.22f,     1, 1, 1, .18f,           {6, 8, 5, 7, 7}, "Good at everything. Lead with the edge.", 0,
		"longsword", 1.4f, 1, 8, 0, WF_STICK},
	{"Great axe", 19, .70f, .97f, 1.7f, 2.0f, .16f,     K_EDGE, true, true, false,    .45f, .9f, 0, 1,       1.35f, 1, 0, -.24f,      1, 1.78f, 1.22f, 1.22f,     1, 1.35f, 1.4f, 0,       {6, 2, 10, 4, 2}, "Slow, but one clean swing takes a limb.", 160,
		"axe", 3, 1.5f, 11, 0, WF_STICK | WF_THROUGH},
	{"Mace", 30, .48f, .76f, 1.4f, 1.5f, .04f,         K_BLUNT, true, false, false,  .55f, .4f, 0, 1,       1.9f, 1.2f, .27f, 0,     1, 1.66f, 1.08f, 1.08f,     1, 1.2f, 1.2f, 0,        {4, 4, 7, 5, 4}, "Breaks bones, even under steel. Cuts nothing.", 80,
		"mace", 2.2f, 2, 8, 0, WF_KNOCK},
	{"Spear", 34, .80f, 1.55f, .5f, 1.3f, 0,            K_POINT, true, true, false,   .75f, .75f, .35f, 1.4f, .7f, 1, 0, .30f,         1, 2.60f, 1.80f, 2.32f,     1.15f, 1.2f, 2.0f, .85f,     {10, 4, 6, 5, 5}, "Push the point in. When they are close, shove.", 120,
		"spear", 2, 1, 13, 0, WF_STICK},
	{"Dagger", 130, .06f, .43f, .75f, .75f, 0,          K_POINT, false, false, false, 1, 1.0f, .85f, 1.6f,    .5f, 2.2f, .17f, 0,      .78f, 1.62f, .92f, .92f,    .75f, .75f, .6f, .55f,   {1, 10, 5, 2, 9}, "Get close and stab. Finds gaps in armour.", 40,
		"dagger", .5f, .7f, 6, 0, WF_STICK | WF_BLEED},
	{"Two swords", 130, .15f, .82f, .84f, 1.3f, 0,       K_EDGE, false, false, true,   1, .85f, 0, 1,         .85f, .9f, 0, 0,         1, 1.68f, 1.14f, 1.14f,     1, 1, 1, .12f,           {5, 8, 4, 9, 4}, "Left blade: tilt the Nunchuk to guard, Z to cut.", 240,
		"twin", 1.1f, .8f, 7, 0, WF_STICK},
	/* ---- new in the second game */
	{"Greatsword", 24, .30f, 1.32f, 1.38f, 1.75f, 0,     K_EDGE, true, true, false,    .60f, .9f, 0, 1,       1.4f, .85f, 0, .20f,     1.15f, 2.05f, 1.50f, 1.50f, 1.1f, 1.25f, 1.35f, .10f,  {9, 3, 9, 7, 2}, "Long and wide. One swing goes through a crowd.", 260,
		"greatsword", 3, 1.3f, 10, 0, WF_STICK | WF_THROUGH},
	{"Halberd", 20, 1.05f, 1.60f, 1.25f, 1.9f, .12f,     K_EDGE, true, true, false,    .55f, .95f, .30f, 1.4f, 1.3f, 1, 0, .34f,        1.15f, 2.55f, 1.85f, 2.15f, 1.2f, 1.35f, 1.7f, .35f,  {10, 2, 9, 5, 3}, "An axe on a pole, with a point. Keep them at its end.", 280,
		"halberd", 3.2f, 1.6f, 12, 0, WF_STICK},
	{"War hammer", 17, .68f, .92f, 1.75f, 2.2f, .10f,    K_BLUNT, true, true, false,   .42f, .5f, 0, 1,        2.4f, 1.1f, 0, -.22f,    1, 1.75f, 1.20f, 1.20f,     1.1f, 1.4f, 1.5f, 0,     {6, 1, 10, 4, 1}, "Smashes plate and knocks men over.", 220,
		"warhammer", 4.5f, 3.2f, 11, 0, WF_KNOCK},
	{"Flail", 40, .30f, .48f, 1.85f, 1.5f, 0,            K_BLUNT, true, false, false,  .7f, .2f, 0, 1,         1.7f, 2.0f, .24f, 0,     1, 1.70f, 1.10f, 1.10f,     1.1f, 1.15f, 1.25f, 0,   {5, 4, 8, 1, 4}, "The ball flies its own way, round any shield.", 180,
		"flail", 2.4f, 2, 8, 0, WF_CHAIN | WF_KNOCK},
	{"Rapier", 130, .12f, 1.06f, .52f, .9f, 0,           K_POINT, false, false, false, 1, 1.05f, .55f, 1.7f,   .55f, 1.3f, .17f, 0,     1, 1.95f, 1.38f, 1.62f,     .9f, .9f, .8f, .80f,     {8, 10, 6, 6, 9}, "All point. A straight thrust finds the gaps.", 200,
		"rapier", 1, .5f, 6, 0, WF_STICK},
	{"Scimitar", 130, .12f, .86f, .90f, .85f, .02f,      K_EDGE, false, false, false,  1, .6f, 0, 1,          .9f, 1.05f, .27f, 0,     1, 1.70f, 1.14f, 1.14f,     .9f, .9f, .85f, .05f,    {5, 9, 6, 6, 8}, "Light and keen. Cuts best while you move.", 150,
		"scimitar", 1.1f, .8f, 7, 0, WF_STICK | WF_DANCE},
	{"Falx", 60, .30f, 1.02f, 1.22f, 1.35f, .03f,        K_EDGE, false, true, false,   .9f, .5f, 0, 1,        1.1f, 1.1f, 0, .18f,     1, 1.80f, 1.26f, 1.26f,     1, 1.05f, 1.1f, 0,       {7, 6, 8, 5, 5}, "The hooked edge goes round guards and takes limbs.", 230,
		"falx", 1.7f, 1, 9, 0, WF_STICK | WF_HOOK | WF_LIMBS},
	{"Cleaver", 110, .10f, .50f, 1.30f, 1.0f, .05f,      K_EDGE, false, false, false,  1, .3f, 0, 1,          .9f, 1.7f, .27f, 0,      .85f, 1.50f, .94f, .94f,    .85f, .9f, .8f, 0,       {2, 8, 7, 3, 7}, "Short and thick. What it cuts goes on bleeding.", 70,
		"cleaver", 1.2f, 1.2f, 9, 0, WF_STICK | WF_BLEED | WF_LIMBS},
	{"Club", 60, .30f, .74f, .77f, 1.2f, .03f,           K_BLUNT, false, false, false, .9f, .3f, 0, 1,         1.2f, 1.2f, .27f, 0,     1, 1.62f, 1.05f, 1.05f,     1, 1.1f, 1.1f, 0,        {4, 6, 5, 4, 6}, "A piece of wood. Nobody laughs twice.", 20,
		"club", 1.5f, 1.2f, 6, 0, WF_KNOCK},
	{"Torch", 90, .30f, .58f, .60f, .9f, .03f,           K_BLUNT, false, false, false, 1, .5f, 0, 1,          .7f, 1.8f, .27f, 0,      .9f, 1.55f, .98f, .98f,     .85f, .95f, .9f, .1f,    {3, 8, 2, 2, 8}, "Weak blows, but what it touches burns.", 90,
		"torch", 1, .6f, 4, FX_FIRE, 0},
	{"Scythe", 22, .95f, 1.32f, 1.35f, 1.8f, .10f,       K_EDGE, true, true, false,    .55f, .3f, 0, 1,       1.1f, 1.4f, 0, .32f,     1.1f, 2.10f, 1.52f, 1.52f,  1.15f, 1.3f, 1.4f, 0,    {8, 3, 9, 3, 3}, "Reaps legs. Swing low and wide.", 210,
		"scythe", 2.6f, 1, 9, 0, WF_LEGS | WF_THROUGH | WF_HOOK},
	/* ---- not for the choosing screen */
	{"Bow", 60, .0f, .55f, .30f, .8f, 0,                 K_BLUNT, false, true, false,  1, .2f, 0, 1,          .4f, 2.5f, 0, .0f,       .9f, 7.0f, 6.0f, 9.0f,      1, 1, 1, 0,              {10, 5, 5, 0, 7}, "Arrows. Only for those who shoot from afar.", 0,
		"bow", .9f, .5f, 2, 0, 0},
	{"Fists", 130, -.05f, .09f, .52f, .55f, .02f,        K_BLUNT, false, false, false, 1, .6f, 0, 1.8f,        .5f, 3, .27f, 0,         .72f, 1.25f, .82f, .82f,    .7f, .8f, .6f, .6f,      {0, 10, 1, 0, 10}, "Better than nothing.", 0,
		"", 0, .3f, 0, 0, WF_LOOSE},
	{"Limb", 70, .10f, .52f, .75f, 1, .03f,              K_BLUNT, false, false, false, .9f, .3f, 0, 1,        .8f, 2, .27f, 0,         .9f, 1.5f, .95f, .95f,      1, 1, 1, 0,              {3, 6, 3, 1, 7}, "Somebody will miss it.", 0,
		"", 3, .6f, 5, 0, WF_LOOSE},
	{"Head", 90, -.05f, .16f, .60f, 1, .08f,             K_BLUNT, false, false, false, 1, .3f, 0, 1,          .7f, 3, .27f, 0,         .8f, 1.3f, .86f, .86f,      1, 1, 1, 0,              {0, 8, 2, 0, 7}, "It still looks surprised.", 0,
		"", 4, .6f, 6, 0, WF_LOOSE},
	{"Rock", 90, -.03f, .12f, .85f, 1, .06f,             K_BLUNT, false, false, false, 1, .3f, 0, 1,          .8f, 3, .27f, 0,         .8f, 1.3f, .84f, .84f,      1, 1, 1, 0,              {0, 8, 3, 0, 7}, "Throw it.", 0,
		"rock", 2, 1.3f, 7, 0, WF_LOOSE},
	{"Bottle", 120, .02f, .22f, .55f, .8f, .03f,         K_BLUNT, false, false, false, 1, .3f, 0, 1,          .5f, 3, .27f, 0,         .8f, 1.35f, .88f, .88f,     1, 1, 1, 0,              {1, 9, 2, 0, 8}, "Breaks on the first head.", 0,
		"bottle", .6f, .3f, 5, 0, WF_LOOSE},
	{"Bomb", 90, -.03f, .12f, .60f, 1, .06f,             K_BLUNT, false, false, false, 1, .3f, 0, 1,          .6f, 3, .27f, 0,         .8f, 1.3f, .84f, .84f,      1, 1, 1, 0,              {0, 8, 3, 0, 7}, "Do not hold it for long.", 0,
		"bomb", 1.5f, 1, 3, FX_FIRE, WF_LOOSE},
	{"Throwing knife", 130, .02f, .24f, .50f, .5f, 0,    K_POINT, false, false, false, 1, .7f, .5f, 1.6f,     .3f, 3, .27f, 0,         .75f, 1.4f, .84f, .84f,     .7f, .7f, .6f, .6f,      {0, 10, 2, 1, 10}, "Z throws it.", 0,
		"knife", .3f, .4f, 6, 0, WF_STICK},
	{"Throwing axe", 100, .22f, .42f, .85f, .8f, .08f,   K_EDGE, false, false, false,  1, .3f, 0, 1,          .8f, 2, .27f, 0,         .8f, 1.4f, .90f, .90f,      .9f, .9f, .9f, 0,        {1, 8, 5, 1, 8}, "Z throws it.", 0,
		"hatchet", .8f, 1, 9.5f, 0, WF_STICK | WF_LIMBS},
	{"Arrow", 130, .1f, .70f, .3f, .5f, 0,               K_POINT, false, false, false, 1, .4f, .3f, 1.4f,     .2f, 3, .27f, 0,         .8f, 1.4f, .9f, .9f,        .8f, .8f, .7f, 1,        {1, 9, 1, 0, 9}, "", 0,
		"arrow", .1f, .3f, 5, 0, WF_STICK},
	/* ---- thrown in by the stands */
	{"Fish", 60, .08f, .56f, .95f, .9f, .05f,            K_BLUNT, false, false, false, .9f, .3f, 0, 1,        1.3f, 1.6f, .27f, 0,     .9f, 1.5f, .96f, .96f,      1, 1, 1, 0,              {3, 6, 5, 2, 7}, "Fresh this morning. Slaps harder than it looks.", 0,
		"fish", 2.5f, .6f, 7, 0, WF_KNOCK},
#define GOOD_(name, model, heft) {name, 90, -.03f, .10f, .1f, 1, .05f, K_BLUNT, false, false, false, 1, .1f, 0, 1, .1f, 3, .27f, 0, .8f, 1.3f, .84f, .84f, 1, 1, 1, 0, {0, 0, 0, 0, 0}, "", 0, model, heft, .1f, 0, 0, WF_LOOSE | WF_GOOD}
	GOOD_("Bread", "bread", .5f), GOOD_("Apple", "apple", .2f), GOOD_("Roast meat", "meat", 1), GOOD_("Potion", "potion", .5f), GOOD_("Rose", "rose", .1f), GOOD_("Purse", "moneybag", .5f), GOOD_("Tomato", "tomato", .2f),
#undef GOOD_
	/* ---- a boon of the gauntlet: the greatsword, drawn larger (dress.cpp) */
	{"Titan", 30, .30f, 1.70f, 1.55f, 1.35f, .02f,       K_EDGE, true, true, false,    .66f, .9f, 0, 1,       1.8f, .7f, 0, .20f,      1.2f, 2.40f, 1.80f, 1.80f,  1.1f, 1.25f, 1.35f, .10f,  {10, 4, 10, 8, 4}, "As long as a man. Only you can lift it.", 0,
		"greatsword", 3.4f, 1.8f, 14, 0, WF_STICK | WF_THROUGH | WF_KNOCK},
	/* ---- the famous ones */
	{"Ember", 125, .15f, .98f, 1.05f, 1.05f, 0,         K_EDGE, false, false, false,  1, 1, 0, 1,            1, 1, .27f, 0,           1, 1.78f, 1.22f, 1.22f,     1, 1, 1, .18f,           {6, 8, 6, 7, 6}, "Forged for a king who feared the dark. It is never cold.", 0,
		"emberblade", 1.5f, 1, 9, FX_FIRE, WF_STICK},
	{"Winter", 118, .15f, 1.02f, 1.1f, 1.15f, 0,        K_EDGE, false, false, false,  .97f, 1, 0, 1,         1.1f, .95f, .24f, 0,     1, 1.82f, 1.26f, 1.26f,     1, 1.05f, 1.05f, .12f,   {7, 7, 6, 7, 5}, "Found in the ice. Whom it touches slows down.", 0,
		"frostbrand", 1.7f, 1, 9, FX_FROST, WF_STICK},
	{"Kingsword", 135, .15f, 1.06f, 1.25f, .95f, 0,     K_EDGE, false, false, false,  1, 1, .15f, 1,         1.2f, .8f, .27f, 0,      1, 1.86f, 1.30f, 1.30f,     .95f, .95f, .95f, .15f,  {7, 9, 8, 8, 7}, "It knows your arm. Your arm knows it.", 0,
		"kingsword", 1.5f, 1.4f, 10, FX_HOLY, WF_STICK | WF_THROUGH},
	{"Bone saw", 105, .10f, .62f, 1.15f, 1.0f, .04f,    K_EDGE, false, false, false,  1, .3f, 0, 1,          .9f, 1.5f, .24f, 0,      .85f, 1.55f, 1.0f, 1.0f,    .9f, .95f, .85f, 0,      {3, 8, 7, 3, 7}, "From a doctor who never lost a patient. Only parts of him.", 0,
		"bonesaw", 1.2f, 1, 8, 0, WF_STICK | WF_BLEED | WF_LIMBS},
	/* ---- the second rack: one trick each */
	{"Katana", 130, .13f, .98f, 1.0f, .95f, .01f,        K_EDGE, false, true, false,   1, .8f, 0, 1,          .9f, 1.05f, 0, -.13f,    1, 1.80f, 1.24f, 1.24f,     1, .95f, 1.05f, .10f,    {6, 9, 7, 6, 7}, "Hold it still for a moment. The first cut goes through anything.", 240,
		"katana", 1.2f, .9f, 8, 0, WF_STICK | WF_DRAW},
	{"War pick", 58, .58f, .84f, 1.36f, 1.35f, .22f,     K_BLUNT, true, false, false,  .68f, .5f, .5f, 1,     1.3f, 1.3f, .27f, 0,     1, 1.68f, 1.12f, 1.12f,     1, 1.1f, 1.15f, 0,       {5, 5, 6, 4, 5}, "One long steel beak. Opens plate like an egg.", 170,
		"warpick", 1.9f, 6, 9, 0, WF_STICK},
	{"Morning star", 34, .50f, .84f, 1.28f, 1.45f, .06f, K_BLUNT, true, false, false,  .6f, .5f, .1f, 1,      1.6f, 1.2f, .27f, 0,     1, 1.68f, 1.12f, 1.12f,     1, 1.15f, 1.2f, 0,       {5, 4, 8, 4, 4}, "A club that bites. The wounds go on bleeding.", 190,
		"morningstar", 2.1f, 1.8f, 9, 0, WF_KNOCK | WF_BLEED},
	{"Trident", 32, .95f, 1.55f, .60f, 1.35f, .10f,      K_POINT, true, true, false,   .75f, .85f, .3f, 1.5f, .9f, .75f, 0, .30f,      1.15f, 2.60f, 1.80f, 2.32f, 1.15f, 1.2f, 1.9f, .80f, {10, 4, 7, 7, 5}, "Three points find more than one. Its fork catches blades.", 230,
		"trident", 2.3f, 1, 14, 0, WF_STICK | WF_BLEED},
	{"Two sickles", 130, .16f, .52f, .88f, 1.15f, .12f,  K_EDGE, false, false, true,   1, .3f, 0, 1,          .8f, 1.2f, 0, 0,         .85f, 1.52f, .96f, .96f,    .9f, .9f, .85f, 0,       {2, 9, 6, 6, 6}, "They hook behind every guard. Harvest is early this year.", 210,
		"sickle", .8f, .7f, 7, 0, WF_STICK | WF_HOOK | WF_LEGS},
	{"Anchor", 13, .74f, 1.03f, 2.1f, 2.6f, .22f,        K_BLUNT, true, true, false,   .36f, .4f, 0, 1,       3.2f, 1.2f, 0, -.28f,    1.05f, 1.85f, 1.30f, 1.30f, 1.2f, 1.5f, 1.6f, 0,     {7, 1, 10, 3, 1}, "It held a ship. Nobody stays on his feet.", 330,
		"anchor", 7, 3, 13, 0, WF_KNOCK | WF_THROUGH},
	{"Frying pan", 95, .33f, .60f, .86f, .9f, .06f,      K_BLUNT, false, false, false, 1, .3f, 0, 1,          1.2f, .6f, .27f, 0,      .9f, 1.55f, .98f, .98f,     .9f, .95f, .9f, 0,       {3, 8, 4, 9, 8}, "Blocks anything, and rings every bell they have.", 60,
		"pan", 1.6f, 1.1f, 8, 0, WF_KNOCK | WF_DAZE},
	{"Flamberge", 25, .30f, 1.33f, 1.24f, 1.7f, .01f,    K_EDGE, true, true, false,    .62f, .9f, 0, 1,       2.6f, .85f, 0, .20f,     1.15f, 2.05f, 1.50f, 1.50f, 1.1f, 1.22f, 1.3f, .10f,  {9, 3, 9, 7, 3}, "Blocking its waves takes the breath away. So do the wounds.", 340,
		"flamberge", 2.9f, 1.2f, 10, 0, WF_STICK | WF_BLEED},
	{"Thirst", 122, .13f, .92f, .92f, 1.1f, 0,           K_EDGE, false, false, false,  1, 1, 0, 1,            1, 1.1f, .24f, 0,        1, 1.76f, 1.20f, 1.20f,     1, 1, 1, .15f,           {6, 8, 5, 6, 6}, "It drinks with you. What they lose, you get.", 420,
		"thirst", 1.4f, .9f, 8, FX_LEECH, WF_STICK},
	{"Storm hammer", 40, .48f, .70f, 1.32f, 1.6f, .09f,  K_BLUNT, true, false, false,  .62f, .4f, 0, 1,       2, 1.3f, .27f, 0,        1, 1.62f, 1.06f, 1.06f,     1, 1.2f, 1.2f, 0,        {4, 4, 8, 4, 3}, "Throw it. It knows the way back to your hand.", 460,
		"stormhammer", 3.4f, 2.4f, 13, FX_THUNDER, WF_KNOCK | WF_RETURN},
	{"Shield", 90, -.03f, .08f, .6f, 1, .05f,            K_BLUNT, false, false, false, 1, .3f, 0, 1,          .8f, 3, .27f, 0,         .8f, 1.3f, .84f, .84f,      1, 1, 1, 0,              {0, 6, 4, 0, 7}, "It comes off, too.", 0,
		"", 4, 2, 9, 0, WF_LOOSE | WF_KNOCK},
};

static Col mix(Col a, Col b, float t) { return {(u8)lerpf(a.r, b.r, t), (u8)lerpf(a.g, b.g, t), (u8)lerpf(a.b, b.b, t), 255}; }
/* everything that has no careful drawing below: a handle, and a head of boxes */
static void plain(int id, const Xf &x, float blood) {
	const Weapon &W = weapons[id]; const Col red = {170, 20, 26, 255}, wood = {106, 66, 40, 255}, iron = {96, 98, 108, 255}, gold = {214, 164, 72, 255}, steel = mix({206, 212, 224, 255}, red, blood * .6f);
	auto B = [&](float x0, float y0, float z0, float x1, float y1, float z1, Col c) { box(x, v3(x0, y0, -z1), v3(x1, y1, -z0), c); };
	auto bent = [&](float z, float l, float w, float up, float turn, Col c) { box({x.q * rotX(turn), x.p + rot(x.q, v3(0, up, -z))}, v3(-.006f, -w, -l), v3(.006f, w, 0), c); };
	switch (id) {
	case W_GREAT: B(-.015f, -.018f, -.36f, .015f, .018f, .16f, {60, 50, 58, 255}); B(-.018f, -.17f, .15f, .018f, .17f, .18f, gold); B(-.011f, -.034f, .18f, .011f, .034f, 1.20f, steel); B(-.007f, -.02f, 1.20f, .007f, .02f, 1.32f, steel); break;
	case W_HALBERD: B(-.016f, -.018f, -.62f, .016f, .018f, 1.30f, wood); B(-.012f, .02f, 1.10f, .012f, .15f, 1.29f, steel); B(-.010f, -.13f, 1.15f, .010f, -.02f, 1.21f, steel); B(-.010f, -.018f, 1.30f, .010f, .018f, 1.62f, steel); break;
	case W_HAMMER: B(-.017f, -.02f, -.36f, .017f, .02f, .80f, wood); B(-.042f, -.09f, .76f, .042f, .13f, .85f, iron); B(-.012f, -.19f, .785f, .012f, -.09f, .815f, steel); B(-.010f, -.01f, .85f, .010f, .01f, .95f, steel); break;
	case W_FLAIL: B(-.016f, -.018f, -.16f, .016f, .018f, CHAIN_AT, wood); B(-.020f, -.022f, .28f, .020f, .022f, CHAIN_AT, iron); break;
	case W_RAPIER: B(-.012f, -.014f, -.09f, .012f, .014f, .08f, {52, 44, 50, 255}); B(-.045f, -.05f, .08f, .045f, .05f, .105f, gold); B(-.005f, -.010f, .1f, .005f, .010f, 1.06f, steel); break;
	case W_SCIMITAR: B(-.013f, -.016f, -.09f, .013f, .016f, .08f, {52, 44, 50, 255}); B(-.016f, -.07f, .08f, .016f, .07f, .10f, gold); bent(.10f, .32f, .024f, 0, .06f, steel); bent(.40f, .26f, .030f, .018f, -.12f, steel); bent(.64f, .24f, .022f, -.008f, -.32f, steel); break;
	case W_FALX: B(-.015f, -.018f, -.30f, .015f, .018f, .32f, wood); bent(.30f, .36f, .024f, 0, 0, steel); bent(.64f, .24f, .026f, 0, .30f, steel); bent(.84f, .20f, .022f, .07f, .62f, steel); break;
	case W_CLEAVER: B(-.014f, -.018f, -.08f, .014f, .018f, .10f, wood); B(-.007f, -.03f, .10f, .007f, .075f, .50f, steel); break;
	case W_CLUB: B(-.017f, -.017f, -.10f, .017f, .017f, .30f, wood); B(-.030f, -.030f, .28f, .030f, .030f, .52f, wood); B(-.040f, -.040f, .50f, .040f, .040f, .74f, {92, 58, 36, 255}); break;
	case W_TORCH: B(-.015f, -.015f, -.14f, .015f, .015f, .42f, wood); B(-.036f, -.036f, .40f, .036f, .036f, .55f, {60, 36, 28, 255}); B(-.022f, -.022f, .55f, .022f, .022f, .61f, {255, 190, 90, 255}); break;
	case W_SCYTHE: B(-.016f, -.018f, -.60f, .016f, .018f, 1.24f, wood); bent(1.20f, .30f, .026f, 0, 1.25f, steel); bent(1.29f, .30f, .018f, .28f, 1.75f, steel); break;
	case W_BOW: bent(0, .34f, .012f, 0, .25f, wood); bent(.33f, .24f, .009f, .08f, -.25f, wood); box({x.q * rotX(M_PI - .25f), x.p}, v3(-.010f, -.012f, -.34f), v3(.010f, .012f, 0), wood); break;
	case W_KNIFE: B(-.008f, -.010f, -.08f, .008f, .010f, .04f, {52, 44, 50, 255}); B(-.004f, -.014f, .04f, .004f, .014f, .24f, steel); break;
	case W_HATCHET: B(-.011f, -.013f, -.10f, .011f, .013f, .40f, wood); B(-.008f, -.03f, .30f, .008f, .10f, .41f, steel); break;
	case W_ARROW: B(-.004f, -.004f, 0, .004f, .004f, .68f, wood); B(-.008f, -.008f, .66f, .008f, .008f, .73f, steel); B(-.002f, -.022f, 0, .002f, .022f, .10f, {220, 210, 190, 255}); break;
	case W_ROCK: { box(x, v3(-.07f, -.06f, -.08f), v3(.07f, .06f, .08f), {132, 122, 118, 255}); box({x.q * rotY(.7f) * rotX(.5f), x.p}, v3(-.06f, -.06f, -.06f), v3(.06f, .06f, .06f), {146, 134, 128, 255}); break; }
	case W_BOTTLE: B(-.032f, -.032f, .02f, .032f, .032f, .20f, {64, 112, 72, 255}); B(-.012f, -.012f, -.08f, .012f, .012f, .02f, {76, 130, 84, 255}); break;
	case W_BOMB: { box(x, v3(-.065f, -.065f, -.065f), v3(.065f, .065f, .065f), {44, 42, 48, 255}); box({x.q * rotY(.78f) * rotX(.78f), x.p}, v3(-.06f, -.06f, -.06f), v3(.06f, .06f, .06f), {52, 50, 58, 255}); box(x, v3(-.008f, -.008f, -.12f), v3(.008f, .008f, -.05f), {200, 160, 100, 255}); break; }
	default: (void)W; break;
	}
}
void drawWeapon(int id, const Xf &x, float blood) {
	if (dressWeapon(id, x, blood, weapons[id].fx)) return;
	Col red = {170, 20, 26, 255}, wood = {106, 66, 40, 255}, gold = {214, 164, 72, 255};
	auto P = [&](float a, float b, float c) { return x.p + rot(x.q, v3(a, b, c)); };
	auto N = [&](float a, float b, float c) { return rot(x.q, norm(v3(a, b, c))); };
	if (id == W_SWORD || id == W_DUAL) {
		box(x, v3(-.014f, -.017f, -.09f), v3(.014f, .017f, .11f), wood);
		box(x, v3(-.022f, -.026f, .10f), v3(.022f, .026f, .145f), gold);
		box(x, v3(-.018f, -.115f, -.115f), v3(.018f, .115f, -.085f), gold);
		const float k = id == W_DUAL ? .84f : 1, z0 = -.115f, z1 = -.84f * k, z2 = -.98f * k, h0 = .030f, h1 = .022f, t = .0085f;   /* the pair is a little shorter */
		for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) {
			Col c0 = shade(mix({206, 212, 224, 255}, red, blood * .35f), N(s, e * .28f, 0)), c1 = shade(mix({222, 226, 236, 255}, red, blood * .85f), N(s, e * .28f, 0));
			quad4(P(s * t, 0, z0), c0, P(0, e * h0, z0), c0, P(0, e * h1, z1), c1, P(s * t * .8f, 0, z1), c1);
			tri(P(s * t * .8f, 0, z1), P(0, e * h1, z1), P(0, 0, z2), c1);
		}
	} else if (id == W_AXE) {
		box(x, v3(-.017f, -.02f, -.98f), v3(.017f, .02f, .2f), wood);
		box(x, v3(-.026f, -.03f, -.96f), v3(.026f, .03f, -.74f), {96, 98, 108, 255});
		for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) {
			Col c = shade({150, 154, 166, 255}, N(s, 0, 0)), d = shade(mix({226, 230, 238, 255}, red, blood * .8f), N(s, e * .4f, 0));
			V3 a = P(s * .02f, e * .03f, -.79f), b = P(s * .02f, e * .03f, -.91f), a1 = P(s * .013f, e * .13f, -.73f), b1 = P(s * .013f, e * .13f, -.97f), a2 = P(0, e * .185f, -.70f), b2 = P(0, e * .185f, -1.0f), m1 = P(s * .013f, e * .15f, -.85f), m2 = P(0, e * .215f, -.85f);
			quad(a, b, b1, a1, c); tri(a1, b1, m1, c); quad(a1, m1, m2, a2, d); quad(m1, b1, b2, m2, d);
		}
	} else if (id == W_MACE) { /* a ball of iron ribs on a short shaft */
		const Col iron = {150, 154, 166, 255}, dark = {92, 94, 104, 255};
		box(x, v3(-.015f, -.015f, -.60f), v3(.015f, .015f, .13f), wood); box(x, v3(-.021f, -.021f, .11f), v3(.021f, .021f, .15f), gold);
		box(x, v3(-.019f, -.019f, -.56f), v3(.019f, .019f, -.42f), dark); box(x, v3(-.034f, -.034f, -.72f), v3(.034f, .034f, -.55f), dark);
		for (int i = 0; i < 6; i++) {
			float a = i * M_PI / 3, c = cosf(a), s = sinf(a); V3 n = norm(v3(-s, c, 0)) * .009f;
			auto R = [&](float r, float z, int e) { return x.p + rot(x.q, v3(c * r, s * r, z) + n * (float)e); };
			for (int e = -1; e <= 1; e += 2) {
				Col k = shade(iron, N(-s * e, c * e, 0)), k1 = shade(mix(iron, red, blood * .8f), N(-s * e, c * e, 0));
				quad4(R(.02f, -.53f, e), k, R(.085f, -.60f, e), k1, R(.085f, -.68f, e), k1, R(.02f, -.75f, e), k);
			}
			Col k = shade(mix({222, 226, 236, 255}, red, blood), N(c, s, 0));
			quad(R(.085f, -.60f, -1), R(.085f, -.60f, 1), R(.085f, -.68f, 1), R(.085f, -.68f, -1), k);
			quad(R(.085f, -.60f, -1), R(.085f, -.60f, 1), R(.02f, -.53f, 1), R(.02f, -.53f, -1), k); quad(R(.085f, -.68f, -1), R(.085f, -.68f, 1), R(.02f, -.75f, 1), R(.02f, -.75f, -1), k);
		}
		tri(P(-.03f, 0, -.72f), P(.03f, 0, -.72f), P(0, 0, -.80f), shade(iron, N(0, 1, 0))); tri(P(0, -.03f, -.72f), P(0, .03f, -.72f), P(0, 0, -.80f), shade(iron, N(1, 0, 0)));
	} else if (id == W_SPEAR) {
		box(x, v3(-.015f, -.015f, -1.26f), v3(.015f, .015f, .52f), wood); box(x, v3(-.019f, -.019f, .50f), v3(.019f, .019f, .56f), {96, 98, 108, 255});
		box(x, v3(-.021f, -.021f, -1.27f), v3(.021f, .021f, -1.15f), {96, 98, 108, 255}); box(x, v3(-.02f, -.02f, -1.12f), v3(.02f, .02f, -1.08f), {176, 40, 44, 255});
		for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) {
			Col a = shade(mix({206, 212, 224, 255}, red, blood * .4f), N(s, e * .3f, 0)), b = shade(mix({226, 230, 238, 255}, red, blood * .9f), N(s, e * .3f, 0));
			tri(P(s * .012f, 0, -1.25f), P(0, e * .045f, -1.33f), P(s * .010f, 0, -1.36f), a); tri(P(s * .010f, 0, -1.36f), P(0, e * .045f, -1.33f), P(0, 0, -1.56f), b);
		}
	} else if (id == W_DAGGER) {
		box(x, v3(-.013f, -.016f, -.06f), v3(.013f, .016f, .07f), {70, 40, 44, 255}); box(x, v3(-.019f, -.022f, .065f), v3(.019f, .022f, .095f), gold);
		box(x, v3(-.015f, -.065f, -.085f), v3(.015f, .065f, -.062f), gold);
		for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) {
			Col a = shade(mix({206, 212, 224, 255}, red, blood * .4f), N(s, e * .28f, 0)), b = shade(mix({226, 230, 238, 255}, red, blood * .9f), N(s, e * .28f, 0));
			quad4(P(s * .008f, 0, -.085f), a, P(0, e * .025f, -.085f), a, P(0, e * .018f, -.28f), b, P(s * .006f, 0, -.28f), b); tri(P(s * .006f, 0, -.28f), P(0, e * .018f, -.28f), P(0, 0, -.43f), b);
		}
	} else plain(id, x, blood);
}
void drawChain(V3 from, V3 ball, float blood) {
	if (dressChain(from, ball, blood)) return;
	V3 d = ball - from; float l = len(d); Q q = qfromto(v3(0, 0, -1), d); const Col iron = {120, 122, 134, 255};
	for (int i = 0; i < 6; i++) box({q * rotZ(i & 1 ? M_PI / 2 : 0), from + d * ((i + .5f) / 6)}, v3(-.012f, -.005f, -l / 14), v3(.012f, .005f, l / 14), iron);
	Col c = mix({140, 144, 156, 255}, {170, 20, 26, 255}, blood * .7f); const float r = BALL * .72f;
	box({q, ball}, v3(-r, -r, -r), v3(r, r, r), c); box({q * rotZ(M_PI / 4) * rotX(M_PI / 4), ball}, v3(-r, -r, -r), v3(r, r, r), c);
	for (int i = 0; i < 6; i++) { V3 n = i < 2 ? v3(i ? 1 : -1, 0, 0) : i < 4 ? v3(0, i & 1 ? 1 : -1, 0) : v3(0, 0, i & 1 ? 1 : -1); box({q * qfromto(v3(0, 0, -1), n), ball}, v3(-.010f, -.010f, -BALL * 1.5f), v3(.010f, .010f, 0), {206, 210, 222, 255}); }
}
void drawShield(const Xf &x, float r) {
	int n = 9;
	V3 f = rot(x.q, v3(0, 0, -1));
	for (int i = 0; i < n; i++) {
		float a = i * 2 * M_PI / n, b = (i + 1) * 2 * M_PI / n;
		V3 A = x.p + rot(x.q, v3(sinf(a) * r, cosf(a) * r, 0)), B = x.p + rot(x.q, v3(sinf(b) * r, cosf(b) * r, 0)), C = x.p + f * .05f;
		tri(A, B, C, shade(i & 1 ? Col{176, 40, 44, 255} : Col{226, 206, 172, 255}, norm(cross(B - A, C - A)) * (dot(cross(B - A, C - A), f) > 0 ? 1.f : -1.f)));
		tri(A - f * .012f, B - f * .012f, x.p - f * .012f, shade({110, 72, 46, 255}, -f));
	}
}
