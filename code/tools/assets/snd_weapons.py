"""Blades in the air, what stops them, blunt blows and things that break.  /tmp/snd/v/bin/python tools/assets/snd_weapons.py"""
from snd_lib import *

def pick(names, i): return names[i % len(names)]

# ---------------------------------------------------------------- through the air: a recorded swing over made air, for weight
def whoosh(i):
    rec = S(pick(['sn_seax-swing-1', 'sn_sabre-swing-2', 'sn_katana-swing-3', 'sn_seax-swing-4', 'sn_norse-sword-katana-1', 'sn_sabre-swing-4'], i).replace('sn_norse-sword-katana-1', 'sn_katana-swing-1'))
    rec = loudest(rec, .32, .14); d = .30
    air = swish(d, 260, 1500 + 120 * i, 420, .5, 1.5)
    return mix((rec, -3), (air, -5), (loudest(raw('whoosh', i), .32, .14), -4), (swish(d, 90, 260, 80, .5, 1.2), -9))
def whoosh_big(i):
    rec = loudest(S(pick(['sn_axe-swing-1', 'sn_axe-swing-2', 'sn_spear-swing-2', 'sn_axe-swing-4'], i), -4), .5, .22); d = .48
    return lp(mix((loudest(raw('whoosh_big', i), .5, .24), 0), (rec, -5), (swish(d, 120, 750 + 60 * i, 160, .52, 1.4), -5), (swish(d, 50, 180, 50, .55, 1.3), -3), (S('con_swing-hammer-%d' % (i % 3 + 1)), -8, .05)), 7000)
def whoosh_fast(i):
    rec = loudest(S('sn_dagger-swing-%d' % (i % 4 + 1), 1), .2, .08)
    return hp(mix((pitch(loudest(raw('whoosh', i), .26, .11), 4), 0), (rec, -9), (swish(.17, 600, 2600 + 200 * i, 900, .5, 1.6), -5)), 250)
put('whoosh', [lambda i=i: whoosh(i) for i in range(5)], 22050, -17)
put('whoosh_big', [lambda i=i: whoosh_big(i) for i in range(4)], 22050, -15)
put('whoosh_fast', [lambda i=i: whoosh_fast(i) for i in range(4)], 22050, -19)
def throw(i):
    d = .42; sp = swish(d, 300, 1400, 500, .25, 1.5) * (1 + .8 * np.sin(2 * np.pi * (13 + i) * t_(d)))
    return mix((loudest(S('sn_axe-swing-%d' % (i + 2), -1), .35, .12), -3), (sp, -3))
put('throw', [lambda i=i: throw(i) for i in range(2)], 22050, -16)
def spin():                                  # turning in the air: a loop of two turns
    d = 1.0; t = t_(d + .2); beat = (.5 + .5 * np.cos(2 * np.pi * 6 * t)) ** 3
    x = moving(noise(d + .2), [(0, 800), (d + .2, 800)], 1.4) * beat + moving(noise(d + .2), [(0, 240), (d + .2, 240)], 1.4) * (.25 + beat)
    return make_loop(x, .2)
put('spin', [spin], 22050, -20, loop=True)
def dash(i):
    return mix((swish(.3, 200, 900, 250, .4, 1.2), -4), (grains(.25, 500, .006, 700, 4500, .08), -8, .04), (S('con_cloth-rustle-%d' % (i + 1)), -5), (thump(95, 45, .16, .05), -9, .02))
put('dash', [lambda i=i: dash(i) for i in range(3)], 22050, -19)

# ---------------------------------------------------------------- drawn, taken, dropped
put('draw', [lambda i=i: mix((loudest(raw('draw', i), .7, .12), 0) if i < 2 else (S('sn_sabre-draw-fast-1'), -4), (S(pick(['sn_seax-draw-fast-1', 'sn_sabre-draw-fast-2', 'sn_katana-draw-fast-1'], i)), -3), (S('con_unsheathe-%d' % (i + 1)), -10)) for i in range(3)], 32000, -18)
put('pickup', [lambda i=i: mix((S('con_equip-leather-%d' % (i + 1)), -3), (S('bbk_Big-Knife---Tap-%d' % (i + 1), -5), -6, .06), (S('con_clink-%d' % (i + 1), -3)[:int(.25 * SR)], -10, .09))[:int(.55 * SR)] for i in range(3)], 32000, -19)
put('drop', [lambda i=i: mix((E('drop', i, 1.0, -(i > 2)), -1), (S('con_drop-weapon-%d' % (i % 3 + 1), -2 - (i > 2) * 2), -4), (S('rubfall_bfh1_metal_falling_0%d' % (i + 1), -2), -7, .03), (thump(150, 60, .14, .04), -8)) for i in range(4)], 32000, -18)

