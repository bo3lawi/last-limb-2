"""helm/<name>: all fit the human heads (hair is not drawn below them, except with crown and laurel). For head/brute draw them 1.13 times larger round (0, 1.47, -.01)."""
from chars_hair import *
IRON = V(.40, .385, .38); BRASS = V(1.0, .80, .46); BLACK = V(.10, .085, .08)
Y = lambda P: P[:, 1]
X = lambda P: np.abs(P[:, 0])
def hollow(f, t, y0, k=.002):
    """open below at y0, walls t thick"""
    def inner(P): Q = P.copy(); Q[:, 1] = np.maximum(Q[:, 1], y0 + t * 1.6); return f(Q) + t
    return D(k, f, F(inner))
class Helm:
    def __init__(s, name, size=(128, 128)): s.S = Set('h' + name, size); s.p = s.S.part('helm/' + name); s.n = 'h%s_' % name
    def add(s, f, mat, tris, paint, **kw):
        kw.setdefault('h', .0055); kw.setdefault('sym', True); kw.setdefault('uv', ('cyl', (0, 0, 0), (0, 1, 0))); m = mat if kw.get('tile') or not isinstance(mat, str) else s.n + mat; return s.p.shell(f, m, tris, kw.pop('uv'), paint, **kw)
    def bowl(s, f, t, y0, mat, tris, paint, cut=(), k=.003, inside=.10, fine=None, **kw):
        """a hollow helmet: coarse and dark inside"""
        f = real(f); g = hollow(f, t, y0); g = D(k, g, *cut) if cut else g; dn = lambda P: np.where(f(P) < -t * .6, inside, 1.) * (1 if fine is None else fine(P)); dark = lambda P, N, tt: paint(P, N, tt) * (1 - .72 * tt.inner)[:, None]
        kw.setdefault('over', scalp); kw.setdefault('gap', .004); return s.add(g, mat, tris, dark, dense=dn, outer=f, **kw)
    def done(s): s.S.finish()
def mailskirt(H, keys, tris=90, slot='metal', y=None, cut=(), over=None):
    """the rings that hang from a helmet; the picture of the rings repeats"""
    f = loft(keys, 2.1, .006, wob=lambda a, y: 1 + .02 * np.sin(a * 7)); o = f; f = hollow(f, .011, keys[0][0]) if not cut else D(.004, hollow(f, .011, keys[0][0]), *cut)
    H.add(f, 'mail.' + slot, tris, lambda P, N, t: grey(.95) * (1 - .7 * t.inner)[:, None], tile=.085, dense=lambda P: np.where(o(P) < -.006, .4, 1.), outer=o, over=over)
def vents(P, xs, ys, r=.0036): return np.max([1 - step(r * .6, r, np.hypot(X(P) - x, Y(P) - y)) for x in xs for y in ys], axis=0) * (P[:, 2] > 0)
def around(y, R, n, off=0.):
    """n points round the head at height y"""
    return lambda P: np.hypot((((np.arctan2(P[:, 0], P[:, 2]) + off) / (2 * np.pi) * n) % 1 - .5) * 2 * np.pi / n * R, P[:, 1] - y)
def studs(P, d, r=.0055, h=.0035): return h * np.sqrt(np.clip(1 - (d / r) ** 2, 0, 1))
def studpaint(c, d, r=.0055, col=None): m = 1 - step(r * .85, r * 1.05, d); c = c * (1 - .45 * line(d - r * 1.15, r * .35))[:, None]; return mix(c, (c * 1.22 if col is None else np.broadcast_to(col, c.shape)), m)

def greathelm():
    H = Helm('great'); H.p.name = 'helm/greathelm'
    f = loft([(1.462, 0, .006, .104, .132, .104), (1.55, 0, .006, .111, .137, .112), (1.655, 0, .004, .113, .134, .118), (1.715, 0, .002, .109, .124, .114), (1.775, 0, 0, .097, .106, .102), (1.800, 0, -.002, .080, .086, .084), (1.812, 0, -.004, .050, .052, .052)], 2.25, .008, wob=lambda a, y: 1 + .055 * np.exp(-(a / .30) ** 2))
    slit = pair(box((.045, 1.673, .13), (.034, .0062, .05), .002, rz=0), 0)
    top, rim = around(1.730, .115, 12), around(1.700, .118, 16, .1)
    cross = lambda P: np.minimum(np.abs(P[:, 0]), np.where(X(P) < .098, np.abs(Y(P) - 1.673), 9)) * (P[:, 2] > 0) + 9 * (P[:, 2] <= 0)
    def rel(P): return .004 * step(.0165, .0150, cross(P)) * (Y(P) < 1.70) + .003 * step(1.7135, 1.7115, Y(P)) + studs(P, top(P)) + .0025 * step(1.484, 1.482, Y(P))
    def paint(P, N, t):
        c = steel(P, t, .80, .8, .0); d = cross(P); c = c * (1 - .45 * line(Y(P) - 1.7135, .0030) - .35 * line(Y(P) - 1.484, .0030))[:, None]; c = studpaint(c, top(P)); m = step(.0168, .0150, d) * (Y(P) < 1.709); c = c * (1 - .45 * line(d - .0180, .0028) * (Y(P) < 1.70))[:, None]
        s = steel(P, t, .95) * V(1., .86, .58); c = mix(c, s, m); pts = around(0, 1, 1); ds = np.minimum(np.hypot(P[:, 0], ((Y(P) - 1.49) % .036) - .018), 9 + 0 * d); c = mix(c, c * .55, line(ds - .0045, .0016) * m * (Y(P) < 1.645) * (P[:, 2] > 0))
        v = vents(P, (.030, .046, .062), (1.545, 1.565, 1.585, 1.605)) ; c = mix(c, BLACK * .6, v); c = mix(c, BLACK * .45, step(.0025, -.0015, slit(P)))
        return c
    fine = lambda P: 1 + 2.5 * step(.02, .008, np.abs(slit(P))) * (P[:, 2] > .05)
    H.bowl(f, .009, 1.462, 'steel.metal', 330, paint, cut=[slit & F(lambda P: -(f(P) + .030))], relief=rel, fine=fine, uv=('face', .25, .02, 1.40, .55), h=.0050); H.done()

