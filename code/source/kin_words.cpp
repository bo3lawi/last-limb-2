/* The people of kin.h: names, lives, pairs, what falls from their coats, and what they say. Only words here, the rules are in kin.cpp.
 * How to write one: one plain fact, true sounding, nothing about dying, no lesson. Jokes are allowed in the lives, never at the body.
 * Children are rare on purpose: tools/sim/kin.sh counts them. A fact may say he or she only when the life is for men or women alone. */
#include "kin.h"

const char *const kinMen[KIN_MEN] = {"Tom", "Will", "Ned", "Hob", "Col", "Rafe", "Hew", "Bran", "Perkin", "Osric", "Pip", "Jory", "Alf", "Diggory", "Martin", "Simon", "Walt", "Gil", "Robin", "Adam", "Edric", "Cuthbert",
	"Amos", "Ben", "Corin", "Dickon", "Emmet", "Finn", "Giles", "Hal", "Jack", "Kit", "Lambert", "Miles", "Noll", "Oswin", "Piers", "Ralph", "Sandy", "Tobias", "Ulric", "Wilfred", "Abel", "Barnaby", "Clem", "Davy", "Eamon",
	"Fulk", "Godwin", "Humphrey", "Jasper", "Luke", "Matthew", "Nicol", "Paul", "Rowan", "Stephen", "Theo", "Bertram", "Colm", "Hodge", "Wymond", "Silas", "Everard"};
const char *const kinWomen[KIN_WOMEN] = {"Ida", "Joan", "Maud", "Alys", "Cecily", "Edith", "Greta", "Hilda", "Ivy", "Kate", "Lettice", "Mabel", "Nell", "Olive", "Rosie", "Sybil", "Tess", "Una", "Winnie", "Agnes", "Bess", "Dorrit", "Elsie", "Marjory"};
const char *const kinHomes[KIN_HOMES] = {"Nether Wick", "Upper Wick", "Saltmarsh", "Cold Ash", "Mill Lane", "Three Elms", "the Potters' Row", "Fenny Bridge", "Little Marrow", "Ox Hill", "Hare Green", "the harbour", "Wetherby End", "Dunmoor", "Candle Street", "Long Barrow"};
/* where it happened, by the name of the arena; w1..w7 are the walks of the story */
const KinPlace kinPlaces[KIN_PLACES] = {{"", "Not long ago."}, {"bridge", "At the bridge."}, {"pit", "In the pit."}, {"yard", "In the yard."}, {"forest", "In the forest."}, {"crypt", "Down in the crypt."}, {"snow", "In the snow."}, {"colosseum", "In front of everybody."},
	{"forge", "At the forge."}, {"throne", "On the marble."}, {"w1", "In the village."}, {"w2", "On the forest road."}, {"w3", "Among the graves."}, {"w4", "Up in the snow."}, {"w5", "On the road here."}, {"w6", "On the road here."}, {"w7", "In the castle."}};

