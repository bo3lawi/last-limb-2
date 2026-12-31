/* The Road to the Crown: all fights and every word that is told. */
#include "road.h"
#include "armoury.h"
#include "bosses.h"
#include "dress.h"
#include "style.h"
#include <stdio.h>

const Region regions[REGIONS] = {
	{"Lower Turnip", "Home. It smells of turnips", 176, 366}, {"The Crooked Wood", "Nobody goes in with full pockets", 322, 236}, {"Saint Nobody's", "Buried here: everybody", 452, 392}, {"The Cold Shoulder", "Snow, and people who like it", 566, 168},
	{"The Long Bridge", "Two hundred steps, no rail", 672, 318}, {"Crownsgate", "The city. Mind the gutters", 824, 398}, {"The Castle", "He is expecting you", 890, 148}};

/* the red line of the map from each place to the next, for the marker (from ui/map.txt) */
const u16 way[REGIONS - 1][WAY][2] = {
	{{176, 366}, {188, 357}, {201, 348}, {214, 338}, {225, 325}, {235, 312}, {246, 300}, {256, 290}, {268, 281}, {280, 272}, {293, 260}, {307, 248}, {322, 236}, {322, 236}, {322, 236}, {322, 236}},
	{{322, 236}, {337, 243}, {353, 251}, {366, 262}, {371, 277}, {372, 295}, {376, 312}, {383, 326}, {392, 339}, {404, 352}, {418, 365}, {435, 378}, {452, 392}, {452, 392}, {452, 392}, {452, 392}},
	{{452, 392}, {469, 384}, {487, 377}, {500, 366}, {502, 346}, {498, 323}, {498, 300}, {502, 279}, {510, 260}, {520, 240}, {533, 216}, {549, 192}, {566, 168}, {566, 168}, {566, 168}, {566, 168}},
	{{566, 168}, {579, 182}, {592, 197}, {602, 214}, {605, 232}, {604, 252}, {606, 270}, {611, 284}, {618, 296}, {628, 306}, {641, 311}, {656, 314}, {672, 318}, {672, 318}, {672, 318}, {672, 318}},
	{{672, 318}, {687, 319}, {702, 320}, {716, 326}, {724, 339}, {730, 356}, {738, 372}, {749, 383}, {762, 392}, {776, 398}, {791, 399}, {807, 398}, {824, 398}, {824, 398}, {824, 398}, {824, 398}},
	{{824, 398}, {844, 390}, {864, 383}, {880, 372}, {888, 353}, {892, 330}, {892, 308}, {883, 287}, {870, 267}, {862, 248}, {862, 229}, {866, 212}, {872, 196}, {877, 179}, {883, 163}, {890, 148}},
};

const Portrait speakers[SPEAKERS] = {
	{"", NULL, NULL, NULL, NULL, 0, 0, 0, 0},
	{"Old Gristle", "7", NULL, "3", NULL, 0xE0B090, 0xD8D4CC, 0x6A5A48, 0x8A2020},
	{"Nan Stitch", "5", "5", NULL, NULL, 0xECC8A8, 0xB8B4B0, 0x5A6A7A, 0xC8B080},
	{"The Headsman", "2", NULL, "2", "executioner", 0xC09070, 0x302420, 0x302828, 0x701818},
	{"The Twins", "6", "4", NULL, NULL, 0xE8D0C0, 0xC03828, 0x301830, 0xC0A040},
	{"The Bone King", "skull", NULL, NULL, "crown", 0xD8CCB0, 0, 0x403848, 0x806028},
	{"Morcant", "3", NULL, NULL, "greathelm", 0xE0B090, 0x202020, 0x181820, 0x601010},
	{"The Jester", "4", NULL, NULL, "jester", 0xF0E0D0, 0x202020, 0x902060, 0xE0C030},
	{"The Mad King", "2", "3", "3", "crown", 0xF0D0B8, 0xE0D8C8, 0x801828, 0xE0B040},
	{"The Cold Count", "1", "4", "1", NULL, 0xD0D8E8, 0xE8F0FF, 0x406890, 0xE0F0FF},
	{"Berta", "5", "5", NULL, NULL, 0xF0C8A4, 0xA84A24, 0x3C5C8C, 0xD0B060},
	{"The Smith", "4", NULL, "2", NULL, 0x8A5C44, 0x241C1C, 0x5A3A28, 0xA06030},
	{"A neighbour", "1", "1", NULL, NULL, 0xECC09C, 0x8A5A30, 0x6A7A4A, 0xA08050},
	{"The priest", "7", NULL, NULL, NULL, 0xF0D0B8, 0xD8D4CC, 0x282430, 0xE8E0D0},
	{"A bandit", "3", "4", "1", NULL, 0xC89070, 0x302420, 0x4A3A2A, 0x7A3020},
	{"A soldier", "2", NULL, "2", "kettle", 0xE0B090, 0x604028, 0x8A2A28, 0xC8A050},
};

