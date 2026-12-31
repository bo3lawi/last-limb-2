"""Things for the challenges (source/things.cpp). fruit/*: they fly and are cut, their middle is at 0; their materials (g_...) say what is inside of them.
prop/*: they stand on z = 0 or, when they hang or roll, have their middle at 0; the front looks towards -y."""
from props_parts import *
import props_lib as K
PLANK = (.56, .37, .21); OLD = (.44, .33, .24)
for n_ in ('g_melon', 'g_pumpkin', 'g_pale', 'g_green', 'g_citrus', 'g_cheese', 'g_ham'): K.MATS[n_] = (None, 1, .0, None); K.MAT.append(n_)

def ribbed(r, n, prof, mat, col, dent):
    p = lathe([(a * r, b) for a, b in prof], 2 * n, mat, col, sharp=55); return p.warp(lambda v: Vector((v.x * (1 - dent * (round(math.atan2(v.y, v.x) / (pi / n)) % 2)), v.y * (1 - dent * (round(math.atan2(v.y, v.x) / (pi / n)) % 2)), v.z)))
def leaf(l, w, col=(.30, .48, .16)):
    from props_items import leaf as f
    return f(l, w, col)
def ang(q): return math.atan2(q[1], q[0])
def stalk(z, col=(.45, .42, .22), r=.012, l=.05): return tube([(0, 0, z - .01), (.008, 0, z + l * .5), (.030, 0, z + l)], [r * 1.2, r, r * 1.1], 5, 'p_wood', col, sharp=60)

def melon():
    n = 14; p = lathe([(0, -.185), (.095, -.168), (.158, -.098), (.180, 0), (.158, .098), (.095, .168), (0, .185)], n, 'g_melon', (.17, .44, .16), sharp=80).scale(1.0, 1, 1)
    return p.paint(lambda q, n, c, w: (.80, .92, .46) if round(ang(q) / (2 * pi / 14)) % 2 else (.30, .62, .24)) + stalk(.18)
def pumpkin():
    p = ribbed(.205, 8, ((0, -.125), (.45, -.150), (.86, -.10), (1, -.01), (.88, .09), (.50, .140), (0, .118)), 'g_pumpkin', (.96, .50, .11), .10)
    p.paint(lambda q, n, c, w: mul(mix(c, (1, .70, .22), smooth(.02, .14, q[2])), .74 + .28 * smooth(.155, .20, Vector((q[0], q[1])).length) + .2 * smooth(.05, .14, q[2])))
    return p + tube([(0, 0, .11), (.006, 0, .16), (.030, .01, .20), (.055, .01, .21)], [.040, .024, .021, .025], 6, 'p_wood', (.42, .50, .20), sharp=50)
def cabbage():
    p = ball(.150, 'g_green', (.62, .80, .36), 9, 5, sharp=70); L = P()
    for i in range(6): # leaves with a thickness, so that they can be cut
        sec = lambda w, y, z, t=.007: [(-w, y, z), (w, y, z), (w * .9, y - t * 1.6, z + t), (-w * .9, y - t * 1.6, z + t)]
        L + loft([sec(.045, .045, -.148), sec(.10, .118, -.10), sec(.105, .176, .02), sec(.05, .168, .11)], 'g_green', (.44, .66, .24), sharp=80).rot(i * 60 + (i % 2) * 14)
    p.paint(lambda q, n, c, w: mix(c, (.88, .94, .62), smooth(.02, .16, q[2]))); return p + L.paint(lambda q, n, c, w: mix(c, (.70, .84, .42), smooth(-.02, .12, q[2])))
def apple():
    p = lathe([(0, -.092), (.040, -.108), (.090, -.070), (.118, .010), (.104, .074), (.052, .100), (0, .072)], 11, 'g_pale', (.86, .13, .10), sharp=80)
    p.paint(lambda q, n, c, w: mix(c, (.98, .72, .22), .8 * smooth(.2, 1, cos(ang(q) * 1 + .6)) * smooth(-.06, .09, q[2]))); return p + stalk(.080, r=.008, l=.06) + leaf(.09, .04).rot(18, 'X').rot(40).move(.01, 0, .115)
def orange():
    p = ball(.105, 'g_citrus', (1, .55, .08), 10, 5, sharp=80); p.paint(lambda q, n, c, w: mix(c, (1, .74, .20), .6 * smooth(0, .1, q[2]))); return p + leaf(.09, .04).rot(20, 'X').rot(200).move(0, 0, .098) + lathe([(.014, .098), (.010, .110), (0, .112)], 5, 'p_wood', (.42, .50, .20))