enum { M = KL_MAN, W = KL_WOMAN, B = KL_MAN | KL_WOMAN, V = KL_TOWN, A = KL_ARMY, F = KL_FIVE };
const KinLife kinLives[] = {
	/* the one with the five children: about every third fight, see kin.cpp */
	{"baker", "Five children. The youngest is called Wren.", 5, KT_HORSE, KA_MID, M | V | F},
	{"ferryman", "Five children. They wave from the bank, every crossing.", 5, KT_SHOE, KA_MID, M | V | F},
	{"quartermaster", "Five children. Can name them in any order.", 5, KT_DRAWING, KA_MID, M | A | F},
	/* town, village, bandits, arena */
	{"miller", "Sneezes at flour.", 0, KT_BREAD, KA_MID, B | V},
	{"thatcher", "Afraid of heights. Never told anyone.", 0, KT_LETTER, KA_MID, M | V},
	{"cooper", "Was going to stop after this one.", 0, KT_RING, KA_MID, M | V},
	{"shepherd", "Knows every sheep by its cough.", 0, KT_BREAD, KA_OLD, B | V},
	{"tinker", "Married in spring. It rained.", 0, KT_RING, KA_YOUNG, B | V},
	{"potter", "Always puts the handle on the wrong side. People ask for them now.", 0, KT_LETTER, KA_MID, B | V},
	{"fisherman", "Cannot swim.", 0, KT_BREAD, KA_MID, M | V},
	{"gravedigger", "Has already dug tomorrow's.", 0, KT_BREAD, KA_OLD, M | V},
	{"charcoal burner", "Has not been properly clean since he was nine.", 0, KT_BREAD, KA_MID, M | V},
	{"beekeeper", "Tells the bees all the news. Somebody has to tell them now.", 0, KT_LETTER, KA_OLD, B | V},
	{"weaver", "Half a blanket is still on the loom.", 0, KT_BREAD, KA_MID, B | V},
	{"cobbler", "His own boots leak. His daughter's do not.", 1, KT_SHOE, KA_MID, M | V},
	{"carter", "The horse knows the way home alone.", 0, KT_BREAD, KA_MID, M | V},
	{"spoon maker", "Every spoon a little different, on purpose.", 0, KT_RING, KA_MID, M | V},
	{"brewer", "Does not drink. Nobody believes it.", 0, KT_LETTER, KA_MID, B | V},
	{"fishwife", "Can whistle with two fingers. Taught the whole lane.", 0, KT_BREAD, KA_MID, W | V},
	{"washerwoman", "One son. He is four and a half, and insists on the half.", 1, KT_DRAWING, KA_MID, W | V},
	{"laundress", "Has washed half the shirts in the stands.", 0, KT_LETTER, KA_MID, W | V},
	{"goose girl", "The geese listen to nobody else.", 0, KT_BREAD, KA_YOUNG, W | V},
	{"candle maker", "Keeps the short ends, to read at night.", 0, KT_LETTER, KA_MID, B | V},
	{"bell ringer", "Deaf in the left ear. Stand on the right.", 0, KT_BREAD, KA_OLD, M | V},
	{"pedlar", "Sells the needles. Gives away the thread.", 0, KT_RING, KA_MID, B | V},
	{"cook", "Left the beans to soak.", 0, KT_BREAD, KA_MID, B | V},
	{"ropemaker", "Tied half the knots in the harbour. None has slipped.", 0, KT_RING, KA_MID, B | V},
	{"gardener", "Planted an apple tree this autumn. It takes seven years.", 0, KT_LETTER, KA_OLD, B | V},
	{"midwife", "Brought half this street into the world.", 0, KT_LETTER, KA_OLD, W | V},
	{"teacher", "Twenty pupils. They think there is no lesson today.", 0, KT_DRAWING, KA_MID, B | V},
	{"saddler", "Two boys, who share one pair of gloves.", 2, KT_DRAWING, KA_MID, M | V},
	{"farmhand", "Sends the pay home. Keeps a penny for cake.", 0, KT_LETTER, KA_YOUNG, B | V},
	{"dairymaid", "Named a calf after her sister. The sister knows.", 0, KT_LETTER, KA_YOUNG, W | V},
	{"stonemason", "Cut his own name into the church, very small.", 0, KT_BREAD, KA_MID, M | V},
	{"fiddler", "Knows one sad song and plays it too fast.", 0, KT_RING, KA_YOUNG, B | V},
	{"egg seller", "Drops one every morning. The dog waits for it.", 0, KT_BREAD, KA_MID, B | V},
	{"woodcarver", "Widowed. Still lays two plates.", 0, KT_RING, KA_OLD, B | V},
	{"carpenter", "Building a cradle. One side is done.", 0, KT_HORSE, KA_YOUNG, M | V},
	{"seamstress", "Puts pockets in everything. People write to thank her.", 0, KT_LETTER, KA_MID, W | V},
	{"tanner", "Nobody sits beside him at supper but his wife.", 0, KT_RING, KA_MID, M | V},
	{"rat catcher", "Lets the small ones go.", 0, KT_BREAD, KA_MID, B | V},
	{"fruit picker", "Puts the best pear aside for his father.", 0, KT_BREAD, KA_YOUNG, M | V},
	{"night watchman", "Afraid of the dark. Took the job to get over it.", 0, KT_LETTER, KA_MID, M | V},
	{"poacher", "Robs the lord. Never the widow next to him.", 0, KT_BREAD, KA_MID, B | V},
	{"runaway soldier", "Walked home from the war. It took two years.", 0, KT_LETTER, KA_MID, M | V},
	{"horse thief", "Gave one back because it looked sad.", 0, KT_HORSE, KA_MID, B | V},
	{"smuggler", "Salt, mostly. Once a church bell.", 0, KT_RING, KA_MID, B | V},
	{"gambler", "Lost the house. Won it back. Lost the door.", 0, KT_RING, KA_MID, B | V},
	{"pickpocket", "Always puts the letters back.", 0, KT_LETTER, KA_YOUNG, B | V},
	{"wrestler", "Sends flowers to everybody he beats.", 0, KT_LETTER, KA_MID, M | V},
	{"debtor", "One more fight and it is paid.", 0, KT_LETTER, KA_MID, B | V},
	{"acrobat", "Walks to market on both hands, for the boy next door.", 0, KT_DRAWING, KA_YOUNG, B | V},
	{"butcher", "Buys the lame dogs at market. There are six now.", 0, KT_BREAD, KA_MID, B | V},
	{"sailor", "Has been round the world. Liked his own street best.", 0, KT_LETTER, KA_OLD, M | V},
	{"actor", "Played a corpse last winter. People clapped.", 0, KT_LETTER, KA_MID, B | V},
	{"lamplighter", "The street will be dark tonight.", 0, KT_BREAD, KA_OLD, B | V},
	{"innkeeper", "Left the key under the pot, in case.", 0, KT_LETTER, KA_MID, B | V},
	{"plasterer", "Three girls. He braids better than their mother.", 3, KT_DRAWING, KA_MID, M | V},
	{"hatter", "A boy of two, who says no to everything.", 1, KT_SHOE, KA_YOUNG, B | V},
	{"woodcutter", "One son, who asks each tree first.", 1, KT_HORSE, KA_MID, M | V},
	{"ploughman", "A girl, born on Tuesday. No name yet.", 1, KT_SHOE, KA_YOUNG, M | V},
	{"porter", "Two children and a very old aunt.", 2, KT_DRAWING, KA_MID, B | V},
	{"dyer", "One daughter. They both have blue hands.", 1, KT_DRAWING, KA_MID, B | V},
	/* army and court */
	{"pikeman", "Eleven weeks until he can go home.", 0, KT_LETTER, KA_YOUNG, M | A},
	{"recruit", "Lied about his age. So did his friend.", 0, KT_BREAD, KA_YOUNG, M | A},
	{"new recruit", "Third day. Does not know all the names yet.", 0, KT_LETTER, KA_YOUNG, B | A},
	{"corporal", "Writes the letters home for those who cannot write.", 0, KT_LETTER, KA_MID, B | A},
	{"company cook", "Puts bacon in the soup when somebody has a birthday.", 0, KT_BREAD, KA_MID, B | A},
	{"sentry", "Feeds a crow. It comes at six.", 0, KT_BREAD, KA_MID, B | A},
	{"farrier", "One daughter, who wants to be a farrier.", 1, KT_HORSE, KA_MID, M | A},
	{"drummer", "Drums with two fingers on every table.", 0, KT_RING, KA_YOUNG, B | A},
	{"flag bearer", "Washes the flag by hand.", 0, KT_RING, KA_MID, B | A},
	{"old soldier", "Two months from his pension.", 0, KT_LETTER, KA_OLD, M | A},
	{"clerk", "Raised a hand by mistake and did not like to say so.", 0, KT_LETTER, KA_MID, B | A},
	{"sapper", "Digs well. Wanted to grow roses.", 0, KT_LETTER, KA_MID, B | A},
	{"scout", "Draws birds in the corners of the maps.", 0, KT_LETTER, KA_YOUNG, B | A},
	{"gate guard", "Lets the beggars in when it rains.", 0, KT_BREAD, KA_OLD, B | A},
	{"ensign", "His mother ironed the collar.", 0, KT_LETTER, KA_YOUNG, M | A},
	{"armourer", "Twin girls. Tells them apart by the sneeze.", 2, KT_DRAWING, KA_MID, B | A},
	{"trooper", "Is learning to read. Has got as far as M.", 0, KT_LETTER, KA_YOUNG, B | A},
	{"groom", "Sleeps in the stable when it thunders, for the horses.", 0, KT_HORSE, KA_MID, B | A},
	{"company barber", "Cuts everybody's hair. Has none.", 0, KT_RING, KA_MID, M | A},
	{"halberdier", "Engaged since Sunday.", 0, KT_RING, KA_YOUNG, B | A},
	{"veteran", "Has a wooden toe, and a story about it.", 0, KT_RING, KA_OLD, B | A},
	{"surgeon's mate", "Faints at blood. It is getting better.", 0, KT_LETTER, KA_YOUNG, B | A},
	{"guard", "A girl who counts the days on the kitchen wall.", 1, KT_DRAWING, KA_MID, B | A},
	{"messenger", "A boy he has met twice.", 1, KT_HORSE, KA_MID, M | A},
	{"tent maker", "Has never slept well indoors.", 0, KT_BREAD, KA_MID, B | A},
	{"archer's boy", "Saves his pay for a goat. He has the bell already.", 0, KT_BREAD, KA_YOUNG, M | A},
	{"steward", "Knows how everybody takes their eggs.", 0, KT_LETTER, KA_OLD, B | A},
	{"footman", "Hums when nobody is there.", 0, KT_RING, KA_YOUNG, B | A},
};
const int kinLifeN = sizeof kinLives / sizeof *kinLives;

