/* What a blow does to a body, and everything that can happen to a fighter because of it. */
#include "rules.h"
#include "solid.h"
#include "heart.h"
#include "style.h"
#include "fx.h"

/* A swing needs a moment before the next one. Shaking the remote leaves no force in the blade. */
/* between two players a spear keeps the other away all by itself, so there its point does less */
float thrustOf(const Fighter &f) { return weapons[f.weapon].stab * (!f.player ? 1 : weapons[f.weapon].kind != K_POINT ? game.mode == G_OPEN && !game.versus ? weapons[f.weapon].twoHanded ? 2.05f : 1.25f : 1 : game.versus ? weapons[f.weapon].twoHanded ? .95f : 1.f : game.mode == G_OPEN ? weapons[f.weapon].twoHanded ? 2.05f : 1.35f : weapons[f.weapon].twoHanded ? 1.7f : 1.25f); }   /* against a crowd a thrust has to be worth it: it meets only one man */
/* two players against each other: what one weapon has too much of and the other one lacks, from TABLE=1 tools/sim/sim.sh 4. In the order of weapons.h */
static const float duelForce[WEAPONS] = {1, 1, 1.05f, 1, .56f, .64f, .97f, 2.05f, 1.2f, 1.61f, 1.06f, .90f, .69f, .86f, 1.58f, 1.5f, 1.25f};
/* the same for the fish and what stands behind it */
static float duelOther(int w) {
	switch (w) { case W_FISH: return 1.65f; case W_TITAN: return .55f; case W_EMBER: return .80f; case W_FROSTBRAND: return .87f; case W_KINGSWORD: return .68f; case W_BONESAW: return .72f; case W_KATANA: return .55f; case W_PICK: return .90f; case W_STAR: return .75f; case W_TRIDENT: return .80f; case W_SICKLES: return 1.4f; case W_ANCHOR: return 1.25f; case W_PAN: return 1.35f; case W_FLAMBERGE: return .83f; case W_THIRST: return 1.05f; case W_STORM: return 1.22f; }
	return 1;
}
float force(const Fighter &f) { return (!game.versus ? 1 : f.weapon < WEAPONS ? duelForce[f.weapon] : duelOther(f.weapon)) * (1 - .9f * clampf((f.rush - .6f) * 1.6f, 0, 1)) * (.35f + .65f * fminf(1, f.stamina * 3)); }

/* ------------------------------------------------------------------ limbs, armour, things in the hand */
/* still there, in one piece and with its bone whole; a limb is its lower half and what that hangs on */
bool intact(const Fighter &f, int low) { int up = parentOf[low]; return has(f.c, low) && bodies[f.c.body[low]].gen == 0 && !(f.broken & (1 << low | 1 << up)); }
void dropShield(Fighter &f) {
	int s = f.c.body[SHIELD]; for (auto &j : joints) if (j.used && j.b == s) j.used = false;
	detach(f.c, v3(0, 1, 0)); f.hasShield = false;
}
void dropWeapon(Fighter &f, V3 v) {
	if (f.held >= 0) { Body &b = bodies[f.held]; b.owner = OWN_LOOSE; b.dyn = true; b.asleep = false; b.v = v; b.w = v3(rnd2(), rnd2(), rnd2()) * 4; b.hold = 4; }
	else if (f.weapon != W_FIST) {
		int i = itemNew(f.weapon, f.hand, gripOf(f, f.q), v, v3(rnd2(), rnd2(), rnd2()) * 7); if (i >= 0) { items[i].stained = f.stained; items[i].fx = f.kit.fx; }
	}
	f.held = -1; f.weapon = W_FIST; f.two = f.charged = false; f.charge = 0; f.stained = 0;
}
/* the dead of the open fights leave their weapons to the others; in a duel they keep lying as in the first game */
void dropAll(Fighter &f) {
	if (!game.disarm) return;
	if (f.weapon != W_FIST || f.held >= 0) dropWeapon(f, f.vel + v3(rnd2(), .8f, rnd2()));
	if (f.knives > 0) { int i = itemNew(f.kit.off, f.pos + v3(0, .7f, 0), QID, v3(rnd2(), 1, rnd2())); if (i >= 0) items[i].count = f.knives; f.knives = 0; }
}
void giveWeapon(Fighter &f, int id, int fx) {
	if (f.held >= 0) { bodies[f.held].owner = OWN_LOOSE; bodies[f.held].dyn = true; f.held = -1; }
	f.weapon = id; f.kit.fx = fx ? fx : weapons[id].fx; f.two = f.charged = false; f.charge = 0; f.stained = 0; f.shield.p.y = -1; f.dull = fmaxf(f.dull, .1f);
	f.ball = f.hand + v3(0, -CHAIN, 0); f.ballV = v3(0, 0, 0); if (!f.player) minds[f.id].list = NULL;
	if (weapons[id].twoHanded && f.hasShield) dropShield(f);
}
void countLimbs(Fighter &f) {
	bool r = intact(f, FARM_R), l = intact(f, FARM_L);
	f.arms = r + l; f.legs = intact(f, SHIN_L) + intact(f, SHIN_R);
	if (!l && f.hasShield && has(f.c, SHIELD)) dropShield(f);
	f.hasShield = has(f.c, SHIELD);
	bool hand = !(f.lefty ? l : r);                                /* the hand that held the weapon is gone */
	if (!r && l && !f.lefty) { f.lefty = true; if (f.hasShield) dropShield(f); }   /* the shield has to go to free the hand */
	else if (r && !l && f.lefty) f.lefty = false;                  /* a left-handed player */
	if (hand && game.disarm && !f.player) dropWeapon(f, v3(rnd2(), 1.5f, rnd2()));  /* players just take it in the other hand */
	f.armed = r || l;
	if (!f.armed && f.weapon != W_FIST && game.disarm) dropWeapon(f, v3(rnd2(), 1.5f, rnd2()));
}
void takeArmor(Fighter &f, int bone, V3 vel, int by) {
	if (bone == HELMET) bone = HEAD;
	f.armor[bone] = 0; int slot = slotOf[bone]; V3 at = has(f.c, bone) ? bodies[f.c.body[bone]].pos : f.pos;
	if (bone == HEAD) {
		if (!has(f.c, HELMET)) return;
		int h = f.c.body[HELMET]; for (auto &j : joints) if (j.used && j.b == h) j.used = false;
		detach(f.c, vel * .35f + v3(0, 2, 0));
	} else if (armorFalls(f.c, bone, vel * .3f + v3(0, 1.5f, 0)) < 0) return;
	event(E_ARMOR, by, f.id, at, 0, slot, norm(vel)); sparks(at, 8); play(S_CLANG, .8f, .7f);
}
void burstOpen(Fighter &f) { V3 at = f.pos + v3(0, 1, 0); f.mods.flags &= ~MF_BLAST_KILL; blast(at, 1.9f, 9, f.lastBy); }