const Tale prologue[] = {
	{NOBODY_, "Twenty years ago King Osric lost his right arm. He never said how. He only made a law."},
	{NOBODY_, "The Limb Tax: every house gives one arm. The king tries them all on. So far none has fitted."},
	{NOBODY_, "On Tuesday the Headsman came to Lower Turnip and took yours."},
	{GRISTLE, "Stop screaming. I had a spare in a barrel of brandy. It fits, near enough."},
	{GRISTLE, "Look, it twitches when it sees a sword. Whose it was? Nobody's. Hold still, I am sewing."},
};
const int prologueN = sizeof prologue / sizeof *prologue;
const Tale epilogue[] = {
	{NOBODY_, "The king is dead. The crown rolls through the hall and stops at your feet, as if it had been called."},
	{NOBODY_, "Your right hand picks it up. You had not asked it to."},
	{GRISTLE, "It was his, yes. I cut it off myself. Twenty years I have waited to see what it would do in better company."},
	{NOBODY_, "You go home to your turnips. They are the best in the land now, by royal order."},
	{GRISTLE, "It signs papers in your sleep. I would let it. It has good ideas."},
};
const int epilogueN = sizeof epilogue / sizeof *epilogue;

const char *const lostWords[] = {"I can sew that. I can sew most of that.", "You fought like a turnip. No offence to the turnips.", "Do not cry. You are salting the wound.", "Was that a plan, or did you just fall over?", "Keep the arm. It is the only part of you that can fence.",
	"Dead men learn nothing. Lucky for you that I am good.", "He told you what he was going to do. With his whole body. Watch the body.", "Step aside. Aside! Not into it.", "I found your ear. The other one is still thinking about it.", "Next time bring your feet, too. They were standing there the whole time."};
const int lostN = sizeof lostWords / sizeof *lostWords;