# ---------------------------------------------------------------- steel on steel
CLASH = ['sn_seax-norse-sword-1', 'sn_sabre-katana-2', 'sn_seax-katana-3', 'sn_norse-sword-katana-4', 'sn_seax-norse-sword-3', 'sn_sabre-katana-4']
def ringing(f, tau, spread=1.0):
    """the partials of a struck blade"""
    return modes(tau * 3, [(f * m * spread, a, tau * d) for m, a, d in ((1, 1, 1), (1.506, .6, .8), (2.31, .8, .7), (2.97, .4, .55), (3.93, .45, .45), (5.2, .25, .3), (6.71, .2, .22))])
def clang(i):
    rec = events(S(CLASH[i], -1), .09, -30)[0][:int(.65 * SR)]
    hit = mix((hp(rec, 200), 0), (E('clang', i, .75, [0, 0, 0, 0, -2, 1.5][i]), 1), (S('con_clash-%d' % (i + 1), -3), -7), (ringing(720 + 90 * i, .2), -14), (thump(210, 90, .12, .03), -11), (grains(.02, 2000, .001, 2000, 9000), -8))
    return fade(comp(drive(hit, 1.6), -14, 2.5)[:int(.75 * SR)], .0005, .2)
put('clang', [lambda i=i: clang(i) for i in range(6)], 32000, -12)
def parry(i):                                # a perfect parry: two real blades that ring, and the made ring only as a shimmer below
    f = [1180, 1320, 1040][i]
    bell = modes(1.3, [(f, 1, .34), (f * 1.004, .7, .3), (f * 2.09, .7, .26), (f * 2.76, .45, .18), (f * 4.07, .35, .12), (f * 5.4, .2, .08), (f * .5, .25, .15)], .0003, .001)
    hit = mix((E('parry', i, 1.2, rel=.4), 0), (S(CLASH[i * 2], 1)[:int(.25 * SR)], -4), (bell, -15), (grains(.012, 3000, .001, 3000, 12000), -6), (thump(260, 110, .1, .025), -9))
    return fade(room(hit, .5, .12, 7000)[:int(1.25 * SR)], .0005, .35)
put('parry', [lambda i=i: parry(i) for i in range(3)], 32000, -13)
def block(i):                                # caught on the guard: short and heavy
    hit = mix((E('block', i, .4), 1), (S('con_block-%d' % (i + 1), -2), -3), (S(CLASH[i], -5)[:int(.3 * SR)], -1), (thump(170, 58, .12, .03), -13),
              (S('ken_impactMetal_heavy_00%d' % i, -3), -6))
    return fade(comp(drive(lp(hit, 9000), 2), -12, 3)[:int(.38 * SR)], .0005, .1)
put('block', [lambda i=i: block(i) for i in range(4)], 32000, -12)
def scrape(i):
    rec = S(['bbk_Big-Knife---Scrape-2', 'bbk_Big-Knife---Scrape-5', 'bbk_Serrated-Knife---Scrape-1'][i], -5)[:int(.55 * SR)]
    drag = S(['sn_seax-draw-fast-2', 'sn_sabre-draw-fast-1', 'sn_katana-draw-fast-2'][i], -3)[:int(.5 * SR)]
    return fade(mix((loudest(raw('scrape', i), .55, .1), 0), (rec, -5), (drag, -5), (S('con_clink-%d' % (i + 1)), -9)), .004, .12)
def scrape_more(i):                          # short ones: a blade that only slides along another
    rec = ['bbk_Big-Knife---Scrape-3', 'bbk_Small-Knife---Scrape-2', 'bbk_Big-Knife---Scrape-7', 'bbk_Serrated-Knife---Scrape-3', 'bbk_Small-Knife---Scrape-5', 'bbk_Big-Knife---Scrape-9'][i]
    drag = ['sn_dagger-draw-slow-1', 'sn_seax-draw-fast-1', 'sn_dagger-draw-fast-2', 'sn_sabre-draw-fast-3', 'sn_katana-draw-fast-1', 'sn_seax-draw-fast-3'][i]
    return fade(mix((loudest(S(rec, -4), .42, .08), 0), (loudest(S(drag, -2), .40, .08), -3), (pitch(loudest(raw('scrape', i + 1), .40, .06), 2 - i % 3 * 2), -7), (S('con_clink-%d' % (i % 5 + 1), -2), -13)), .004, .12)