/* ------------------------------------------------------------------ states of a fighter */
/* some blows go on whatever happens */
static bool unmoved(const Fighter &f, float t) {
	const Mind &m = minds[f.id];
	/* a blow that is already on its way comes, unless something heavy stops it; who has learnt it does not let the last moment of his warning be spoilt either */
	if (!f.player && game.mode == G_OPEN && f.type && f.legs == 2 && t < .62f && (m.st == M_SWING || (m.st == M_WIND && f.type->skill >= .4f && m.t > m.dur * .62f))) return true;
	return !f.player && (m.st == M_WIND || m.st == M_SWING) && (f.mods.flags & MF_FEARLESS || (m.list && m.now >= 0 && m.now < m.n && m.list[m.now].flags & AT_ARMORED));
}
void stagger(Fighter &f, float t) {
	if (f.safe > 0) return;
	t *= builds[f.kit.build].stag * f.mods.steady; if (t < 1.0f && unmoved(f, t)) return;
	if (!f.player && game.mode == G_OPEN && f.type && t > .15f) { Mind &m = minds[f.id]; if (t < .9f) t /= 1 + m.poise * f.type->skill; m.poise = fminf(3, m.poise + 1); }
	f.stagger = fmaxf(f.stagger, t);
}
/* the computer is open while it staggers; a player's hand would just go on, so it goes numb for a moment */
void stun(Fighter &f, float t) { if (game.versus && human(f)) f.stun = fmaxf(f.stun, t * builds[f.kit.build].stag); }
void pushBack(Fighter &f, V3 push) { if (f.safe <= 0) f.push += v3(push.x, 0, push.z) * weightOf(f); }
/* blood comes back, and what the limbs took is forgotten bit by bit; what is off or broken stays so */
void heal(Fighter &f, float x) {
	if (f.state != ALIVE || x <= 0) return;
	f.blood = fminf(1, f.blood + x / f.mods.health); for (int i = 0; i < HELMET; i++) if (has(f.c, i)) bodies[f.c.body[i]].dmg *= fmaxf(0, 1 - x);
}
void knockDown(Fighter &f, V3 push, float t, int by) {
	if (f.state != ALIVE || f.fallen > 0 || f.safe > 0 || (drill.on && f.player)) return;
	if (f.mods.flags & MF_STEADY) { pushBack(f, push * .4f); stagger(f, .4f); return; }
	tumble(f.c, v3(push.x, fmaxf(push.y, .8f), push.z)); f.fallen = t; f.rising = 0; f.dodge = 0; f.push = v3(0, 0, 0); f.status[ST_DOWN] = t; f.dose[ST_DOWN] = 1; f.statusBy[ST_DOWN] = by;
	f.kick = f.bash = -1; f.charge = 0; f.charged = false; minds[f.id].st = M_STAGGER; minds[f.id].t = 0; minds[f.id].token = false;
	event(E_KNOCK, by, f.id, f.pos, len(push), 0, norm(push)); jolt(f, 1); buzz(f, .3f);
}
bool disarm(Fighter &f, V3 fly, int by) {
	if (!game.disarm || f.weapon == W_FIST || f.mods.flags & MF_KEEP || f.state != ALIVE || f.safe > 0) return false;
	int w = f.weapon; V3 at = f.hand; dropWeapon(f, fly); event(E_DISARM, by, f.id, at, 0, w, norm(fly));
	play(S_CLANG, .8f, 1.4f); if (by >= 0) tell(fighters[by], f, "DISARMED", "YOUR WEAPON IS GONE - B picks up"); return true;
}
void kill(Fighter &f, float wait, int by, int how) {
	if (f.state != ALIVE) return;
	if (f.type && !f.player && f.type->refuse && f.type->refuse(f, by, how)) return;     /* bones that rise again, bosses who go on without arms */
	if (f.mods.flags & MF_SECOND_LIFE && has(f.c, HEAD) && f.arms + f.legs == 4 && has(f.c, CHEST)) {
		f.mods.flags &= ~MF_SECOND_LIFE; f.blood = .5f; f.stamina = 1; clearStatus(f); f.safe = 1.5f; event(E_SECOND, f.id, by, f.pos); say(f, "NOT YET", SAY_GOOD); return;
	}
	Fighter *A = by >= 0 ? &fighters[by] : NULL;
	f.state = DYING; f.timer = game.mode == G_OPEN && !f.player ? wait * .45f : wait; f.lastBy = by; minds[f.id].token = false;
	if (A) { A->kills++; if (A->player && A != &f) game.kills++; }
	event(E_KILL, by, f.id, f.pos + v3(0, 1.2f, 0), 0, how); if (len(acts[f.id].fall) > 2.7f && how == K_BY_CRUSH) f.timer = fminf(f.timer, .04f);   /* the big hammers carry him off his feet */
	for (auto &b : bodies) if (b.used && b.owner == f.id) b.hold = 5;
	if (f.status[ST_SLOW] > 0 && how != K_BY_FIRE) { chips(f.pos + v3(0, 1, 0), v3(0, 1, 0), 24, {190, 226, 255, 255}); f.timer = 0; }
	if (A && A->mods.flags & MF_BLAST_KILL && A != &f && how != K_BY_BLAST) burstOpen(f);
}
void wound(Fighter &f, float x, int by, int how) {
	if (x <= 0 || f.state != ALIVE || f.safe > 0 || (drill.on && f.player)) return;
	const bool blow = by >= 0 && how != K_BY_FIRE && how != K_BY_POISON && how != K_BY_BLOOD; Fighter *A = by >= 0 && by != f.id ? &fighters[by] : NULL;
	if (A) x *= A->mods.damage; if (f.player && f.id < 2 && furies[f.id].on) x *= .4f;
	f.blood -= x / f.mods.health; if (blow || x > .02f) f.hurtAgo = 0;
	if (A) f.lastBy = by; else if (f.lastBy >= 0 && f.lastBy != f.id) A = &fighters[f.lastBy];       /* whoever opened the wound */
	if (blow && A && by != f.id) {
		if (A->mods.leech > 0) heal(*A, x * A->mods.leech);
		if (f.mods.thorns > 0 && A->state == ALIVE) { A->blood = fmaxf(.02f, A->blood - x * f.mods.thorns / A->mods.health); A->hurtAgo = 0; }
	}
	if (f.blood > 0) return;
	f.blood = 0;
	if (how != K_BY_FIRE && heartYields(f)) return;
	if (f.type && !f.player && f.type->mercy > 0 && !heartSeed(f.id) && f.begging <= 0 && game.mode == G_OPEN && f.legs == 2 && f.arms > 0 && f.fallen <= 0 && how != K_BY_FIRE && rnd() < f.type->mercy) { /* he gives up */
		f.blood = .02f; f.begging = 7; f.stagger = 0; clearStatus(f); dropWeapon(f, v3(rnd2(), 1.5f, rnd2())); f.status[ST_BLEED] = 0; minds[f.id].st = M_GUARD; minds[f.id].token = false; f.safe = .6f; play(S_GASP, .8f, 1.2f); event(E_BEG, f.id, A ? A->id : -1, f.pos); return;
	}
	kill(f, .3f, A ? A->id : -1, how); if (f.state == ALIVE) return;
	if (A) tell(*A, f, how == K_BY_FIRE ? "BURNT" : "BLED OUT", how == K_BY_FIRE ? "YOU BURNT" : "YOU BLED OUT"); else say(f, "YOU BLED OUT", SAY_BAD);
	game.excite = 1; play(S_CHEER, game.mode == G_OPEN ? .6f : 1);
}
/* what lies on the blade gets into the wound */
static void magic(const Blow &b, Fighter &D, float power) {
	Fighter *A = b.by >= 0 ? &fighters[b.by] : NULL; float k = clampf(power * .12f, .3f, 1.3f);
	if (b.W->flags & WF_BLEED) addStatus(D, ST_BLEED, 5 * k, b.by);
	switch (b.fx) {
	case FX_FIRE: addStatus(D, ST_BURN, 3.2f * k, b.by); break;
	case FX_FROST: addStatus(D, ST_SLOW, 3.5f * k, b.by); break;
	case FX_POISON: addStatus(D, ST_POISON, 7 * k, b.by); break;
	case FX_LEECH: if (A) heal(*A, .02f + .05f * k); break;
	case FX_HOLY: if (D.mods.flags & MF_UNDEAD) { wound(D, .12f * k, b.by, K_BY_OTHER); addStatus(D, ST_BURN, 1.5f, b.by); } else if (A) A->stamina = fminf(1, A->stamina + .08f); break;
	case FX_THUNDER: { /* jumps to one more */
		int n = -1; float best = 3.2f;
		for (auto &o : fighters) if (o.state == ALIVE && &o != &D && A && hostile(*A, o)) { float d = flat(o.pos - D.pos); if (d < best) { best = d; n = o.id; } }
		addStatus(D, ST_STUN, .25f * k, b.by);
		if (n >= 0) {
			Fighter &o = fighters[n]; V3 p = D.pos + v3(0, 1.2f, 0), q = o.pos + v3(0, 1.2f, 0);
			for (int i = 0; i < 9; i++) sparks(lerp(p, q, i / 8.f) + v3(rnd2(), rnd2(), rnd2()) * .12f, 1);
			addStatus(o, ST_STUN, .5f * k, b.by); wound(o, .08f * k, b.by, K_BY_OTHER); sparks(q, 8);
		}
		break; }
	}
}

