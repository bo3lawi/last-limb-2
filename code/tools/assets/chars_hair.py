"""hair/0..5 and beard/0..3: they fit every human head (the skull cap of all heads is the same)."""
from chars_head import *
def hl(front=1.748, temple=1.742, side=1.692, ear=1.690, behind=1.640, back=1.590):
    A = np.radians([0, 38, 62, 84, 108, 135, 180]); Y = [front, temple, side + .012, ear - .006, behind + .012, back + .012, back]
    return lambda P: pchip(A, Y, np.abs(np.arctan2(P[:, 0], P[:, 2] + .010))) - P[:, 1]
def clumps(P, n=11, a=.004, tw=9., seed=0.): g = np.arctan2(P[:, 0], P[:, 2] + .01); return a * np.sin(g * n + np.sin(P[:, 1] * 40 + seed) * .8 + P[:, 1] * tw) + a * .5 * np.sin(g * n * 2.3 + 2 + seed)
def capf(g, line_, cl=(11, .004, 9., 0.), k=.010):
    c0 = lambda P, d: ell((0, 1.706, -.010), (.0845, .0885, .101))(P) - d
    return F(lambda P: -smin(-c0(P, g + clumps(P, *cl)), -line_(P) * .8, k))
def strands(v=.85, dark=.5):
    def f(P, N, t):
        g = np.arctan2(P[:, 0], P[:, 2] + .01); n = noise(np.stack([g * .35, P[:, 1] * .12, 0 * g], 1), 30); return grey(1.) * (v * (.72 + .5 * n) * (1 - dark * t.cave) * (1 + .35 * t.edge) * (.80 + .28 * step(1.60, 1.78, P[:, 1])))[:, None]
    return f
TL = .075
_heads = []
def scalp(P):
    """all human heads together"""
    if not _heads: _heads.extend(shape(par(**q))[0] for q in FACES.values())
    return np.minimum.reduce([f(P) for f in _heads])
def under(l, m=.010): return dict(over=scalp, gap=.0025, where=lambda P: l(P) < -m)
def one(name, shells):
    S = Set('hairset'); p = S.part(name)
    for f, tris, kw in shells: p.shell(f, kw.pop('mat', 'hair.hair'), tris, kw.pop('uv', ('sph', (0, 1.690, -.01))), kw.pop('paint', strands()), h=kw.pop('h', .0052), tile=TL, ao=.8, edge=.6, sharp=48, **kw)
    S.finish()
