/* The sheet behind button 1: what is special about a thing, how to use it well, and where it comes from. */
#include "info.h"
#include "armoury.h"
#include "challenge.h"
#include "dress.h"
#include "rules.h"
#include "sound.h"
#include "mind.h"
#include "trial.h"
#include "ui.h"
#include <wiiuse/wpad.h>
#include <string.h>
#include <stdio.h>

struct Tale { u8 id; const char *special, *use, *lore; };
static const Tale arms[] = {
	{W_SWORD, "The measure of all others: no weakness, no trick. It follows your hand at once.", "Lead with the edge, not the flat. Mix cuts and thrusts, and parry: every parry opens him for a moment.", "The smith makes ten a week. Nine come back."},
	{W_AXE, "Very heavy. A clean swing goes through a body and on into the next one.", "Begin the swing early, it lags behind your hand. Rest between blows: it eats your breath.", "It was made for oaks. Oaks do not run away."},
	{W_MACE, "Crushes. Armour hardly helps against it, and a full blow knocks a man over.", "Use it on plate and mail. It cuts nothing off, so go for the head.", "Bishops carried it, because a bishop may not shed blood. They found it splashes anyway."},
	{W_SPEAR, "The longest reach there is. A thrust finds its way past armour.", "Push it straight forward and keep him at the point. If he gets inside, kick or shove him out again.", "The oldest idea in the world: stand further away."},
	{W_DAGGER, "As quick as your hand. It finds gaps in armour better than anything else, and its wounds go on bleeding.", "Step in right after his blow, stab two or three times, step out. Do not try to block with it.", "It cuts bread, too. Do not ask."},
	{W_DUAL, "One blade guards while the other cuts. The best guard of all blades.", "Tilt the Nunchuk to guard with the left one, Z cuts with it.", "He could not decide in the shop."},
	{W_GREAT, "Long and heavy. One swing goes through a whole crowd.", "Let them come together, then swing wide. Against a single quick man keep your distance.", "It needs two hands, and so do those it meets."},
	{W_HALBERD, "An axe and a spear on one pole, with the reach of both.", "Thrust while they come, swing when they stand. Close to you it is only a stick.", "A committee designed it. For once that went well."},
	{W_HAMMER, "Breaks plate in a few blows and throws men on their backs.", "One blow at a time. Wait until he has missed, then bring it down.", "It has no edge. Nobody has complained so far."},
	{W_FLAIL, "The ball has a will of its own and goes round shields and blades.", "Keep it moving in circles. It is a bad guard, so carry a shield or keep turning.", "The first man who used it hit himself. So did the second."},
	{W_RAPIER, "All point: long, light and never tired.", "Thrust straight and fast at the neck, the armpit, the face. Its cuts are weak.", "From the south, where they apologise before they kill you."},
	{W_SCIMITAR, "Light and keen. It cuts harder while you are moving.", "Never stand still: walk round him and cut in passing.", "It came with a sailor and stayed without him."},
	{W_FALX, "The edge is on the inside. It hooks round a guard and takes limbs easily.", "Swing at arms and legs, and pull towards you.", "Farmers made it from a sickle. Then the tax collector came."},
	{W_CLEAVER, "Short and thick. It takes limbs easily, and its wounds go on bleeding.", "Get very close. One good chop, then wait and let him bleed.", "The butcher wants it back. The butcher is patient."},
	{W_CLUB, "A full blow knocks men over. It costs almost nothing.", "Swing wide to knock him down, then finish him on the ground.", "It grew by itself. The best weapons do."},
	{W_TORCH, "Weak blows, but whatever it touches may burn.", "Touch him once and back away. Fire does the rest.", "It is dark in the arena at night. That was the excuse."},
	{W_SCYTHE, "Takes legs like grass and goes through more than one body.", "Swing low and wide. Up close it is useless, so step back.", "Somebody tall in black asked for it. He said he can wait."},
	{W_FISH, "It knocks men over. They will not talk about it.", "Swing it like a club. The crowd is on your side.", "Fresh this morning. That was four mornings ago."},
	{W_EMBER, "A longsword that always burns.", "Fight as with a sword. Give the fire time to work.", "Forged for a king who feared the dark. He got used to it later. He had to."},
	{W_FROSTBRAND, "Those it wounds slow down.", "Wound him first, then take your time: he cannot answer quickly any more.", "The Cold Count kept it in a barrel of water. The barrel is still frozen."},
	{W_KINGSWORD, "Better than a longsword in every way, and it goes through more than one body. It hurts the dead most of all.", "It forgives nearly everything. Attack.", "The king said nobody can lift it. He never let anybody try."},
	{W_BONESAW, "Takes limbs easily and leaves wounds that bleed.", "Short reach: step in, one long draw across an arm or a leg, step out.", "From a doctor who never lost a patient. Only parts of him."},
	{W_KATANA, "After a moment of rest its first cut is far stronger.", "Hold it still for a second, then one clean cut. Then wait again.", "It travelled for two years to get here. It is not impressed."},
	{W_PICK, "One steel beak that opens plate faster than anything else.", "Aim at armour, two or three blows on the same place. It can stay stuck in things.", "For opening things that do not want to be opened."},
	{W_STAR, "Knocks men over like a mace, and its wounds bleed.", "Heavy blows from the side, then step back and let him bleed.", "Its name is prettier than its work."},
	{W_TRIDENT, "Three points: a wide thrust that bleeds. Blades get caught in its fork.", "Keep him at the end of it. Hold it across to block, it is good at that for a pole.", "The fisherman retired. The fish did not send a card."},
	{W_SICKLES, "They hook behind every guard and take legs easily.", "Stay very close and low. The left one guards when you tilt the Nunchuk, Z cuts with it.", "Two sisters owned one each. They do not talk any more."},
	{W_ANCHOR, "The hardest blow in the game. Nobody stays on his feet.", "Start the swing long before he arrives, and never swing twice in a row when you are tired.", "The ship is still looking for it, somewhere out there."},
	{W_PAN, "A surprisingly good guard. A blow on the head stuns.", "Block, then ring his bell. While he is stunned everything hits.", "Tilda wants it back by dinner."},
	{W_FLAMBERGE, "Whoever blocks it loses his breath, and its wounds bleed.", "Keep hitting his guard until he is out of breath, then cut.", "The waves have no purpose, said the smith. The smith lied."},
	{W_THIRST, "What they lose, you get: every wound heals you a little.", "Do not hide when you are hurt. Attack.", "It was very thirsty when they found it. So was the man beside it."},
	{W_STORM, "Thrown, it comes back into your hand. It strikes with lightning that jumps to the next one.", "Hold B and swing to throw it, then fight with your feet until it is back.", "Found in a crater. It was humming."},
};
static const Tale lids[SHIELDS] = {
	{SHIELD_ROUND, "All-round shield. The best one to throw: it hits hardest and flies well.", "Hold it where his blade comes from. B and Z throw it, B picks it up again.", "A lid with a handle. The pot is missing."},
	{SHIELD_BUCKLER, "Small shield. Moved into a blow it parries, and it bashes again very quickly. You are a little faster on your feet.", "Do not hide behind it, it is too small for that. Move it to meet the blade, then hit back at once.", "For those who trust their eyes. There are fewer of them every year."},
	{SHIELD_HEATER, "All-round shield. The best one to throw: it hits hardest and flies well.", "Hold it where his blade comes from. B and Z throw it, B picks it up again.", "Every knight in every picture has one. The painter had only one, too."},
	{SHIELD_KITE, "Large shield. It covers far more, a blow on it costs less breath, and its bash knocks men over. You walk slower.", "Stop a blow or two, but do not only hide: every blow you just take costs more breath. Then bash with Z and finish him on the ground.", "Long enough for the knees. The knees asked for it."},
	{SHIELD_TOWER, "Large shield. It covers far more, a blow on it costs less breath, and its bash knocks men over. You walk slower.", "Stop a blow or two, but do not only hide: every blow you just take costs more breath. Then bash with Z and finish him on the ground.", "It was a door. Somewhere a house is cold."},
	{SHIELD_PAVISE, "Large shield. It covers far more, a blow on it costs less breath, and its bash knocks men over. You walk slower.", "Good against archers. Too heavy to throw far, so keep it.", "Made to hide a crossbow man. He is not in there any more, we looked."},
	{SHIELD_SPIKED, "All-round shield with a spike: its bash wounds, and it flies well.", "Push Z when he is close. Again. And again.", "For friendly people in a crowd."},
};
static const Tale none_ = {0, "Both feet light and the left hand free.", "Parry with the blade and step aside. You still have the kick.", "Brave, they will say. At the funeral."};
static const Tale blades[FXS] = {
	{FX_NONE, "Plain steel, no gift.", "Nothing to think about.", "It has always been enough."},
	{FX_FIRE, "Those you wound burn for a few seconds.", "One wound each, then on to the next one. The fire works alone.", "It has to be fed. It is not picky."},
	{FX_FROST, "Those you wound slow down.", "Good against quick men and big ones: slow means late.", "A gift from a cold man."},
	{FX_POISON, "Those you wound lose health for a long time.", "Scratch him and keep away. Nothing works longer.", "Mixed by a cook who was let go."},
	{FX_LEECH, "Each wound you cause heals you a little.", "Many wounds, many sips: best on a quick weapon.", "The barber recommends it. The barber has the leeches."},
	{FX_THUNDER, "Jumps from the one you wound to another one near him.", "Stay where they stand close together.", "Do not carry it in the rain. Do carry it in the rain, if you hate your neighbour."},
	{FX_HOLY, "Hurts and burns the dead. Against the living each wound gives you a little breath back.", "Take it into the crypt.", "It glows a little when somebody lies."},
};
static const Tale left[] = {
	{0, "Your left hand stays free. Things you find can still be picked up.", "Good with two-handed weapons.", "An open hand is a friendly sign. Once."},
	{1, "Four bottles. They break on the first head.", "Z or 2 throws one. Good to disturb somebody who winds up.", "All empty. Sadly."},
	{2, "Three rocks, harder than bottles.", "Throw at the head from near by.", "The country is full of them. Nobody has ever run out."},
	{3, "Five knives that stay in whatever they hit.", "Throw while he walks towards you, then draw even.", "The cook counts them every evening."},
	{4, "Three axes that can take a limb.", "Aim at arms and legs, not at plate.", "They fly straight. Whoever throws them rarely walks straight."},
	{5, "Two bombs for a whole group.", "Throw it early and step away. It does not know whose side it is on.", "Count to three, but not aloud."},
};
static const Tale suit[ARMOR_SETS] = {
	{0, "No weight at all: quickest feet, longest breath, no protection.", "Only for those who do not get hit.", "Light feet, long breath, short life."},
	{0, "A little protection for very little weight.", "Goes with quick weapons.", "Better than skin. It used to be skin."},
	{0, "Stops edges well. Blunt weapons go right through it.", "Good against swords, bad against hammers.", "Thirty thousand rings. One of them is always loose."},
	{0, "Cuts slide off until it has been knocked off. It is heavy: slower feet, less breath.", "Take short fights. Points find the gaps, hammers break it.", "Two men have to help you into it. One has to stay."},
	{0, "The strongest there is, and lighter than plate for what it does.", "Wear it when you are done with being careful.", "Everybody will want it. That is the trouble with it."},
	{0, "Light, and tougher than it looks.", "A good middle for people who move a lot.", "Somebody grew it himself."},
};
static const Tale size_[3] = {
	{0, "Fast feet and long breath, but less health, and heavy weapons drag.", "Dagger, rapier, scimitar, two sickles.", "He eats standing up."}, {0, "Good at everything, best at nothing.", "Any weapon.", "The tailor has him on the wall as a pattern."},
	{0, "More health, hard to shake, strong with heavy weapons. Slow, and short of breath.", "Great axe, hammer, anchor, and a large shield.", "The chair did not survive."}};