/* ------------------------------------------------------------------ a blow */
void impact(const Weapon &W, float t, float power) {
	game.hitstop = fmaxf(game.hitstop, clampf(t * (.6f + .28f * fminf(W.heft, 3.2f)) * (.75f + .035f * fminf(power, 16)), .012f, .10f));
}
/* Where a blow lands decides how the body takes it: a head flies back, a stab folds him over the blade, a blow on the arm turns the shoulder,
 * one on the leg takes the knee away. A heavy one from the side can turn him right round. Nothing of this changes the rules. */
void react(Fighter &D, int bone, V3 at, V3 dir, float power, bool blunt, bool stab, bool slap) {
	Act &X = acts[D.id]; if (D.state == DOWN || D.fallen > 0 || D.busy > 0 || X.led) return;
	const bool still = unmoved(D, .3f) || (D.type && D.type->flags & FB_BOSS), man = human(D);
	const float k = clampf(power * .11f * (slap ? 1.6f : 1), .12f, 1.15f) * sqrtf(weightOf(D)) * (man ? .45f : still ? .4f : 1);
	const V3 l = rot(rotY(-D.c.yaw), norm(dir)); const float left = bone == UARM_L || bone == FARM_L ? 1 : -1; const bool wide = fabsf(l.x) > .5f && !man && !still && D.legs == 2;   /* +x: his left, +z: ahead */
	if (!stab) X.lean = clampf(X.lean + l.z * (l.z > 0 ? .55f : .36f) * k, -.7f, .9f); X.roll = clampf(X.roll - l.x * .32f * k, -.6f, .6f); bool round = false;
	switch (bone) {
	case HEAD: case HELMET: X.nod += l.z * .95f * k + (l.y < -.6f ? .5f * k : 0); if (l.y < -.6f && blunt) X.buckle = 1; X.look += l.x * 1.1f * k; round = wide && (slap || (blunt && k > .75f && rnd() < .7f)); break;
	case CHEST: case SHIELD:
		if (stab) { const bool front = l.z < .3f; X.lean = clampf(X.lean + (front ? 1.7f : -1.0f) * k, -.6f, .85f); X.nod += (front ? .5f : -.8f) * k; if (front) X.buckle = fmaxf(X.buckle, .5f); } else X.twist += l.x * .55f * k;
		round = wide && !stab && k > .95f && rnd() < .35f; break;
	case UARM_L: case UARM_R: case FARM_L: case FARM_R: X.twist += (l.x * .3f - left * l.z) * .7f * k; round = wide && !stab && k > .85f && rnd() < .4f; break;
	case PELVIS: case THIGH_L: case THIGH_R: case SHIN_L: case SHIN_R:
		if (X.buckle < .3f) X.buckle = fminf(1, .35f + k);
		if (!man && !still && D.legs == 2 && bone >= THIGH_L && power > 3 && D.state == ALIVE) { X.hop = .9f; X.limb = bone; }
		break;
	}
	if (!still && power > 3 && bone != SHIELD && bone != HELMET && (bone != HEAD || blunt) && X.hop <= 0) { X.clutch = man ? .7f : 1.3f; X.limb = bone; }
	if (round && fabsf(X.turn) < .1f) { X.turn = l.x > 0 ? -2 * M_PI : 2 * M_PI; X.nod += .15f; }
	const V3 r = at - (D.pos + v3(0, .95f, 0)); X.fall = v3(dir.x, fmaxf(dir.y, 0) + .12f, dir.z) * clampf(power * (blunt ? .22f : .13f) * sqrtf(weightOf(D)), .5f, blunt ? 4.5f : 2.6f);
	X.spin = cross(r, dir) * clampf(power * .35f, 0, 5);
}
/* one of the two halves of the consequences: a limb, the head or the trunk is no longer in one piece */
static void lost(Fighter *A, Fighter &D, int bone, int arms, int legs, V3 at, bool mine) {
	bool torso = !has(D.c, CHEST) || (bone == CHEST && !has(D.c, HEAD)), head = torso || !has(D.c, HEAD) || bone == HEAD; int by = A ? A->id : -1; Fighter &W = A ? *A : D;
	float cost = game.mode == G_OPEN && !D.player ? .30f : .12f;
	if (torso) { event(E_HALF, by, D.id, at, 0, bone); tell(W, D, "CUT IN HALF", "YOU ARE CUT IN HALF"); kill(D, .12f, by, K_BY_HALF); drama(.22f, .6f); }
	else if (head) { event(E_HEAD, by, D.id, at, 0, bone); if (mine) game.heads++; tell(W, D, "HEAD OFF", "YOU LOST YOUR HEAD"); kill(D, 1.0f, by, K_BY_HEAD); drama(.22f, .55f); }
	else if (D.arms < arms) {
		event(E_LIMB, by, D.id, at, 0, bone);
		if (!D.arms) { tell(W, D, "BOTH ARMS OFF", "NO ARMS LEFT"); kill(D, 1.2f, by, K_BY_LIMBS); } else tell(W, D, "ARM OFF", D.lefty ? "ARM OFF - you switch hands" : "LEFT ARM OFF");
		Act &X = acts[D.id]; if (!X.led) { X.clutch = 2.2f; X.limb = bone; X.nod += .3f; }
		drama(.4f, .3f); wound(D, cost, by, K_BY_LIMBS);
	}
	else if (D.legs < legs) {
		if (Act &X = acts[D.id]; !X.led) { X.hop = D.legs == 1 ? human(D) ? .7f : 1.25f : 0; X.clutch = D.legs == 1 ? 2.4f : 0; X.limb = bone; }   /* a few hops before he goes down on the knee */
		event(E_LIMB, by, D.id, at, 0, bone); tell(W, D, "LEG OFF", "LEG OFF - you fight on your knees"); drama(.4f, .3f); wound(D, cost + (D.legs ? 0 : .2f), by, K_BY_LIMBS); }
	else { tell(W, D, "DEEP CUT", "DEEP CUT"); wound(D, cost, by, K_BY_LIMBS); }
	stagger(D, .9f);
	if (D.state == DYING) { game.excite = 1; play(S_BOOM); play(S_CHEER, 1); }
}
bool cutAt(Fighter &D, int bone, int by, V3 at, V3 n, V3 vel) {
	if (!has(D.c, bone) || D.state == DOWN) return false;
	int arms = D.arms, legs = D.legs; if (!sever(D.c, D.c.body[bone], at, n, vel)) return false;
	play(S_SLICE); if (D.state != ALIVE) return true;
	Fighter *A = by >= 0 ? &fighters[by] : NULL; bool mine = A && A->player; if (mine) game.limbs++;
	countLimbs(D); lost(A, D, bone, arms, legs, at, mine); return true;
}
bool cutOff(Fighter &D, int bone, int by, V3 dir) {
	if (!has(D.c, bone) || D.state == DOWN) return false;
	Body &b = bodies[D.c.body[bone]]; V3 l = bone == HEAD ? v3(0, 1.50f * D.c.size, 0) - b.org : v3(0, bone <= CHEST ? 0 : b.hi.y * .45f, 0);
	return cutAt(D, bone, by, toWorld(b, l), rot(b.q, v3(0, 1, 0)), dir * 6);
}
/* what covers a bone: the share of a blow that comes through, and the piece gives way */
static float throughArmor(const Blow &b, Fighter &D, int bone, V3 at, bool blunt, bool &fell) {
	int slot = slotOf[bone]; const ArmorSet &S = armorSets[D.kit.armor[slot]]; float k = blunt ? 1 - .28f * S.stop : b.stab ? lerpf(1, b.W->gaps, S.stop) : 1 - S.stop;
	D.armor[bone] -= b.power * b.W->dent * (blunt ? 1 : b.stab ? .4f : .6f) * (b.shaft ? .3f : 1); fell = D.armor[bone] <= 0;
	event(E_DENT, b.by, D.id, at, b.power, slot, norm(b.vel));
	if (fell) { takeArmor(D, bone, b.vel, b.by); if (b.by >= 0 && D.state == ALIVE) tell(fighters[b.by], D, "ARMOUR OFF", "YOUR ARMOUR COMES OFF"); }
	return k;
}
static const float SPARED = .34f; float armGuard[2];
/* it would have been the end: he feels it, the helmet flies instead of the head */
static void closeCall(Fighter &D, const Blow &b, int bone) {
	say(D, "THAT NEARLY KILLED YOU", SAY_BAD); jolt(D, 1.6f); slowMotion(.32f, .32f); stagger(D, .6f); if (bone == HEAD && has(D.c, HELMET)) takeArmor(D, HEAD, b.vel, b.by);
}
bool hurt(const Blow &b, Fighter *owner, int id, Mat mat) {
	static Fighter nobody; Fighter &D = owner ? *owner : nobody; Fighter *A = b.by >= 0 ? &fighters[b.by] : NULL; const Weapon &W = *b.W;
	const bool direct = A && !b.thrown, mine = b.full, blunt = b.shaft || W.kind == K_BLUNT, stab = b.stab; float power = b.power * b.crit;
	/* what the computer does to a player hurts more than its force says; not so much where many strike */
	const bool crowd = game.mode == G_OPEN && D.player; const float sore = crowd ? .65f : 1; auto pain = [&](float duel) { return mine ? 1 : crowd ? duel * .62f : duel; };
	Body *B = &bodies[id]; int bone = B->bone; V3 dir = norm(b.vel);
	/* against a crowd nobody dies out of the blue: as long as a player has blood enough, a blow that would take his head or his last arm only costs him a lot of it */
	const bool spared = crowd && !mine && D.state == ALIVE && D.blood > SPARED;
	const bool attached = owner && B->owner == D.id, live = attached && D.state == ALIVE;
	auto stop = [&](float t) { if (direct) { A->stuck = t; A->blocked = true; } };
	auto word = [&](const char *s, bool good) { if (A) say(*A, s, good ? SAY_GOOD : SAY_BAD); };
	if (live && direct && D.player && D.id < 2 && !A->player && armGuard[D.id] > 0 && D.arms > 0 && D.fallen <= 0 && (armGuard[D.id] > 1.5f || D.blood < .55f)) {
		armGuard[D.id] = 0; B->cool = .5f; stop(.2f); parried(*A, D); say(D, "THE ARM DID THAT", SAY_GOOD); SYS_Report("LL the arm parries, blood %.2f\n", D.blood); fx(P_EMBER, 14, D.hand, v3(0, 1, 0), 2, .9f); slowMotion(.30f, .35f); D.safe = fmaxf(D.safe, .5f); return false;
	}
	B->cool = .32f; if (direct) buzz(*A, .08f);
	if (W.flags & WF_DAZE && live && attached && (bone == HEAD || bone == HELMET) && b.arc > .5f && b.rush <= 1) { addStatus(D, ST_STUN, .7f, b.by); play(S_HELMET, 1, .8f); }
	if (live && b.crit > 1.05f && b.why) event(E_CRIT, b.by, D.id, b.at, b.crit, b.why, dir);
	/* armour. A mace is felt through the steel, a point finds the gaps in it, leather and mail only hold back a part */
	bool holds = bone == SHIELD || (!attached && mat == M_STEEL), helm = attached && bone == HELMET;
	if (helm || (attached && bone < HELMET && slotOf[bone] >= 0 && D.armor[bone] > 0 && (bone != CHEST || mat == M_STEEL) && bone != HEAD)) {
		int on = helm ? HEAD : bone; const ArmorSet &S = armorSets[D.kit.armor[slotOf[on]]]; bool fell = false; float k;
		if (helm) {
			k = b.shaft ? 0 : blunt ? 1 - .28f * S.stop : stab ? lerpf(1, W.gaps, S.stop) : 1 - S.stop; D.armor[HEAD] -= power * W.dent * .5f;
			fell = (k <= .01f && power > 5 * S.tough / 28) || D.armor[HEAD] <= 0; event(E_DENT, b.by, D.id, b.at, power, A_HELM, dir);
		} else k = b.shaft ? 0 : throughArmor(b, D, bone, b.at, blunt, fell);
		if (b.sure) k = fmaxf(k, .7f);
		if (k <= .01f) holds = true;
		if (helm && fell) { takeArmor(D, HEAD, b.vel, b.by); if (live && A) tell(*A, D, "HELMET OFF", "YOUR HELMET IS OFF"); }
		if (fell) { if (live) stagger(D, helm ? .8f : .5f); game.excite = fmaxf(game.excite, .5f); }
		if (!holds) {
			power *= k; play(S_CLANG, .7f, blunt ? .7f : 1.3f); sparks(b.at, 6); mat = M_FLESH;
			if (helm && has(D.c, HEAD)) { B->cool = .32f; id = D.c.body[HEAD]; B = &bodies[id]; bone = HEAD; B->cool = .32f; }
		} else {
			play(S_CLANG, .9f, .9f + rnd() * .2f); sparks(b.at, 12); stop(.12f); if (direct) jolt(*A, .5f); impact(W, .04f, power);
			wobble(D.c, bone, b.at, b.vel * .35f); D.push += v3(dir.x, 0, dir.z) * (fminf(power * .07f, 1.6f) * weightOf(D)); buzz(D, .25f); if (live) jolt(D, 1);
			if (live && !fell) { word("ARMOUR HOLDS", false); D.stamina -= power * .012f; if (power > 9) stagger(D, .35f); }
			return false;
		}
	}
	/* the push of it */
	if (attached) {
		float mp = A ? A->mods.push : 1;
		if (D.fallen > 0) { B->v += b.vel * .12f; } else wobble(D.c, bone, b.at, b.vel * .35f);
		D.push += v3(dir.x, 0, dir.z) * ((b.shaft ? fminf(power * 1.5f, 4) : fminf(power * .07f, 1.6f) * (.7f + .2f * fminf(W.heft, 4))) * weightOf(D) * mp); buzz(D, .25f); if (live) jolt(D, .7f + .15f * W.heft);
		if (live && !b.shaft && !holds) { const int w = b.W - weapons; const bool flat = !stab && !blunt && b.edge < .30f; react(D, bone, b.at, dir, flat ? power * .4f : power, blunt || flat, stab, w == W_FISH || w == W_LIMB); }
	} else { B->asleep = false; B->v += b.vel * .15f; }
	if (holds) {
		bool shield = bone == SHIELD, off = shield && attached && (B->dmg += power * .5f * W.beat) > (game.mode == G_OPEN && !D.player ? 9 : 13);
		play(shield ? S_BONK : S_CLANG, .9f, .9f + rnd() * .2f); sparks(b.at, shield ? 4 : 12); stop(.12f); if (direct) jolt(*A, .5f); impact(W, .04f, power); if (live) react(D, bone, b.at, dir, power * .5f, true, false, false);
		if (live && shield) event(E_SHIELD, b.by, D.id, b.at, power, 0, dir);
		if (direct && mine && shield && !off && power > 6 && b.edge > .5f) solidBite(*A, id, b.at, b.vel);
		if (off) {
			for (auto &j : joints) if (j.used && j.b == id) j.used = false;
			detach(D.c, b.vel * .35f + v3(0, 2, 0)); sever(D.c, id, b.at, b.n, b.vel); D.hasShield = false; event(E_SHIELD_OFF, b.by, D.id, b.at);
			if (live) { if (A) tell(*A, D, "SHIELD BROKEN", "SHIELD BROKEN"); stagger(D, .6f); }
			game.excite = fmaxf(game.excite, .5f);
		} else if (live) { word("BLOCKED", false); D.stamina -= power * .012f; if (power > 9) stagger(D, .35f); }
		return false;
	}
	const Mat inside = polys[B->poly[0]].mat; const bool flesh = inside == M_FLESH && !B->juice.a; if (!live) event(E_CHOP, b.by, -1, b.at, power, inside, dir);
	if (B->juice.a) juice(b.at, b.n, dir, 1.6f, B->juice, 8);
	if (!stab && !b.shaft && !blunt && b.edge < .30f) {
		play(S_BONK, .8f, .8f + rnd() * .2f); if (live) { word("TOO FLAT - turn your wrist", false); event(E_FLAT, b.by, D.id, b.at, power, bone); }
		stop(.1f); impact(W, .03f, power); B->dmg += power * .1f * sore; if (live && power > 3) stagger(D, .25f);
		return false;
	}
	if (live && !b.shaft) {
		event(E_HIT, b.by, D.id, b.at, power, bone, dir); if (power > 1.5f) magic(b, D, power);
		if (D.state != ALIVE) return false;
		bool over = b.flags & AT_KNOCK || (W.flags & WF_KNOCK && game.mode == G_OPEN && b.arc > .8f && b.rush <= 1 && power * weightOf(D) > 14 - 2.2f * fminf(W.heft, 2.3f)) || (b.why == C_CHARGED && game.mode == G_OPEN && power * weightOf(D) > 11);
		if (over) knockDown(D, v3(dir.x, .25f, dir.z) * clampf(power * .28f, 2, 4.5f), 1.1f, b.by);
	}
	auto shortOf = [&](bool cut) { return b.rush > 1 ? "TOO WILD - one clean swing" : b.arc < .5f ? cut && power > 1.6f ? "" : "SHORT SWING - wind up more" : b.breath < .2f ? "TIRED - catch your breath" : cut && b.edge < .3f + .7f * .38f ? "SCRATCH - lead with the edge" : ""; };
	if (blunt) {
		play(S_BONK, 1, .6f + rnd() * .15f); stop(.12f); impact(W, .045f, power); if (direct) jolt(*A, .35f + .2f * W.heft);
		B->dmg += power * (b.shaft ? .15f : b.rush > 1.1f ? game.mode == G_OPEN && mine ? .12f : .22f : .75f) * sore; if (b.sure) B->dmg = fmaxf(B->dmg, B->tough + .1f);
		if (!live) return false;
		if (b.shaft) { event(E_FLAT, b.by, D.id, b.at, power, bone); word("TOO CLOSE - push them away", false); D.stamina -= power * .01f; if (power > 1.2f) stagger(D, .35f); return false; }
		D.stamina -= power * .012f;
		if (bone == HEAD && flesh) { bleed(b.at, dir, 6, 2, .5f); if (direct) A->stained = fminf(1, A->stained + .2f); }
		if (power > 3) stagger(D, .3f + power * .045f);
		if (bone == HEAD && power > 7 && has(D.c, HELMET)) takeArmor(D, HEAD, b.vel, b.by);
		wound(D, power * (bone <= HEAD ? .014f : .008f) * pain(1.5f), b.by, K_BY_CRUSH);
		if (B->dmg < B->tough || (spared && (bone <= HEAD || (D.arms < 2 && bone < THIGH_L)))) {
			if (B->dmg >= B->tough && D.state == ALIVE) { closeCall(D, b, bone); return false; }
			const char *s = shortOf(false); word(*s ? s : power > 5 ? "HEAVY BLOW" : "BRUISED", !*s); say(D, "YOU ARE HIT", SAY_BAD);
			return false;
		}
		if (D.broken & 1 << bone || D.state != ALIVE) return false;
		D.broken |= 1 << bone; play(S_THUD, 1, 1.6f); play(S_CHEER, .55f); game.excite = fmaxf(game.excite, .7f); drama(.4f, .3f); stagger(D, 1.1f); if (direct) jolt(*A, 1);
		if (mine) game.limbs++;
		event(bone == HEAD ? E_HEAD : E_BONE, b.by, D.id, b.at, power, bone, dir);
		if (bone <= HEAD) {
			if (mine && bone == HEAD) game.heads++;
			if (bone == HEAD) { if (A) tell(*A, D, "SKULL CRUSHED", "YOUR SKULL IS CRUSHED"); if (flesh) bleed(b.at, dir, 24, 3, .8f); else chips(b.at, dir, 20, {230, 220, 194, 255}); }
			else if (A) tell(*A, D, "RIBS CRUSHED", "YOUR RIBS ARE CRUSHED");
			kill(D, .5f, b.by, K_BY_CRUSH); drama(.22f, .55f); game.excite = 1; play(S_BOOM); play(S_CHEER, 1); return false;
		}
		int arms = D.arms, legs = D.legs; countLimbs(D); wound(D, game.mode == G_OPEN && !D.player ? .2f : .08f, b.by, K_BY_LIMBS);
		if (!A) return false;
		if (D.arms < arms) {
			if (!D.arms) { tell(*A, D, "NO ARMS LEFT", "NO ARMS LEFT"); kill(D, 1.2f, b.by, K_BY_LIMBS); game.excite = 1; play(S_CHEER, 1); }
			else tell(*A, D, "ARM BROKEN", D.lefty ? "ARM BROKEN - you switch hands" : "LEFT ARM BROKEN");
		} else if (D.legs < legs) tell(*A, D, "LEG BROKEN", "LEG BROKEN - you fight on your knees");
		return false;
	}
	if (stab) {
		if (W.kind == K_POINT && direct) { A->stamina -= .04f; A->stuck = .1f; }
		if (power < 1.5f) { /* wild poking only pricks */
			B->dmg += power * .2f * sore; if (direct) A->blocked = true;
			if (flesh) bleed(b.at, -dir, 3, 1.2f, .3f);
			play(S_SPLAT, .3f, 1.4f); if (live) word(b.rush > .8f ? "TOO WILD - one clean thrust" : "PRICKED - push harder", false);
			return false;
		}
		B->dmg += power * .8f * sore; play(S_SPLAT, .9f, 1.1f); if (direct) { A->stained = fminf(1, A->stained + .25f); A->blocked = true; }
		if (flesh) { bleed(b.at, -dir, 14, 2.2f, .35f); B->bp = toLocal(*B, b.at); B->bn = rot(conj(B->q), -dir); B->bleed = 2; } else chips(b.at, -dir, 8, {230, 220, 194, 255});
		impact(W, .05f, power); if (!live) return false;
		stagger(D, .5f * fminf(power * .3f, 1)); bool deep = (bone == CHEST || bone == HEAD) && (B->dmg > B->tough * (mine && game.mode == G_OPEN ? .62f : .8f) || b.sure) && !spared;
		if (deep) { event(E_IMPALE, b.by, D.id, b.at, power, bone, dir); if (A) tell(*A, D, "RUN THROUGH", "YOU ARE RUN THROUGH"); kill(D, .5f, b.by, K_BY_IMPALE); game.excite = 1; play(S_CHEER, .9f); }
		else { const bool near = spared && bone > PELVIS && bone <= HEAD && B->dmg > B->tough * .8f; if (A) tell(*A, D, "STABBED", "YOU ARE STABBED"); if (near) closeCall(D, b, bone); wound(D, power * (W.kind == K_POINT ? .023f : .02f) * (W.kind == K_POINT && !mine ? 1.1f : 1), b.by, K_BY_IMPALE); }
		return false;
	}
	float ease = (W.flags & WF_LIMBS && bone >= UARM_L ? 1.25f : 1) * (W.flags & WF_LEGS && bone >= THIGH_L ? 1.4f : 1);
	bool cut = (power * ease >= B->tough - B->dmg || b.sure) && !(spared && (bone <= HEAD || (D.arms < 2 && bone < THIGH_L))) && (D.c.owner == B->owner || !owner || B->owner == OWN_LOOSE) && sever(D.c, id, b.at, b.n, b.vel);
	if (direct) A->stained = fminf(1, A->stained + (cut ? .3f : .12f) * (flesh ? 1 : .2f));
	if (!cut) {
		float wild = b.rush > 1.1f ? game.mode == G_OPEN && mine ? .16f : .3f : 1;   /* flailing only scratches */
		B->dmg += power * .55f * wild * sore; play(S_SPLAT, .6f, 1.2f);
		if (flesh) { bleed(b.at, dir, 7, 2, .5f); B->bp = toLocal(*B, b.at); B->bn = rot(conj(B->q), b.n); B->bleed = fmaxf(B->bleed, .6f); } else chips(b.at, dir, 6, {230, 220, 194, 255});
		stop(.11f); impact(W, .035f, power); if (!live) return false;
		if (direct && mine && !A->offhand && power > 2.5f && W.kind == K_EDGE) solidBite(*A, id, b.at, b.vel, .07f);      /* what does not go through stays in it for a moment */
		if (power > 3.5f) stagger(D, .25f + power * .03f);
		const char *s = shortOf(true); word(*s ? s : "WOUNDED", !*s); say(D, "YOU ARE HIT", SAY_BAD);
		if (spared && power * ease >= B->tough - B->dmg + power * .55f * wild * sore && (bone <= HEAD || (D.arms < 2 && bone < THIGH_L))) closeCall(D, b, bone);
		wound(D, fmaxf(0, power - (mine && b.rush <= 1 ? .8f : 1.5f)) * (bone <= HEAD ? .02f : .012f) * pain(1.8f) * (mine && game.mode == G_OPEN && wild < 1 ? .6f : 1), b.by, K_BY_BLOOD);
		return false;
	}
	play(S_SLICE, 1, .9f + rnd() * .2f); play(S_SPLAT, .7f, .8f + rnd() * .3f); if (direct) { jolt(*A, .6f + .25f * W.heft); buzz(*A, .18f); }
	if (!live) { game.hitstop = .02f; return true; }
	impact(W, .055f, power); game.excite = fmaxf(game.excite, .7f); play(S_CHEER, .55f, 1 + rnd() * .1f); if (mine) game.limbs++;
	int arms = D.arms, legs = D.legs; countLimbs(D); lost(A, D, bone, arms, legs, b.at, mine);
	return true;
}

