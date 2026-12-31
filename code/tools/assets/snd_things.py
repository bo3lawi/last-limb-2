"""Arrows, fire, ice and lightning, traps and things of the arena.  /tmp/snd/v/bin/python tools/assets/snd_things.py"""
from snd_lib import *

def bow(i):
    string = modes(.3, [(96 + 9 * i, 1, .06), (197 + 13 * i, .7, .045), (402, .35, .03), (910 + 40 * i, .2, .012)]) * (1 + .4 * np.sin(2 * np.pi * 34 * t_(.3)))
    return mix((E('bow', i, .5, -1.5 * (i > 1)), 0), (S('con_arrow-%d' % (i + 1)), -5), (string, -11), (swish(.2, 500, 2600, 900, .25, 1.5), -9, .01), (S('ken_impactWood_light_00%d' % i), -12))
put('bow', [lambda i=i: bow(i) for i in range(3)], 32000, -16)
put('arrow_fly', [lambda i=i: mix((loudest(S(['sn_scythian-recurve-arrow-passby-1', 'sn_scythian-recurve-arrow-passby-2', 'sn_crossbow-bolt-passby-1'][i]), .4, .15), 0), (swish(.3, 900, 3600, 700, .5, 3), -9, .02))
    for i in range(3)], 32000, -19)
put('arrow_hit', [lambda i=i: comp(mix((E('arrow_hit', i, .5, -1.5 * (i > 1)), 1), (S('con_arrow-%d' % (i + 3)), -5), (S('con_pierce-%d' % (i + 2)), -3, .004), (thump(165, 65, .12, .035), -3),
    (modes(.25, [(130 + 12 * i, 1, .06), (385, .4, .03)]) * (1 + .7 * np.sin(2 * np.pi * 31 * t_(.25))), -10, .01)), -13, 2.5) for i in range(3)], 32000, -15)
put('arrow_off', [lambda i=i: mix((S('con_clink-%d' % (i + 2), 2), -2), (modes(.4, [(2350 + 240 * i, 1, .07), (3900, .5, .05), (5600, .25, .03)]), -7), (swish(.3, 4200, 2000, 800, .2, 3), -12, .03),
    (S('ken_impactWood_light_00%d' % (i + 2), 3), -9, .19)) for i in range(2)], 32000, -17)

# ---------------------------------------------------------------- fire, bombs, weather, magic
def loop_of(name, t0, dur, cross=.4): return make_loop(S(name, 0, -70)[int(t0 * SR):int((t0 + dur + cross) * SR)], cross)
def fuse():
    d = 1.6; hiss = bp(noise(d), 3200, 9000) * wobble(d, 34, .5) ; return make_loop(mix((hiss, -5), (grains(d, 90, .002, 1500, 8000), 0)), .3)
put('fuse', [fuse], 32000, -23, loop=True)
def fire():
    crackle = loop_of('con_campfire-loop-1', 4, 2.6)
    roar = make_loop(lp(brown(3.0), 700) * wobble(3.0, 9, .45), .4)
    return mix((crackle, -2), (roar[:len(crackle)], -5))
put('fire', [fire], 22050, -21, loop=True)
def bomb(i):
    blast = mix((E('bomb', i, 1.8, rel=.5), 1), (S('rubbang_cannon_0%d' % (i % 2 + 1), -3), -4), (S('rubbang_bang_0%d' % (i % 2 + 3), -6), -6), (thump(105, 27, 1.1, .34), -1), (lp(brown(1.4), 500) * decay(np.ones(int(1.4 * SR)), .35), -5),
                (grains(1.1, 140, .006, 600, 6000, .35), -12, .08), (S('rubfall_bfh1_rock_falling_0%d' % (i % 2 + 2)), -14, .3))
    return fade(comp(drive(blast, 2.4), -16, 3.5), .0006, .4)
put('bomb', [lambda i=i: bomb(i) for i in range(3)], 22050, -9)
def boom(i):                                 # big and low: a kill, a title
    d = 1.6; rumble = lp(brown(d), 160) * decay(np.ones(int(d * SR)), .45, .01)
    hit = mix((E('boom', i, 1.5, rel=.5), 1), (thump(90, 31, 1.5, .5), -2), (rumble, -6), (S('ken_impactSoft_heavy_00%d' % (i + 1), -9), -6), (lp(S('rubbang_cannon_0%d' % (i + 3), -9), 900), -8))
    return fade(comp(drive(hit, 1.5), -12, 2), .002, .5)