#define NONE {-1, 0}
const Stage road[] = {
	/* ------------------------------------------------ Lower Turnip */
	{"Two neighbours", "They want your arm for the tax", "yard", 0, KIND_WAVES, 0, {"village1", "village2"}, -1, 0.7f, 25, AIM_LIMBS_ON, 0, 30, NONE,
		{{NOBODY_, "The village owes the king eleven arms. The neighbours have counted yours."}, {GRISTLE, "Lead with the edge, not with your mouth open. And block when they swing."}},
		{{GRISTLE, "Both of them. Well. The arm did most of it."}}},
	{"Closing time", "Bare hands, many bottles", "pit", 0, KIND_WAVES, ROAD_UNARMED, {"village1", "tavern"}, -1, 0.65f, 50, AIM_THROW, 2, 40, {SL_OFF, 1},
		{{NOBODY_, "No swords in the tavern. That is the only rule, and it is Friday."}, {GRISTLE, "Pick something up. Throw it. Repeat. That is all I know about taverns."}},
		{{NOBODY_, "The landlord thanks you and gives you the empty bottles."}, {GRISTLE, "Empty. That tells you what he thinks of us."}}},
	{"After church", "Forks, stones and opinions", "pit", 0, KIND_WAVES, 0, {"village2", "village3"}, -1, .85f, 50, AIM_TAKE, 4, 50, NONE,
		{{NOBODY_, "The priest has spoken against extra arms. He spoke for a long time. They are in a mood."}, {GRISTLE, "Do not stand in the middle. The middle is where the dead people are."}},
		{{NOBODY_, "The village has paid its tax. More than it owed."}}},
	{"The turnip war", "Everybody, over a cart of turnips", "yard", 0, KIND_WAVES, ROAD_SIDE, {"mob", "bertram"}, -1, .85f, 85, AIM_KILLS, 10, 60, {SL_HELM, HELM_PUMPKIN},
		{{NOBODY_, "Upper Turnip says that Lower Turnip stole a cart. Lower Turnip says: which cart?"}, {GRISTLE, "Four hundred years of war, and nobody has ever eaten one of the things."}},
		{{NOBODY_, "Peace. They crown you with what they have."}, {GRISTLE, "Orange suits you."}}},
	{"The Headsman", "He came for the arm. He will come again", "pit", 0, KIND_BOSS, 0, {}, BOSS_HEADSMAN, 0.32f, 100, AIM_BLOOD, 50, 120, {SL_HELM, HELM_EXECUTIONER},
		{{HEADSMAN_, "One arm from every house. You have two again. That is a problem for my book."}, {GRISTLE, "That axe weighs more than you. When it sticks in the ground, he is just a big man who bends down."}},
		{{NOBODY_, "In his book your name is crossed out. Below it stands: BRING ME THAT ARM. THE KING."}, {GRISTLE, "Hm? Oh, that. That can be anybody's arm."}}},
	/* ------------------------------------------------ The Crooked Wood */
	{"Toll road", "Your purse, please", "forest", 1, KIND_WAVES, 0, {"bandits1", "ambush"}, -1, .9f, 40, AIM_PARRY, 3, 60, NONE,
		{{NOBODY_, "The road to the castle goes through the wood. So does everybody who was thrown out of the village."}, {GRISTLE, "Meet his blade with yours, quick and short. He will stand there like a door. Then go through the door."}},
		{{GRISTLE, "They had forty purses and not one arm between them. Tax collectors, too, in their way."}}},
	{"The doctor's cart", "Keep Nan Stitch alive", "forest", 1, KIND_PROTECT, 0, {"bandits1", "bandits2"}, -1, .85f, 45, AIM_FRIEND, 60, 70, {SL_ARMS, 1},
		{{NAN_, "I sell bandages. They want to steal the bandages. They will need the bandages."}, {GRISTLE, "Nan and I were married once. Keep her alive, or she will haunt me."}},
		{{NAN_, "Good work. This is for your arms. The left one looks jealous."}}},
	{"Fire in the camp", "Send the bombs back", "forest", 1, KIND_WAVES, 0, {"bandits3", "bandits4"}, -1, .95f, 65, AIM_DEFLECT, 1, 80, {SL_OFF, 3},
		{{NOBODY_, "They sell arms here. Not weapons. Arms. By the dozen, with a discount for the crown."}, {GRISTLE, "If somebody throws a bomb at you, hit it. Trust me. Or do not, but hit it."}},
		{{NOBODY_, "In the last tent is a price list. Your arm is at the top. It has no price, only the word ANY."}}},
	{"Thieves' market", "They took your armour while you slept", "forest", 1, KIND_WAVES, ROAD_SIDE | ROAD_BARE, {"thieves", "ambush"}, -1, .9f, 45, AIM_LIMBS_ON, 0, 80, {SL_STYLE, WEAR_GLADIATOR},
		{{NOBODY_, "You wake up cold. Your armour is for sale two trees away."}, {GRISTLE, "I saw them take it. I thought it was a joke. It was, a bit."}},
		{{GRISTLE, "You got it back, and theirs as well. I am almost proud. Almost."}}},
	{"The Twins of Marrow", "One heart, four blades", "forest", 1, KIND_BOSS, 0, {}, BOSS_TWINS, 0.7f, 150, AIM_PARRY, 4, 160, {SL_WEAPON, 5},
		{{TWINS_, "The king pays for one arm. We thought: one each. Then we fight about who gets the thumb."}, {GRISTLE, "They count together under their breath. Hit the one who counts."}},
		{{NOBODY_, "They are buried in one grave, as they wanted. Slightly mixed."}, {GRISTLE, "Take the blades. One for you, one for the arm."}}},
	/* ------------------------------------------------ Saint Nobody's */
	{"Old bones", "Smash the skulls", "crypt", 2, KIND_WAVES, 0, {"dead1", "dead2"}, -1, .95f, 50, AIM_HEADS, 4, 80, NONE,
		{{NOBODY_, "The dead of Saint Nobody's have paid the limb tax as well. They would like it back."}, {GRISTLE, "They do not bleed and they do not listen. My first marriage. Aim for the skull."}},
		{{GRISTLE, "Lie down. Not you. Them."}}},
	{"The night watch", "Hold out until sunrise", "crypt", 2, KIND_SURVIVE, 0, {"dead1", "dead3", "dead2"}, -1, .9f, 80, AIM_KILLS, 9, 90, NONE,
		{{NOBODY_, "The door has fallen shut. It opens again at sunrise. It is not nearly sunrise."}, {GRISTLE, "I will wait outside. Somebody has to tell them who you were."}},
		{{NOBODY_, "Light. The dead go back to bed, grumbling."}}},
	{"Feeding time", "The doctor of the crypt is in", "crypt", 2, KIND_WAVES, ROAD_SIDE, {"dead3", "plague"}, -1, 1, 45, AIM_KICK, 4, 110, {SL_WEAPON, 21},
		{{NOBODY_, "Below the crypt there is a hospital. Nobody ever left it cured. Nobody ever left it."}, {GRISTLE, "When they hold on to you, kick. It is not rude. They are dead."}},
		{{GRISTLE, "Oh, a bone saw! I learned on one of these. Do not ask on whom."}}},
	{"The Bone King", "Dead, and still in charge", "crypt", 2, KIND_BOSS, 0, {}, BOSS_BONEKING, 1, 80, AIM_BLOOD, 40, 200, {SL_CHEST, 5},
		{{BONEKING_, "I KNOW THAT ARM. IT WAS CHRISTENED IN THIS CHURCH. IT DROPPED THE CANDLE."}, {GRISTLE, "He is old. He is confusing you with somebody. Smash the skull, quickly."}},
		{{BONEKING_, "TELL THE BOY... TO SIT... UP STRAIGHT..."}, {GRISTLE, "What boy? No idea. Take his ribs, they are good against arrows."}}},
	/* ------------------------------------------------ The Cold Shoulder */
	{"The wall", "Archers behind a barricade", "snow", 3, KIND_WALL, 0, {"army1"}, -1, 0.95f, 100, AIM_DEFLECT, 3, 100, {SL_SHIELD, 6},
		{{NOBODY_, "The king's soldiers hold the pass. They have arrows, soup, and a wall of beer barrels."}, {GRISTLE, "You can strike arrows out of the air. No, really. The arm can. Let it."}},
		{{NOBODY_, "You keep the shield. The soup is cold."}}},
	{"The sergeant", "Take him first, or listen to him all day", "snow", 3, KIND_WAVES, 0, {"army2", "army3"}, -1, 1, 105, AIM_FINISH, 2, 120, {SL_ARMS, 2},
		{{NOBODY_, "A sergeant is a man who has shouted so long that others have started to die for it."}, {GRISTLE, "When one of them staggers, finish it. Properly. My mother always said: clear your plate."}},
		{{GRISTLE, "Do you hear that? No shouting. Lovely."}}},
	{"The foundry", "Something in there is still burning", "forge", 3, KIND_WAVES, ROAD_SIDE, {"executioners", "ember"}, -1, 1.05f, 50, AIM_FALL, 1, 150, {SL_WEAPON, 18},
		{{SMITH_, "They made me forge hooks and pegs for the king. Thousands. Then a champion moved in, and he burns my floor."}, {GRISTLE, "Hot floor, big men. Use the one against the other."}},
		{{SMITH_, "This was made for the king. He was afraid of it. You take it."}}},
	{"The Cold Count", "He never lost his temper. He froze it", "snow", 3, KIND_WAVES, 0, {"army1", "frost"}, -1, 1.4f, 50, AIM_LIMBS_ON, 0, 180, {SL_WEAPON, 19},
		{{COUNT_, "A peasant with a noble arm. How sad. Like a crown on a goat."}, {GRISTLE, "When the ice comes in a ring, leave the ring. I explain these things only once."}},
		{{COUNT_, "It is... finally... warm..."}, {GRISTLE, "He has a nice sword. Had."}}},
	/* ------------------------------------------------ The Long Bridge */
	{"Papers, please", "The bridge has no rail", "bridge", 4, KIND_WAVES, 0, {"army2", "archers"}, -1, 1.2f, 80, AIM_FALL, 1, 130, NONE,
		{{NOBODY_, "To cross you need a passport, a stamp, and two arms of your own. You have a sword."}, {GRISTLE, "There is no rail. I mention it because of the people standing next to the edge."}},
		{{NOBODY_, "Far below somebody is still falling. Papers follow, more slowly."}}},
	{"Two and two", "With Berta at your side", "bridge", 4, KIND_PAIR, 0, {"court2", "army3"}, -1, 1.05f, 80, AIM_FRIEND, 40, 140, {SL_LEGS, 2},
		{{BERTA_, "They took my brother's arm and sent him the bill. I have a mace. Shall we?"}, {GRISTLE, "At last somebody who can hold a shield. Watch and learn."}},
		{{BERTA_, "Same time tomorrow? No? Then give the king my regards. In the teeth."}}},
	{"The fish market", "The crowd wants a show", "bridge", 4, KIND_WAVES, ROAD_SIDE | ROAD_UNARMED, {"thieves", "brute"}, -1, 1, 55, AIM_RANK, RANK_B, 150, {SL_WEAPON, 17},
		{{NOBODY_, "It is market day on the bridge. Somebody has called somebody's cod old."}, {GRISTLE, "Never the same blow twice. People have paid. With fish, but still."}},
		{{GRISTLE, "They gave you the cod. It is old."}}},
	{"Black Knight Morcant", "Nobody passes", "bridge", 4, KIND_BOSS, 0, {}, BOSS_MORCANT, 1.2f, 135, AIM_BLOOD, 40, 240, {SL_STYLE, WEAR_DARK},
		{{MORCANT_, "Nobody passes. I have it in writing. I have it in stone, there, look."}, {GRISTLE, "Knock the steel off first. And when he has no arms left, do not let him talk to you."}},
		{{MORCANT_, "That arm... it knighted me. I would know that... sloppy wrist... anywhere."}, {GRISTLE, "Delirious, poor man. Come along. Quickly."}}},
	/* ------------------------------------------------ Crownsgate */
	{"First on the bill", "The Grand Arena, and you are the warm-up", "colosseum", 5, KIND_WAVES, 0, {"arena1", "arena2"}, -1, 1.45f, 35, AIM_RANK, RANK_C, 150, NONE,
		{{NOBODY_, "Nobody enters the castle but the champion of the arena. Nobody becomes champion and is still in one piece. Usually."}, {GRISTLE, "Make them cheer. A crowd that loves you throws food. A crowd that does not throws food, too."}},
		{{NOBODY_, "They shout a name. It is not yours. They shout it at your arm."}}},
	{"Doubles", "Berta has bought a ticket", "colosseum", 5, KIND_PAIR, 0, {"arena2", "arena3"}, -1, 1.02f, 50, AIM_THROW, 3, 160, {SL_SHOULDERS, 3},
		{{BERTA_, "I sold the mill. Front row. Then I thought: closer."}, {GRISTLE, "She has better manners than you and a heavier mace. Do not get between them."}},
		{{BERTA_, "Best money I ever spent."}}},
	{"The long evening", "Hold out until the bell", "colosseum", 5, KIND_SURVIVE, 0, {"arena1", "ambush", "arena2"}, -1, 0.8f, 100, AIM_TAKE, 10, 180, NONE,
		{{NOBODY_, "The programme says: everybody against the peasant, until the bell. The bell has been sold."}, {GRISTLE, "I will bring a bell. Give me a hundred seconds. My knee."}},
		{{NOBODY_, "Ding."}}},
	{"The big one", "Bare hands against a barn", "colosseum", 5, KIND_WAVES, ROAD_SIDE | ROAD_UNARMED, {"brute", "bertram"}, -1, 0.95f, 75, AIM_KICK, 3, 200, {SL_CHEST, 4},
		{{NOBODY_, "A bet: no weapons, two giants, a gold breastplate. The bet was made by your trainer."}, {GRISTLE, "I believe in you. At nine to one."}},
		{{GRISTLE, "We are rich! That is, I am rich. You may have the breastplate."}}},
	{"The Jester", "He laughs last", "colosseum", 5, KIND_BOSS, 0, {}, BOSS_JESTER, 0.7f, 80, AIM_DEFLECT, 3, 280, {SL_HELM, HELM_JESTER},
		{{JESTER_, "What has two arms, but only one of them is his? Oh, you have heard it."}, {GRISTLE, "Strike back what he throws. And do not laugh, it only makes him worse."}},
		{{JESTER_, "It is HIS arm! The king's! Is that not... the best... joke..."}, {GRISTLE, "Yes. All right. It is the king's. I cut it off. He deserved it. Can we talk about this later?"}}},
	/* ------------------------------------------------ The Castle */
	{"The doorman", "You are not on the list", "throne", 6, KIND_WAVES, 0, {"court1", "court2"}, -1, 1.55f, 60, AIM_FINISH, 2, 200, {SL_COLOUR, 11},
		{{NOBODY_, "The castle gate knows the arm. It opens. The doorman does not, and does not."}, {GRISTLE, "One shields, one strikes. Part them like a bad marriage. I could draw you a map."}},
		{{NOBODY_, "Four thousand arms hang in the great hall, each with a little label. NO, says every label."}}},
	{"The masque", "They laugh a lot here", "throne", 6, KIND_WAVES, 0, {"court3", "executioners"}, -1, 1.15f, 60, AIM_PARRY, 5, 210, {SL_LEGS, 3},
		{{NOBODY_, "The court is dancing. It has been dancing since spring. Nobody dares to be the first to sit down."}, {GRISTLE, "Fools in front, headsmen behind. It was the same when I worked here."}},
		{{NOBODY_, "The music would have stopped now, if there had been any."}}},
	{"Thunder in the tower", "Never stand still when the ground glows", "throne", 6, KIND_WAVES, ROAD_SIDE, {"court1", "storm"}, -1, 1.2f, 60, AIM_BLOOD, 50, 240, {SL_FX, FX_THUNDER},
		{{NOBODY_, "In the tower lives a champion who was struck by lightning nine times. He asked for more."}, {GRISTLE, "Steel armour, thunderstorm, stone tower. I will be downstairs."}},
		{{GRISTLE, "Your hair stands up. Keep the spark. And stay away from my beard."}}},
	{"The inner ring", "The best steel money can buy", "throne", 6, KIND_WAVES, 0, {"court4", "siege"}, -1, 0.72f, 140, AIM_KILLS, 12, 240, NONE,
		{{NOBODY_, "Behind this door sits the king. In front of this door stands everybody he still trusts. It is not a long row."}, {GRISTLE, "Listen. I am old and I say this once. You are not bad. There. Go."}},
		{{NOBODY_, "The door is open. Somebody inside is singing to swans."}}},
	{"The Mad King", "He wants his arm back", "throne", 6, KIND_BOSS, 0, {}, BOSS_MADKING, 0.8f, 140, AIM_LIMBS_ON, 0, 600, {SL_HELM, HELM_CROWN},
		{{KING_, "Four thousand and eleven arms! And the only one that fits walks in by itself!"}, {KING_, "Gristle, you old butcher! Come and sew! Hold it still, peasant, this will hurt you a lot."}, {GRISTLE, "Go for the left one. For symmetry."}},
		{{KING_, "It waved... did you see?... it waved at me..."}}},
};
const int roadN = sizeof road / sizeof *road;

const char *aimText(const Stage &s) {
	static char t[48]; const int n = s.aimN; const char *f = "";
	switch (s.aim) {
	case AIM_LIMBS_ON: return "Lose no limb";
	case AIM_BLOOD: f = "Keep %d%% of your blood"; break;
	case AIM_TAKE: f = "Take %d limbs or heads"; break;
	case AIM_HEADS: f = "Take %d heads"; break;
	case AIM_PARRY: f = "Parry %d blows"; break;
	case AIM_THROW: f = "Hit %d times with thrown things"; break;
	case AIM_DEFLECT: f = n == 1 ? "Strike one shot out of the air" : "Strike %d shots out of the air"; break;
	case AIM_FALL: f = n == 1 ? "Push one man into fire or a pit" : "Push %d men into fire or a pit"; break;
	case AIM_KICK: f = "Kick %d of them"; break;
	case AIM_FINISH: f = "Finish %d of them"; break;
	case AIM_KILLS: f = "Kill %d"; break;
	case AIM_RANK: snprintf(t, sizeof t, "Style %c or better", "DCBAS"[n]); return t;
	case AIM_FRIEND: f = "Your friend keeps %d%% blood"; break;
	}
	snprintf(t, sizeof t, f, n); return t;
}