/* A's weapon meets a body: how good was the swing? */
void struck(Fighter &A, Fighter *D, int id, V3 at, V3 vel, float speed, float align, Mat mat, bool stab, bool shaft) {
	const Weapon &W = weapons[A.weapon]; const Mind &m = minds[A.id]; const Attack *a = !A.player && m.list && m.now >= 0 ? &m.list[m.now] : NULL;
	bool mine = A.player, blunt = shaft || W.kind == K_BLUNT, live = D && bodies[id].owner == D->id && D->state == ALIVE;
	float arcF = stab ? 1 : clampf(mine ? (A.arc - .20f) / .75f : A.arc / .95f, 0, 1), al = clampf((align - .30f) / .38f, 0, 1);
	if (blunt) { align = 1; al = 1; } if (shaft) arcF = 1;
	float power = (shaft ? .5f : A.offhand ? leftPad(A) ? .85f : .5f : 1) * speed * (stab ? thrustOf(A) : W.power) * (.3f + .7f * arcF) * (.3f + .7f * al) * force(A) * (A.arms == 1 && W.twoHanded ? .6f : 1) * (mine ? 1 : A.might) * A.mods.power;
	if (a) power *= a->power;
	for (int i = 0; i < A.through; i++) power *= W.flags & WF_THROUGH ? .92f : .72f;     /* the bodies it went through */
	/* a blade that only lies against somebody does nothing, and does not keep the real blow away that follows */
	if (game.mode == G_OPEN && live && !stab && (power < (W.kind == K_POINT ? 2.0f : .8f) || (mine && !A.offhand && speed < 6.3f && A.arc < .20f && W.kind == K_EDGE))) { bodies[id].cool = .05f; graze(A, *D, at, vel, mat); return; }
	/* who kneels before you is not cut by a sword that is only being lowered: that takes a real blow */
	if (mine && live && heartKneels(D->id) && (stab ? speed < 5 : speed < 8 * clampf(W.z1, .55f, 1) || A.arc < .6f)) { bodies[id].cool = .05f; graze(A, *D, at, vel, mat); return; }
	V3 f = rot(A.q, v3(0, 0, -1)), n = norm(cross(f, vel));
	Blow b = {A.id, &W, power, at, vel, n, mine, stab, shaft, false, arcF, align, A.rush, A.stamina, speed, A.mods.fx ? A.mods.fx : A.kit.fx, 1, 0, a ? a->flags : 0};
	if (live && arcF > .5f && A.rush <= 1 && !shaft) { /* what makes a good blow a great one */
		if (rnd() < A.mods.crit) { b.crit *= A.mods.critPower; b.why = C_LUCK; }
		if (D->fallen > 0) { b.crit *= 1.35f; b.why = C_FALLEN; }
		if (aside(*D, A.pos) > 1.25f && D->target != A.id) { b.crit *= 1.3f * A.mods.back; b.why = C_BACK; }
		if (A.run > .6f && dot(A.vel, f) > 1.5f) { b.crit *= 1.25f * A.mods.run; b.why = C_RUNNING; }
		if (W.flags & WF_DRAW && mine && restedFor(A) > .8f) { b.crit *= 1.7f; b.why = C_CHARGED; }
		if (W.flags & WF_DANCE && len(A.vel) > 1.2f) b.crit *= 1.15f;
		if (A.riposte > 0) { b.crit *= (game.mode == G_OPEN ? 1.35f : 1.15f) * A.mods.riposte; b.why = C_RIPOSTE; A.riposte = 0; }
		if (A.charged) { b.crit *= 1.6f * A.mods.charge; b.why = C_CHARGED; }
	}
	if (live && mine && A.id < 2 && furies[A.id].on && arcF > .3f && A.rush <= 1 && !shaft) { if ((D->type && D->type->flags & FB_BOSS) || bodies[id].bone == SHIELD) b.power *= 1.6f; else { b.power *= 1.3f; b.sure = true; } }
	blowLog[blowN++ % BLOWS] = {A.id, D ? D->id : -1, bodies[id].bone, id, bodies[id].serial, speed, arcF, align, A.rush, power * b.crit, bodies[id].tough - bodies[id].dmg, stab, live, at, vel};
	if (live) SYS_Report("LL %s hits bone %d speed %.1f arc %.2f edge %.2f power %.1f of %.1f%s\n", mine ? "player" : "knight", bodies[id].bone, speed, A.arc, align, power * b.crit, bodies[id].tough - bodies[id].dmg, stab ? " stab" : "");
	if (drill.on && !mine) {
		bodies[id].cool = .32f; A.stuck = .12f; A.bounce = .38f; A.blocked = true;
		if (live) { say(*D, "HE HIT YOU - try again", SAY_BAD); buzz(*D, .25f); jolt(*D, .6f); play(S_BONK, .7f, .8f); }
		return;
	}
	if (drill.on && live && bodies[id].bone != SHIELD) {
		drill.hits++; if (stab) drill.stabs += power >= 1.5f;
		else if (A.rush <= 1 && arcF >= .4f && al >= .7f)   /* a little kinder than the message */
		{ drill.clean++; if (fabsf(vel.x) + fabsf(vel.z) > fabsf(vel.y) * 1.3f) drill.sideways++; }
	}
	if (hurt(b, D, id, mat)) A.through++;
}