def hair(n):
    if n == 0:                                       # short, brushed forward
        tuft = [cap((x, 1.775, .055), (x * 1.25 + .006, 1.748 - abs(x) * .1, .094 - abs(x) * .35), .016, .006) for x in (-.050, -.028, -.004, .020, .043)]
        l = hl(1.752, 1.744, 1.694, 1.690, 1.640, 1.592); one('hair/0', [(U(.008, capf(.012, l), *tuft), 190, under(l)), ])
    if n == 1:                                       # long and loose, parted in the middle
        l = hl(1.762, 1.735, 1.66, 1.600, 1.55, 1.50); a = capf(.013, l, (9, .0045, 6., 1.)); a = D(.010, a, cap((0, 1.80, .11), (0, 1.80, -.04), .010, .004))
        loc = [chain([(s * .070, 1.740, .035), (s * .092, 1.665, .020), (s * .092, 1.580, .015), (s * .080, 1.500, .030)], [.016, .017, .018, .008], .012) for s in (1, -1)]
        bk = loft([(1.455, 0, -.075, .060, .020, .018), (1.50, 0, -.070, .082, .034, .032), (1.60, 0, -.055, .092, .050, .055), (1.70, 0, -.030, .092, .060, .080)], 2.2, .014, wob=lambda g, y: 1 + .05 * np.sin(g * 9 + y * 9))
        one('hair/1', [(U(.014, a, bk, *loc), 240, under(l, .02))])
    if n == 2:                                       # combed back, tied high, a tail
        l = hl(1.757, 1.742, 1.690, 1.690, 1.645, 1.605); a = capf(.009, l, (16, .0022, 3., 2.)); tail = chain([(0, 1.775, -.095), (.004, 1.785, -.135), (.010, 1.735, -.160), (.008, 1.640, -.150), (.0, 1.560, -.130)], [.016, .024, .027, .021, .006], .012); lk = [chain([(s * .066, 1.735, .050), (s * .084, 1.680, .040), (s * .080, 1.620, .040)], [.008, .008, .003], .006) for s in (1, -1)]
        one('hair/2', [(U(.010, a, *lk), 160, under(l)), (tail, 64, dict(uv=('cyl', (0, 0, -.145), (0, 1, -.145)))), (ring((0, 1.779, -.106), .0165, .0055, (0, .25, -1)), 26, dict(paint=lambda P, N, t: grey(.35), h=.004))])
    if n == 3:                                       # shaved sides, a crest
        c = U(.010, *[cap((0, 1.706 + math.sin(a) * .080, -.010 + math.cos(a) * .092), (0, 1.706 + math.sin(a + .16) * (.118 + .012 * (i % 2)), -.010 + math.cos(a + .16) * (.128 + .010 * (i % 2))), .019, .008) for i, a in enumerate(np.linspace(.62, 3.35, 11))])
        l = hl(1.750, 1.742, 1.700, 1.692, 1.650, 1.620); st = capf(.0040, l, (3, .0, 0., 0.), .003); one('hair/3', [(c, 150, dict(sym=True, uv=('flat', 'x'))), (st, 130, dict(under(l, .006), paint=lambda P, N, t: grey(.42) * (.9 + .3 * noise(P, 300))[:, None]))])
    if n == 4:                                       # what is left: a wreath and a few strands on top
        l = hl(1.70, 1.70, 1.690, 1.688, 1.632, 1.578); a = capf(.012, l, (13, .005, 8., 3.)); top = F(lambda P: (P[:, 1] - 1.728 - .012 * np.sin(np.arctan2(P[:, 0], P[:, 2]) * 7) * .5) * .8); fr = F(lambda P: (P[:, 2] - .030) * .9); st = [chain([(x, 1.785, -.060), (x * .7, 1.8015, -.005), (x * .6 + .008, 1.778, .055)], [.006, .0045, .002], .004) for x in (-.03, .0, .028)]
        one('hair/4', [(I(.010, a, top, fr), 170, dict(over=scalp, gap=.0025, where=lambda P: (l(P) < -.012) & (top(P) < -.010) & (fr(P) < -.010)))] + [(s, 18, dict(h=.004, uv=('flat', 'y'))) for s in st])
    if n == 5:                                       # a wild mop with a fringe
        r = np.random.default_rng(5); sp = []
        for i in range(24):
            g = i * 2.399; e = .15 + 1.15 * ((i + .5) / 24); d = V(math.sin(g) * math.cos(e), math.sin(e), math.cos(g) * math.cos(e)); b = V(0, 1.706, -.010) + d * V(.082, .082, .096); tip = b + d * .030 + V(d[0] * .022, -.030 * (1.25 - math.sin(e)) - .006, d[2] * .022); sp.append(cap(b, tip, .020, .004))
        fr = [cap((x, 1.768, .064), (x * 1.15 + .008, 1.718 + abs(x) * .12, .102 - abs(x) * .42), .017, .004) for x in (-.056, -.032, -.006, .020, .046)]
        l = hl(1.745, 1.722, 1.675, 1.668, 1.612, 1.555); one('hair/5', [(U(.008, capf(.014, l, (8, .005, 12., 4.)), *sp, *fr), 250, under(l))])