put('boom', [lambda i=i: boom(i) for i in range(2)], 16000, -11)
def ignite(i):
    d = .7; woof = moving(noise(d), [(0, 180), (.18, 1500), (d, 350)], .9) * np.interp(t_(d), [0, .12, .3, d], [0, 1, .5, 0])
    return mix((E('ignite', i, .7), 0), (woof, -4), (lp(brown(d), 300) * decay(np.ones(int(d * SR)), .25, .1), -6), (loudest(S('rubrpg_spell_fire_0%d' % (i + 2)), .6), -7), (grains(d, 60, .003, 1500, 7000), -14))
put('ignite', [lambda i=i: ignite(i) for i in range(2)], 22050, -16)
def freeze(i):                               # ice creeping: crackle that thickens, a glassy tone under it
    d = .9; t = t_(d); creak = grains(d, 260, .0022, 1800, 9500) * np.interp(np.arange(int(d * SR) + int(.0022 * SR) + 1) / SR, [0, .5, .8, d], [.15, 1, .8, 0])
    glass = modes(d, [(1870 + 90 * i, .5, .12), (2790, .35, .1), (4410, .25, .07)]) * np.interp(t, [0, .5, d], [0, 1, 0])
    return mix((creak, 0), (glass, -13), (S('ken_impactGlass_light_00%d' % i, -4), -10, .55), (bp(noise(d), 4000, 9000) * np.interp(t, [0, .6, d], [0, 1, 0]), -16))
put('freeze', [lambda i=i: freeze(i) for i in range(2)], 32000, -18)
def frost(i):                                # a frozen man shatters
    hit = mix((E('frost', i, 1.0, rel=.3), 1), (S('ken_impactGlass_heavy_00%d' % i), -3), (S('rubfall_bfh1_glass_breaking_0%d' % (i + 1)), -2), (S('rubfall_bfh1_glass_falling_0%d' % (i + 1)), -6, .14),
              (thump(130, 46, .25, .07), -4), (grains(.6, 220, .002, 2500, 10000, .18), -9, .03), (S('con_crush-%d' % (i + 1), 3), -6))
    return comp(hit, -13, 2.5)
put('frost', [lambda i=i: frost(i) for i in range(2)], 32000, -13)
def thunder(i):
    snap = grains(.12, 500, .004, 900, 9000, .03)
    return fade(comp(drive(mix((E('thunder', i, 2.6, rel=.8), 1), (snap, -5), (S('con_thunder-%d' % (i + 1), 0, -60)[:int(2.6 * SR)], -4, .03), (thump(120, 34, .8, .22), -4, .05)), 2), -16, 3), .0006, .8)
put('thunder', [lambda i=i: thunder(i) for i in range(2)], 16000, -10)
def poison(i):
    d = .8; hiss = moving(noise(d), [(0, 2600), (d, 900)], 2) * np.interp(t_(d), [0, .1, d], [0, 1, 0])
    bubbles = mix(*[(sweep(f, f * 1.8, .05) * np.exp(-t_(.05) / .015), rng.uniform(-9, 0), rng.uniform(0, .55)) for f in rng.uniform(220, 520, 12)])
    return mix((hiss, -4), (bubbles, 0))
put('poison', [lambda i=i: poison(i) for i in range(2)], 22050, -19)
def heal(i):                                 # a deep breath and warm air, no tone
    d = 1.0; t = t_(d); breath = moving(noise(d), [(0, 500), (.45, 1500), (d, 700)], 1.2) * np.interp(t, [0, .3, .5, .62, d], [0, 1, .2, .7, 0])
    return mix((breath, 0), (swish(d, 300, 900, 1500, .6, 1.2), -8), (S('con_potion-drink-%d' % (i + 1))[:int(.4 * SR)], -4), (thump(70, 50, .2, .06), -10, .5), (thump(66, 48, .2, .06), -13, .72))
put('heal', [lambda i=i: heal(i) for i in range(2)], 22050, -19)

# ---------------------------------------------------------------- traps and the arena
def spikes(i):
    shoot = hp(S(['sn_katana-draw-fast-1', 'sn_sabre-draw-fast-3', 'sn_seax-draw-fast-3'][i], -2)[:int(.3 * SR)], 400)
    return comp(mix((E('spikes', i, .7, -1.5 * (i > 1)), 1), (S('rubrpg_blade_0%d' % (i + 1)), -6), (shoot, -2), (thump(160, 55, .18, .05), -2), (S('ken_impactMetal_heavy_00%d' % i, -2), -4, .05), (S('ken_impactMining_00%d' % i, -6), -8, .04)), -13, 3)