def bascinet():
    H = Helm('basc'); H.p.name = 'helm/bascinet'
    dome = U(.03, loft([(1.590, 0, -.004, .103, .086, .108), (1.66, 0, -.004, .106, .100, .115), (1.72, 0, -.006, .101, .102, .112), (1.77, 0, -.014, .080, .078, .088), (1.812, 0, -.026, .044, .044, .046), (1.850, 0, -.040, .010, .010, .010)], 2.05, .008), ell((0, 1.72, -.008), (.09, .09, .10)))
    vis = U(.03, loft([(1.545, 0, .030, .070, .068, .05), (1.60, 0, .026, .100, .092, .05), (1.665, 0, .020, .107, .098, .05), (1.708, 0, .016, .106, .095, .05)], 2.1, .008), cap((0, 1.640, .085), (0, 1.612, .190), .052, .012)) & F(lambda P: .004 - P[:, 2] + (Y(P) - 1.66) * .0)
    slit = pair(box((.044, 1.677, .13), (.032, .0052, .06), .002, rz=-3), 0); mo = pair(box((.030, 1.592, .15), (.022, .0035, .06), .001, rz=10), 0)
    r1 = around(1.612, .11, 18)
    def pd(P, N, t): c = steel(P, t, .82, .8); c = c * (1 - .3 * line(P[:, 0], .0024) * (Y(P) > 1.7))[:, None]; b = band(Y(P), 1.590, 1.618, .002); c = mix(c, steel(P, t, .95) * V(1, .84, .55), b); return studpaint(c, r1(P), .0045)
    H.bowl(dome, .009, 1.590, 'steel.metal', 152, pd, relief=lambda P: .003 * band(Y(P), 1.590, 1.618, .002) + studs(P, r1(P), .0045) + .004 * line(P[:, 0], .006) * (Y(P) > 1.70), cut=[box((0, 1.60, .12), (.074, .085, .09), .02)], uv=('sph', (0, 1.66, 0)))
    def pv(P, N, t):
        c = steel(P, t, .86, .8); e = np.minimum(np.abs(slit(P)), 9); c = c * (1 + .25 * line(slit(P) - .004, .003))[:, None]; c = mix(c, BLACK * .45, step(.0025, -.0010, slit(P))); c = mix(c, BLACK * .5, step(.0020, -.0010, mo(P)))
        u = P[:, 2] - .085; v = np.max([1 - step(.0026, .0042, np.hypot(P[:, 2] - z, Y(P) - y)) for z in (.095, .112, .129, .146) for y in (1.632, 1.616)] , axis=0) * (P[:, 0] < 0); c = mix(c, BLACK * .5, v); c = studpaint(c, np.linalg.norm(np.stack([X(P), Y(P), P[:, 2]], 1) - V(.107, 1.678, .022), axis=1), .010, V(.98, .80, .46)); return c
    H.bowl(vis, .008, 1.545, 'steel.metal', 150, pv, cut=[slit], relief=lambda P: studs(P, np.linalg.norm(np.stack([X(P), Y(P), P[:, 2]], 1) - V(.107, 1.678, .022), axis=1), .010, .006) + .003 * line(slit(P) - .005, .004), uv=('face', .10, .0, 1.4, .7), over=None, h=.0050, fine=lambda P: 1 + 2 * step(.02, .008, np.abs(slit(P))))
    mailskirt(H, [(1.425, 0, -.006, .150, .108, .112), (1.47, 0, -.006, .128, .098, .104), (1.54, 0, -.004, .104, .088, .104), (1.605, 0, -.004, .099, .080, .103)], 76); H.done()

def cone(y0, tip, g=0.): return loft([(y0, 0, -.004, .102 + g, .114 + g, .112 + g), (1.715, 0, -.005, .101 + g, .113 + g, .111 + g), (1.755, 0, -.007, .086 + g, .095 + g, .095 + g), (1.795, 0, -.010, .056 + g, .060 + g, .062 + g), (tip, 0, -.012, .010 + g, .010 + g, .010 + g)], 2.05, .006)
def nasal():
    H = Helm('nasal'); f = cone(1.688, 1.846); s4 = lambda P: np.abs(((np.arctan2(P[:, 0], P[:, 2] + .006) / (np.pi / 2) + .5) % 1) - .5) * np.pi / 2 * np.hypot(P[:, 0], P[:, 2] + .006)
    bd = lambda P: np.minimum(np.where(Y(P) > 1.70, s4(P), 9), 9); r1 = around(1.703, .108, 20)
    def rel(P): return .0035 * step(.0125, .0105, bd(P)) + .004 * step(1.7215, 1.7195, Y(P)) + studs(P, r1(P), .0045)
    def paint(P, N, t): c = steel(P, t, .80, 1., .15); w = steel(P, t, .93) * V(1, .85, .57); d = bd(P); c = c * (1 - .4 * line(d - .0135, .0028) - .4 * line(Y(P) - 1.7225, .003))[:, None]; c = mix(c, w, np.maximum(step(.0125, .0110, d), step(1.7215, 1.7200, Y(P)))); return studpaint(c, r1(P), .0045)
    H.bowl(f, .008, 1.688, 'steel.metal', 170, paint, relief=rel, uv=('sph', (0, 1.70, 0)))
    bar = U(.008, box((0, 1.660, .1245), (.0125, .045, .0045), .003, rx=-5), box((0, 1.622, .1285), (.019, .012, .0045), .003, rx=-5), box((0, 1.706, .1175), (.024, .014, .006), .003, rx=6))
    H.add(bar, 'steel.metal', 40, lambda P, N, t: steel(P, t, .95) * V(1, .85, .57) * (1 - .3 * line(np.abs(P[:, 0]) - .009, .0018))[:, None], h=.0035, uv=('flat', 'z'), res=.9)
    keys = [(1.430, 0, -.008, .140, .10, .108), (1.48, 0, -.008, .122, .094, .104), (1.56, 0, -.006, .102, .090, .104), (1.66, 0, -.004, .101, .100, .108), (1.700, 0, -.004, .0985, .108, .1085)]
    mailskirt(H, keys, 110, cut=[U(.02, ell((0, 1.640, .13), (.066, .085, .13)), ell((0, 1.57, .12), (.045, .035, .12)))]); H.done()

