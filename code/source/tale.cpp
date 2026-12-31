/* Every word and every beat of the story, see story.h. The keys are the names of the spoken files (tools/assets/snd_story.py reads them from here). */
#include "story.h"
#include "boons.h"
#include "bosses.h"
#define SAVE(room, arena) {T_SAVE, room, 0, arena}
#define SAY(who, key, text) {T_SAY, who, 0, text, key}
#define HUSH {T_HUSH}
#define WAIT(t) {T_WAIT, 0, t}
#define FIGHT(room, group, hard) {T_FIGHT, room, hard, group}
#define CLEAR(n) {T_CLEAR, n}
#define OPEN(n) {T_DOOR, n, 1}
#define SHUT(n) {T_DOOR, n, 0}
#define GOTO(n) {T_GOTO, n}
#define MEND {T_MEND}
#define FILM {T_FILM}
#define CUT {T_CUT}
#define VIEW(ax, ay, az, bx, by, bz, fov) {T_VIEW, 0, fov, NULL, NULL, {ax, ay, az}, {bx, by, bz}}
#define VIEWS(name) {T_VIEW, 0, 0, name}
#define MEET(who, side, far) {T_MEET, who, 0, NULL, NULL, {side, 0, far}}
#define GONE(who) {T_GONE, who}
#define FRIEND(who) {T_FRIEND, who}
#define BOSS(id) {T_BOSS, id}
#define CHOICE(who) {T_CHOICE, who}
#define IF(what) {T_IF, what}
#define CALL(f) {T_CALL, 0, 0, NULL, NULL, {}, {}, f}
#define PRIZE {T_PRIZE}
#define END {T_END}

/* ------------------------------------------------ 1. Lower Turnip */
static const Beat turnip[] = {
	SAVE(0, "w1"),
	FILM, VIEW(1.6f, 3.4f, -21.5f, -.6f, 1.6f, -9, 50), SAY(NOBODY_, "a01", "Twenty years ago King Osric lost his right arm. He never said how. He only made a law."),
	VIEW(12, 4.5f, 24.5f, 17, .8f, 13, 52), SAY(NOBODY_, "a02", "One arm from every house. He tries them all on. So far none of them has fitted."),
	VIEW(-5.4f, 2.2f, 7.4f, 3, 1.2f, -2, 54), SAY(NOBODY_, "a03", "On Tuesday the Headsman came to Lower Turnip. He came for yours."),
	SAY(GRISTLE, "a04", "Stop screaming. I had a spare one in a barrel of brandy. There. It fits, near enough."), CALL(setWave),
	SAY(GRISTLE, "a05", "Whose it was? Nobody's. Look, it likes the sword. Come along, before somebody counts again."), CUT,
	WAIT(1), SAY(VILLAGER_, "a06", "He has two arms! Look, two! That is one for the king!"), FIGHT(0, "village1", 1), CLEAR(0),
	SAY(GRISTLE, "a07", "Your own neighbours. Well. They never gave the ladder back, either."), WAIT(1), OPEN(0), GOTO(1),
	SAVE(1, "w1"), SHUT(0), SAY(PRIEST_, "a08", "The spare one belongs to the Crown! Seize him! Both of him!"), FIGHT(1, "village2", 1), CLEAR(1),
	SAY(GRISTLE, "a09", "Do not stand in the middle. The middle is where the dead people are."), FIGHT(1, "tavern", .95f), CLEAR(0),
	SAY(GRISTLE, "a10", "Sit. Hold this. No, that is your elbow. Hold this."), MEND, OPEN(1), GOTO(2),
	SAVE(2, "w1"), SHUT(1), SAY(VILLAGER_, "a11", "Nobody leaves the market without paying!"), FIGHT(2, "village3", 1), CLEAR(0),
	SAY(GRISTLE, "a12", "Did you see that? It parried all by itself. I never taught it that. You did not, either."), HUSH, SAY(GRISTLE, "a13", "Do not look at it like that. It is shy."), MEND, OPEN(2), GOTO(3),
	SAVE(3, "w1"), SHUT(2), SAY(VILLAGER_, "a14", "Ring the bell! Everybody! And bring the big one!"), FIGHT(3, "mob", .8f), CLEAR(0), HUSH, SAY(GRISTLE, "a15", "So. That was the village. And there comes the man with the book."), HUSH, WAIT(.5f),
	SAVE(-1, "pit"), FILM, VIEWS("menu"), SAY(HEADSMAN_, "a16", "One arm from every house. You have two again. That is a problem for my book."), SAY(GRISTLE, "a17", "That axe weighs more than you do. When it sticks in the ground, he is only a big man who bends down."), CUT, BOSS(BOSS_HEADSMAN),
	CHOICE(HEADSMAN_),
	IF(IF_STRUCK), SAY(GRISTLE, "a18", "It did that before you did. Your arm. I felt it learn something."), IF(IF_SPARED), SAY(HEADSMAN_, "a19", "Nobody has ever done that. What do I write in my book?"),
	HUSH, SAY(GRISTLE, "a20", "He got a letter. Bring me that arm. Signed, the King. With his left. Terrible handwriting."), HUSH, PRIZE, END};

