"""Shields. x right, y up, z = the front (towards the enemy, -z in the game); the hand holds it at 0. Emblems are coloured by the slots cloth and trim."""
from props_parts import *
A = slot('p_paint', 'cloth'); B = slot('p_paint', 'trim'); CA = (.92, .92, .92); BACK = (.42, .27, .16)
flip = Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))

def strap(w=.05, y=0, h=.055, x=.0):
    """leather loop and grip at the back"""
    return tube([(-w * 1.5 + x, y, -.012), (-w + x, y, -h), (w + x, y, -h), (w * 1.5 + x, y, -.012)], [.010, .013, .013, .010], 5, 'p_leather', LEATHER, up=(0, 1, 0), sx=1, sy=.8, sharp=60)
def dish(rings, n, back=-.014, ph=0, cols=None, mats=None, warp=None):
    """round front of several rings (radius, z), one closed solid. cols(i, j): material and colour of the front fields"""
    R = [ring(n, r, z, ph=ph) for r, z in rings]; bk = [ring(n, r, back + z - .002, ph=ph) for r, z in (rings[-1], )]
    p = loft([[(0, 0, rings[0][1] + .001)]] + R + bk, A, CA, sharp=50, jc=None).box_uv(); return p
def boss(r, h, z0, mat='p_iron', col=(.46, .47, .52), n=8, spike=0):
    pr = [(r * 1.28, z0 - .006), (r * 1.28, z0 + .008), (r * 1.02, z0 + .014), (r * .88, z0 + h * .62), (r * .5, z0 + h * .95)] + ([(0, z0 + h)] if not spike else [(r * .34, z0 + h), (0, z0 + h + spike)])
    p = lathe(pr, n, mat, col, ph=.5, sharp=36); return p.wear(.8, lambda f: abs(Vector(f.calc_center_median()).z - z0 - .011) < .004)
def rim(pts, w=.016, d=.030, mat='p_iron', col=IRON, zf=None, out=.006, cl=True):
    """metal edge along a closed outline of (x, y, z)"""
    n = len(pts); R = [[], [], [], [], []]; xy = [(p[0], p[1]) for p in pts]; o = inset(xy, -out); i = inset(xy, w)
    m = inset(xy, w * .25)
    for k in range(n):
        zz = pts[k][2]; R[0].append((*i[k], zz + .010)); R[1].append((*m[k], zz + .017)); R[2].append((*o[k], zz + .006)); R[3].append((*o[k], zz - d + .012)); R[4].append((*i[k], zz - d + .010))
    V = [q for r in R for q in r]; F = []
    for a in range(5):
        for k in range(n): F.append((a * n + k, a * n + (k + 1) % n, ((a + 1) % 5) * n + (k + 1) % n, ((a + 1) % 5) * n + k))
    p = P().add(V, F, mat, col, None, 40).out(); fs = list(p.bm.faces)
    for k in range(n): fs[n + k][p.w] = .9
    return p