const KinPair kinPairs[] = {
	{KB_BROTHERS, M | V, {{"Tam", "farmhand", "Shares one good coat with his brother Rob. It was his turn.", 0, KT_BREAD, KA_YOUNG, M}, {"Rob", "farmhand", "Shares one good coat with his brother Tam.", 0, KT_LETTER, KA_YOUNG, M}}},
	{KB_BROTHERS, M | V, {{"Jem", "goatherd", "Lent his brother Dob a goat.", 0, KT_BREAD, KA_MID, M}, {"Dob", "cheese maker", "Owes his brother Jem a goat.", 0, KT_LETTER, KA_MID, M}}},
	{KB_TWINS, M | V, {{"Luc", "ox driver", "Older than Noah by ten minutes. Mentions it daily.", 0, KT_BREAD, KA_YOUNG, M}, {"Noah", "ox driver", "Younger than Luc by ten minutes. Hears about it daily.", 0, KT_HORSE, KA_YOUNG, M}}},
	{KB_FATHER, M | V, {{"Old Harry", "hedge cutter", "Taught his son to fight. It was meant for fairs.", 0, KT_LETTER, KA_OLD, M}, {"Young Harry", "hedge cutter", "Came because his father came.", 0, KT_BREAD, KA_YOUNG, M}}},
	{KB_FATHER, M | A, {{"Gregor", "sergeant's cook", "Asked for the same company as his son.", 0, KT_LETTER, KA_OLD, M}, {"Anselm", "recruit", "Does not want the others to know that Gregor is his father.", 0, KT_LETTER, KA_YOUNG, M}}},
	{KB_OLD, M | A, {{"Hamo", "old soldier", "Thirty years in one tent with Bede, who snores.", 0, KT_BREAD, KA_OLD, M}, {"Bede", "old soldier", "Thirty years in one tent with Hamo. Denies the snoring.", 0, KT_RING, KA_OLD, M}}},
	{KB_SISTERS, W | V, {{"Ann", "spinner", "The older one. Packed food for both.", 0, KT_BREAD, KA_MID, W}, {"Jenny", "spinner", "The younger one. Ate it on the way.", 0, KT_LETTER, KA_YOUNG, W}}},
	{KB_COUPLE, B | V, {{"Martha", "chandler", "Married to Joss. Came to keep an eye on him.", 0, KT_RING, KA_MID, W}, {"Joss", "chandler", "Married to Martha. Told her to stay at home.", 0, KT_RING, KA_MID, M}}},
	{KB_FRIENDS, M | V, {{"Crispin", "stable hand", "At the fair he is the front half of the horse.", 0, KT_HORSE, KA_YOUNG, M}, {"Dunstan", "stable hand", "At the fair he is the back half. No complaints.", 0, KT_HORSE, KA_MID, M}}},
	{KB_FRIENDS, M | A, {{"Barlow", "pikeman", "Gives half his ration to Finch, who is still growing.", 0, KT_BREAD, KA_MID, M}, {"Finch", "pikeman", "Carries Barlow's pack when his back is bad.", 0, KT_LETTER, KA_YOUNG, M}}},
};
const int kinPairN = sizeof kinPairs / sizeof *kinPairs;