def turnip():
    p = lathe([(0, -.200), (.012, -.150), (.050, -.105), (.108, -.040), (.118, .020), (.085, .080), (.030, .100), (0, .098)], 10, 'g_pale', (.96, .92, .84), sharp=80)
    p.paint(lambda q, n, c, w: mix(c, (.72, .20, .46), smooth(-.02, .05, q[2]))); L = P()
    for i in range(5): L + leaf(.19, .07, (.34, .58, .20)).rot(58, 'X').rot(i * 72).move(0, 0, .09)
    return p + L
def cheese():
    p = lathe([(0, -.062), (.150, -.062), (.172, -.045), (.176, 0), (.172, .045), (.150, .062), (0, .062)], 14, 'g_cheese', (.96, .76, .24), sharp=40)
    return p.paint(lambda q, n, c, w: mul(mix(c, (.86, .30, .16), 1 if abs(q[2]) < .045 else 0), 1))
def ham():
    p = lathe([(0, -.150), (.070, -.135), (.118, -.060), (.112, .030), (.066, .110), (.038, .150), (0, .160)], 10, 'g_ham', (.80, .38, .27), sharp=80).scale(1, .82, 1); p.paint(lambda q, n, c, w: mix(c, (.94, .74, .56), smooth(.02, .10, q[2]) * .7 + .5 * smooth(.5, 1, sin(ang(q) * 3))))
    return p + lathe([(.020, .12), (.017, .215), (.030, .235), (.026, .262), (0, .262)], 6, 'p_bone', (.95, .90, .78), sharp=50)
def roll():                                 # straw mat round a stick, to try blades on: 1 m
    p = lathe([(.062, 0), (.068, .02), (.066, .5), (.068, .98), (.062, 1.0), (.018, 1.0)], 10, 'p_straw', (.94, .80, .46), sharp=40, wrap=2); p.paint(lambda q, n, c, w: mul(c, .92 + .12 * (round(ang(q) * 5 / pi) % 2)))
    for z_ in (.10, .37, .64, .90): p + band(z_ - .012, z_ + .012, .067, 'p_paint', (.80, .18, .12), 10, .004)
    return p + lathe([(.018, .98), (.018, 1.02), (0, 1.025)], 6, 'p_wood', (.86, .68, .42), sharp=50)
def bigcandle():                            # .52 high
    p = lathe([(.058, 0), (.056, .20), (.054, .46), (.048, .485), (.036, .480), (0, .470)], 11, 'g_pale', (.96, .91, .76), sharp=45); d = P()
    for a, l in ((.4, .12), (1.7, .20), (3.0, .09), (4.4, .26), (5.5, .15)): d + lathe([(.006, .475 - l), (.012, .485 - l), (.008, .48)], 5, 'g_pale', (.99, .95, .82), sharp=60).move(cos(a) * .054, sin(a) * .054, 0)
    return p.paint(lambda q, n, c, w: mix(c, (1, .80, .48), .7 * smooth(.30, .48, q[2]))) + d + lathe([(.005, .46), (.004, .52)], 4, 'p_soft', INK)
def block():                                # stands under rolls and candles, top at .62
    p = lathe([(.20, 0), (.19, .04), (.165, .56), (.170, .62)], 9, 'p_wood', (.48, .34, .22), sharp=40).paint(lambda q, n, c, w: (.84, .66, .42) if n.z > .7 else mul(c, 1 + .4 * nz((q[0] * 3, q[1] * 3, q[2]), 7))); return p + band(.50, .55, .172, 'p_iron', IRON, 9, .004) + band(.06, .11, .197, 'p_iron', IRON, 9, .004)
def trestle():                              # holds one end of a log at .95, the fork opens upwards
    p = P()
    for s in (-1, 1): p + beam((s * .30, 0, 0), (s * -.10, 0, 1.12), .06, .07, col=OLD) + beam((s * .22, -.24, 0), (s * .06, 0, .62), .05, .05, col=PLANK)
    return p + beam((-.24, 0, .30), (.24, 0, .30), .045, .045, col=PLANK) + band(.86, .92, .062, 'p_iron', IRON, 6, .004)