put('scrape', [lambda i=i: scrape(i) if i < 3 else scrape_more(i - 3) for i in range(9)], 32000, -17)

# ---------------------------------------------------------------- what else stops a blade
def plate(i):
    low_ = modes(.3, [(310 + 25 * i, 1, .05), (522 + 31 * i, .7, .045), (897, .5, .035), (1433, .4, .03), (2210, .25, .02)])
    hit = mix((E('plate', i, .6), 1), (S('con_hit-plate-%d' % (i + 1)), -3), (S('ken_impactPlate_heavy_00%d' % i, -3), -7), (low_, -9), (thump(140, 55, .18, .05), -3), (grains(.015, 2500, .001, 1500, 8000), -9))
    return comp(drive(hit, 1.8), -13, 3)
put('plate', [lambda i=i: plate(i) for i in range(4)], 32000, -13)
def mail(i):
    return mix((E('mail', i, .5), 0), (S('con_hit-mail-%d' % (i % 3 + 1), -2), -4), (grains(.14, 650, .0025, 2500, 9000, .04), -4), (S('con_equip-mail-%d' % (i % 2 + 1)), -12, .02), (thump(120, 55, .15, .045), -3))
put('mail', [lambda i=i: mail(i) for i in range(3)], 32000, -15)
def wood_more(i):
    return fade(comp(drive(mix((loudest(S(['rubwm_wood_hit_05', 'rubwm_wood_hit_06', 'rub2_sfx100v2_wood_hit_01', 'rubwm_wood_hit_08', 'rubfall_bfh1_wood_hit_02'][i], -2), .45, .01), 0), (S('ken_impactWood_medium_00%d' % i, -4), -3), (pitch(E('wood', i, .5), 2.5 - i), -5),
                          (thump(150 + 12 * i, 65, .12, .035), -5)), 1.5), -14, 2.5), .001, .1)
put('wood', [lambda i=i: comp(drive(mix((E('wood', i, .5), 1), (S('ken_impactWood_heavy_00%d' % i, -3), -3), (S('rubwm_wood_hit_0%d' % (i + 1), -2), -4), (thump(160, 70, .12, .035), -5),
    (grains(.1, 250, .002, 900, 5000, .03), -12)), 1.5), -14, 2.5) if i < 4 else wood_more(i - 4) for i in range(9)], 32000, -14)
put('stone', [lambda i=i: mix((E('stone', i, .6, -1.5 * (i > 1)), 0), (S('ken_impactMining_00%d' % i, -3), -3), (S(CLASH[i], -2)[:int(.1 * SR)], -8), (grains(.3, 220, .004, 900, 6000, .08), -10, .02), (thump(130, 60, .12, .035), -6)) for i in range(3)], 32000, -14)
def helmet(i):
    f = [540, 610, 485][i]
    bell = modes(.9, [(f, 1, .2), (f * 1.008, .6, .18), (f * 1.83, .7, .13), (f * 2.61, .5, .09), (f * 3.9, .3, .06), (f * 5.7, .15, .04)], .0004, .002)
    return fade(mix((E('helmet', i, .8, rel=.3), 0), (bell, -10), (S('con_hit-plate-%d' % (i + 2), 1), -3), (S('ken_impactPlate_heavy_00%d' % i, 2)[:int(.2 * SR)], -10), (thump(180, 70, .14, .04), -5)), .0004, .25)
put('helmet', [lambda i=i: helmet(i) for i in range(3)], 32000, -14)
def armor_off(i):
    return mix((E('armor_off', i, 1.0, -1.5 * (i > 1)), -1), (S('con_plate-clank-%d' % (i + 1), -3), -4), (S('con_drop-weapon-%d' % (i + 1), -5), -5, .16), (S('con_equip-plate-%d' % (i + 1)), -9, .02), (S('con_plate-clank-%d' % (i + 4), -1), -8, .33),
               (grains(.08, 200, .002, 1000, 6000, .03), -12), (thump(110, 55, .14, .045), -9, .17))
put('armor_off', [lambda i=i: armor_off(i) for i in range(3)], 32000, -16)
def shield_break(i):
    hit = mix((E('shield_break', i, 1.0, rel=.25), 1), (S('rubfall_bfh1_wood_breaking_0%d' % (i % 2 + 1), -2), -4), (S('rubwm_wood_cracking_0%d' % (i + 1)), -6), (thump(150, 45, .3, .08), -3), (grains(.45, 260, .003, 700, 7000, .12), -9, .03),
              (S('ken_impactMetal_medium_00%d' % i, -4), -9, .02))
    return comp(drive(hit, 1.7), -14, 3)