/* ------------------------------------------------ 2. The Crooked Wood */
static const Beat wood[] = {
	SAVE(0, "w2"),
	FILM, VIEW(2.6f, 1.2f, -21, -.8f, 2.2f, -9, 50), SAY(NOBODY_, "b01", "The road to the castle goes through the Crooked Wood. So does everybody who was thrown out of the village."),
	SAY(GRISTLE, "b02", "We need Nan Stitch. She sells bandages. We were married once. She got the house, I got the leg."), CUT,
	WAIT(1), SAY(BANDIT_, "b03", "Your purse, please. And the arm. There is a price on the arm."), FIGHT(0, "bandits1", 1), CLEAR(0), OPEN(0), SAY(GRISTLE, "b04", "A price? How much? I only ask."), GOTO(1),
	SAVE(1, "w2"), SHUT(0), SAY(GRISTLE, "b05", "That is her cart. And no Nan. She never leaves the cart. She left me, but never the cart."), WAIT(2.5f), FIGHT(1, "ambush", 1), CLEAR(1), FIGHT(1, "bandits2", .9f), CLEAR(0),
	SAY(GRISTLE, "b06", "They sell arms here. Not weapons. Arms. By the dozen, with a discount for the Crown."), MEND, OPEN(1), GOTO(2),
	SAVE(2, "w2"), SHUT(1), CALL(setCage), SAY(NAN_, "b07", "Is that you, you old goat? Mind the bombs! Hit them back, they hate that!"), FIGHT(2, "bandits3", .95f), CLEAR(0), FIGHT(2, "bandits4", .9f), CLEAR(0), HUSH,
	FILM, MEET(NAN_, .4f, 2.2f), SAY(NAN_, "b08", "Forty years I sew people up, and he brings me one with somebody else's arm on it."), SAY(NAN_, "b09", "I know that arm, Gristle. Does the boy know?"), SAY(GRISTLE, "b10", "Know what? Nothing to know. She hit her head. Come along."), CUT, GONE(NAN_), MEND, OPEN(2), GOTO(3),
	SAVE(3, "w2"), SHUT(2), SAY(BANDIT_, "b11", "They have done this before. Well, so have we!"), FIGHT(3, "thieves", 1), CLEAR(0), HUSH, SAY(GRISTLE, "b12", "Do you hear that? Somebody is counting. Two people. One, two, three."), HUSH,
	SAVE(-1, "forest"), FILM, VIEWS("menu"), SAY(TWINS_, "b13", "The King pays for one arm. We thought, one each. Then we fight about who gets the thumb."), SAY(GRISTLE, "b14", "They count together, under their breath. Hit the one who counts."), CUT, BOSS(BOSS_TWINS),
	CHOICE(TWINS_),
	IF(IF_STRUCK), SAY(GRISTLE, "b15", "One grave for two. As they wanted. Slightly mixed."), IF(IF_SPARED), SAY(TWINS_, "b16", "He let us go. Both of us. We have never been let go together before."),
	HUSH, SAY(NAN_, "b17", "It hesitated. That arm. Did you feel it? The old owner never did."), HUSH, PRIZE, END};