def kettle():
    H = Helm('kettle'); f = loft([(1.698, 0, -.004, .105, .116, .114), (1.745, 0, -.005, .100, .110, .109), (1.785, 0, -.006, .083, .092, .092), (1.815, 0, -.007, .054, .060, .061), (1.832, 0, -.008, .016, .018, .018)], 2.05, .006); r1 = around(1.716, .11, 14)
    brim = D(.004, loft([(1.655, 0, -.004, .186, .192, .190), (1.664, 0, -.004, .186, .192, .190), (1.690, 0, -.004, .150, .160, .158), (1.712, 0, -.004, .112, .122, .120), (1.722, 0, -.004, .103, .113, .111)], 2.0, .004), F(lambda P: loft([(1.60, 0, -.004, .185, .191, .189), (1.654, 0, -.004, .178, .184, .182), (1.680, 0, -.004, .146, .156, .154), (1.702, 0, -.004, .100, .111, .109), (1.76, 0, -.004, .096, .107, .105)], 2.0, .003)(P)))
    def rel(P): return .004 * line(P[:, 0], .009) + .003 * step(1.7265, 1.7245, Y(P)) + studs(P, r1(P), .0050)
    def pf(P, N, t): c = steel(P, t, .82, .9, .2); c = c * (1 - .4 * line(Y(P) - 1.7275, .003) - .22 * (line(P[:, 0] - .011, .003) + line(P[:, 0] + .011, .003)))[:, None]; return studpaint(c, r1(P), .0050)
    H.bowl(f, .008, 1.700, 'steel.metal', 120, pf, relief=rel, uv=('sph', (0, 1.70, 0)))
    def pb(P, N, t): R = np.hypot(P[:, 0], P[:, 2] + .004); c = steel(P, t, .84, .9, .2); c = c * (1 - .35 * line(R - .174, .0028))[:, None]; return c * (1 - .5 * step(.1, -.3, N[:, 1]))[:, None]
    H.add(brim, 'steel.metal', 150, pb, relief=lambda P: .003 * step(.174, .177, np.hypot(P[:, 0], P[:, 2] + .004)), uv=('flat', 'y'), h=.0055, res=.6)
    strap = chain([(.099, 1.700, -.004), (.098, 1.640, .004), (.080, 1.575, .022), (.048, 1.532, .050), (.0, 1.520, .064)], [.0075] * 5, .004)
    H.add(strap, 'leather', 64, lambda P, N, t: leather(P, t, BROWN), h=.0040, uv=('flat', 'x'), res=.6, where=None); H.done()

def barbute():
    H = Helm('barbute')
    f = U(.02, loft([(1.478, 0, -.002, .100, .108, .118), (1.52, 0, -.002, .101, .116, .108), (1.60, 0, 0, .104, .124, .108), (1.67, 0, 0, .106, .124, .116), (1.73, 0, -.004, .100, .112, .112), (1.785, 0, -.008, .074, .080, .086), (1.815, 0, -.012, .036, .040, .044), (1.826, 0, -.014, .010, .012, .012)], 2.12, .008, wob=lambda a, y: 1 + .05 * np.exp(-(a / .35) ** 2)))
    face = U(.010, pair(box((.036, 1.668, .13), (.036, .0175, .07), .010, rz=5), .01), loft([(1.40, 0, .13, .030, .07, .07), (1.52, 0, .13, .023, .07, .07), (1.60, 0, .13, .0145, .07, .07), (1.66, 0, .13, .016, .07, .07)], 2.6, .004)); r1 = around(1.704, .112, 20)
    e = lambda P: face(P)
    def rel(P): return .004 * step(.0095, .0080, e(P)) * (P[:, 2] > 0) + .005 * line(P[:, 0], .007) * (Y(P) > 1.69) + studs(P, r1(P), .0040) * (X(P) > .02)
    def paint(P, N, t): c = steel(P, t, .82, .8); fr = P[:, 2] > 0; w = steel(P, t, .96) * V(1, .84, .55); c = c * (1 - .45 * line(e(P) - .0110, .0028) * fr)[:, None]; c = mix(c, w, step(.0098, .0082, e(P)) * fr); return studpaint(c, r1(P), .0040, BRASS)
    H.bowl(f, .009, 1.478, 'steel.metal', 340, paint, cut=[face], relief=rel, fine=lambda P: 1 + 2.0 * step(.014, .005, np.abs(face(P))) * (P[:, 2] > .02), uv=('face', .22, .02, 1.40, .6), h=.0050); H.done()
