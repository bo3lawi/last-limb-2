"""Small things: food, potions, bombs, treasure, what the crowd throws. z is up, the middle of the base (or of the thing, for thrown ones) is at 0."""
from props_parts import *
FRUIT = (.80, .13, .10); GREEN = (.30, .48, .16)
Y0 = Matrix(((1, 0, 0, 0), (0, 0, -1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))   # an outline drawn in (x, z), its front towards -y

def bread():
    n = 9; R = []
    for i in range(8):
        t = i / 7; x = -.15 + .30 * t; k = max(.18, sin(pi * (t * .86 + .07)) ** .6) * (1 + .06 * (i % 2)); R.append([(x, cos(a) * .068 * k, .052 * k + max(-.050 * k, sin(a) * .058 * k)) for a in [j * 2 * pi / n for j in range(n)]])
    p = loft(R, 'p_soft', (.74, .45, .20), sharp=60); p.paint(lambda q, n, c, w: mix(mix((.86, .66, .38), (.62, .32, .12), smooth(.03, .10, q[2] + .02 * nz(q, 20))), (.95, .82, .58), .0))
    s = P(); top = lambda x: .110 * max(.18, sin(pi * ((x + .15) / .30 * .86 + .07)) ** .6)
    for i in range(4):
        x = -.082 + i * .054; h = top(x); s + loft([[(x - .022, -.040, h * .72)], [(x - .020, -.012, h - .008), (x - .008, -.018, h + .003), (x + .004, -.012, h - .008)], [(x - .002, .014, h - .008), (x + .010, .012, h + .003), (x + .020, .014, h - .008)], [(x + .022, .040, h * .72)]], 'p_soft', (.97, .86, .62), sharp=70)
    return p + s
def meat():
    m = lathe([(0, .075), (.040, .080), (.072, .120), (.082, .175), (.066, .225), (.036, .262), (.020, .275)], 9, 'p_wet', (.62, .27, .13), 1, .85, sharp=70); m.paint(lambda q, n, c, w: mix(mul(c, 1 + .35 * nz(q, 14, 2)), (.86, .52, .26), smooth(.0, .5, nz(q, 9, 6))))
    b = lathe([(.0145, .25), (.0125, .33), (.015, .345)], 6, 'p_bone', BONE, sharp=60) + ball(.019, 'p_bone', BONE, 6, 2).move(.013, 0, .357) + ball(.019, 'p_bone', BONE, 6, 2).move(-.013, 0, .357)
    c = lathe([(.050, .0835), (.030, .0765), (0, .0755)], 9, 'p_wet', (.90, .56, .46), 1, .85, sharp=60, cap=(True, False)); return (m + b + c).move(0, 0, -.09).rot(74, 'Y').rot(35).move(-.12, .08, .075)
def fruit(col, r, hole=.35, n=9):
    return lathe([(0, -r * .80), (r * .42, -r * .88), (r * .82, -r * .52), (r, 0), (r * .90, r * .50), (r * .50, r * .86), (r * .20, r * .80), (0, r * .62)], n, 'p_wet', col, sharp=80)
def leaf(l, w, col=GREEN): return loft([[(0, 0, 0)], [(-w, l * .4, .010), (0, l * .4, -.002), (w, l * .4, .010), (0, l * .4, .006)], [(-w * .7, l * .72, .008), (0, l * .72, -.006), (w * .7, l * .72, .008), (0, l * .72, .002)], [(0, l, -.012)]], 'p_soft', col, sharp=30)
def apple():
    p = fruit(FRUIT, .045); p.paint(lambda q, n, c, w: mix(mul(c, .8 + .3 * smooth(0, .07, q[2])), (.86, .78, .26), .8 * smooth(.062, .082, q[2] + .010 * nz(q, 40))))
    return (p + tube([(0, 0, .025), (.003, 0, .045), (.010, 0, .060)], [.0035, .0030, .0040], 4, 'p_wood', DWOOD, sharp=60) + leaf(.040, .011).rot(20, 'X').rot(-70).move(.004, 0, .045)).move(0, 0, .042)
def tomato():
    p = fruit((.86, .14, .08), .045).scale(1, 1, .84); s = P()
    for i in range(5): s + leaf(.030, .006).rot(-8, 'X').rot(i * 72).move(0, 0, .0300)
    return p + s + tube([(0, 0, .026), (.002, 0, .044)], [.004, .003], 4, 'p_soft', GREEN, sharp=60)
def potion():
    c = (.86, .10, .16)
    g = lathe([(.030, 0), (.050, .012), (.062, .042), (.060, .072), (.040, .102), (.022, .116)], 9, 'p_glass', c, sharp=60).paint(lambda q, n, c, w: mix(mul(c, .62), (1, .42, .40), smooth(.02, .10, q[2])) if q[2] < .09 else (.80, .86, .88))
    nk = lathe([(.0225, .110), (.0205, .118), (.0195, .142), (.0265, .146), (.0265, .156), (.017, .158)], 9, 'p_glass', (.78, .86, .90), sharp=40); co = lathe([(.0165, .150), (.0195, .182), (.016, .188)], 7, 'p_wood', LWOOD, sharp=40)
    st = lathe([(.0225, .117), (.0265, .121), (.0225, .126)], 9, 'p_wrap', (.70, .55, .32), sharp=60, wrap=2); tg = plate([(-.016, -.020), (.016, -.020), (.016, .014), (0, .022), (-.016, .014)], -.0015, .0015, 'p_soft', (.92, .84, .64)).tr(Y0).rot(-14, 'X').move(.012, -.058, .078)
    ht = plate([(0, -.011), (.010, 0), (.007, .007), (0, .003), (-.007, .007), (-.010, 0)], .0012, .0030, 'p_soft', (.80, .10, .12)).tr(Y0).rot(-14, 'X').move(.012, -.058, .078)
    return g + nk + co + st + tg + ht
def bomb():
    b = ball(.078, 'p_iron', (.22, .22, .26), 10, 6, sharp=60).move(0, 0, .078); c = lathe([(.030, .146), (.034, .150), (.032, .172), (.024, .175)], 8, 'p_iron', (.40, .41, .46), sharp=35).wear(.7, lambda f: f.normal.z > .4)
    f = tube([(0, 0, .168), (.004, 0, .195), (.022, .004, .216), (.046, .004, .220)], .0065, 5, 'p_wrap', (.86, .76, .54), wrap=1, sharp=60); t = ico(.013, 'p_glow', (1, .66, .20), 0).move(.050, .004, .220)
    return b + c + f + t + band(.070, .086, .0815, 'p_iron', (.34, .35, .40), 10, .003, ph=0)
def rock():
    p = ico(.075, 'p_stone', (.60, .58, .56), 1, 24); p.warp(lambda v: v * (1 + .45 * nz(v, 11, 3))).scale(1.15, .95, .82).bevel(.005, 12, wear=.35); return p.move(0, 0, .055)
def bottle():
    g = lathe([(.030, 0), (.037, .008), (.038, .110), (.030, .142), (.0145, .166), (.0135, .205), (.0175, .209), (.0175, .220), (.012, .222)], 9, 'p_glass', (.20, .38, .20), sharp=45); g.paint(lambda q, n, c, w: mul(c, .7 + .6 * smooth(0, .15, q[2])))
    l = lathe([(.0375, .040), (.0395, .042), (.0395, .096), (.0375, .098)], 9, 'p_soft', (.90, .82, .60), sharp=40); k = lathe([(.0110, .215), (.0125, .236), (.010, .239)], 6, 'p_wood', LWOOD, sharp=40); d = plate([(cos(i * pi / 3) * .017, .069 + sin(i * pi / 3) * .017) for i in range(6)], .0375, .0408, 'p_soft', RED).tr(Y0)
    return g + l + k + d
def coin(r=.030, t=.007):                # stands upright, turns around z
    c = lathe([(r * .74, -t * .28), (r * .78, -t * .5), (r * .95, -t * .5), (r, -t * .3), (r, t * .3), (r * .95, t * .5), (r * .78, t * .5), (r * .74, t * .28)], 12, 'p_gold', (.92, .68, .26), sharp=30).wear(1, lambda f: Vector(f.calc_center_median()).xy.length > r * .8 and abs(f.normal.z) > .8); k = P()
    cr = [(-.45, -.35), (.45, -.35), (.50, .32), (.24, .02), (0, .42), (-.24, .02), (-.50, .32)]
    for s in (1, -1): k + plate([(x * r, y * r) for x, y in cr], t * .2, t * .5, 'p_gold', (1, .84, .46)).rot(0 if s > 0 else 180, 'Y')
    return (c + k).rot(90, 'X')
def moneybag():
    p = lathe([(.040, 0), (.074, .012), (.090, .050), (.084, .092), (.055, .125), (.030, .143), (.027, .152), (.038, .172), (.046, .186), (.028, .180)], 9, 'p_leather', (.66, .46, .26), sharp=70).warp(lambda v: v + Vector((nz(v, 14, 1), nz(v, 14, 5), 0)) * .009)
    s = lathe([(.0285, .140), (.0350, .147), (.0285, .154)], 9, 'p_wrap', RED, sharp=60, wrap=2); co = P()
    for x, y, a, b in ((.105, -.030, 80, 0), (.085, -.075, 86, 40), (-.090, -.062, 84, 10)): co + lathe([(.024, -.004), (.024, .004)], 9, 'p_gold', (.92, .68, .26), sharp=30).wear(.4, lambda f: abs(f.normal.z) < .5).rot(90 - a, 'X').rot(b).move(x, y, .006)
    c = coin(.034, .010).rot(-12, 'X').move(0, -.090, .062); return p + s + co + c
def chest():
    W, D, H = .52, .34, .21; b = box((0, 0, H / 2), (W, D, H), 'p_plank:s', (.52, .31, .17), .008, wear=.8); return chestfit(b, W, D, H)
def chestfit(b, W, D, H):
    b.color((.16, .09, .06), lambda f: f.normal.z > .9); g = P()
    for x in (-W / 2 + .028, W / 2 - .028, -.0):
        g + box((x, 0, H / 2 + .002), (.050 if x else .062, D + .022, H + .010), 'p_iron', IRON, .005)
    top = P()
    for y in (-1, 1): top + box((0, y * (D / 2 - .008), H - .012), (W - .02, .030, .034), 'p_iron', IRON, .004)
    lk = box((0, -D / 2 - .016, H - .045), (.070, .020, .075), 'p_gold', GOLD, .005) + plate([(-.007, -.022), (.007, -.022), (.005, -.002), (.009, .006), (0, .014), (-.009, .006), (-.005, -.002)], .0, .0014, 'p_soft', INK).tr(Y0).move(0, -D / 2 - .0258, H - .046); st = P()
    for s in (1, -1): st + ringtube_(.030, .007, 7).rot(90, 'Y').move(s * (W / 2 + .012), 0, H * .55) + rivet((-s * (W / 2 - .028), -D / 2 - .010, .05), (0, -1, 0), .012, 'p_gold', GOLD) + rivet((-s * (W / 2 - .028), -D / 2 - .010, H - .06), (0, -1, 0), .012, 'p_gold', GOLD)
    return b + g + top + lk + st
def ringtube_(R, r, n):
    from props_weapons2 import ringtube
    return ringtube(R, r, n, (.55, .56, .60))
def chest_lid():                         # hinge = the back edge of the box, at 0 0 0; put it at (0, .21, -.17) of the chest in the game's axes and turn around x
    W, D = .52, .34; a = [(cos(i * pi / 6) * D / 2, sin(i * pi / 6) * .125) for i in range(7)]; f = lambda k, w, m, c, x=0: loft([[(x + s * w / 2, y * k, zz * k) for y, zz in a] for s in (-1, 1)], m, c, sharp=40).box_uv()
    p = f(1, W, 'p_plank:s', (.55, .33, .18)).rot(0); g = P()
    for x in (-W / 2 + .028, W / 2 - .028, 0): g + f(1.055, .050 if x else .062, 'p_iron', IRON, x).bevel(.004, 60)
    g + box((0, -D / 2 - .006, .014), (W - .02, .022, .030), 'p_iron', IRON, .004) + box((0, -D / 2 - .020, -.004), (.044, .014, .070), 'p_gold', GOLD, .004); return (p + g).move(0, -D / 2, 0)
def key():                               # lies along x, turns around z
    r = ringtube_(.026, .0065, 9).color((.86, .62, .26), mat='p_gold').scale(1, 1.15, 1).move(-.052, 0, 0); s = tube([(-.024, 0, 0), (.075, 0, 0)], .0068, 6, 'p_gold', GOLD, sharp=50); b = P()
    for x, l in ((.066, .030), (.050, .024)): b + box((x, -l / 2 - .004, 0), (.010, l, .0085), 'p_gold', GOLD, .002)
    k = ball(.0105, 'p_gold', GOLD, 7, 2).move(-.020, 0, 0) + ball(.0095, 'p_gold', GOLD, 7, 2).move(.078, 0, 0) + gem((-.052, 0, .004), (0, 0, 1), .012, (.15, .45, .85)) ; return (r + s + b + k).rot(90, 'X')
def bandage():
    b = lathe([(.014, 0), (.040, 0), (.043, .004), (.043, .066), (.040, .070), (.014, .070)], 12, 'p_cloth', (.93, .89, .80), sharp=50, wrap=2); h = lathe([(.0145, -.0010), (.0145, .0712)], 8, 'p_soft', (.36, .28, .24), sharp=40)
    t = loft([[(x, y, zz) for y, zz in ((-.0435, .003), (-.0395, .003), (-.0395, .067), (-.0435, .067))] if i == 0 else [(x, y + .001, zz) for y, zz in ((-.0435 - d, .003), (-.0405 - d, .003), (-.0405 - d, .067), (-.0435 - d, .067))] for i, (x, d) in enumerate(((0, 0), (.045, -.004), (.085, .010), (.120, .006)))], 'p_cloth', (.96, .92, .84), sharp=60).box_uv()
    c = plate([(0, .018), (.020, .036), (.017, .050), (.007, .052), (0, .045), (-.007, .052), (-.017, .050), (-.020, .036)], .040, .0465, 'p_soft', (.80, .12, .12)).tr(Y0)
    return b + h + t + c.rot(-35)
def rose():                              # thrown by the crowd; middle at 0, flower up
    s = tube([(0, 0, -.16), (.006, .003, -.06), (0, 0, .055)], [.0050, .0046, .0052], 5, 'p_soft', (.22, .40, .15), sharp=70); R = (.80, .07, .12)
    f = lathe([(.006, .048), (.026, .058), (.036, .082), (.038, .104), (.028, .098), (.020, .112), (.012, .100), (0, .106)], 8, 'p_soft', R, sharp=50).warp(lambda v: v * (1 + .10 * sin(math.atan2(v.y, v.x) * 4) * smooth(.06, .1, v.z))).paint(lambda q, n, c, w: mul(c, .60 + .6 * smooth(.012, .038, Vector((q[0], q[1])).length) ) if n.z > .1 else mul(c, .8 + .3 * smooth(.05, .1, q[2])))
    l = P()
    for a, zz in ((20, -.02), (190, -.055)): l + leaf(.055, .015, (.24, .44, .17)).rot(35, 'X').rot(a).move(0, 0, zz)
    for i in range(3): l + leaf(.028, .006, (.24, .44, .17)).rot(20, 'X').rot(i * 120 + 40).move(0, 0, .050)
    th = P()
    for a, zz in ((80, .015), (250, -.03), (120, -.09)): th + between(lathe([(.004, 0), (0, .010)], 3, 'p_soft', (.40, .30, .15), sharp=20), (0, 0, zz), (cos(a), sin(a), zz + .3)).move(cos(math.radians(a)) * .003, sin(math.radians(a)) * .003, 0)
    return s + f + l + th

if __name__ == '__main__':
    todo = [bread, meat, apple, potion, bomb, rock, bottle, coin, moneybag, chest, chest_lid, key, bandage, rose, tomato]; pick = sys.argv[1:]; air = (coin, key, rose, tomato, chest_lid)
    for f in todo:
        if not pick or f.__name__ in pick: ship('item/' + f.__name__, f(), ao=.05 if not f.__name__.startswith('chest') else .16, strength=.8, ground=None if f in air else 0)
    if not pick: report('items')
    sheet('items.png' if not pick else 'one.png', cols=min(5, len(SHOWN)), size=(1250, 780) if not pick else (1200, 500), angle=(66, 24))