static const char *const trialUse[] = {
	"Wait until two or three hang side by side, then take them with one wide swing. Rows double and triple your points.", "Slow down. Look at the whole line first, turn the blade along it, then draw through in one movement.", "Swing when the ring closes, not when the arrow leaves. One clean swing sends it back, waving about does not.",
	"Turn the blade flat and take a whole row of heads at once. Pull your swing up when somebody has his arms raised.", "Hold the remote still on the mark, then one quick flick forward. The next knife is ready once your hand has come to rest.", "The arrow shows where his blow goes. Swing against it just before it arrives: holding still only blocks.",
	"You need space more than kills. Step aside, let them run past, and take one at a time from the edge of the group.", "Swing slowly and straight. The first pin should be hit a little beside the middle, then the others fall by themselves.", "Look first: who smiles too much or hides a hand did not come for a title. For the others, rest the blade softly on one shoulder, then the other."};

static struct { const char *title, *special, *use, *lore, *atlas, *pic; InfoBar bar[5]; int bars, weapon; bool on, game; } now; static bool open_; static float in;
static char words[3][240];
bool infoOffered() { return now.on; }
bool infoOpen() { return open_; }
void infoClear() { now.on = false; }
void infoOffer(const char *title, const char *special, const char *use, const char *lore, const char *atlas, const char *pic, const InfoBar *bar, int bars) {
	now = {title, special, use, lore, atlas, pic, {}, bars, -1, true, false}; for (int i = 0; i < bars && i < 5; i++) now.bar[i] = bar[i];
}
void infoWeapon(int id) {
	if (id < 0 || id >= W_ALL) return; const Weapon &W = weapons[id]; const Tale *t = NULL; for (auto &a : arms) if (a.id == id) t = &a;
	const InfoBar b[5] = {{"Reach", W.show[0] * .1f}, {"Speed", W.show[1] * .1f}, {"Power", W.show[2] * .1f}, {"Guard", W.show[3] * .1f}, {"Breath", W.show[4] * .1f}};
	if (t && W.shield <= 0) snprintf(words[0], sizeof words[0], "%s No shield goes with it.", t->special);
	infoOffer(W.name, t ? W.shield > 0 ? t->special : words[0] : W.desc, t ? t->use : NULL, t ? t->lore : NULL, NULL, NULL, b, 5); now.weapon = id;
}
int shieldBars(int kind, InfoBar out[5]) {
	const bool no = kind < 1 || kind >= SHIELDS; const ShieldKind &K = shieldKinds[shieldClass(kind)]; const float v[5] = {K.size * .70f, .95f / (1 + K.cost), K.bash * .62f, K.hit * K.fly * .66f, (K.feet - .75f) * 2.6f}; static const char *const n[5] = {"Cover", "Breath", "Bash", "Throw", "Feet"};
	for (int i = 0; i < 5; i++) out[i] = {n[i], no ? (i == 4 ? .72f : 0) : clampf(v[i], 0, 1)};
	return 5;
}
void infoShield(int kind) {
	const Tale *t = &none_; for (auto &s : lids) if (s.special && s.id == kind) t = &s;
	const Ware w = wareOf(SL_SHIELD, t == &none_ ? SHIELDS - 1 : kind - 1); InfoBar b[5]; const int n = shieldBars(t == &none_ ? 0 : kind, b); infoOffer(w.name, t->special, t->use, t->lore, w.atlas, w.pic, b, n);
}
void infoWare(int slot, int item) {
	if (slot == SL_WEAPON) { for (int id = 0; id < W_ALL; id++) if (wareWeapon(id) == item) infoWeapon(id); return; }
	if (slot == SL_SHIELD) { infoShield(item + 1); return; }
	const Ware w = wareOf(slot, item); const Tale *t = slot == SL_FX && item < FXS ? &blades[item] : slot == SL_OFF && item < (int)(sizeof left / sizeof left[0]) ? &left[item] : slot >= SL_CHEST && slot <= SL_LEGS && item < ARMOR_SETS ? &suit[item] : slot == SL_BUILD ? &size_[item % 3] : NULL;
	if (t) { infoOffer(w.name, t->special, t->use, t->lore, w.atlas, w.pic); return; }
	if (slot == SL_HELM) {
		Worn q = {}; warePut(q, SL_HELM, item); static const char *const hard[ARMOR_SETS] = {"No protection for your head at all.", "Soft: takes the worst out of one blow.", "Good against edges, less against hammers.", "Steel: stops cuts until it is knocked off.", "The strongest a head can wear.", "Light and fairly tough."};
		infoOffer(w.name, hard[q.armor[A_HELM] < ARMOR_SETS ? q.armor[A_HELM] : 0], item ? "A helmet falls off before the head does. Until then a blow on the head is only a blow." : "Mind your head. It comes off.", w.text, w.atlas, w.pic); return;
	}
	infoOffer(w.name, slot == SL_SIGN ? "It is painted on your shield and hangs beside your gold." : "Only for the looks. It changes nothing in a fight.", NULL, w.text, w.atlas, w.pic);
}
void infoFoe(const Foe &f) {
	const Weapon &W = weapons[f.kit.weapon]; int hard = 0; for (int a : {A_CHEST, A_SHOULDERS, A_ARMS, A_LEGS}) hard += f.kit.armor[a] >= AR_MAIL; const bool lid = f.kit.shield && W.shield > 0;
	const char *a = hard > 1 ? "Good armour: crush it, or push the point into the gaps." : "Little armour: a clean cut does it.";
	const char *b = lid ? "Strike round his shield, or kick it aside." : W.z1 > 1.25f ? "Long reach: get past the point and stay close." : W.heavy ? "Slow, heavy blows: step aside, do not block." : W.z1 < .6f ? "Short reach: keep your distance and use yours." : "Parry, then strike at once.";
	snprintf(words[0], sizeof words[0], "Weapon: %s%s. %s", W.name, lid ? " and shield" : "", f.health * f.tough > 1.25f ? "Takes a lot of beating." : f.health * f.tough < .8f ? "Does not take much." : f.speed > 1.1f ? "Quick on the feet." : "Takes about as much as you do."); snprintf(words[2], sizeof words[2], "%s%s%s", f.hint ? f.hint : "", f.hint && *f.hint ? ". " : "", b); snprintf(words[1], sizeof words[1], "%s %s", words[2], a);
	infoOffer(f.name, words[0], words[1], NULL, "icons", "skull"); now.game = true;
}
void infoTrial(int i) {
	const Trial &T = trials[i]; static_assert(sizeof trialUse / sizeof trialUse[0] == CHALLENGES, "one each");
	snprintf(words[0], sizeof words[0], "%s. %s. %s.", T.how[0] ? T.how[0] : "", T.how[1] ? T.how[1] : "", T.how[2] ? T.how[2] : ""); infoOffer(T.name, words[0], trialUse[i], NULL, "icons", T.icon); now.game = true;
}
void infoStep(const Nav &nav) {
	bool one = false; for (auto &p : pads) one |= p.conn && p.down & WPAD_BUTTON_1;
	if (open_ ? one || nav.ok || nav.back || !now.on : one && now.on) { open_ = !open_; in = 0; play(open_ ? U_CARD : U_BACK); }
}
void infoDraw(float dt) {
	if (!open_ || !now.on) return;
	in = fminf(1, in + dt * 7); const float e = 1 - (1 - in) * (1 - in), w = 520, x = 320 - w * .5f, h = 384, y = 26 + 24 * (1 - e); gfx2D(); rect(-200, -20, 1040, 520, {10, 5, 8, (u8)(170 * e)}); uiNine("paper", x, y, w, h, 30);
	const bool sword = now.weapon >= 0; float tx = x + 34; if (sword) uiWeapon(now.weapon, x + w - 176, y + 14, 146); else if (now.pic) { const bool ink = !strcmp(now.atlas, "icons"); uiPicMid(now.atlas, now.pic, x + 62, y + 50, 54, 54, ink ? INKRED : Col{255, 255, 255, 255}); tx = x + 98; }
	fitText(F_TITLE, tx, y + 28, 40, x + w - 30 - tx - (sword ? 150 : 0), INKRED, -1, now.title); float ly = y + 86;
	if (now.bars) { const float bw = (w - 68) / now.bars; for (int i = 0; i < now.bars; i++) { const float X = x + 34 + i * bw; text(F_TEXT, X, ly, 18, INK, -1, "%s", now.bar[i].name); rect(X, ly + 22, bw - 12, 9, {61, 33, 23, 90}); rect(X + 1, ly + 23, (bw - 14) * clampf(now.bar[i].is, 0, 1), 7, INKRED); } ly += 42; }
	const struct { const char *head, *s; } part[3] = {{"What is special", now.special}, {now.game ? "How to win" : "How to use it", now.use}, {"They say", now.lore}};
	float z = 21; for (int tries = 0; tries < 5; tries++) { float need = 0; for (auto &p : part) if (p.s && *p.s) need += 24 + uiWrapN(F_TEXT, z, w - 68, p.s) * z * 1.0f + 9; if (ly + need <= y + h - 20) break; z -= 1; }
	for (auto &p : part) if (p.s && *p.s) { text(F_TITLE, x + 34, ly, 23, INKRED, -1, "%s", p.head); uiWrap(F_TEXT, x + 34, ly + 24, z, w - 68, INK, -1, p.s, 1.0f); ly += 24 + uiWrapN(F_TEXT, z, w - 68, p.s) * z + 9; }
	rect(-200, 432, 1040, 60, {20, 9, 13, (u8)(255 * e)}); uiKeys("pad_updown Next   1 Close");
}