/* ------------------------------------------------ 3. Saint Nobody's */
static const Beat nobody[] = {
	SAVE(0, "w3"),
	FILM, VIEW(1.6f, 2.4f, -20.4f, 0, 1.2f, -8, 52), SAY(NOBODY_, "c01", "Under Saint Nobody's lie the dead of a hundred wars. They have paid the tax as well. They would like it back."),
	SAY(GRISTLE, "c02", "They do not bleed and they do not listen. My first marriage. Aim for the skull."), CUT,
	WAIT(1.5f), FIGHT(0, "dead1", 1), CLEAR(0), SAY(GRISTLE, "c03", "Lie down. Not you. Them."), OPEN(0), GOTO(1),
	SAVE(1, "w3"), SHUT(0), SAY(GRISTLE, "c04", "Do you feel that? The arm is pulling. It knows the way. That is not good. Is it? No."), WAIT(3), FIGHT(1, "dead2", .95f), CLEAR(0), HUSH, SAY(GRISTLE, "c05", "It scratched something on that pillar. O, S, R. Very childish. Come on."), MEND, OPEN(1), GOTO(2),
	SAVE(2, "w3"), SHUT(1), SAY(GRISTLE, "c06", "The old hospital. I learned here. Nobody ever left it cured. Nobody ever left it."), WAIT(2.5f), FIGHT(2, "dead3", .95f), CLEAR(1), SAY(GRISTLE, "c07", "When they hold on to you, kick. It is not rude. They are dead."), FIGHT(2, "plague", .9f), CLEAR(0),
	MEND, SAY(GRISTLE, "c08", "Somebody still sings in the chapel. Nobody has paid him since the flood."), OPEN(2), GOTO(3),
	SAVE(3, "w3"), SHUT(2), FIGHT(3, "dead4", .95f), CLEAR(0), HUSH,
	SAVE(-1, "crypt"), FILM, VIEWS("menu"), SAY(BONEKING_, "c09", "I know that arm. It was christened in this church. It dropped the candle."), SAY(GRISTLE, "c10", "He is old. He is confusing you with somebody. Smash the skull, quickly."), CUT, BOSS(BOSS_BONEKING),
	CHOICE(BONEKING_),
	IF(IF_STRUCK), SAY(BONEKING_, "c11", "Tell the boy to sit up straight."), IF(IF_SPARED), SAY(BONEKING_, "c12", "Mercy. He had it, too. Before. They cut it off him."),
	HUSH, SAY(GRISTLE, "c13", "What boy? No idea. The dead talk such nonsense. Do not look at me like that. Or like that. Tell it to stop pointing."), HUSH, PRIZE, END};

/* ------------------------------------------------ 4. The Cold Shoulder */
static const Beat shoulder[] = {
	SAVE(0, "w4"),
	FILM, VIEW(2.2f, 1.4f, -24.4f, -.4f, 3, -12, 50), SAY(NOBODY_, "d01", "The Cold Shoulder. Two soldiers hold the pass, and they have a hill, and on the hill they have stones."),
	SAY(GRISTLE, "d02", "Something is rolling. If it is round and bigger than you, step aside. That is all of my mountain lore."), CUT,
	CALL(setBoulders), FIGHT(0, "army1", .9f), CLEAR(0), SAY(GRISTLE, "d03", "I counted eight. The ninth must be around here somewhere."), OPEN(0), GOTO(1),
	SAVE(1, "w4"), SHUT(0), SAY(SOLDIER_, "d04", "Halt! This is a wall! The barrels are the wall! Archers!"), FIGHT(1, "archers", 1), CLEAR(1), SAY(GRISTLE, "d05", "You can strike arrows out of the air. No, really. The arm can. Let it."), FIGHT(1, "army3", .9f), CLEAR(0), MEND, OPEN(1), GOTO(2),
	SAVE(2, "w4"), SHUT(1), FILM, MEET(SMITH_, .5f, 2.4f), SAY(SMITH_, "d06", "Hooks. I forge hooks for the King. Four thousand, and every one for an arm. I have stopped asking."), SAY(SMITH_, "d07", "You are the one with the arm? Then hit something for me. They are coming in through the back."), CUT,
	FRIEND(SMITH_), FIGHT(2, "ember", .9f), CLEAR(0), FIGHT(2, "army2", .9f), CLEAR(0), HUSH, SAY(SMITH_, "d08", "Good arm. I shook that hand once. It said thank you. The rest of him never did."), HUSH, GONE(SMITH_), MEND, OPEN(2), GOTO(3),
	SAVE(3, "w4"), SHUT(2), SAY(GRISTLE, "d09", "Said thank you! The hand! Smiths. It is the smoke."), WAIT(2), FIGHT(3, "siege", .8f), CLEAR(0), HUSH,
	SAVE(-1, "snow"), FILM, VIEWS("menu"), SAY(COUNT_, "d10", "A peasant with a noble arm. How sad. Like a crown on a goat."), SAY(GRISTLE, "d11", "When the ice comes in a ring, leave the ring. I explain these things only once."), CUT, FIGHT(-1, "frost", 1.35f), CLEAR(0),
	CHOICE(COUNT_),
	IF(IF_STRUCK), SAY(COUNT_, "d12", "At last. It is warm."), IF(IF_SPARED), SAY(COUNT_, "d13", "You are sparing me? How very... I believe I am melting. Look away."),
	HUSH, SAY(GRISTLE, "d14", "All right. It belonged to somebody at court. Somebody quite high up. Eat your soup."), HUSH, PRIZE, END};

