"""Falls, feet and cloth.  /tmp/snd/v/bin/python tools/assets/snd_body.py"""
from snd_lib import *

def fall(i):                                 # a man with all he wears
    body = mix((E('fall', i, 1.1, rel=.3), 1), (S('ken_impactSoft_heavy_00%d' % (i % 4 + 1), -6), -2), (thump(110, 36, .34, .1), -1), (S('con_fall-armoured-%d' % (i % 3 + 1), -2), -5), (S('con_equip-mail-%d' % (i % 2 + 1), -2), -11, .06),
               (grains(.3, 300, .004, 500, 4000, .09), -12, .01), (S('con_fall-%d' % (i % 3 + 1), -3), -3, .09), (thump(95, 40, .18, .05), -8, .17))
    return comp(body, -13, 2.5)
put('fall', [lambda i=i: fall(i) for i in range(5)], 22050, -13)
def step(kind, i, weight=-8):
    rec = loudest(S('con_step-%s-%d' % (kind, i + 1)), .24, .012)
    return fade(mix((rec, 0), (thump(95, 55, .08, .025), weight)), .002, .06)
put('step_sand', [lambda i=i: step('sand', i) for i in range(6)], 22050, -22)
put('step_stone', [lambda i=i: mix((step('stone', i, -10), 0), (hp(loudest(S('ken_footstep_concrete_00%d' % (i % 5)), .18), 900), -8)) for i in range(6)], 22050, -22)
def snow(i): return step('snow', i, -12) if i < 4 else fade(mix((loudest(S('ken_footstep_snow_00%d' % (i - 4)), .24, .012), 0), (loudest(S('con_step-snow-%d' % (i % 4 + 1), 2.5 - i % 3), .20, .012), -9), (thump(95, 55, .08, .025), -12)), .002, .06)
put('step_snow', [lambda i=i: snow(i) for i in range(9)], 22050, -24)
put('step_wood', [lambda i=i: step('wood', i) for i in range(6)], 22050, -22)
put('step_grass', [lambda i=i: step('grass', i) for i in range(6)], 22050, -23)
def bone_step(i):
    return mix((step('gravel', i, -12), -3), (grains(.14, 110, .002, 1200, 6000, .04), -2), (modes(.05, [(830 + 90 * i, 1, .012), (1710, .5, .008)]), -10, .015))
put('step_bone', [lambda i=i: bone_step(i) for i in range(4)], 22050, -22)
put('land', [lambda i=i: comp(mix((step('gravel', i, -4), -2), (step('dirt', i + 1), -3, .035), (thump(105, 40, .22, .065), 0), (S('con_equip-leather-%d' % (i + 1)), -10, .01)), -12, 2.5) for i in range(3)], 22050, -16)
def cloth(i):
    if i < 4: return mix((S('con_cloth-rustle-%d' % (i + 1)), 0), (S('ken_cloth%d' % (i + 1)), -5))
    a, b, k = [('con_cloth-rustle-5', 'con_equip-cloth-1', 0), ('con_cloth-rustle-6', 'con_equip-cloth-2', 0), ('con_equip-cloth-3', 'ken_cloth2', -2), ('con_equip-cloth-1', 'ken_clothBelt', 2), ('con_equip-cloth-2', 'con_cloth-rustle-3', -3)][i - 4]
    return fade(mix((loudest(S(a, k), .40, .06), 0), (loudest(S(b, -k), .34, .05), -6)), .004, .10)
put('cloth', [lambda i=i: cloth(i) for i in range(9)], 22050, -24)
done()