def round_():
    n = 14; f = lambda r: .052 * (1 - (r / .27) ** 2)
    rs = [.075, .165, .262]
    front = P()
    p = loft([[(0, 0, f(0))]] + [ring(n, r, f(r)) for r in rs] + [ring(n, .262, -.016), ring(n, .150, .012), [(0, 0, .022)]], A, CA, sharp=50).box_uv()
    fs = list(p.bm.faces)
    for i, fc in enumerate(fs):
        row = i // n if i >= n else 0; j = i % n
        c = Vector(fc.calc_center_median()); a = math.atan2(c.y, c.x); s = int((a % (2 * pi)) / (2 * pi / n)) % n
        if fc.normal.z > .3: fc[p.m] = MAT.index(B if (s // 2 + (1 if c.xy.length > .17 else 0)) % 2 else A)
        else:
            fc[p.m] = MAT.index('p_plank:s'); 
            for q in range(3): fc[p.c[q]] = BACK[q]
    r = rim([(*q[:2], f(.262)) for q in ring(n, .262, 0)]); rv = P()
    for i in range(7):
        a = (i + .5) * 2 * pi / 7 ; rv + rivet((cos(a) * .214, sin(a) * .214, f(.214) - .001), (cos(a) * .3, sin(a) * .3, 1), .011, 'p_iron', (.62, .63, .68))
    return weapon(p + r + rv + boss(.062, .052, .040, col=(.62, .64, .70)) + strap())

def board(out, xs, ys, pat, bend, t=.024, extra=()):
    """flat outline cut into fields, coloured by pat(x, y) -> 0 cloth, 1 trim, then bent"""
    p = plate(out, -t / 2, t / 2, A, CA, 50)
    for x in xs: p.cut((x, 0, 0), (1, 0, 0))
    for y in ys: p.cut((0, y, 0), (0, 1, 0))
    for q, n in extra: p.cut((*q, 0), (*n, 0))
    for f in p.bm.faces:
        c = f.calc_center_median()
        if f.normal.z > .5: f[p.m] = MAT.index(B if pat(c.x, c.y) else A)
        else:
            f[p.m] = MAT.index('p_plank:s')
            for q in range(3): f[p.c[q]] = BACK[q]
    return p.warp(lambda v: (v.x, v.y, v.z + bend(v.x, v.y)))
def sign(poly, xs, ys, bend, z0=.010, h=.010, mat=B, col=(1, 1, 1), ins=.006):
    """raised emblem that follows the bend"""
    p = plate(poly, z0, z0 + h, mat, col, 40, inset(poly, ins))
    for x in xs: p.cut((x, 0, 0), (1, 0, 0))
    for y in ys: p.cut((0, y, 0), (0, 1, 0))
    p.wear(.35, lambda f: .1 < f.normal.z < .95); return p.warp(lambda v: (v.x, v.y, v.z + bend(v.x, v.y)))
def edge(out, bend, xs=(), **k):
    """rim along the outline, with corners where the board bends"""
    o = []; n = len(out)
    for i in range(n):
        a, b = out[i], out[(i + 1) % n]; o.append(a)
        for x in sorted((x for x in xs if min(a[0], b[0]) + .02 < x < max(a[0], b[0]) - .02), reverse=a[0] > b[0]): t = (x - a[0]) / (b[0] - a[0]); o.append((x, a[1] + (b[1] - a[1]) * t))
    out = o
    return rim([(x, y, bend(x, y)) for x, y in out], **k)
def studs(pts, bend, r=.010, mat='p_iron', col=(.66, .67, .72), z0=.010):
    p = P()
    for x, y in pts: p + rivet((x, y, bend(x, y) + z0), (0, 0, 1), r, mat, col)
    return p

def kite():
    r = [(sin(a) * .235, .165 + cos(a) * .175) for a in [i * pi / 6 for i in range(-3, 4)]]; o = r + [(.222, .02), (.170, -.18), (.090, -.36), (0, -.485), (-.090, -.36), (-.170, -.18), (-.222, .02)]
    b = lambda x, y: .045 - 1.05 * x * x - .05 * (y - .05) ** 2; xs = (-.12, 0, .12)
    p = board(o, xs, (.06,), lambda x, y: (x > 0) != (y > .06), b); w = .030
    c = sign([(-w, -.36), (0, -.42), (w, -.36), (w, .06 - w), (.165, .06 - w), (.195, .06), (.165, .06 + w), (w, .06 + w), (w, .255), (0, .29), (-w, .255), (-w, .06 + w), (-.165, .06 + w), (-.195, .06), (-.165, .06 - w), (-w, .06 - w)], (0,), (), b, mat='p_iron', col=(.52, .53, .58), h=.008)
    return weapon(p + edge(o, b, xs) + c + boss(.056, .048, .052, col=(.66, .68, .74)).move(0, .06, 0) + strap(y=.06, h=.045))
def heater():
    o = [(-.225, .235), (0, .250), (.225, .235), (.228, .06), (.200, -.07), (.130, -.205), (0, -.320), (-.130, -.205), (-.200, -.07), (-.228, .06)]
    b = lambda x, y: .040 - .95 * x * x; xs = (-.12, 0, .12); p = board(o, xs, (), lambda x, y: 0, b); s = P()
    for y in (.045, -.105):
        k = .185 if y > 0 else .125; s + sign([(0, y + .085), (k, y - k * .55 + .085), (k, y - k * .55 + .020), (0, y + .018), (-k, y - k * .55 + .020), (-k, y - k * .55 + .085)], (0,), (), b)
    st = lambda x, y, r: [(x + sin(i * pi / 5) * (r if i % 2 == 0 else r * .45), y + cos(i * pi / 5) * (r if i % 2 == 0 else r * .45)) for i in range(10)]
    for x in (-.115, .115): s + sign(st(x, .165, .042), (), (), b, ins=.004)
    s + sign(st(0, -.215, .034), (), (), b, ins=.004); return weapon(p + edge(o, b, xs, mat='p_gold', col=GOLD) + s + strap(y=.02, h=.045))
def tower():
    o = [(-.225, .455), (-.09, .475), (.09, .475), (.225, .455), (.250, .42), (.250, -.42), (.225, -.455), (.09, -.475), (-.09, -.475), (-.225, -.455), (-.250, -.42), (-.250, .42)]
    b = lambda x, y: .085 - 1.6 * x * x; xs = (-.18, -.09, .0, .09, .18); p = board(o, xs, (-.38, .38), lambda x, y: abs(x) > .18 or abs(y) > .38, b, t=.028); s = P()
    for i in range(8):
        a = i * pi / 4; u, v = sin(a), cos(a); L = .30 if i % 4 == 0 else .150 if i % 4 == 2 else .175; q = lambda r, w: (u * r + v * w, v * r - u * w)
        s + sign([q(.095, -.026), q(L * .62, -.018), q(L, 0), q(L * .62, .018), q(.095, .026)], (), (), b, z0=.012)
    s + sign([(cos(i * pi / 6) * .110, sin(i * pi / 6) * .110) for i in range(12)], (0,), (), b, z0=.012, h=.012, ins=.008)
    return weapon(p + edge(o, b, xs, d=.034, w=.018) + s + boss(.066, .052, .100, col=(.66, .68, .74)) + strap(h=.03))
def buckler():
    n = 12; pr = [(.055, .036), (.092, .024), (.118, .030), (.158, .010), (.170, .010), (.172, -.004), (.156, -.006), (.09, .006), (.045, .016)]
    p = lathe([(0, .036)] + pr + [(0, .018)], n, 'p_steel', (.62, .64, .70), sharp=28); fs = list(p.bm.faces)
    for i, f in enumerate(fs):
        r = Vector(f.calc_center_median()).xy.length
        if f.normal.z > 0 and .118 < r < .158:
            f[p.m] = MAT.index(A)
            for q in range(3): f[p.c[q]] = CA[q]
        if f.normal.z > 0 and (r > .158 or .092 < r < .118): f[p.w] = .7
        if f.normal.z < -.2:
            for q in range(3): f[p.c[q]] = (.34, .34, .38)[q]
    rv = P()
    for i in range(6): a = (i + .5) * pi / 3; rv + rivet((cos(a) * .138, sin(a) * .138, .020), (cos(a) * .2, sin(a) * .2, 1), .0095, 'p_gold', GOLD)
    return weapon(p + boss(.050, .046, .032, 'p_gold', GOLD) + rv + strap(.035, h=.045))
def spiked():
    n = 12; f = lambda r: .052 * (1 - (r / .27) ** 2); T = lambda r, z_, h: between(lathe([(r, -.004), (r * .72, h * .30), (0, h)], 5, 'p_steel', (.72, .74, .80), sharp=30).paint(lambda q, n, c, w: c), (0, 0, 0), (0, 0, 1))
    p = loft([[(0, 0, f(0))]] + [ring(n, r, f(r), ph=.5) for r in (.13, .262)] + [ring(n, .262, -.016, ph=.5), ring(n, .150, .012, ph=.5), [(0, 0, .022)]], A, (.80, .80, .82), sharp=50).box_uv()
    for q in p.bm.faces:
        if q.normal.z < .3:
            q[p.m] = MAT.index('p_plank:s')
            for k in range(3): q[p.c[k]] = BACK[k]
    s = P()
    for i in range(4):
        a = i * 90; s + sign([(.05, -.020), (.255, -.030), (.255, .030), (.05, .020)], (.13,), (), lambda x, y: f(math.hypot(x, y)), z0=.000, h=.010, mat='p_iron', col=IRON).rot(a) + T(.017, 0, .062).rot(24, 'Y').move(.200, 0, f(.2) + .004).rot(a) + T(.015, 0, .052).rot(20, 'Y').move(.185, 0, f(.185) - .003).rot(a + 45)
    return weapon(p + rim([(*q[:2], f(.262)) for q in ring(n, .262, 0, ph=.5)]) + s + boss(.064, .046, .040, col=(.44, .45, .50), spike=.085) + strap())
def pavise():
    o = [(-.26, .50), (-.10, .565), (.10, .565), (.26, .50), (.275, .40), (.275, -.56), (-.275, -.56), (-.275, .40)]
    b = lambda x, y: .030 + .050 * (1 - smooth(.03, .085, abs(x))) - .3 * x * x; xs = (-.17, -.085, -.03, .03, .085, .17)
    p = board(o, xs, (.02,), lambda x, y: abs(x) < .085, b, t=.030, extra=()); s = P(); w = .016
    for k in (1, -1):
        s + sign([(k * x + k * .172, y) for x, y in ((0, .26), (.024, .22), (.024, -.13), (.066, -.13), (.066, -.165), (.018, -.165), (.018, -.26), (.030, -.28), (0, -.31), (-.030, -.28), (-.018, -.26), (-.018, -.165), (-.066, -.165), (-.066, -.13), (-.024, -.13), (-.024, .22))], (), (), b, z0=.013, h=.009, ins=.004)
    bars = P()
    for y in (.36, -.44): bars + sign([(-.265, y - .024), (.265, y - .024), (.265, y + .024), (-.265, y + .024)], xs[1:-1], (), b, z0=.012, h=.010, mat='p_iron', col=IRON)
    f = studs([(x, y) for y in (.36, -.44) for x in (-.22, 0, .22)], b, .013, z0=.021)
    ft = P()
    for x in (-.17, .17): ft + loft([ring(4, .022, -.52), ring(4, .020, -.60), [(0, 0, -.68)]], 'p_iron', IRON, sharp=30).tr(Matrix(((1, 0, 0, x), (0, 0, 1, 0), (0, 1, 0, .012), (0, 0, 0, 1))))
    return weapon(p + edge(o, b, xs, d=.036, w=.018) + s + bars + f + ft + strap(h=.04))
NAMES = {'round_': 'round'}

if __name__ == '__main__':
    todo = [round_, kite, heater, tower, buckler, spiked, pavise]; pick = sys.argv[1:]
    for f in todo:
        if not pick or f.__name__ in pick: ship('shield/' + NAMES.get(f.__name__, f.__name__), f(), ao=.09, strength=.8)
    if not pick: report('shields')
    sheet('shields.png' if not pick else 'one.png', cols=min(4, len(SHOWN)), size=(1200, 700), angle=(80, 155)); sheet('shields_back.png', cols=min(4, len(SHOWN)), size=(1200, 700), angle=(80, -20))