/* what lies there: one or two sentences, for the thing alone. He and she are left out, it may be either */
const KinThing kinThings[] = {
	{KT_HORSE, "A wooden horse. One leg is newer than the others."}, {KT_HORSE, "A wooden horse. The ears have been chewed."}, {KT_HORSE, "A wooden horse, half carved. The knife marks are fresh."},
	{KT_HORSE, "A wooden horse with a name under its belly. The name is Horse."}, {KT_HORSE, "A wooden horse. The tail is real hair."},
	{KT_DRAWING, "A child's drawing. Everybody in it has six fingers and is smiling."}, {KT_DRAWING, "A child's drawing of a house. The smoke is bigger than the house."}, {KT_DRAWING, "A child's drawing of a dog, or a table. It says: for you."},
	{KT_DRAWING, "A child's drawing. The tallest one has a sword and the sun beside it."}, {KT_DRAWING, "A child's drawing, folded so often that it is coming apart."}, {KT_DRAWING, "A child's drawing of a fish. It has been kept very flat."},
	{KT_RING, "A ring on a string, too small for the owner."}, {KT_RING, "A ring on a string. Tin, polished every day."}, {KT_RING, "A ring on a string. Worn flat on one side by a thumb."}, {KT_RING, "Half a ring on a string. Somebody has the other half."},
	{KT_RING, "A ring on a string. Inside it says: do not lose this one."}, {KT_RING, "A ring on a string. The knot has been tied again and again."}, {KT_RING, "A ring on a string. It still smells of soap."},
	{KT_LETTER, "A letter. It begins: I will probably be home before this is."}, {KT_LETTER, "A letter with one question in it. Are you eating?"}, {KT_LETTER, "A letter, not sent yet. The ink of the last line has run."}, {KT_LETTER, "A letter. Mostly about the roof."},
	{KT_LETTER, "A list. Nails, thread, something nice for Sunday."}, {KT_LETTER, "A letter in large careful writing. The first one, it says."}, {KT_LETTER, "A letter that says only: The dog is better."}, {KT_LETTER, "A letter. Somebody has pressed a flower in it, and a bit of the lunch."},
	{KT_LETTER, "A letter, still closed. It was being saved for after."}, {KT_LETTER, "A letter. The last page is all greetings from other people."},
	{KT_SHOE, "A small shoe. The other one must be at home."}, {KT_SHOE, "A small shoe, not worn yet."}, {KT_SHOE, "A small shoe. It was to be shown to the cobbler, to make the next size."}, {KT_SHOE, "A small shoe with a bell on it, so that one hears where it goes."},
	{KT_BREAD, "Half a loaf. The other half was given away this morning."}, {KT_BREAD, "Half a loaf in a clean cloth. Somebody else tied the knot."}, {KT_BREAD, "Half a loaf, for the way back."}, {KT_BREAD, "Half a loaf. Small teeth have been at the crust."},
	{KT_BREAD, "Half a loaf and a little salt in a twist of paper."}, {KT_BREAD, "Half a loaf. Still a bit warm."}, {KT_BREAD, "Half a loaf, cut very fairly down the middle."},
};
const int kinThingN = sizeof kinThings / sizeof *kinThings;