def sallet():
    H = Helm('sallet'); f = loft([(1.600, 0, -.060, .070, .050, .155), (1.625, 0, -.040, .100, .075, .150), (1.655, 0, -.012, .110, .130, .140), (1.70, 0, -.006, .109, .122, .122), (1.745, 0, -.008, .098, .108, .108), (1.785, 0, -.010, .076, .084, .086), (1.815, 0, -.012, .046, .050, .054), (1.828, 0, -.012, .014, .014, .016)], 2.05, .008, wob=lambda a, y: 1 + .05 * np.exp(-(a / .30) ** 2))
    low = F(lambda P: (1.648 - .30 * np.maximum(.10 - P[:, 2] - .02, 0) * step(.09, -.10, P[:, 2]) - Y(P)) * .95); slit = pair(box((.043, 1.678, .13), (.036, .0055, .06), .002, rz=-4), 0); r1 = around(1.712, .115, 18)
    def rel(P): return .006 * line(P[:, 0], .008) * (Y(P) > 1.70) + studs(P, r1(P), .0045) + .003 * step(.012, .010, -low(P))
    def paint(P, N, t): c = steel(P, t, .84, .8); c = c * (1 - .4 * line(-low(P) - .013, .003))[:, None]; c = c * (1 + .25 * line(slit(P) - .004, .003))[:, None]; c = studpaint(c, r1(P), .0045, BRASS); return mix(c, BLACK * .45, step(.0025, -.0010, slit(P)))
    H.bowl(f & low, .009, 1.40, 'steel.metal', 280, paint, relief=rel, cut=[slit & F(lambda P: -(f(P) + .030))], fine=lambda P: 1 + 2 * step(.02, .008, np.abs(slit(P))) * (P[:, 2] > .05), uv=('sph', (0, 1.68, 0)), h=.0050, res=1.)
    bev = D(.003, U(.02, loft([(1.490, 0, .010, .080, .078, .05), (1.53, 0, .012, .086, .092, .05), (1.585, 0, .012, .093, .108, .05), (1.612, 0, .010, .096, .110, .05)], 2.1, .006, wob=lambda a, y: 1 + .06 * np.exp(-(a / .30) ** 2))), loft([(1.40, 0, .010, .076, .074, .046), (1.53, 0, .012, .078, .084, .042), (1.585, 0, .012, .085, .100, .042), (1.70, 0, .010, .088, .102, .042)], 2.1, .004)) & F(lambda P: .012 - P[:, 2])
    H.add(bev, 'steel.metal', 90, lambda P, N, t: steel(P, t, .82, .8) * (1 - .4 * line(Y(P) - 1.601, .003) - .3 * line(P[:, 0], .002))[:, None], relief=lambda P: .003 * step(1.601, 1.604, Y(P)), res=.6); H.done()

def horned():
    H = Helm('horned'); f = loft([(1.688, 0, -.004, .104, .115, .113), (1.735, 0, -.005, .101, .112, .110), (1.785, 0, -.006, .082, .091, .091), (1.815, 0, -.007, .054, .060, .061), (1.834, 0, -.008, .014, .015, .015)], 2.05, .006); r1 = around(1.704, .112, 18); sp = lambda P: np.minimum(np.abs(P[:, 0]), np.abs(P[:, 2] + .006))
    def rel(P): return .004 * step(1.7225, 1.7205, Y(P)) + .004 * step(.0135, .0115, sp(P)) + studs(P, r1(P), .0055)
    def paint(P, N, t): c = steel(P, t, .70, 1., .45); d = sp(P); c = c * (1 - .45 * line(d - .0145, .003) - .45 * line(Y(P) - 1.7240, .0032))[:, None]; c = mix(c, steel(P, t, .52, 1., .3), np.maximum(step(.0130, .0118, d), step(1.7222, 1.7208, Y(P)))); return studpaint(c, r1(P), .0055, BRASS)
    H.bowl(f, .008, 1.688, 'steel.metal', 130, paint, relief=rel, uv=('sph', (0, 1.70, 0)))
    spec = U(.006, *[ring((s * .034, 1.668, .110), .0275, .0062, (s * .30, .06, 1), 1.0) for s in (1, -1)], box((0, 1.655, .1255), (.0095, .036, .0045), .003, rx=-6)) | box((0, 1.697, .117), (.052, .010, .006), .004)
    H.add(spec, 'steel.metal', 90, lambda P, N, t: steel(P, t, .56, 1., .25), h=.0040, uv=('flat', 'z'), res=.6)
    hp = [(.088, 1.742, -.004), (.128, 1.746, -.004), (.166, 1.768, .000), (.190, 1.812, .010), (.194, 1.862, .026), (.184, 1.900, .040)]; hr = [.0250, .0240, .0205, .0160, .0095, .0025]; k = chain(hp, hr, .012)
    def ph(P, N, t): u = seg_along(P, hp); c = bonecol(P, t) * mix(grey(1.0)[None], V(.42, .32, .25)[None], step(.55, 1.0, u)); return c * (1 - .28 * (np.sin(u * 95 + 2 * noise(P, 60)) > .55) * step(.75, .3, u))[:, None]
    H.add(k, 'bone', 84, ph, h=.0055, sym=True, uv=('flat', 'z'), relief=lambda P: .002 * np.sin(seg_along(P, hp) * 95), res=.8)
    H.add(cyl((.085, 1.7415, -.004), (.112, 1.7445, -.004), .0315, .0290), 'steel.metal', 32, lambda P, N, t: steel(P, t, .95) * V(1, .82, .52), h=.0045, uv=('flat', 'z'), res=.5); H.done()
def seg_along(P, pts):
    """0..1 along a chain of points"""
    pts = [V(*p) for p in pts]; L = [0.]; best = np.full(len(P), 9.); u = np.zeros(len(P)); Q = np.stack([np.abs(P[:, 0]), P[:, 1], P[:, 2]], 1)
    for a, b in zip(pts, pts[1:]): L.append(L[-1] + np.linalg.norm(b - a))
    for i, (a, b) in enumerate(zip(pts, pts[1:])): ab = b - a; t = np.clip((Q - a) @ ab / (ab @ ab), 0, 1); d = np.linalg.norm(Q - a - t[:, None] * ab, axis=1); m = d < best; best[m] = d[m]; u[m] = (L[i] + t[m] * (L[i + 1] - L[i])) / L[-1]
    return u
