"""What falls from the coats of the dead (kin.cpp): small, worn, made by somebody. z is up, the middle of the base is at 0. /tmp/bl/v/bin/python tools/assets/kin_things.py [name]"""
from props_parts import *
from props_items import bread
PAPER = (.90, .84, .68); PENCIL = (.30, .24, .26)

def horse():                             # a toy, 13 cm long, lies on its side a little: one leg newer than the others
    w = (.56, .36, .20); new = (.80, .62, .38)
    b = box((0, 0, .066), (.092, .034, .036), 'p_wood', w, .007, wear=.8)
    n = loft([[(.030, -.013, .062), (.052, -.013, .066), (.052, .013, .066), (.030, .013, .062)], [(.048, -.010, .106), (.066, -.010, .100), (.066, .010, .100), (.048, .010, .106)]], 'p_wood', w, sharp=40)
    h = loft([[(.046, -.011, .100), (.050, -.011, .120), (.050, .011, .120), (.046, .011, .100)], [(.088, -.008, .090), (.090, -.008, .103), (.090, .008, .103), (.088, .008, .090)]], 'p_wood', w, sharp=40)
    p = b + n + h
    for y in (-.007, .007): p + loft([[(.048, y - .004, .118), (.056, y - .004, .118), (.056, y + .004, .118), (.048, y + .004, .118)], [(.051, y, .132)]], 'p_wood', w, sharp=40)
    for i, (x, y) in enumerate(((.034, -.011), (.034, .011), (-.034, -.011), (-.034, .011))): p + box((x, y, .026), (.014, .012, .054), 'p_wood', new if i == 1 else w, .003, wear=.6)
    p + tube([(-.044, 0, .078), (-.060, 0, .070), (-.064, 0, .040)], [.004, .006, .002], 5, 'p_wrap', (.36, .22, .14), sharp=70)
    for y in (-.0092, .0092): p + ball(.0032, 'p_soft', INK, 5, 2).move(.066, y, .110)
    p + tube([(.030, 0, .100), (.040, 0, .112), (.046, 0, .122)], [.006, .007, .004], 4, 'p_wrap', (.36, .22, .14), sharp=60)
    return p
def stroke(pts, r=.0022, col=PENCIL): return tube([(x, y, .0062) for x, y in pts], [r] * len(pts), 3, 'p_soft', col, sharp=80)
def sheet_(w, h, lift=.010, col=PAPER, n=4):
    """paper that has been folded: raised at the folds"""
    zs = lambda i, j: .0030 + (lift if (i % 2) else 0) * (.5 + .5 * ((j * 7) % 3) / 2); V = []; F = []
    for s in (0, 1):
        for j in range(3):
            for i in range(n + 1): V.append((-w / 2 + w * i / n, -h / 2 + h * j / 2, zs(i, j) - .0012 * s))
    k = 3 * (n + 1)
    for j in range(2):
        for i in range(n):
            a = j * (n + 1) + i; F.append((a, a + 1, a + n + 2, a + n + 1)); F.append((k + a, k + a + n + 1, k + a + n + 2, k + a + 1))
    return P().add(V, F, 'p_soft', col, sharp=20)
def drawing():                           # a house, somebody tall, somebody small, the sun
    p = sheet_(.170, .130, .0); red, blue, sun = (.72, .16, .12), (.16, .26, .58), (.92, .66, .14)
    p + stroke([(-.070, -.045), (-.070, .000), (-.046, .026), (-.022, .000), (-.022, -.045), (-.070, -.045)], .0024, red) + stroke([(-.070, .000), (-.022, .000)], .0024, red)
    def man(x, y, s, c): return stroke([(x, y), (x, y + .030 * s)], .0022, c) + stroke([(x - .010 * s, y - .018 * s), (x, y), (x + .010 * s, y - .018 * s)], .0022, c) + stroke([(x - .014 * s, y + .026 * s), (x, y + .018 * s), (x + .014 * s, y + .026 * s)], .0022, c) + stroke([(x + cos(a) * .008 * s, y + .038 * s + sin(a) * .008 * s) for a in [i * pi / 3 for i in range(7)]], .0020, c)
    p + man(.014, -.024, 1.25, blue) + man(.044, -.036, .72, red)
    p + stroke([(.060 + cos(a) * .010, .040 + sin(a) * .010) for a in [i * pi / 3 for i in range(7)]], .0030, sun)
    for i in range(5): a = i * 2 * pi / 5; p + stroke([(.060 + cos(a) * .015, .040 + sin(a) * .015), (.060 + cos(a) * .022, .040 + sin(a) * .022)], .0020, sun)
    return p + stroke([(-.078, -.050), (.078, -.050)], .0022, (.26, .46, .18))