def beard(n):
    q = par(jaw=1.10, chin=.006, neck=.6, ear=.1, nose=.3, brow=.1); H, a = shape(q); mouth = ell((0, a.mx - .001, .105), (.026, .0092, .030)); top = F(lambda P: (P[:, 1] - np.interp(np.abs(np.arctan2(P[:, 0], P[:, 2])), np.radians([0, 22, 45, 70, 95]), [1.560, 1.590, 1.612, 1.640, 1.692])) * .85); rear = F(lambda P: (-.012 - P[:, 2]) * 1.); low = lambda y0: F(lambda P: y0 - P[:, 1] - .35 * (P[:, 2] - .05))
    mus = pair(chain([(.004, a.mx + .0145, a.mz + .013), (.020, a.mx + .0105, a.mz + .007), (.034, a.mx - .008, a.mz - .010)], [.0070, .0078, .0045], .006), .004); cl = lambda g, m, am, s: F(lambda P: H(P) - g - am * np.sin(np.arctan2(P[:, 0], P[:, 2]) * m + np.sin(P[:, 1] * 60 + s)) - am * .6 * np.sin(np.arctan2(P[:, 0], P[:, 2]) * m * 2.1 + s))
    P0 = dict(uv=('cyl', (0, 0, .02), (0, 1, .02)), h=.0045, paint=strandsb)
    base = lambda g, y0, m=13, am=.0028: D(.006, I(.008, cl(g, m, am, n), top, rear, low(y0)), mouth)
    if n == 0: one('beard/0', [(U(.007, base(.0100, 1.535), ell((0, 1.545, .078), (.034, .020, .026))), 130, dict(P0)), (mus, 40, dict(P0))])
    if n == 1:
        lg = loft([(1.375, .004, .098, .006, .008, .008), (1.42, .002, .100, .026, .018, .018), (1.48, 0, .088, .046, .027, .030), (1.55, 0, .060, .064, .046, .040), (1.585, 0, .045, .060, .044, .04)], 2.1, .008, wob=lambda g, y: 1 + .08 * np.sin(g * 8 + y * 45)); one('beard/1', [(D(.006, U(.012, base(.012, 1.50), lg), mouth), 170, dict(P0)), (mus.grow(.0018), 40, dict(P0))])
    if n == 2: one('beard/2', [(D(.004, U(.008, ell((0, 1.546, .083), (.020, .024, .020)), cap((0, 1.545, .095), (.002, 1.505, .102), .012, .003), pair(cap((.026, 1.585, .083), (.018, 1.555, .086), .0065, .009), .004)), mouth), 60, dict(P0)), (U(.004, mus, pair(cap((.032, a.mx - .004, a.mz - .008), (.052, a.mx + .006, a.mz - .020), .0045, .0018), 0)), 56, dict(P0))])
    if n == 3:
        br = [chain([(s * .020, 1.545, .078), (s * .028, 1.500, .100), (s * .026, 1.455, .108), (s * .022, 1.415, .108)], [.022, .017, .014, .006], .006) for s in (1, -1)]; kn = [F(lambda P, b=b: b(P) - .0028 * np.abs(np.sin(P[:, 1] * 165))) for b in br]
        one('beard/3', [(U(.008, base(.012, 1.525), ), 120, dict(P0)), (mus.grow(.0015), 40, dict(P0))] + [(k, 40, dict(P0, uv=('cyl', (s * .026, 0, .10), (s * .026, 1, .10)))) for k, s in zip(kn, (1, -1))] + [(ring((s * .0245, 1.446, .108), .0135, .0045, (0, 1, -.08), 1.6), 22, dict(mat='gold', h=.003, paint=lambda P, N, t: V(1.0, .84, .52) * grey(.95), uv=('cyl', (s * .0245, 0, .108), (s * .0245, 1, .108)))) for s in (1, -1)])
def strandsb(P, N, t): g = np.arctan2(P[:, 0], P[:, 2]); n = noise(np.stack([g * .5, P[:, 1] * .15, 0 * g], 1), 30); return grey(1.) * (.88 * (.66 + .55 * n) * (1 - .5 * t.cave) * (1 + .3 * t.edge) * (.86 + .22 * step(1.40, 1.60, P[:, 1])))[:, None]
if __name__ == '__main__':
    ll.reset(); w = sys.argv[1:] or ['h%d' % i for i in range(6)] + ['b%d' % i for i in range(4)]
    for x in w: (hair if x[0] == 'h' else beard)(int(x[1:]))