def bonecol(P, t): n = fbm(P, 26, 3); return V(.93, .87, .74) * (.78 + .30 * n)[:, None] * (1 + .2 * t.edge - .3 * t.cave)[:, None]

def crown():
    H = Helm('crown'); an = lambda P: np.arctan2(P[:, 0], P[:, 2] + .006); tip = lambda P: 1.775 + .040 * np.abs(((an(P) / (2 * np.pi) * 8 + .5) % 1) - .5) * -2 + .040
    o = real(loft([(1.722, 0, -.006, .1075, .118, .118), (1.76, 0, -.006, .110, .121, .121), (1.83, 0, -.006, .120, .132, .132)], 2.05, .003)); w = D(.0015, o, F(lambda P: o(np.stack([P[:, 0], np.clip(P[:, 1], 1.735, 1.815), P[:, 2]], 1)) + .0075)) & F(lambda P: (Y(P) - tip(P)) * .75)
    def jewel(P): return around(1.7440, .118, 8)(P)
    def rel(P): return .0035 * (step(1.7300, 1.7285, Y(P)) + band(Y(P), 1.7590, 1.7640, .001)) + studs(P, jewel(P), .0085, .005)
    def paint(P, N, t):
        c = V(1., .86, .56) * (.92 + .12 * fbm(P, 40, 2))[:, None]; c = c * (1 - .45 * (line(Y(P) - 1.7315, .0025) + line(Y(P) - 1.7575, .0025) + line(jewel(P) - .0100, .0022)))[:, None]; k = np.floor((an(P) / (2 * np.pi) * 8) % 2); g = np.where(k[:, None] > .5, V(.80, .10, .10), V(.12, .30, .75)); q = 1 - step(.0074, .0084, jewel(P)); sh = line(np.hypot(jewel(P), 0 * k) - .003, .0022)
        return mix(c, g * (.75 + .9 * step(1.744, 1.750, Y(P)))[:, None], q)
    H.add(w, 'gold', 240, paint, relief=rel, outer=o, h=.0042, dense=lambda P: np.where(o(P) < -.0045, .4, 1.)); pearls = [ell((math.sin(a) * .1205, 1.8175, -.006 + math.cos(a) * .1325), .0072) for a in np.arange(8) * np.pi / 4]
    H.add(U(0, *[p for p in pearls]), 'gold', 96, lambda P, N, t: V(1., .90, .66), h=.0036, res=.35)
    H.add(U(.01, ell((0, 1.752, -.006), (.099, .056, .109))) & above(1.733), 'cloth.cloth', 60, lambda P, N, t: cloth(P, t, .82), relief=lambda P: .004 * np.cos(an(P) * 8), res=.5, over=None); H.done()

def cowl(hem, top=1., open_=(.058, .078), point=0.):
    """a hood of cloth round head and neck, open in front"""
    f = U(.03, loft([(hem, 0, -.006, .185, .125, .135), (hem + .035, 0, -.006, .158, .116, .124), (1.50, 0, -.008, .096, .092, .102), (1.56, 0, -.006, .098, .100, .106), (1.66, 0, -.004, .112, .126, .124), (1.73, 0, -.006, .106, .118, .120), (1.785, 0, -.012, .082, .090, .098), (1.818, 0, -.020, .044, .046, .060), (1.830, 0, -.026, .012, .012, .016)], 2.1, .008, wob=lambda a, y: 1 + .035 * np.cos(a * 9) * step(1.50, hem, y)))
    return f, U(.02, ell((0, 1.668, .16), (open_[0], open_[1], .105)), ell((0, 1.60, .15), (open_[0] * .72, .055, .095)))
def hoodfolds(P): return folds(P, (0, 1, .45), 48, .006, .8, 9, 1.4) * step(1.46, 1.52, Y(P)) + folds(P, (1, .1, 0), 60, .006, .5, 9, 1.4) * step(1.50, 1.44, Y(P))
def hood():
    H = Helm('hood', (256, 128)); f, face = cowl(1.405, open_=(.066, .092)); peak = cap((0, 1.775, .070), (0, 1.752, .128), .030, .012); f = U(.03, f, peak, cap((0, 1.79, -.05), (0, 1.765, -.135), .040, .010))
    def paint(P, N, t): c = cloth(P, t, .80, None, 2.); e = face(P); c = mix(c, c * .62, line(e - .013, .0022) * (P[:, 2] > .0)); c = mix(c, c * 1.15, step(.011, .009, e) * (P[:, 2] > 0) * .8); y = Y(P) + .006 * np.cos(np.arctan2(P[:, 0], P[:, 2]) * 9); return mix(c, c * .6, line(y - 1.422, .0025)) * (1 - .25 * line(P[:, 0], .0022) * (Y(P) > 1.6))[:, None]
    H.bowl(f, .015, 1.405, 'cloth.cloth', 300, paint, cut=[face], relief=lambda P: hoodfolds(P) + .003 * step(.012, .009, face(P)) * (P[:, 2] > 0), inside=.3, k=.006); H.done()

