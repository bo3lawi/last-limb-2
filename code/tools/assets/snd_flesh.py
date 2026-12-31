"""Flesh, bone and blood.  /tmp/snd/v/bin/python tools/assets/snd_flesh.py"""
from snd_lib import *

def squelch(i, dur=.35, hz=2600):
    """wet: recorded mud and slime with a crackle of small drops"""
    a = loudest(S('rubmud_mud_%02d' % (2 + i * 3)), dur); b = loudest(S('rubwet_slime_%02d' % (i % 9 + 1)), dur)
    return lp(mix((a, 0), (b, -4, .02), (grains(dur * .8, 350, .003, 500, 3500, dur / 4), -9)), hz * 2)
def crack(i, f=1.0):
    """a bone: two or three dry snaps close together, and splinters"""
    y = np.zeros(int(.22 * SR)); at = 0.0
    for k in range(3 if i % 2 else 2):
        c = bp(noise(.014), 900 * f, 6500 * f) * np.exp(-t_(.014) / .0022) + modes(.014, [(1150 * f * (1 + .2 * k), 1, .006), (2350 * f, .6, .004)]) * .5
        a = int(at * SR); y[a:a + len(c)] += c * (1 - .25 * k); at += rng.uniform(.016, .045)
    wood = S(pick_(['rubwm_wood_cracking_01', 'rubwm_wood_cracking_02', 'rubwm_wood_cracking_03', 'rubwm_wood_cracking_04'], i), 3)
    return mix((y, 0), (loudest(wood, .18), -3, .004), (grains(.12, 220, .0015, 1500, 7000, .03), -13, .01))
def pick_(names, i): return names[i % len(names)]

def slice_(i):                               # a cut: the blade goes through, then it is wet
    blade = hp(S('con_slash-%d' % (i % 4 + 1), -1), 500)
    meat = S('con_hack-%d' % (i % 3 + 1), -2)[:int(.3 * SR)]
    return fade(comp(mix((E('slice', i, .45, -2 * (i > 3)), 1), (blade, -6), (meat, -6, .012), (squelch(i, .3), -6, .025), (thump(155, 60, .14, .04), -5, .012)), -14, 2.5), .0006, .08)
put('slice', [lambda i=i: slice_(i) for i in range(5)], 32000, -14)
def splat(i):
    return lp(mix((E('splat', i, .5, -2 * (i > 2)), 1), (loudest(S('rubwet_splash_%02d' % (i + 3)), .4), -7), (squelch(i + 2, .3), -4), (S('rubmud_mud_%02d' % (i + 14)), -5, .02), (thump(120, 55, .1, .03), -9)), 7000)
put('splat', [lambda i=i: splat(i) for i in range(4)], 22050, -17)
def sever(i):                                # a limb comes off: blade, crack, wet
    blade = hp(S('con_slash-%d' % ((i + 2) % 4 + 1), -2), 350)
    hit = mix((E('sever', i, .75, -2 * (i > 3), rel=.2), 2), (blade, -7), (S('con_crush-%d' % (i % 4 + 1), -1), -6, .015), (crack(i, .85), -5, .02), (squelch(i + 1, .5, 3200), -5, .035), (thump(125, 40, .3, .08), -2, .018),
              (S('ken_impactSoft_heavy_00%d' % i, -3), -5, .02))
    return fade(comp(drive(hit, 1.6), -14, 3)[:int(.75 * SR)], .0006, .2)
put('sever', [lambda i=i: sever(i) for i in range(5)], 32000, -11)
put('bone', [lambda i=i: comp(mix((E('bone', i, .4), 1), (crack(i), -7), (thump(160, 75, .1, .03), -8), (S('ken_impactSoft_medium_00%d' % i, -3), -9)), -14, 3) for i in range(4)], 32000, -14)
def stab(i):
    point = S('con_pierce-%d' % (i + 1))
    return fade(comp(mix((E('stab', i, .4, [0, 0, -2, 2][i]), 1), (point, -4), (squelch(i + 4, .25, 2000), -7, .03), (thump(145, 52, .16, .045), -2), (moving(noise(.09), [(0, 2500), (.09, 600)], 1.5) * decay(np.ones(int(.09 * SR)), .03, .006), -7)), -13, 3), .0005, .06)
put('stab', [lambda i=i: stab(i) for i in range(4)], 32000, -14)
def pull(i):                                 # and out again: a wet drag that rises
    d = .34; drag = moving(mix((squelch(i + 1, d, 3000), 0), (noise(d), -14)), [(0, 500), (d * .75, 2400 + 300 * i), (d, 900)], 1.3)
    return env(mix((drag, 0), (loudest(S('rubwet_slime_%02d' % (i + 11)), .2), -8, .1)), [(0, .1), (.22, 1), (.3, .6), (.5, 0)])
put('pull', [lambda i=i: pull(i) for i in range(3)], 22050, -19)
def spray(i):
    d = .75; t = t_(d); pulse = np.clip(1 + .55 * np.sin(2 * np.pi * (7.5 + i) * t - 1), 0, None)
    hiss = moving(noise(d), [(0, 3400), (d, 1300)], 1.0) * pulse * np.interp(t, [0, .03, .3, d], [0, 1, .6, 0])
    return mix((loudest(raw('spray', i), .8, .15), 0), (hiss, -9), (grains(d, 170, .006, 400, 3000, .25), -5), (squelch(i + 5, .4), -7))
put('spray', [lambda i=i: spray(i) for i in range(3)], 22050, -19)
def drip(i):
    f = 520 + 130 * i; plop = sweep(f, f * 1.9, .05) * np.exp(-t_(.05) / .012) * np.clip(t_(.05) / .002, 0, 1)
    return mix((plop, -4), (bp(noise(.02), 700, 3500) * np.exp(-t_(.02) / .004), 0), (grains(.06, 60, .002, 900, 4000), -10, .02))
put('drip', [lambda i=i: drip(i) for i in range(4)], 22050, -24)
def head_drop(i):                            # it lands, bounces and rolls
    def knock(j, g): return mix((thump(170 - 12 * j, 70, .12, .035), 0), (S('ken_impactSoft_heavy_00%d' % ((i + j) % 5), -2), -4), (modes(.05, [(290 + 20 * i, 1, .014), (710, .4, .008)]), -9))
    return mix((knock(0, 0), 0), (squelch(i + 2, .25), -7, .01), (knock(1, 0), -7, .21 + .03 * i), (knock(2, 0), -13, .36 + .03 * i), (lp(grains(.35, 90, .012, 200, 1500, .15), 1800), -16, .4), (knock(3, 0), -18, .5))
put('head_drop', [lambda i=i: head_drop(i) for i in range(3)], 22050, -15)
def crush(i):                                # a skull under a hammer, a body in two
    hit = mix((E('crush', i, .85, rel=.25), 2), (S('con_crush-%d' % (i + 2), -5), -4), (crack(i, .7), -6), (crack(i + 1, 1.1), -9, .045), (squelch(i + 3, .55, 2600), -5, .02), (thump(110, 34, .45, .12), 0),
              (loudest(S('rubwet_splash_%02d' % (i + 9)), .4), -9, .03))
    return fade(comp(drive(hit, 1.9), -15, 3)[:int(.85 * SR)], .0006, .25)
put('crush', [lambda i=i: crush(i) for i in range(3)], 32000, -11)
done()