/* ------------------------------------------------ 5. The Long Bridge */
static const Beat bridge_[] = {
	SAVE(0, "w5"),
	FILM, VIEW(4.2f, 2.8f, -29.6f, -1, 1, -14, 54), SAY(NOBODY_, "e01", "The Long Bridge. To cross it you need a passport, a stamp, and two arms of your own."),
	SAY(GRISTLE, "e02", "There are holes in it. I mention it because of the people who are standing next to the holes."), CUT,
	WAIT(1), SAY(SOLDIER_, "e03", "Papers, please!"), FIGHT(0, "army2", .95f), CLEAR(0), SAY(GRISTLE, "e04", "Somebody down there is still falling. His papers follow, more slowly."), OPEN(0), GOTO(1),
	SAVE(1, "w5"), SHUT(0), FILM, MEET(BERTA_, .4f, 2.4f), SAY(BERTA_, "e05", "They took my brother's arm and sent him the bill. I have a mace. Shall we?"), SAY(GRISTLE, "e06", "At last, somebody who can hold a shield. Watch and learn."), CUT, FRIEND(BERTA_),
	FIGHT(1, "army3", 1.05f), CLEAR(1), FIGHT(1, "archers", 1), CLEAR(0), SAY(BERTA_, "e07", "Mind the gap! Oh. He did not mind the gap."), MEND, OPEN(1), GOTO(2),
	SAVE(2, "w5"), SHUT(1), FRIEND(BERTA_), SAY(BERTA_, "e08", "Here come the expensive ones."), FIGHT(2, "court2", 1), CLEAR(0), FIGHT(2, "brute", .9f), CLEAR(0), MEND, OPEN(2), GOTO(3),
	SAVE(3, "w5"), SHUT(2), FRIEND(BERTA_), FIGHT(3, "siege", .85f), CLEAR(0), HUSH, SAY(BERTA_, "e09", "I hold this end. You take the big black one. Give him my regards. In the teeth."), HUSH, GONE(BERTA_),
	SAVE(-1, "bridge"), FILM, VIEWS("menu"), SAY(MORCANT_, "e10", "Nobody passes. I have it in writing. I have it in stone. There, look."), SAY(GRISTLE, "e11", "Knock the steel off first. And when he has no arms left, do not let him talk to you."), CUT, BOSS(BOSS_MORCANT),
	CHOICE(MORCANT_),
	IF(IF_STRUCK), SAY(MORCANT_, "e12", "That arm. It knighted me. I would know that sloppy wrist anywhere."), IF(IF_SPARED), SAY(MORCANT_, "e13", "It shook my hand. It did that the first time, too. Before he went mad. Pass, then."),
	HUSH, SAY(GRISTLE, "e14", "Yes. All right. It is the King's. I cut it off myself. I will explain it on the way. It is a very long bridge."), HUSH, PRIZE, END};