def jester():
    H = Helm('jester', (256, 128)); f, face = cowl(1.412, open_=(.064, .088)); n = 8; an = lambda P: np.arctan2(P[:, 0], P[:, 2] + .006)
    zig = F(lambda P: (Y(P) - 1.425 - .034 * np.abs(((an(P) / (2 * np.pi) * n) % 1) - .5) * 2) * .8); H.p.name = 'helm/jester'
    horns = [[(s * .050, 1.780, .010), (s * .120, 1.850, .012), (s * .195, 1.835, .020), (s * .232, 1.752, .032)] for s in (1, -1)] + [[(0, 1.785, -.060), (0, 1.850, -.125), (0, 1.825, -.200), (0, 1.745, -.240)]]
    f = U(.030, f, chain(horns[0], [.056, .046, .033, .011], .03).both(), chain(horns[2], [.060, .048, .034, .011], .03)); lim = F(lambda P: 1.44 - Y(P))
    def paint(P, N, t):
        c = cloth(P, t, .86); e = face(P); fr = P[:, 2] > 0; c = mix(c, c * .6, line(e - .013, .0022) * fr); c = c * (1 - .45 * line(P[:, 0], .0028))[:, None]; dia = (np.abs(((an(P) * 6 / np.pi) % 2) - 1) + np.abs(((Y(P) / .045) % 2) - 1)) < .72
        c = mix(c, c * .55, dia * step(1.52, 1.50, Y(P)) * .8); return mix(c, c * .5, line(np.linalg.norm(np.stack([np.minimum(np.abs(P[:, 0]) - .095, 9), P[:, 2] - .012], 1) * V(1, 0), axis=1), .0025) * (Y(P) > 1.76) * .6)
    H.bowl(f, .017, 1.36, ('hjester_cloth.cloth', 'hjester_cloth.trim'), 400, paint, cut=[face, zig], relief=lambda P: folds(P, (0, 1, .3), 55, .005, .7, 9, 1.4), inside=.22, k=.004)
    bells = [ell(h[-1], .0165) for h in horns]; b2 = [ell((math.sin(a) * .178, 1.420, -.006 + math.cos(a) * (.125 if math.cos(a) > 0 else .132)), .0095) for a in (np.arange(n) + .5) * 2 * np.pi / n]
    def pb(P, N, t): return V(1., .85, .52) * (1 - .75 * band(Y(P), 1.7625, 1.7675, .001))[:, None]
    H.add(U(0, *bells), 'gold', 66, pb, h=.0045, res=.5, sym=False); H.add(U(0, *b2), 'gold', 80, lambda P, N, t: grey(1.) * V(1., .85, .52), h=.0042, res=.3, sym=False); H.done()

def executioner():
    H = Helm('exec', (256, 128)); H.p.name = 'helm/executioner'
    f = U(.02, loft([(1.392, 0, .004, .200, .140, .140), (1.425, 0, .002, .176, .130, .130), (1.495, 0, .000, .104, .108, .104), (1.56, 0, .004, .104, .126, .108), (1.66, 0, .002, .112, .134, .122), (1.73, 0, -.004, .106, .120, .118), (1.785, 0, -.010, .084, .092, .098), (1.825, 0, -.018, .052, .054, .062), (1.852, 0, -.026, .018, .018, .020)], 2.1, .008, wob=lambda a, y: 1 + .04 * np.cos(a * 7) * step(1.50, 1.40, y)))
    eye = pair(ell((.036, 1.670, .13), (.0195, .0115, .08), rz=-10), 0); rag = F(lambda P: (Y(P) - 1.402 - .016 * np.abs(np.sin(np.arctan2(P[:, 0], P[:, 2]) * 11) + .4 * np.sin(np.arctan2(P[:, 0], P[:, 2]) * 23))) * .7); sx = lambda P: P[:, 0] - .004 * np.sin(Y(P) * 90)
    def rel(P): return hoodfolds(P) * .8 + .003 * step(.008, .005, eye(P)) * (P[:, 2] > 0) - .003 * line(sx(P), .0025) * (Y(P) > 1.69)
    def paint(P, N, t):
        c = leather(P, t, V(.255, .215, .205), .7); e = eye(P); fr = P[:, 2] > 0; c = mix(c, c * 1.5 + .03, step(.0085, .0065, e) * fr * .7); c = mix(c, V(.62, .50, .36), stitch(P, e - .011, .0016, .010, X(P) + Y(P)) * fr * .8)
        c = mix(c, V(.62, .50, .36), (np.abs(sx(P)) < .009) * (np.sin(Y(P) * 420) > .45) * ((Y(P) > 1.70) | (Y(P) < 1.585) * (Y(P) > 1.47)) * fr * .9); c = mix(c, c * .45, line(sx(P), .0016) * ((Y(P) > 1.70) | (Y(P) < 1.59)) * fr); return mix(c, V(.30, .05, .04), step(.60, .72, fbm(P + 1.7, 18)) * step(1.50, 1.42, Y(P)) * .7)
    H.bowl(f, .010, 1.36, 'leather', 330, paint, cut=[eye & F(lambda P: .02 - P[:, 2]), rag], relief=rel, inside=.3, k=.004, fine=lambda P: 1 + 2 * step(.02, .008, np.abs(eye(P))) * (P[:, 2] > .05)); H.done()

def leaf(c, d, up, L, w, h=.006):
    """a pointed leaf with a ridge, closed: 8 corners' worth of paper"""
    c, d, up = V(*c), V(*d), V(*up); d /= np.linalg.norm(d); s = np.cross(d, up); s /= np.linalg.norm(s); up = np.cross(s, d); P = [c - d * L * .5, c + s * w, c + d * L * .55 + up * h * .8, c - s * w, c + up * h + d * L * .05, c - up * h * .5]
    return np.array(P), np.array([(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4), (1, 0, 5), (2, 1, 5), (3, 2, 5), (0, 3, 5)])