/* ------------------------------------------------------------------ a bomb */
void blast(V3 at, float r, float power, int by) {
	event(E_BOOM, by, -1, at, r); play(S_BOOM, 1, 1.2f); dust(v3(at.x, .1f, at.z), 22, 3.5f); sparks(at, 34);
	flashes[rand() % 4] = {at, {0, 0, 0}, .3f, .3f, r * .7f}; game.hitstop = .05f;
	for (auto &f : fighters) {
		if (f.state != ALIVE) continue;
		V3 d = f.pos + v3(0, .9f, 0) - at; float k = 1 - len(d) / r; if (f.player) jolt(f, clampf(1.6f + k, 0, 1.5f));
		if (k <= 0 || f.dodge > 0) continue;
		float hit = (f.player ? .45f : 1) * power * sqrtf(k);
		if (k > .55f && hit * weightOf(f) > 5 && !f.player) { static const u8 which[4] = {FARM_L, FARM_R, SHIN_L, SHIN_R}; cutOff(f, which[rand() % 4], by, norm(d)); }
		wound(f, hit * .05f, by, K_BY_BLAST); knockDown(f, norm(v3(d.x, 0, d.z)) * (2 + 4 * k) + v3(0, 2.5f * k, 0), 1.2f, by); addStatus(f, ST_BURN, 1.5f * k, by);
	}
	for (auto &b : bodies) if (b.used && b.dyn && b.owner == OWN_LOOSE) {
		V3 d = b.pos - at; float l = len(d); if (l > r) continue;
		b.asleep = false; b.still = 0; b.v += norm(d + v3(0, .4f, 0)) * ((1 - l / r) * 7); b.w += v3(rnd2(), rnd2(), rnd2()) * 8;
	}
}