/* ------------------------------------------------ 6. Crownsgate */
static const Beat gate_[] = {
	SAVE(0, "w6"),
	FILM, VIEW(1.8f, 2.2f, -21.4f, 0, 1.8f, -8, 50), SAY(GRISTLE, "f01", "He was a good boy with a bad temper. But that hand was kind. It would not sign a death warrant. It simply put down the pen."),
	SAY(GRISTLE, "f02", "So he told his surgeon to take it off. That was me. I kept it. Somebody had to."), SAY(NOBODY_, "f03", "Crownsgate, at night. The whole city is looking for an arm. There is a song about it already."), CUT,
	WAIT(1), SAY(BANDIT_, "f04", "That is him! That is the arm from the song!"), FIGHT(0, "thieves", 1), CLEAR(0), OPEN(0), GOTO(1),
	SAVE(1, "w6"), SHUT(0), SAY(JESTER_, "f05", "What has two arms, but only one of them is his? Take your time! They are not taking theirs!"), FIGHT(1, "arena1", 1), CLEAR(0), FIGHT(1, "court3", .95f), CLEAR(0), SAY(GRISTLE, "f06", "He is up on the roofs. He always is. Do not laugh, it only makes him worse."), MEND, OPEN(1), GOTO(2),
	SAVE(2, "w6"), SHUT(1), SAY(BERTA_, "f07", "You started without me? In a tavern?"), FRIEND(BERTA_), FIGHT(2, "arena2", 1), CLEAR(0), FIGHT(2, "tavern", 1.4f), CLEAR(0), HUSH, SAY(BERTA_, "f08", "Best evening I have had in years. I will pay for the table. And for the wall."), MEND, OPEN(2), GOTO(3),
	SAVE(3, "w6"), SHUT(2), FRIEND(BERTA_), SAY(JESTER_, "f09", "And now, for one night only, everybody I could find!"), FIGHT(3, "arena3", .95f), CLEAR(0), HUSH, GONE(BERTA_),
	SAVE(-1, "colosseum"), FILM, VIEWS("menu"), SAY(JESTER_, "f10", "It is his arm! The King's! He cuts off four thousand to replace the one that said no! Is that not the best joke?"), SAY(GRISTLE, "f11", "Strike back what he throws. And whatever he says about me is true."), CUT, BOSS(BOSS_JESTER),
	CHOICE(JESTER_),
	IF(IF_STRUCK), SAY(JESTER_, "f12", "I had one more. It was a good one. Knock, knock."), IF(IF_SPARED), SAY(JESTER_, "f13", "You let me live? And they say I am the funny one."),
	HUSH, SAY(GRISTLE, "f14", "Tomorrow the castle. If I should die there, Nan gets my leg back. It was hers."), HUSH, PRIZE, END};

/* ------------------------------------------------ 7. The Castle */
static const Beat castle_[] = {
	SAVE(0, "w7"),
	FILM, VIEW(3.6f, 2.2f, -22.4f, -.6f, 1.6f, -9, 50), SAY(NOBODY_, "g01", "The gate of the castle knows the arm. It opens. The doorman does not know it, and does not."), CUT,
	WAIT(1), SAY(SOLDIER_, "g02", "You are not on the list. Your arm is on the list. You are not on the list."), FIGHT(0, "court1", 1.1f), CLEAR(0), FIGHT(0, "court2", 1), CLEAR(0), OPEN(0), GOTO(1),
	SAVE(1, "w7"), SHUT(0), FILM, VIEW(6.6f, 2.6f, -4.4f, -5, 2, 6, 58), SAY(NOBODY_, "g03", "Four thousand arms hang in the great hall. Each has a little label. No, says every label."), VIEW(-6.6f, 1.7f, 5, 3, 2.4f, -4, 50), SAY(GRISTLE, "g04", "Those two there are from Lower Turnip. Wave to them. Go on. Look, yours does it by itself."), CALL(setWave), CUT,
	FIGHT(1, "court3", 1.05f), CLEAR(0), WAIT(1.2f), FILM, VIEW(3.9f, 1.75f, -.9f, 7.8f, 2.35f, -2.9f, 52), CALL(setClap), WAIT(3.4f), SAY(GRISTLE, "g05", "They are clapping. Do not turn round. Do not bow. You bowed."), CUT, HUSH, MEND, OPEN(1), GOTO(2),
	SAVE(2, "w7"), SHUT(1), SAY(NOBODY_, "g06", "The court has been dancing since spring. Nobody dares to be the first to sit down."), WAIT(2), FIGHT(2, "executioners", 1.05f), CLEAR(0), FIGHT(2, "storm", .95f), CLEAR(0), MEND, OPEN(2), GOTO(3),
	SAVE(3, "w7"), SHUT(2), FILM, MEET(BERTA_, .6f, 2.8f), IF(IF_KIND), SAY(BERTA_, "g07", "You left a lot of people alive. They are all downstairs. They have brought axes, and one of them a cake."), IF(IF_CRUEL), SAY(BERTA_, "g08", "I came alone. There was nobody left on the road to ask."), CUT, FRIEND(0),
	FIGHT(3, "court4", .95f), CLEAR(0), FIGHT(3, "siege", .85f), CLEAR(0), HUSH, SAY(GRISTLE, "g09", "Listen. I am old, and I say this once. You are not bad. There. Go."), HUSH, GONE(0), MEND,
	SAVE(-1, "throne"), FILM, VIEWS("menu"), SAY(KING_, "g10", "Four thousand and eleven arms! And the only one that fits walks in by itself!"), SAY(KING_, "g11", "Gristle, you old butcher! Come and sew!"), SAY(GRISTLE, "g12", "Go for the left one. For symmetry."), CUT, BOSS(BOSS_MADKING),
	CHOICE(KING_),
	END};      /* it goes on with one of the two below */