def laurel():
    S = Set('hlaurel'); p = S.part('helm/laurel'); Pp = []; Tt = []; Cc = []; n = 0
    for k in range(13):                              # two twigs from the back to the brow
        for s in (1, -1):
            for o in (0, 1):
                a = math.radians(172 - k * 12.6 - o * 5); y = 1.722 + .022 * (1 - math.cos(math.radians(k * 12.6))) ; R = V(math.sin(a) * (.1065 + .004 * o), 0, math.cos(a) * (.119 + .004 * o) * (1 if math.cos(a) > 0 else .99)); c = V(R[0], y + (.011 if o else -.009), R[2] - .006); out = R / np.linalg.norm(R); tan = V(-math.cos(a), 0, math.sin(a)); d = tan * 1.0 + V(0, .55 if o else -.40, 0) + out * .25
                P, T = leaf(c, d, out, .040 - .010 * (k / 12) ** 3, .0092); P = P * V(s, 1, 1); T = T[:, ::-1] if s > 0 else T; g = .80 + .2 * ((k * 7 + o * 3) % 5) / 4; col = np.array([.62, .95, 1.1, .95, 1.12, .55]) * g; Pp.append(P); Tt.append(T + n); Cc.append(np.clip(col[:, None] * V(1., .86, .52), 0, 1)); n += 6
    P = np.concatenate(Pp); T = np.concatenate(Tt); C = np.concatenate(Cc); X_ = P[T]; fn = np.cross(X_[:, 1] - X_[:, 0], X_[:, 2] - X_[:, 0]); cen = np.concatenate([np.repeat(q.mean(0)[None], 8, 0) for q in Pp]); inv = (fn * (X_.mean(1) - cen)).sum(1) < 0; T[inv] = T[inv][:, ::-1]
    p.solid(P, T, (P[T][..., [0, 1]] * 6) % 1.0, 'gold', None, C[T]); twig = ring((0, 1.722, -.006), .1125, .0045, (0, 1, 0), 1., 1.)
    tw = F(lambda P: ring((0, 0, -.006), 1., .0045, (0, 1, 0))(np.stack([P[:, 0] / .105 * 1., np.zeros(len(P)), (P[:, 2] + .006) / .117 - .006], 1)) * 0 + np.hypot((np.hypot(P[:, 0] / .105, (P[:, 2] + .006) / .117) - 1) * .11, Y(P) - 1.722 - .022 * (1 + np.cos(np.arctan2(np.abs(P[:, 0]), P[:, 2] + .006)))) - .0042)
    p.shell(tw, 'gold', 72, None, lambda P, N, t: V(.80, .62, .34), h=.0040, tile=.1, sym=True); S.finish()

def pumpkin():
    H = Helm('pumpkin', (256, 128)); an = lambda P: np.arctan2(P[:, 0], P[:, 2]); rib = lambda P: np.abs(np.sin(an(P) * 5.5 + np.pi / 2))
    base = ell((0, 1.655, .004), (.152, .132, .150)); f = D(.03, F(lambda P: base(P) + .012 * (1 - rib(P) ** .6)), ell((0, 1.800, .0), (.040, .030, .040)))
    face = F(lambda P: np.maximum(np.maximum(np.abs(Y(P) - 1.672 - .010 * np.cos(P[:, 0] * 70)) - .011, np.abs(P[:, 0]) - .078), .02 - P[:, 2]) * .8)      # one slit to look through, no face
    inside = f.grow(-.013)
    def paint(P, N, t):
        c = V(.93, .47, .11) * (.80 + .26 * fbm(P * V(2, .5, 2), 20, 3))[:, None]; c = c * (.62 + .42 * rib(P) ** .5)[:, None]; c = mix(c, V(.45, .52, .16), step(1.755, 1.79, Y(P)) * .6); e = face(P); d = step(.0005, -.002, e); w = step(-.002, -.010, f(P)); c = mix(c, V(1., .74, .26), np.maximum(line(e - .001, .0025) * .85, d * (1 - .2 * w))); return c
    H.add(D(.002, f, face & f.grow(-.0) - inside), 'leather', 400, paint, relief=lambda P: .004 * fbm(P * V(2, .5, 2), 30, 2), dense=lambda P: 1 + 1.6 * step(.012, .003, np.abs(face(P))) * (P[:, 2] > .05), h=.0052, over=scalp, gap=.004, res=1.)
    glow = face.grow(.002) & f.grow(-.0105) & F(lambda P: -(f(P) + .017)); H.add(glow, 'ember', 60, lambda P, N, t: mix(V(1., .42, .06)[None], V(1., .82, .34)[None], step(1.56, 1.66, Y(P)) * step(.075, .0, X(P))), tile=1., ao=0, edge=0, h=.0045)
    stem = chain([(0, 1.765, 0), (.004, 1.800, -.004), (.020, 1.828, -.010), (.038, 1.836, -.012)], [.022, .014, .011, .012], .008); H.add(stem, 'leather', 40, lambda P, N, t: V(.42, .46, .20) * (.75 + .4 * np.abs(np.sin(an(P) * 5)))[:, None], sym=False, res=.6, h=.005)
    H.done()