put('spikes', [lambda i=i: spikes(i) for i in range(3)], 32000, -13)
def saw(i):                                  # a heavy blade swings past: air, iron, the creak of its arm
    return mix((swish(.8, 90, 700 + 90 * i, 110, .55, 1.6, 2.5), 0), (swish(.8, 600, 2600, 700, .57, 4, 3), -11), (S('rubrpg_chain_0%d' % (i + 1))[:int(.5 * SR)], -13, .1), (loudest(S('ken_creak%d' % (i + 1), -4), .3), -12))
put('saw', [lambda i=i: saw(i) for i in range(3)], 22050, -16)
def gate(i):                                 # the portcullis goes up: chain, grinding stone, a last clank
    d = 2.1; clicks = mix(*[(S('ken_impactMetal_medium_00%d' % (k % 5), -5 + (k % 3)), -6 - (k % 2) * 3, .05 + k * .135) for k in range(13)])
    grind = loudest(S('con_grind-%d' % (i % 2 + 1), -7), 1.8)
    return mix((loudest(raw('gate', i), 2.0, .5), 0), (clicks, -8), (S('con_gate-%d' % (i % 2 + 1), -5), -7), (S('rubrpg_chain_0%d' % (i + 1), -3), -10, .2), (lp(brown(d), 240) * np.interp(t_(d), [0, .2, 1.7, d], [0, 1, 1, 0]), -7),
               (grind, -10, .1), (thump(120, 45, .3, .08), -5, 1.85), (S('ken_impactPlate_heavy_00%d' % i, -6), -4, 1.85))
put('gate', [lambda i=i: gate(i) for i in range(3)], 22050, -15)
def gate_shut(i):
    slam = mix((E('gate_shut', i, 1.2, at=-6, rel=.4), 1), (thump(100, 33, .7, .18), -3), (S('rubwm_metal_slam_01', -4 - i), -1), (S('con_gate-%d' % (i + 2), -6), -5), (S('rubfall_bfh1_rock_hit_01', -3 - 2 * i), -7), (grains(.6, 120, .005, 500, 4000, .2), -14, .05))
    return fade(comp(mix((S('rubrpg_chain_0%d' % (i + 2), 1)[:int(.35 * SR)], -8), (slam, 0, .3)), -13, 2.5), .002, .2)
put('gate_shut', [lambda i=i: gate_shut(i) for i in range(2)], 22050, -12)
put('chain', [lambda i=i: mix((S('rubrpg_chain_0%d' % (i + 1)), 0), (S('rubwm_keys_0%d' % (i + 1), -8), -10)) for i in range(3)], 32000, -19)
def horn(i):                                 # no instrument (there is no music in the game): a hundred men shout one battle cry
    return room(mix((E('cry', i, 1.8, -1, lead=.03, rel=.5), 0), (thump(95, 38, .5, .15), -9, .02)), 1.0, .2, 3000)[:int(2.2 * SR)]
put('horn', [lambda i=i: horn(i) for i in range(2)], 22050, -13)
def drum(i):                                 # no drum either: a whole garrison stamps once, boots and shields
    return fade(mix((E('stomp', i, 1.2, -2, rel=.4), 0), (thump(100, 36, .5, .13), -3), (grains(.12, 400, .004, 200, 2500, .03), -12)), .001, .35)
put('drum', [lambda i=i: drum(i) for i in range(4)], 22050, -11)

# ---------------------------------------------------------------- small things
put('melon', [lambda i=i: comp(mix((E('melon', i, .7, -1.5 * (i > 1), rel=.2), 0), (thump(150, 60, .12, .035), -6)), -13, 2.5) for i in range(4)], 32000, -14)
put('coin', [lambda i=i: S('con_coin-pickup-%d' % (i + 1))[:int(.45 * SR)] for i in range(4)], 32000, -21)
put('coins', [lambda i=i: mix((S('con_coins-%d' % (i + 1)), 0), (S('con_coins-%d' % (i + 3), -2), -4, .11), (S('rubrpg_item_coins_0%d' % (i + 1)), -5, .03), (S('ken_dropLeather'), -10))[:int(.8 * SR)] for i in range(2)], 32000, -18)
put('drink', [lambda i=i: mix((S('con_potion-cork-%d' % (i + 1)), -6), (S('con_potion-drink-%d' % (i + 1))[:int(1.0 * SR)], 0, .12)) for i in range(2)], 22050, -19)
def bones(i):                                # a skeleton falls apart
    hits = [(modes(.09, [(f, 1, .02), (f * 2.3, .4, .012)]) + bp(noise(.09), 1500, 6000) * np.exp(-t_(.09) / .004), rng.uniform(-10, 0) - 8 * at, at)
            for at, f in zip(np.sort(rng.uniform(0, .7, 22) ** 1.3), rng.uniform(380, 1500, 22))]
    return mix((loudest(raw('bones', i), 1.0, .15), 0), (mix(*hits), -6), (S('rubfall_bfh1_wood_falling_0%d' % (i % 2 + 1), 5), -9, .02), (thump(120, 60, .12, .035), -9), (S('ken_impactWood_light_00%d' % i, 2), -8, .3))
