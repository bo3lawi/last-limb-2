"""Parts that several weapons share. Coordinates of weapons: x thickness, y edge, z towards the tip, hand at 0."""
from props_lib import *
STEEL = (.70, .73, .78); BRIGHT = (.93, .95, 1.0); IRON = (.36, .37, .41); DARK = (.24, .24, .27); GOLD = (.80, .58, .27); BRASS = (.66, .50, .27)
WOOD = (.50, .31, .17); DWOOD = (.33, .20, .12); LWOOD = (.66, .46, .27); LEATHER = (.42, .20, .12); BLACK = (.17, .14, .14); RED = (.62, .10, .11); BONE = (.88, .82, .68)

def blade(st, mat='p_steel', col=STEEL, edge=BRIGHT, tip=None, full=None, sharp=14, dirt=.18):
    """st: (z, y of one edge, y of the other edge, half thickness, share of the ground part, half width of the fuller as share, its depth as share)"""
    R = []
    for z, a, b, t, g, f, d in st:
        m = (a + b) / 2; h = (a - b) / 2; hb = h * (1 - g); hf = h * f; q = t * (1 - d)
        R.append([(0, a, z), (t, m + hb, z), (t, m + hf, z), (q, m, z), (t, m - hf, z), (t, m - hb, z), (0, b, z), (-t, m - hb, z), (-t, m - hf, z), (-q, m, z), (-t, m + hf, z), (-t, m + hb, z)])
    if tip: R.append([tip])
    fc = full or mul(col, .70); n = len(st) - 1
    def jc(i, j):
        if i >= n: return edge, 0
        if j in (0, 5, 6, 11): return edge, 0
        return (fc if j in (2, 3, 8, 9) else col), 0
    p = loft(R, mat, col, sharp=sharp, jc=jc)
    z0, z1 = st[0][0], st[-1][0]
    p.paint(lambda q, n, c, w: mul(mix(c, (.30, .24, .22), dirt * smooth(.15, .55, nz((q[0], q[1] * 2, q[2]), 9, 4) + .25 * (1 - smooth(z0, z0 + .2, q[1]))) ), .90 + .12 * smooth(z0, z1, q[1])))
    return p


def ridge(st, tip=None, base=None, mat='p_steel', col=STEEL, edge=BRIGHT, sharp=14):
    """blade with a middle ridge and ground edges: (z, half width, half thickness, share of the ground part, offset in y)"""
    R = [[base]] if base else []
    for s in st:
        zz, h, t, g = s[:4]; o = s[4] if len(s) > 4 else 0; k = h * (1 - g); q = t * .72 if g else t
        R.append([(0, o + h, zz), (q, o + k, zz), (t, o, zz), (q, o - k, zz), (0, o - h, zz), (-q, o - k, zz), (-t, o, zz), (-q, o + k, zz)])
    if tip: R.append([tip])
    return loft(R, mat, col, sharp=sharp, jc=lambda i, j: (edge if j in (0, 3, 4, 7) else col, 0))

def grip(z0, z1, rx, ry, col=LEATHER, n=8, turns=None, mat='p_wrap', swell=.12, rings=4):
    """wound with a strap"""
    p = lathe([(1 + swell * sin(pi * i / (rings - 1)), z0 + (z1 - z0) * i / (rings - 1)) for i in range(rings)], n, mat, col, rx, ry, wrap=1, sharp=80, ph=.5)
    return p
def shaft(z0, z1, r, col=WOOD, n=6, rings=(), mat='p_wood', r1=None, sq=0, sy=1):
    """wooden pole; rings: extra heights, where other things sit on it"""
    r1 = r1 or r; zs = sorted({z0, z1, *rings}); f = lambda a: r + (r1 - r) * (a - z0) / (z1 - z0)
    p = lathe([(f(zs[0]) * .8, zs[0])] + [(f(a), a + (.008 if a == zs[0] else -.008 if a == zs[-1] else 0)) for a in zs] + [(f(zs[-1]) * .8, zs[-1])], n, mat, col, 1, sy, sq=sq, sharp=60)
    p.wear(.6, lambda f: abs(f.normal.z) > .3); return p
def band(z0, z1, r, mat='p_iron', col=IRON, n=8, b=.004, sy=1, sx=1, ph=.5):
    """metal ring or cap around a shaft"""
    p = lathe([(r - b, z0), (r, z0 + b), (r, z1 - b), (r - b, z1)], n, mat, col, sx, sy, ph=ph, sharp=30); p.wear(1, lambda f: .2 < abs(f.normal.z) < .98); return p