RED = (.74, .12, .10); CREAM = (.95, .89, .74)
def disc():                                 # a round target without a stand, the middle at 0
    p = P()
    for q, z_, m in ((.36, 0, CREAM), (.275, .010, RED), (.185, .020, CREAM), (.100, .030, RED), (.042, .040, (1, .80, .28))): p + lathe([(q, z_ - .02), (q, z_ + .004), (q - .006, z_ + .010)], 14 if q > .25 else 10, 'p_paint', m, sharp=30)
    p + lathe([(.385, -.10), (.405, -.08), (.405, -.02), (.380, .006), (.355, .006)], 14, 'p_straw', (.90, .74, .40), sharp=35)
    return p.rot(90, 'X')
def bigwheel():                             # for the knife thrower's helper, radius 1.12, the middle at 0
    R = 1.12; n = 16; V = P(); cols = (RED, CREAM)
    for i in range(n):
        a, b = i * 2 * pi / n, (i + 1) * 2 * pi / n
        V + loft([[(cos(a) * r, sin(a) * r, .03), (cos(b) * r, sin(b) * r, .03)] for r in (.001, .55, R)], 'p_paint', cols[i % 2], cap=(False, False), closed=False, sharp=30)
    V + lathe([(R, -.05), (R + .05, -.05), (R + .06, 0), (R + .05, .05), (R, .05), (R - .03, .035)], n, 'p_wood', PLANK, sharp=35, cap=(True, False)) 
    for i in range(8): a = (i + .5) * pi / 4; V + ico(.028, 'p_gold', GOLD, 0).move(cos(a) * (R + .02), sin(a) * (R + .02), .055)
    V + lathe([(.60, .030), (.60, .040), (.57, .040), (.57, .030)], n, 'p_gold', GOLD, sharp=40, cap=(False, False))
    return V.rot(90, 'X')
def wheelstand():                           # carries it, axle at 1.25
    p = P()
    for s in (-1, 1): p + beam((s * .62, .34, 0), (s * .08, .22, 1.34), .10, .10, col=OLD) + beam((s * .62, .34, .02), (s * .62, -.30, .02), .10, .08, col=PLANK)
    return p + beam((-.40, .30, .42), (.40, .30, .42), .08, .07, col=PLANK) + pole((0, .30, 1.25), (0, .02, 1.25), .05, 7, 'p_iron', IRON)
def boulder():                              # radius 1, the middle at 0
    return ico(1, 'p_stone:l', (.62, .60, .60), 2, sharp=28).jitter(.09, 5)
def ball_():                                # of stone, radius .24, the middle at 0
    p = ball(.24, 'p_stone', (.70, .68, .66), 12, 7, sharp=80).jitter(.010, 3)
    for z_ in (0,): p + lathe([(.243, -.03), (.252, -.02), (.252, .02), (.243, .03)], 12, 'p_iron', IRON, sharp=40, cap=(False, False))
    return p
def drum():
    p = lathe([(.30, .0), (.36, .12), (.385, .36), (.36, .60), (.31, .70)], 12, 'p_wood', (.60, .15, .12), sharp=50, cap=(True, False)) + lathe([(.325, .665), (.335, .70), (.325, .725), (.30, .735), (0, .735)], 12, 'p_bone', (.93, .85, .68), sharp=30, cap=(False, True))
    for i in range(12): a = i * pi / 6; b = (i + .5) * pi / 6; p + tube([(cos(a) * .335, sin(a) * .335, .67), (cos(b) * .387, sin(b) * .387, .36), (cos(a) * .318, sin(a) * .318, .05)], .008, 3, 'p_leather', (.86, .70, .44), sharp=60)
    return p + band(.02, .07, .325, 'p_gold', GOLD, 12, .006)

if __name__ == '__main__':
    pick = sys.argv[1:]
    fr = [melon, pumpkin, cabbage, apple, orange, turnip, cheese, ham, roll, bigcandle]; pr = [block, trestle, disc, bigwheel, wheelstand, ball_, boulder, drum]
    for f in fr:
        if not pick or f.__name__ in pick: ship('fruit/' + f.__name__, f(), ao=.10, strength=.7)
    for f in pr:
        if not pick or f.__name__ in pick: ship('prop/' + f.__name__.strip('_'), f(), ao=.25, strength=.85, **(dict(ground=0) if f in (block, trestle, wheelstand, drum) else {}))
    k = len(SHOWN); sheet('props3.png', cols=min(6, k), size=(1200, 200 * -(-k // 6)), samples=6)
    if not pick: report('props3')