put('shield_break', [lambda i=i: shield_break(i) for i in range(4)], 32000, -12)
def stick(i):
    twang = modes(.4, [(88 + 7 * i, 1, .1), (241 + 11 * i, .5, .07), (650, .25, .04), (1900 + 60 * i, .1, .12)]) * (1 + .5 * np.sin(2 * np.pi * 27 * t_(.4)))
    return mix((S('ken_impactWood_medium_00%d' % i, -4), 0), (twang, -6, .006), (thump(190, 80, .08, .025), -6), (S('ken_impactMetal_light_00%d' % i, 2), -14))
put('stick', [lambda i=i: stick(i) for i in range(3)], 22050, -15)
put('break', [lambda i=i: comp(mix((S('rubfall_bfh1_breaking_0%d' % (i + 1), -2), 0), (S('rubwm_wood_breaking_0%d' % (i % 2 + 1), -3 + i), -5), (S('rubfall_bfh1_wood_falling_0%d' % (i % 2 + 1)), -9, .12),
    (thump(130, 50, .22, .06), -5), (grains(.5, 150, .004, 500, 5000, .15), -12, .05)), -14, 2.5) for i in range(3)], 22050, -14)

# ---------------------------------------------------------------- blunt
put('bonk', [lambda i=i: mix((S('ken_impactWood_medium_00%d' % (i + 2), 2), 0), (modes(.12, [(340 + 30 * i, 1, .035), (870 + 50 * i, .45, .02)]), -5), (thump(170, 90, .07, .02), -8)) for i in range(3)], 32000, -16)
put('thud', [lambda i=i: comp(mix((S('ken_impactSoft_heavy_00%d' % i, -4), 0), (S('rubfall_bfh1_hit_0%d' % (i + 1), -5), -7), (thump(125, 42, .28, .075), 0), (bp(noise(.05), 150, 1200) * np.exp(-t_(.05) / .012), -7)), -12, 2.5)
    for i in range(4)], 22050, -13)
# bare hands: the takes fist_* lead. A fist on iron is a dull knock with little ring in it, and never a bell
def fist(i, *more): return comp(mix((E('fist_body', i, .35), 0), (S('con_punch-%d' % (i % 3 + 1), -1), -6), (S('ken_impactPunch_heavy_00%d' % i, -2), -5), (thump(140, 52, .12, .035), -10), *more), -12, 3)
put('punch', [lambda i=i: fist(i) for i in range(4)], 22050, -14)
put('punch_face', [lambda i=i: comp(mix((E('fist_face', i, .3), 0), (E('fist_body', (i + 1) % 4, .25), -7), (S('con_punch-%d' % (i % 3 + 1), 1), -7), (thump(165, 70, .1, .03), -8)), -12, 3) for i in range(4)], 22050, -14)
put('punch_mail', [lambda i=i: comp(mix((E('fist_mail', i, .3), 0), (E('fist_body', i, .3, -2), -4), (S('con_equip-mail-%d' % (i % 2 + 1))[:int(.3 * SR)], -9, .015), (grains(.13, 420, .0025, 2500, 7500, .04), -12, .008), (thump(120, 50, .14, .045), -5)), -13, 3) for i in range(3)], 22050, -15)
put('punch_plate', [lambda i=i: comp(mix((E('fist_body', i, .3, -3), 0), (lp(E('plate', i, .3, -4), 1500), -6), (lp(S('con_hit-plate-%d' % (i + 1), -4)[:int(.25 * SR)], 1200), -8), (E('fist_face', i, .15), -9), (thump(115, 48, .17, .05), -3)), -13, 3) for i in range(3)], 22050, -14)
put('whoosh_fist', [lambda i=i: mix((loudest(raw('fist_air', i), .3, .12), 0), (swish(.24, 180, 700 + 60 * i, 220, .5, 1.6), -7), (S('con_cloth-rustle-%d' % (i + 1))[:int(.25 * SR)], -12)) for i in range(4)], 22050, -20)
put('kick', [lambda i=i: comp(mix((E('kick', i, .45), 0), (S('con_kick-%d' % (i + 1), -2), -3), (S('ken_impactPunch_heavy_00%d' % (i + 2), -6), -3), (thump(115, 38, .3, .085), 0), (S('con_cloth-rustle-%d' % (i + 3)), -13)), -12, 3)
    for i in range(3)], 22050, -13)
done()