def rivet(pos, d, r=.008, mat='p_gold', col=GOLD, h=.6, n=5):
    p = lathe([(r, -.002), (r * .62, r * h)], n, mat, col, sharp=70); p.wear(.5)
    return between(p, pos, Vector(pos) + Vector(d))
def pommel(zc, r, mat='p_gold', col=GOLD, flat=.62, n=8, h=1.0):
    """wheel pommel, flat in x, with a raised middle"""
    a = .5 * r; p = lathe([(r * .56, -r * flat * .70), (r * .84, -r * flat * .52), (r, -r * flat * .16), (r, r * flat * .16), (r * .84, r * flat * .52), (r * .56, r * flat * .70)], n, mat, col, ph=.5, sharp=35)
    p.wear(1, lambda f: .25 < abs(f.normal.z) < .9 and Vector(f.calc_center_median()).xy.length > r * .7); return p.rot(90, 'Y').scale(1, 1, h).move(0, 0, zc)
def cross(z0, half, r=.012, droop=.0, mat='p_gold', col=GOLD, knob=1.5, n=6, cx=1.25):
    """guard: bar along y, thick in the middle, with knobs"""
    ys = [-1, -.89, -.79, 0, .79, .89, 1]; rr = [.6 * knob, knob, .85, 1.45, .85, knob, .6 * knob]
    if knob <= 1.01: ys = [-1, -.35, 0, .35, 1]; rr = [.9, .95, 1.5, .95, .9]
    p = tube([(0, y * half, z0 + droop * abs(y) ** 1.6) for y in ys], [r * k for k in rr], n, mat, col, up=(1, 0, 0), sharp=40, ph=.5, sx=cx)
    return p.wear(1, lambda f: abs(f.normal.y) > .55)
def sabre(st, tip=None, mat='p_steel', col=STEEL, edge=BRIGHT, dirt=.2, sharp=16, teeth=None):
    """blade with one edge. st: (edge (y, z), back (y, z), half thickness, share of the ground part)"""
    R = []
    for (ey, ez), (by, bz), t, g in st:
        R.append([(0, ey, ez), (t, ey + (by - ey) * g, ez + (bz - ez) * g), (t * .6, by, bz), (-t * .6, by, bz), (-t, ey + (by - ey) * g, ez + (bz - ez) * g)])
    if tip: R.append([(0, *tip)])
    p = loft(R, mat, col, sharp=sharp, jc=lambda i, j: (edge if j in (0, 4) else col, .5 if j == 2 else 0))
    z0, z1 = st[0][0][1], st[-1][0][1]
    return p.paint(lambda q, n, c, w: mul(mix(c, (.30, .24, .22), dirt * smooth(.15, .55, nz((q[0], q[1] * 2, q[2]), 9, 4) + .25 * (1 - smooth(z0, z0 + .2, q[1])))), .88 + .14 * smooth(min(z0, z1), max(z0, z1), q[1])))
YZ = Matrix(((0, 0, 1, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))     # an outline drawn in (y, z), thick in x
def gem(pos, d, r, col=(.85, .10, .12), n=6, h=.8):
    p = lathe([(r, -.003), (r * .95, r * h * .35), (r * .5, r * h)], n, 'p_glass', col, sharp=10); return between(p, pos, Vector(pos) + Vector(d))

Y0 = Matrix(((1, 0, 0, 0), (0, 0, -1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))   # an outline drawn in (x, z), its front towards -y
def beam(a, b, w, h, mat='p_wood', col=WOOD, bev=.008, wear=.8, taper=1):
    """squared timber from a to b"""
    a = Vector(a); b = Vector(b); L = (b - a).length; return between(box((0, 0, L / 2), (w, h, L), mat, col, bev, taper, wear=wear), a, b)
def pole(a, b, r, n=6, mat='p_wood', col=WOOD, r1=None, sharp=60):
    a = Vector(a); b = Vector(b); L = (b - a).length; p = lathe([(r, 0), (r1 or r, L)], n, mat, col, sharp=sharp, ph=.5); return between(p, a, b)
def hoop(R, r, n, mat='p_iron', col=IRON, m=4, sq=1):
    """closed ring in the xy plane, sq: height against width"""
    V = []; F = []
    for i in range(n):
        a = i * 2 * pi / n
        for k in range(m): b = (k + .5) * 2 * pi / m; V.append((cos(a) * (R + cos(b) * r), sin(a) * (R + cos(b) * r), sin(b) * r * sq))
    for i in range(n):
        for k in range(m): F.append((i * m + k, ((i + 1) % n) * m + k, ((i + 1) % n) * m + (k + 1) % m, i * m + (k + 1) % m))
    return P().add(V, F, mat, col, None, 40).out()