/* ---- spoken. key: snd/story/<key>, NULL: only written. bond: only to somebody of his (KB_... as a bit, 0 anybody), part: 1 the first of the pair, 2 the second */
#define BOND(x) (u8)(1 << (x))
const KinLine kinLines[] = {
	/* before: to himself, or to whoever is with him */
	{"k01", KW_BEFORE, KV_MAN1, 0, 0, "Not today. I promised."}, {"k02", KW_BEFORE, KV_MAN2, BOND(KB_FATHER), 1, "Did you eat something, at least?"}, {"k03", KW_BEFORE, KV_MAN3, 0, 0, "After this one I stop. I mean it."},
	{"k04", KW_BEFORE, KV_WOMAN, KB_ANY, 0, "Stay on my left. Like always."}, {"k05", KW_BEFORE, KV_MAN1, 0, 3, "My mum came. Don't look."}, {"k06", KW_BEFORE, KV_MAN2, 0, 0, "My knee says rain."}, {"k07", KW_BEFORE, KV_MAN3, BOND(KB_BROTHERS), 1, "You still owe me a goat."},
	{"k27", KW_BEFORE, KV_MAN1, 0, 0, "Is my strap on right?"}, {"k28", KW_BEFORE, KV_MAN2, 0, 0, "I was asleep an hour ago."}, {"k29", KW_BEFORE, KV_MAN3, 0, 0, "We could have gone fishing."}, {"k30", KW_BEFORE, KV_WOMAN, 0, 0, "I have washing out."},
	{"k31", KW_BEFORE, KV_MAN1, BOND(KB_TWINS), 2, "You first. You're older."}, {"k32", KW_BEFORE, KV_MAN2, BOND(KB_OLD), 0, "You snored again."}, {"k33", KW_BEFORE, KV_MAN1, BOND(KB_FATHER), 2, "Dad. Not in front of them."}, {"k34", KW_BEFORE, KV_WOMAN, BOND(KB_COUPLE), 1, "You forgot your scarf."},
	{"k35", KW_BEFORE, KV_WOMAN, BOND(KB_SISTERS), 1, "Did you eat all of it?"}, {"k36", KW_BEFORE, KV_MAN3, BOND(KB_FRIENDS) | BOND(KB_BROTHERS), 0, "Pub, after?"}, {"k37", KW_BEFORE, KV_MAN3, 0, 0, "Whose idea was this?"}, {"k38", KW_BEFORE, KV_WOMAN, 0, 0, "Home by six, I said."},
	{"k39", KW_BEFORE, KV_MAN2, 0, 0, "Forty years and still nervous."}, {"k40", KW_BEFORE, KV_MAN1, 0, 0, "I left the gate open."},
	/* hurt, and still up */
	{"k08", KW_HURT, KV_MAN1, 0, 0, "Ow. That's really deep."}, {"k09", KW_HURT, KV_MAN2, 0, 0, "Wait. Let me get my breath."}, {"k10", KW_HURT, KV_MAN3, 0, 0, "She only just mended this."}, {"k11", KW_HURT, KV_WOMAN, 0, 7, "I need that arm on Monday."},
	{"k41", KW_HURT, KV_MAN1, 0, 0, "It's fine. It's fine."}, {"k42", KW_HURT, KV_MAN2, 0, 8, "Not the good knee."}, {"k43", KW_HURT, KV_MAN3, 0, 0, "That was my good side."}, {"k44", KW_HURT, KV_WOMAN, 0, 0, "Right. That will need a stitch."},
	/* at the body */
	{"k12", KW_BODY, KV_MAN1, BOND(KB_BROTHERS) | BOND(KB_TWINS) | BOND(KB_FATHER), 0, "No. No, get up."}, {"k13", KW_BODY, KV_MAN2, BOND(KB_FATHER), 1, "That's my boy. That's my boy."}, {"k14", KW_BODY, KV_MAN3, 0, 0, "Come on. Up. We're going home."},
	{"k15", KW_BODY, KV_WOMAN, 0, 0, "Look at me. Hey. Look at me."}, {"k16", KW_BODY, KV_MAN2, 0, 4, "I told his mother I'd watch him."}, {"k17", KW_BODY, KV_MAN3, BOND(KB_BROTHERS), 0, "He only came because of me."},
	{"k45", KW_BODY, KV_MAN2, BOND(KB_OLD), 0, "Who do I talk to now?"}, {"k46", KW_BODY, KV_MAN1, 0, 6, "He was just here."}, {"k47", KW_BODY, KV_WOMAN, BOND(KB_COUPLE), 0, "Your hands are cold."},
	{"k48", KW_BODY, KV_WOMAN, 0, 0, "Somebody close the eyes."}, {"k49", KW_BODY, KV_MAN2, 0, 0, "Easy. Easy now."}, {"k50", KW_BODY, KV_MAN3, 0, 0, "I've got you. I've got you."}, {"k51", KW_BODY, KV_MAN3, BOND(KB_COUPLE), 0, "I told you to stay at home."},
	/* the last thing somebody says who dies slowly */
	{"k18", KW_LAST, KV_MAN1, 0, 0, "Is it bad? I can't see it."}, {"k19", KW_LAST, KV_MAN2, 0, 0, "Somebody has to let the dog out."}, {"k20", KW_LAST, KV_MAN3, 0, 0, "Tell her the rent is paid."}, {"k21", KW_LAST, KV_WOMAN, 0, 0, "The bread. It's still in the oven."},
	{"k22", KW_LAST, KV_MAN1, 0, 0, "I said I'd be back for supper."}, {"k23", KW_LAST, KV_MAN2, 0, 0, "Forty years. And then a Tuesday."}, {"k24", KW_LAST, KV_WOMAN, 0, 5, "Don't tell the little one. Not yet."},
	{"k52", KW_LAST, KV_MAN3, 0, 0, "Can you move? You're in the sun."}, {"k53", KW_LAST, KV_MAN1, 0, 0, "I can still get up. Give me a moment."}, {"k54", KW_LAST, KV_MAN2, 0, 0, "It doesn't hurt. That's odd."}, {"k55", KW_LAST, KV_WOMAN, 0, 0, "The key is under the pot."},
	/* whoever comes because of an earlier one; the name follows by itself */
	{"k25", KW_AVENGE, KV_MAN3, 0, 0, "You killed my brother. You don't remember."}, {"k26", KW_AVENGE, KV_WOMAN, 0, 0, "You killed my husband. He made spoons."},
};
const int kinLineN = sizeof kinLines / sizeof *kinLines;