put('bones', [lambda i=i: bones(i) for i in range(3)], 22050, -15)

# ---------------------------------------------------------------- signs for the player
def glint(i):                                # an attack is coming: a blade turned into the light, a short bright steel slide
    return hp(mix((loudest(raw('draw', i), .3, .06), 0), (swish(.22, 2000, 6500, 8000, .75, 3), -5), (S('con_clink-%d' % (i + 1), 4)[:int(.12 * SR)], -9, .03)), 1200)
put('glint', [lambda i=i: glint(i) for i in range(2)], 32000, -18)
def heart():
    beat = lambda f: lp(thump(f * 1.7, f, .22, .05), 260) + bp(noise(.22), 60, 220) * np.exp(-t_(.22) / .03) * .25
    return mix((beat(52), 0), (beat(46), -4, .27))
put('heart', [heart], 16000, -16)
def slow(up):
    d = .9 if not up else .6
    pts = [(0, 3000), (d, 130)] if not up else [(0, 150), (d, 3200)]
    air = moving(noise(d), pts, 2.2) * np.interp(t_(d), [0, d * (.25 if not up else .8), d], [0, 1, 0])
    tone = sweep(300, 45, d) if not up else sweep(50, 280, d)
    return mix((air, 0), (tone * np.interp(t_(d), [0, d * .2, d], [0, 1, 0]), -8), (thump(80, 35, .5, .15), -5, 0 if not up else d - .1))
put('slow_in', [lambda: slow(False)], 22050, -16)
put('slow_out', [lambda: slow(True)], 22050, -18)
put('stamp', [lambda i=i: comp(mix((S('ken_impactPlank_medium_00%d' % i, -5), 0), (thump(125, 48, .25, .07), -1), (S('ken_bookClose', -2), -5), (S('ken_impactSoft_heavy_00%d' % i, -4), -5)), -12, 3) for i in range(2)], 22050, -13)
def combo():                                 # one flick against a blade's edge; the game raises its pitch
    return mix((E('tick', 0, .25), 0), (S('con_coin-pickup-1')[:int(.05 * SR)], -10), (S('ken_impactMetal_light_000', 2)[:int(.1 * SR)], -5), (thump(220, 130, .06, .02), -7))
put('combo', [combo], 32000, -18)

# ---------------------------------------------------------------- menus: wood, parchment, iron
put('ui_move', [lambda i=i: mix((S('ken_impactWood_light_00%d' % i, 2)[:int(.09 * SR)], 0), (modes(.05, [(720 + 30 * i, 1, .012)]), -9)) for i in range(2)], 32000, -24)
put('ui_ok', [lambda i=i: mix((S('ken_metalLatch'), -4), (S('ken_impactPlank_medium_00%d' % (i + 1)), 0), (thump(160, 80, .1, .03), -6)) for i in range(1)], 32000, -18)
put('ui_back', [lambda: mix((S('ken_bookPlace1'), 0), (thump(130, 70, .09, .03), -8))], 22050, -20)
put('ui_buy', [lambda: mix((S('con_coins-2'), 0), (S('rubrpg_item_coins_02'), -4, .08), (S('ken_impactPlank_medium_003'), -7))[:int(.9 * SR)]], 32000, -17)
put('ui_denied', [lambda: mix((S('ken_impactWood_medium_000', -5), 0), (S('ken_impactWood_medium_001', -8), -2, .13), (modes(.3, [(147, 1, .08), (156, .8, .08)]), -8, .13))], 22050, -18)
put('ui_card', [lambda i=i: S('ken_bookFlip%d' % (i + 1))[:int(.4 * SR)] for i in range(3)], 32000, -22)
put('ui_unlock', [lambda i=i: mix((E('lock', i, 1.3, lead=.05, rel=.3), 0), (S('rubwm_lock_open_01'), -5), (thump(110, 50, .4, .12), -6, .22)) for i in range(3)], 32000, -16)
put('ui_ready', [lambda i=i: mix((S('sn_seax-draw-fast-%d' % (i + 1))[:int(.35 * SR)], -5), (thump(130, 55, .3, .09), 0, .03), (S('ken_impactPlate_medium_00%d' % i, -3), -7, .03)) for i in range(2)], 32000, -17)
done()