def ring():
    r = tube([(cos(a) * .017, sin(a) * .017, .006) for a in [i * 2 * pi / 12 for i in range(13)]], .0036, 5, 'p_gold', (.90, .68, .30), sharp=60)
    s = tube([(.018, .000, .004), (.040, .018, .003), (.066, .006, .003), (.072, -.030, .003), (.040, -.052, .003), (.000, -.046, .003), (-.034, -.056, .003), (-.058, -.030, .003), (-.040, -.004, .003), (-.018, .000, .004)], .0024, 4, 'p_wrap', (.62, .46, .30), wrap=1, sharp=70)
    return r + s + ball(.0052, 'p_wrap', (.62, .46, .30), 5, 3).move(.072, -.030, .004)
def letter():                            # folded twice, the seal broken
    a = box((0, 0, .004), (.120, .080, .005), 'p_soft', PAPER, .0015, wear=.3); f = P().add([(-.060, .040, .0072), (.060, .040, .0072), (.030, -.006, .0170), (-.026, -.004, .0150), (-.060, .040, .0060), (.060, .040, .0060), (.030, -.006, .0158), (-.026, -.004, .0138)], [(0, 3, 2, 1), (4, 5, 6, 7)], 'p_soft', mul(PAPER, 1.05), sharp=20)
    s = lathe([(.0001, .0068), (.012, .0068), (.011, .0098), (.0001, .0105)], 7, 'p_wet', (.62, .08, .10), sharp=40).move(.004, -.020, 0); p = a + f + s
    for i, w in enumerate((.050, .042)): p + stroke([(-.050, -.010 - i * .011), (-.050 + w * .5, -.0095 - i * .011), (-.050 + w, -.010 - i * .011)], .0012)
    return p
def shoe():                              # 11 cm, with a strap
    L = (.52, .24, .16); R = []
    for x, w, h in ((-.050, .016, .036), (-.040, .021, .042), (-.014, .021, .040), (.012, .022, .032), (.036, .024, .026), (.052, .018, .020), (.060, .008, .012)): R.append([(x, -w, .005), (x, w, .005), (x, w * .92, h * .62), (x, w * .5, h), (x, -w * .5, h), (x, -w * .92, h * .62)])
    p = loft(R, 'p_leather', L, sharp=60); s = plate([(x, w * sg) for sg, row in ((-1, ((-.052, .017), (-.014, .022), (.034, .026), (.060, .012))), (1, ((.060, .012), (.034, .026), (-.014, .022), (-.052, .017)))) for x, w in row], 0, .006, 'p_leather', (.24, .14, .10))
    hole = lathe([(.0001, 0), (.0165, 0)], 8, 'p_soft', (.12, .07, .06), 1.35, .80, sharp=60, cap=(False, False)).move(-.026, 0, .0425)
    rim = tube([(-.026 + cos(a) * .023, sin(a) * .0145, .042) for a in [i * 2 * pi / 10 for i in range(11)]], .0034, 4, 'p_leather', mul(L, 1.25), sharp=70)
    st = tube([(.004, -.022, .024), (.006, -.012, .038), (.006, .012, .038), (.004, .022, .024)], .0040, 4, 'p_leather', (.34, .15, .10), sharp=70); b = ball(.0052, 'p_gold', GOLD, 5, 3).move(.005, -.020, .031)
    return p + s + hole + rim + st + b
def loaf():                              # half of the bread of the pedlar, on a cloth
    p = bread(); bm = p.bm; g = bm.verts[:] + bm.edges[:] + bm.faces[:]; r = bmesh.ops.bisect_plane(bm, geom=g, plane_co=(.012, 0, 0), plane_no=(1, .12, 0), clear_outer=True)
    e = [x for x in r['geom_cut'] if isinstance(x, bmesh.types.BMEdge)]; f = bmesh.ops.contextual_create(bm, geom=e)['faces']; p.lay()
    for q in f:
        q[p.m] = MAT.index('p_soft'); q[p.sm] = 20; q[p.un] = 0
        for i in range(3): q[p.c[i]] = (.95, .86, .66)[i]
    c = sheet_(.23, .17, .004, (.70, .66, .60)); return p.move(.05, 0, .004) + c

if __name__ == '__main__':
    todo = [horse, drawing, ring, letter, shoe, loaf]; pick = sys.argv[1:]
    for f in todo:
        if not pick or f.__name__ in pick: ship('item/kin_' + f.__name__, f(), ao=.03, strength=.7, ground=0)
    sheet('kin.png', cols=3, size=(1100, 640), angle=(58, 24))