const Beat endCrown[] = {
	FILM, CALL(endCrowned), SAY(NOBODY_, "h01", "The crown rolled through the hall and stopped at your feet. Your right hand picked it up. You had not asked it to."), VIEW(-2.6f, 1.7f, -1.6f, .2f, 1.1f, 4.4f, 50),
	IF(IF_KIND), SAY(NOBODY_, "h02", "It has signed four thousand pardons since. It signs them in your sleep. You let it."), IF(IF_CRUEL), SAY(NOBODY_, "h03", "It has not signed anything since. It lies on the table at night and looks at you."),
	IF(IF_KIND), SAY(GRISTLE, "h04", "Long live the turnip king! Sit up straight. It drops the candle otherwise."), IF(IF_CRUEL), SAY(GRISTLE, "h05", "I have seen that look on a king before. I have kept the saw."), CUT, PRIZE, END};
const Beat endArm[] = {
	FILM, CALL(endThrone), SAY(GRISTLE, "h06", "Hold still. Both of you. I have waited twenty years to put this back."), VIEW(-.2f, 1.6f, 1.7f, .2f, 1.1f, 4.4f, 46), CALL(endCut), WAIT(1.6f),
	SAY(KING_, "h07", "It is warm. It is... oh. Oh no. What have I done? Four thousand? Give me a pen."), VIEW(2.4f, 1.8f, -1.4f, -.3f, 1.1f, 4.4f, 50), SAY(NOBODY_, "h08", "The King burned the law that same evening. He used his right hand. It dropped the candle, but on the right spot."),
	CALL(endHome), SAY(NOBODY_, "h09", "You went home to your turnips with one arm, and nobody in the village dared to count it."), SAY(GRISTLE, "h10", "I found you another one, by the way. It is a left. On the right side nobody will notice."), CUT, PRIZE, END};

const Chapter chapters[REGIONS] = {
	{"The spare arm", "How you came to it, and who wants it back", turnip, .72f, B_JUDGE, "Whom it cuts low loses his head", 4, 120, "One stroke, as he would do it", "He puts down the axe"},
	{"The doctor in the cage", "Bandits, bombs, and a woman you should not marry", wood, .85f, B_GALE, "Every third swing sends out a wind", 9, 160, "Both, quickly", "Let them count to three and run"},
	{"The dead want it back", "Down into Saint Nobody's, with a bad feeling in one arm", nobody, .92f, B_RAISE, "Every eighth you kill fights for you", 13, 200, "Break the skull for good", "Let him sit down again"},
	{"Stones, soup and a Count", "Over the pass, if the pass lets you", shoulder, 1.02f, B_WINTERGUARD, "Its parry freezes everybody near you", 17, 240, "Leave him to the frost", "Take his coat, leave his head"},
	{"Two hundred steps", "The bridge has holes. So have the people on it", bridge_, 1.15f, B_FORTRESS, "Nothing throws you down any more", 21, 280, "Nobody passes, says he", "Shake his hand"},
	{"The best joke in town", "Crownsgate by night, and everybody knows a song about you", gate_, 1.3f, B_LOOSE, "Heads it cuts off explode", 26, 340, "End the show", "Let him have the last laugh"},
	{"Four thousand and eleven", "The King would like his arm back", castle_, 1.35f, -1, "", 31, 800, "Take the crown", "Give the arm back"},
};