def bucket():
    H = Helm('bucket', (256, 128)); an = lambda P: np.arctan2(P[:, 0], P[:, 2]); f = loft([(1.500, 0, 0, .143, .146, .143), (1.835, 0, 0, .112, .115, .112)], 2.0, .006); rec = loft([(1.822, 0, 0, .100, .103, .100), (1.90, 0, 0, .100, .103, .100)], 2.0, .003); n = 14; lip = loft([(1.835, 0, 0, .112, .115, .112), (1.842, 0, 0, .112, .115, .112)], 2.0, .003); f = U(.001, f, lip)
    e1 = pair(ell((.043, 1.672, .13), (.0175, .0165, .08)), 0); st = lambda P: np.abs(((an(P) / (2 * np.pi) * n) % 1) - .5) * 2; hoop = lambda P: np.maximum(band(Y(P), 1.530, 1.556, .0015), band(Y(P), 1.775, 1.799, .0015)); crack = lambda P: np.abs(P[:, 0] + .085 - .012 * np.sin(Y(P) * 60) * (Y(P) - 1.5)) * (P[:, 2] > 0) + 9 * (P[:, 2] <= 0)
    def rel(P): return -.004 * step(.90, 1.0, st(P)) * (1 - hoop(P)) + .005 * hoop(P)
    def paint(P, N, t):
        k = np.floor(an(P) / (2 * np.pi) * n + .5); hue = .80 + .34 * noise(np.stack([k, k * 0, k * 0], 1), 7.3); g = fbm(P * V(5, .35, 5), 30, 3); c = V(.60, .415, .255) * (hue * (.72 + .5 * g))[:, None]; c = c * (1 - .65 * step(.88, .99, st(P)))[:, None]; c = mix(c, c * 1.3, step(.80, .87, st(P)) * (1 - step(.87, .90, st(P))) * .5); h = hoop(P); c = c * (1 - .4 * np.maximum(line(Y(P) - 1.527, .003), line(Y(P) - 1.772, .003)))[:, None]
        w = steel(P, t, .56, 1., .5); c = mix(c, w, h); e = e1(P); fr = P[:, 2] > 0; c = mix(c, c * .55, line(e - .003, .003) * fr); c = mix(c, V(.78, .60, .40), line(e - .0065, .002) * fr * .5); return c * (1 - .7 * line(crack(P), .0016) * band(Y(P), 1.56, 1.66, .01))[:, None]
    H.bowl(f - rec, .010, 1.500, 'leather', 290, paint, cut=[e1 & F(lambda P: .02 - P[:, 2])], relief=rel, inside=.25, k=.002, fine=lambda P: 1 + 2. * step(.02, .006, np.abs(e1(P))) * (P[:, 2] > .05), over=None)
    hd = [(.146, 1.530, 0), (.140, 1.485, .035), (.108, 1.430, .085), (.055, 1.400, .118), (0, 1.392, .128)]; H.add(chain(hd, [.0055] * 5, .004), 'steel.metal', 60, lambda P, N, t: steel(P, t, .60, 1., .3), h=.0042, uv=('flat', 'z'), res=.4)
    H.add(cyl((.132, 1.532, 0), (.151, 1.532, 0), .0135), 'steel.metal', 24, lambda P, N, t: steel(P, t, .66, 1., .3), h=.0042, uv=('flat', 'x'), res=.4); H.done()

def turnip():
    """the golden turnip: the hat for whoever found all seven, and the fruit itself (fruit/goldturnip, its middle at 0)"""
    H = Helm('turnip', (256, 128)); an = lambda P: np.arctan2(P[:, 0], P[:, 2])
    def gold(P, N, y0):
        c = V(1., .80, .36) * (.80 + .24 * fbm(P * V(1, 4, 1), 22, 3))[:, None]; g = np.abs(np.sin((Y(P) - y0) * 95 + 1.2 * np.sin(an(P) * 3))) ** 8; c = c * (1 - .28 * g)[:, None]; return mix(c, V(.82, .42, .20), step(y0 + .055, y0 + .115, Y(P)) * .55)
    def leaves(part, y, k):
        for i, (a, l, w) in enumerate([(.3, .115, .020), (1.7, .095, .018), (3.0, .120, .021), (4.2, .100, .018), (5.4, .110, .019)]):
            d = V(np.sin(a), 0, np.cos(a)); q = [V(0, y, 0) + d * .012 * k, V(0, y + .045 * k, 0) + d * .024 * k, V(0, y + l * .82 * k, 0) + d * .058 * k, V(0, y + l * .86 * k, 0) + d * .098 * k]
            part.shell(real(chain([tuple(x) for x in q], [.007 * k, .008 * k, w * k, .005 * k], .006 * k)), 'hturnip_leather', 26, ('cyl', (0, 0, 0), (0, 1, 0)), lambda P, N, t: V(.34, .56, .20) * (.7 + .5 * fbm(P, 40, 2))[:, None], sym=False, res=.6, h=.0055 * k)
    base = ell((0, 1.662, .004), (.156, .126, .152)); f = D(.05, base, ell((0, 1.775, 0), (.050, .024, .050)))
    face = F(lambda P: np.maximum(np.maximum(np.abs(Y(P) - 1.672) - .011, np.abs(P[:, 0]) - .078), .02 - P[:, 2]) * .8)      # one slit to look through
    inside = f.grow(-.013); H.add(D(.002, f, face & f.grow(-.0) - inside), 'gold', 380, lambda P, N, t: mix(gold(P, N, 1.662), V(.10, .06, .03), step(.0005, -.002, face(P))), dense=lambda P: 1 + 1.6 * step(.012, .003, np.abs(face(P))) * (P[:, 2] > .05), h=.0052, over=scalp, gap=.004, res=1.)
    leaves(H.p, 1.780, 1.)
    q = H.S.part('fruit/goldturnip'); g = D(.03, ell((0, .012, 0), (.120, .092, .120)), chain([(0, -.050, 0), (.004, -.105, .003), (.014, -.150, .008)], [.045, .018, .005], .01)); q.shell(real(g), 'hturnip_gold', 220, ('cyl', (0, 0, 0), (0, 1, 0)), lambda P, N, t: gold(P, N, 0), sym=False, h=.0055)
    leaves(q, .092, .8); H.done()

ALL = 'greathelm bascinet nasal kettle barbute sallet horned crown jester hood executioner laurel pumpkin bucket turnip'.split()
if __name__ == '__main__':
    ll.reset()
    for x in sys.argv[1:] or [a for a in ALL if a in globals()]: globals()[x]()
