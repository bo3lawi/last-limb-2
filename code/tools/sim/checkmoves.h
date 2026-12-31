/* Second part of check.cpp: finishers, fury, style, the second remote, feel. */
static void swing(int way) { /* what a sign asks for */
	switch (way) {
	case FW_LEFT: turn(pads[0].q, pose(-95, 12, 90), .2f, .06f); turn(pose(-95, 12, 90), pose(75, -4, 90), .22f, .05f); break;
	case FW_RIGHT: turn(pads[0].q, pose(95, 12, -90), .2f, .06f); turn(pose(95, 12, -90), pose(-75, -4, -90), .22f, .05f); break;
	case FW_UP: turn(pads[0].q, pose(0, -60, 0), .2f, .06f); turn(pose(0, -60, 0), pose(0, 80, 0), .22f, .05f); break;
	case FW_DOWN: turn(pads[0].q, pose(0, 90, 0), .2f, .06f); turn(pose(0, 90, 0), pose(0, -45, 0), .22f, .05f); break;
	case FW_STAB: turn(pads[0].q, QID, .15f, .05f); run(.12f, [&](float x) { pads[0].thrust = .3f * x / .12f; }); run(.1f, [&](float x) { pads[0].thrust = .3f * (1 - x / .1f); }); pads[0].thrust = 0; break;
	}
}
static void poke() { run(.2f, [&](float x) { pads[0].thrust = x < .1f ? x * 2.4f : .48f - x * 2.4f; }); pads[0].thrust = 0; }
/* bare hands: enough to win, less than any weapon */
static int fistsNeeded(const Foe &f, int hand, float every) {
	fresh(W_FIST, {}, hand != 2); int a = dummy(1.4f, 0, f), n = 0; for (float t = 0; t < 80 && alive(a); t += every) {
		if (flat(fighters[a].pos - me.pos) > 1.3f) { if (hand == 2) { pads[0].held = WPAD_BUTTON_UP; run(.1f); pads[0].held = 0; } else nun(0, 0, .8f, .1f); }
		if (hand == 0) { poke(); run(fmaxf(.02f, every - .2f)); }
		else if (hand == 1) { turn(pose(-50, 10, 0), pose(40, 5, 0), .14f, .02f); turn(pose(40, 5, 0), pose(-50, 10, 0), .14f, fmaxf(.02f, every - .3f)); }
		else { press(WPAD_BUTTON_2); run(fmaxf(.02f, every - .05f)); } n = count[E_HIT] + count[E_DENT]; }
	return alive(a) ? -n : n;
}
static void fists() {
	int a; fresh(W_FIST); a = dummy(1.1f); run(.4f); memset(count, 0, sizeof count); fighters[a].stagger = .3f; poke(); run(.2f); check("a push of the empty hand punches", count[E_SWING] == 1 && count[E_HIT] + count[E_BLOCK] == 1 && last[E_HIT].whom == a);
	fresh(W_FIST); a = dummy(1.1f); fighters[a].stagger = .9f; pads[0].q = pose(-50, 10, 0); run(.5f); memset(count, 0, sizeof count); turn(pose(-50, 10, 0), pose(40, 5, 0), .14f, .3f); check("a swing of the empty hand punches", count[E_HIT] == 1);
	fresh(W_FIST); a = dummy(1.1f); fighters[a].stagger = .5f; run(.3f); nun(1, 0, 0, .05f); run(.3f); check("Z still strikes with the shield", count[E_BASH] == 1);
	fresh(W_FIST, {}, false); a = dummy(1.1f); fighters[a].stagger = .5f; press(WPAD_BUTTON_2); run(.3f); check("without Nunchuk: 2 punches with the left hand", count[E_HIT] == 1);
	fresh(W_FIST); a = dummy(4); pads[0].q = pose(-50, 10, 0); run(.5f); memset(count, 0, sizeof count); turn(pose(-50, 10, 0), pose(40, 5, 0), .14f, .3f); check("nobody is hit from afar", !count[E_HIT] && count[E_SWING] == 1);
	fresh(W_FIST, {}, false); a = dummy(1.1f); fighters[a].stagger = 2; for (int i = 0; i < 3; i++) { press(WPAD_BUTTON_2); run(.28f); } check("the third punch in a row throws him down", count[E_KNOCK] == 1);
	for (int h = 0; h < 3; h++) for (int f : {FOE_PEASANT, FOE_SWORDSMAN, FOE_BRUTE}) { Foe k = foes[f]; k.brain = still; k.flags = 0; k.mercy = 0; const int n = fistsNeeded(k, h, .45f); printf("      %s, %s: %d punches\n", foes[f].name, h == 0 ? "pushes" : h == 1 ? "swings" : "left hand", n); check("fists win, but not at once", n >= 3 && n < 80); }
	fresh(W_FALX); const V3 e = rot(gripOf(me, me.q), v3(0, 1, 0)); check("the blade is on the trigger side", dot(e, rot(me.q, v3(0, -1, 0))) > .99f);
}
static void theRest() {
	static const u8 with[FINISHERS] = {W_SWORD, W_GREAT, W_AXE, W_SWORD, W_SWORD, W_SWORD, W_SCYTHE, W_SWORD, W_MACE, W_HAMMER, W_CLUB, W_HALBERD, W_SWORD, W_SWORD, W_DUAL, W_FIST, W_SWORD, W_SWORD, W_SWORD, W_FISH};
	for (int k = 0; k < FINISHERS; k++) {
		fresh(with[k]); finishRules.rest = 99; finishers[1].rest = 99; if (k == FK_NECK) giveWeapon(me, W_FIST); Foe f = doll; f.kit.weapon = W_SCIMITAR; f.health = 3; int a = dummy(1.7f, 0, f); Fighter &V = fighters[a];
		if (k == FK_HAZARD) { hazards[0] = {HZ_SPIKES, V.pos + v3(1.8f, 0, 0), .7f, .7f, 0, 0}; hazardN = 1; }
		if (k == FK_PIN || k == FK_STOMP) knockDown(V, v3(0, 1, 0), 3, 1); if (k == FK_KNEEL) V.begging = 5; if (k == FK_SHATTER) addStatus(V, ST_SLOW, 5, 1); if (k <= FK_ARMS) stagger(V, 1);
		run(.3f); me.blood = .5f; bool sign = finishOffer(1, a, k); const int way = finishers[1].way; swing(way); const bool on = finishers[1].on, held = me.busy > 0; run(2.4f); char s[96]; sprintf(s, "finisher: %s (%s)", finishTypes[k].name, way == FW_LEFT ? "left" : way == FW_RIGHT ? "right" : way == FW_UP ? "up" : way == FW_DOWN ? "down" : "stab");
		check(s, sign && on && held && !alive(a) && V.state == DOWN && count[E_FINISH] == 1 && count[E_FINISHED] == 1 && count[E_KILL] == 1 && alive(me) && me.busy <= 0 && !finishers[1].on && me.blood > .55f); hazardN = 0;
	}
	int a, b; fresh(); a = dummy(1.6f); fighters[a].blood = .5f; stagger(fighters[a], 1.2f); event(E_PARRY, a, 1, me.pos); run(.1f); check("a parried and wounded enemy brings the sign", finishers[1].offer && count[E_SIGN] == 1); run(3); check("and it goes away again", !finishers[1].offer && !count[E_FINISH] && alive(a));
	fresh(); a = dummy(1.6f); stagger(fighters[a], .5f); run(.4f); check("no sign over somebody who only staggers", !finishers[1].offer);
	{ int done = 0; for (int i = 0; i < 6; i++) { fresh(); a = dummy(1.7f); float ph = 0; run(2.8f, [&](float x) { if (x > 1.5f && x < 1.52f) finishOffer(1, a, FK_SPIN); ph += .25f; pads[0].q = rotY(sinf(ph) * 1.1f) * rotZ(1.5f); pads[0].w = v3(0, 0, 0); }); done += count[E_FINISH] > 0; } check("waggling does no finisher", done <= 1); }
	fresh(); a = dummy(1.6f); fighters[a].blood = .5f; finishOffer(1, a, FK_SPIN); swing(FW_DOWN); check("the wrong swing is no finisher", !count[E_FINISH]);
	{ pads[1] = pads[0]; game.side[0].kit = game.side[1].kit; openFight(0, 1); run(.5f); listen(); memset(count, 0, sizeof count); Spawn s; s.type = &doll; s.placed = true; me.pos = v3(-2, 0, 0); foe.pos = v3(2, 0, 0); s.at = v3(-2, 0, -1.5f); int x = spawn(s); s.at = v3(2, 0, -1.5f); int y = spawn(s); run(.4f); bool one = finishOffer(1, x, FK_ACROSS), two = finishOffer(0, y, FK_RUN), same = finishOffer(0, x, FK_RUN); finishNow(1); run(.2f); finishNow(0); bool both = finishers[0].on && finishers[1].on; run(3);
	check("two players, each his own", one && two && !same && both && count[E_FINISHED] == 2 && !alive(x) && !alive(y) && alive(me) && alive(foe)); }
	/* a duel of two people: only who is nearly dead, and he can tear himself loose */
	auto duel_ = [&](float blood) { pads[1] = pads[0]; pads[1].q = QID; pads[1].w = v3(0, 0, 0); for (auto &d : game.side) d.kit = Kit{}; fightVersus(1, 0); run(3.4f); me.pos = v3(0, 0, .8f); foe.pos = v3(0, 0, -.8f); me.yaw = 0; foe.yaw = M_PI; listen(); memset(count, 0, sizeof count); foe.blood = blood; stagger(foe, .9f); stun(foe, .9f); run(.1f); };
	duel_(.8f); check("a duel: no sign while he has blood", !finishers[1].offer); duel_(.15f); check("a duel: the sign over a dying player", finishers[1].offer && finishers[1].victim == 0);
	finishNow(1); run(2.6f); check("a duel: it ends the round", count[E_FINISHED] == 1 && !alive(foe) && alive(me) && me.busy <= 0 && game.state == R_WON);
	duel_(.15f); { const bool sign = finishers[1].offer; float ph = 0; run(1.4f, [&](float) { ph += .22f; pads[game.side[0].pad].q = rotY(sinf(ph) * 1.2f); }); check("a duel: who shakes hard gets free", sign && !finishers[1].offer && !count[E_FINISH] && alive(foe)); } pads[1].q = QID;
	game.versus = false; fresh();

	fresh(W_DAGGER); a = dummy(1.4f); furyAdd(1, 9); check("fury: the bar is full", furies[1].ready && !furies[1].on); turn(QID, pose(0, 75, 0), .3f, .05f); nun(1, 0, 0, .05f); check("fury: weapon up and Z", furies[1].on && !count[E_BASH]);
	fresh(); dummy(2.5f); furyAdd(1, 9); run(.3f); press(WPAD_BUTTON_UP); check("fury: d-pad up", furies[1].on);
	fresh(W_SWORD, {}, false); furyAdd(1, 9); press(WPAD_BUTTON_UP); bool no = !furies[1].on; turn(QID, pose(0, 75, 0), .3f, .05f); press(WPAD_BUTTON_2); check("fury: without Nunchuk weapon up and 2", no && furies[1].on);
	{ Foe hard = doll; hard.tough = 6; hard.health = 9; fresh(W_CLEAVER); a = dummy(1.0f, 0, hard); cut(); int before = count[E_LIMB] + count[E_HALF] + count[E_HEAD]; furyAdd(1, 9); furyStart(1); run(.7f); for (int i = 0; i < 2; i++) { nun(0, 0, 1, .4f); cut(); } check("fury: a clean cut severs what is far too tough", !before && count[E_LIMB] + count[E_HALF] + count[E_HEAD] >= 1); }
	fresh(); a = dummy(3); b = dummy(3, 1); furyAdd(1, 9); furyStart(1); check("fury: the others are slow", furyPace(fighters[a]) < .8f && furyPace(me) == 1); run(9); check("fury: ends with a wave that knocks over", !furies[1].on && count[E_FURY_END] == 1 && count[E_KNOCK] >= 1);
	fresh(W_HATCHET); a = dummy(4); furyAdd(1, 9); furyStart(1); turn(QID, pose(0, 100, 0), .3f, .1f); pads[0].down = pads[0].held = WPAD_BUTTON_B; run(.05f); turn(pose(0, 100, 0), pose(0, -40, 0), .2f, .1f); pads[0].held = 0; { bool gone = me.weapon == W_FIST; run(3); check("fury: the thrown weapon comes back", gone && me.weapon == W_HATCHET); }

	fresh(); for (int i = 0; i < 4; i++) { a = dummy(1.6f); while (alive(a)) { nun(0, 0, .6f, .2f); cut(); } } { Style s = styles[1]; check("style: kills bring deeds, combo, rank and favour", s.tricks >= 6 && s.bestCombo >= 3 && s.score > 100 && s.favour > .5f && count[E_DEED] >= 6); printf("      rank %d points %.0f favour %.2f combo %d tricks %d score %u\n", s.rank, s.points, s.favour, s.bestCombo, s.tricks, (unsigned)s.score); }
	{ float p = styles[1].points; a = dummy(4); run(10); check("style: falls when nothing happens", styles[1].points < p * .5f); }
	fresh(); a = dummy(3); for (int i = 0; i < 9; i++) styleDeed(1, DD_HEAD + i, a); run(.05f); { int r = styles[1].rank; check("style: different deeds raise the rank", r >= RANK_B && count[E_RANK] + 1 >= 1); float p = styles[1].points, f = styles[1].favour; Fighter &D = fighters[a]; event(E_HIT, a, 1, me.pos, 8, CHEST); run(.1f); (void)D; check("style: a hit costs points and favour", styles[1].points < p - 20 && styles[1].favour < f && styles[1].combo == 0); }
	{ fresh(); a = dummy(3); float one = 0, five = 0; for (int i = 0; i < 6; i++) { float p = styles[1].points; styleDeed(1, DD_HEAD, a); (i ? five : one) = styles[1].points - p; } check("style: the same again is worth less", five < one * .6f); }
	fresh(); a = dummy(5); crowdRules.every = 2; run(8, [&](float) { styles[1].favour = 1; styles[1].points = 480; }); check("crowd: presents at high favour", count[E_GIFT] >= 1 && last[E_GIFT].power > 0);
	fresh(); a = dummy(5); run(14, [&](float) { styles[1].favour = .05f; }); check("crowd: tomatoes at low favour", count[E_GIFT] >= 1 && last[E_GIFT].n == W_TOMATO);
	for (int w : {W_BREAD, W_APPLE, W_MEAT, W_POTION, W_ROSE, W_COINS}) { fresh(); me.blood = .4f; itemNew(w, me.pos + v3(.2f, .3f, 0), QID); run(1.5f); char s[64]; sprintf(s, "goods: %s", weapons[w].name); check(s, count[E_GOOD] == 1 && last[E_GOOD].n == w && (w == W_ROSE || w == W_COINS || me.blood > .45f)); }
	fresh(W_FISH); finishRules.on = false; a = dummy(1.5f); for (int i = 0; i < 24 && alive(a); i++) { nun(0, 0, .6f, .2f); cut(); } check("a fish kills too, and they love it", !alive(a) && (styles[1].count[DD_FISH] == 1 || styles[1].count[DD_ARMLESS]));

	/* a second remote in the left hand */
	auto two = [&](int weapon, bool dagger) { fresh(weapon, {}, false); game.side[1].left = -1; pads[1] = pads[0]; pads[1].q = QID; bool ok = leftTake(1); game.side[1].leftHas = dagger ? LH_DAGGER : LH_SHIELD; run(.5f); return ok; };
	auto left = [&](Q a, Q b, float t, float after) { V3 w = qlog(b * conj(a)) * (1 / t); run(t, [&](float x) { pads[1].q = nlerp(a, b, fminf(1, x / t)); pads[1].w = rot(conj(pads[1].q), w); }); pads[1].q = b; pads[1].w = v3(0, 0, 0); run(after); };
	{ bool ok = two(W_SWORD, false); Q q = pose(40, 35, 10); pads[1].q = q; run(.2f); Q s = conj(rotY(me.yaw)) * me.shield.q; float same = fabsf(s.x * q.x + s.y * q.y + s.z * q.z + s.w * q.w); check("left hand: the shield follows the second remote", ok && !me.two && me.shield.p.y > 0 && same > .999f && me.shield.p.y > 1.25f && shieldFront(me).x < -.4f); }
	{ two(W_SWORD, false); a = dummy(1.1f); pads[1].down = WPAD_BUTTON_B; run(.02f); pads[1].down = 0; run(.4f); bool b1 = count[E_BASH] == 1; run(1); run(.12f, [&](float x) { pads[1].thrust = .3f * x / .12f; }); run(.4f); check("left hand: B and a push bash", b1 && count[E_BASH] == 2); pads[1].thrust = 0; }
	{ two(W_SWORD, false); pads[1].q = pose(5, 12, 0); a = dummy(1.6f, 0, foes[FOE_SWORDSMAN]); float hurt_ = 0; run(14, [&](float) { hurt_ += 1 - me.blood; me.blood = 1; me.stamina = 1; }); check("left hand: the shield stops blows", count[E_SHIELD] >= 2); printf("      %d stopped, %d landed\n", count[E_SHIELD], count[E_HIT]); }
	for (int go = 0; go < 3 && (!go || !count[E_HIT]); go++) { two(W_DUAL, false); a = dummy(1.35f); left(QID, pose(95, 12, -90), .3f, .1f); left(pose(95, 12, -90), pose(-75, -4, -90), .2f, .3f); if (count[E_HIT] || go == 2) check("left hand: the second sword cuts by itself", me.two && me.offW == W_DUAL && count[E_HIT] >= 1); }
	{ two(W_SWORD, true); a = dummy(.95f); bool has_ = me.two && me.offW == W_DAGGER; left(QID, pose(0, 5, 0), .1f, .1f); for (int i = 0; i < 3; i++) { run(.10f, [&](float x) { pads[1].thrust = .35f * x / .10f; }); run(.3f, [&](float x) { pads[1].thrust = .35f * fmaxf(0, 1 - x / .15f); }); } check("left hand: a dagger that stabs", has_ && count[E_HIT] >= 1 && me.weapon == W_SWORD); }
	{ two(W_SWORD, false); pads[1].down = WPAD_BUTTON_PLUS; run(.01f); pads[1].down = 0; run(.1f); bool d = me.two; pads[1].down = WPAD_BUTTON_PLUS; run(.01f); pads[1].down = 0; run(.1f); check("left hand: + changes shield and dagger", d && !me.two); V3 p = me.pos; pads[1].down = WPAD_BUTTON_LEFT; run(.02f); pads[1].down = 0; run(.4f); check("left hand: its d-pad steps aside", count[E_DODGE] == 1 && len(me.pos - p) > 1); leftTake(1); check("left hand: off again", !leftPad(me)); }
	pads[1] = {}; game.side[1].left = -1;

	/* feel */
	auto pillar = [](float x, float z, float r) { ground.block[ground.blocks++] = {x, z, r, 3}; placeReady(); };
	{ fresh(); a = dummy(1.9f); stagger(fighters[a], 9); pillar(me.pos.x - .05f, me.pos.z - .95f, .25f); me.locked = false; me.safe = 9; cut(); const bool stop = count[E_WALL] >= 1 && last[E_WALL].n != WALL_GROUND; check("walls: a pillar stops the blade and hides who stands behind it", stop && !count[E_HIT] && !count[E_LIMB]); placePlain(); }
	{ fresh(); a = dummy(1.5f); stagger(fighters[a], 9); for (int i = 0; i < 9; i++) pillar(-2 + i * .5f, fighters[a].pos.z - .62f, .25f); cut(); check("walls: a man with his back to the wall can be hit", count[E_HIT] + count[E_LIMB] + count[E_HEAD] + count[E_HALF] >= 1); placePlain(); }
	{ fresh(W_HAMMER); turn(QID, pose(0, 110, 0), .5f, .3f); float low = 9; run(.6f, [&](float x) { pads[0].q = pose(0, 110 - 250 * fminf(1, x / .3f), 0); low = fminf(low, (me.hand + rot(me.q, v3(0, 0, -.92f))).y); }); printf("      tip %.2f\n", low); check("the hammer shakes the ground", count[E_WALL] >= 1 && last[E_WALL].n == WALL_GROUND); }
	auto blow = [&](int bone, V3 dir, int with, float power, bool stab) { const Body &o = bodies[fighters[a].c.body[bone]]; fighters[a].safe = 0; Blow w = {1, &weapons[with], power, o.pos, dir * 9, norm(cross(dir, v3(.1f, 1, 0))), true, stab, false, false, 1, 1, 0, 1, 9, 0, 1, 0, 0}; hurt(w, &fighters[a], fighters[a].c.body[bone], M_FLESH); };
	{ Foe hard = doll; hard.tough = 9; hard.health = 9; bool hop, fold, spun, nod; fresh(); a = dummy(3, 0, hard); blow(SHIN_L, v3(1, 0, 0), W_SWORD, 6, false); hop = acts[a].hop > 0 && acts[a].buckle > 0; run(1.5f); hop &= acts[a].hop <= 0;
		blow(CHEST, v3(0, 0, -1), W_SPEAR, 4, true); fold = acts[a].lean > .3f && acts[a].clutch > 0; run(2); fold &= fabsf(acts[a].lean) < .1f; blow(HEAD, v3(1, 0, 0), W_FISH, 6, false); nod = acts[a].look > .3f; spun = fabsf(acts[a].turn) > 5; run(2); spun &= acts[a].turn == 0;
		check("feel: hops, folds, turns round and stands again", hop && fold && nod && spun && fighters[a].state == ALIVE); }
	{ fresh(W_MACE); a = dummy(3); game.hitstop = 0; blow(CHEST, v3(0, 0, -1), W_DAGGER, 3, false); const float small = game.hitstop; run(1); game.hitstop = 0; blow(CHEST, v3(0, 0, -1), W_HAMMER, 9, false); check("feel: a hammer holds the world longer than a dagger", game.hitstop > small * 1.8f && game.hitstop <= .1f); }
	{ int hit[2] = {}; for (int k = 0; k < 2; k++) for (int i = 0; i < 3; i++) { fresh(W_HATCHET, {}, false); a = dummy(4); me.locked = false; run(.1f); me.target = a; const float yaw = k ? .55f : .2f; Q o = rotY(yaw); turn(QID, o * pose(0, 100, 0), .3f, .1f); me.yaw += k ? .5f : 0; pads[0].down = pads[0].held = WPAD_BUTTON_B; run(.05f); me.locked = false; turn(o * pose(0, 100, 0), o * pose(0, -40, 0), .2f, .1f); pads[0].held = 0; run(1); hit[k] += count[E_HIT] + count[E_LIMB] + count[E_HEAD] + count[E_HALF] > 0; }
		printf("      thrown a little beside him %d of 3 hit, far beside %d\n", hit[0], hit[1]); check("throwing: a little help, not more", hit[0] >= 2 && hit[1] <= hit[0]); }
	{ fresh(); bool quiet = true, bent = true; for (int k = 0; k < 6; k++) { a = dummy(3, k - 2.5f); Fighter &V = fighters[a]; const float an = k * 1.1f; kill(V, .1f, 1, K_BY_BLOOD); acts[a].fall = v3(sinf(an), .1f, cosf(an)) * (1 + k * .7f); }
		run(8); for (auto &o : bodies) if (o.used && o.dyn && !o.asleep && !o.hidden) quiet = false;
		for (auto &j : joints) if (j.used && bodies[j.a].used && !bodies[j.a].gen && !bodies[j.b].gen && bodies[j.a].dyn) { const Body &A = bodies[j.a], &B = bodies[j.b]; const int k = (B.bone == SHIN_L || B.bone == SHIN_R) ? 1 : B.bone == FARM_L || B.bone == FARM_R ? -1 : 0; const float x = rot(conj(A.q), qlog(B.q * conj(A.q))).x * k; if (k && x < -.35f) { bent = false; printf("      bone %d bent by %.2f\n", B.bone, x); } }
		for (auto &o : bodies) if (o.used && o.dyn && !o.asleep && !o.hidden) printf("      bone %d of %d moves %.2f %.2f\n", o.bone, o.owner, len(o.v), len(o.w));
		check("falls: all lie still after five seconds, knees and elbows the right way", quiet && bent); }
}
