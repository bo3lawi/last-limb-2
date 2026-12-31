"""head/0..7, head/skull, head/brute, head/ghoul and the picture of the eyes."""
from chars_anat import *
from types import SimpleNamespace as NS
BASE = dict(jaw=1., chin=0., long=0., cheek=0., bone=1., brow=1., nose=1., nlen=0., bridge=0., nw=1., bend=0., hump=0., eye=1., open=1., ex=.0330, tilt=0., mouth=1., lips=1., ear=1., neck=1., fat=0., hollow=0., lid=.5, frown=0., soft=0.)
FACES = {
    '0': dict(jaw=1.0, eye=1.04, open=.80, nose=.92, brow=.95, lips=1.0, frown=.35),
    '1': dict(jaw=.94, long=.004, cheek=-.4, bone=1.15, nose=1.12, nlen=.007, nw=1.05, hump=.004, eye=.93, open=.66, ear=1.28, lips=.6, hollow=.6, neck=.90, brow=1.2, frown=.3),
    '2': dict(jaw=1.08, chin=.004, nose=1.15, nw=1.25, bend=.011, hump=.006, brow=1.35, eye=.95, open=.62, neck=1.12, ear=1.05, frown=.6, mouth=1.08, lips=.8),
    '3': dict(jaw=1.18, cheek=1.0, fat=1., nose=1.05, nw=1.25, bone=.6, eye=.90, open=.66, neck=1.28, mouth=.95, ear=1.05, brow=.9, lips=1.1, frown=.2),
    '4': dict(jaw=.88, long=.010, chin=.006, cheek=-1., bone=1.45, hollow=1., nose=1.08, nlen=.006, nw=.85, hump=.003, eye=1.04, open=.80, neck=.86, brow=1.15, lips=.65, frown=.25),
    '5': dict(jaw=.86, chin=-.002, cheek=.25, bone=1.05, soft=1., nose=.76, nw=.80, bridge=-.002, eye=1.18, open=.88, tilt=6, mouth=.88, lips=1.45, neck=.80, brow=.45, ear=.88, frown=.12),
    '6': dict(jaw=.94, chin=.002, cheek=-.1, bone=1.3, soft=.7, nose=.86, nw=.92, bend=-.004, eye=1.12, open=.80, tilt=5, mouth=.95, lips=1.25, neck=.90, brow=.7, ear=.92, frown=.5),
    '7': dict(jaw=1.22, chin=.008, long=.004, bone=1.25, nose=1.35, nw=1.35, brow=1.7, eye=.92, open=.60, neck=1.30, mouth=1.15, ear=1.15, lips=.85, frown=.7)}
def cranium(g=0.): return ell((0, 1.706, -.010), (.0845 + g, .0885 + g, .101 + g))
def par(**k): return NS(**{**BASE, **k})
def shape(q):
    """the whole head without eyes; also returns the places of eyes, mouth and nose"""
    L = q.long; J = q.jaw; ch = 1.546 - L - q.chin; c = q.cheek; ey = 1.672; mx = 1.592 - L * .6; nz = 1.627 - q.nlen
    face = loft([(ch - .004, 0, .040, .026 * J, .044 + q.chin, .05), (ch + .016, 0, .034, .043 * J, .056 + q.chin * .7, .06), (1.592 - L * .5, 0, .020, (.060 + .004 * c) * J, .073, .07), (1.625, 0, .012, (.069 + .003 * c) * (.5 + .5 * J), .080, .08), (1.665, 0, .006, .0765, .0885, .09), (1.71, 0, 0, .079, .093, .09), (1.745, 0, -.003, .072, .083, .085)], 2.35, .012)
    jaw = pair(cap((.066 * J, 1.640, -.004), (.056 * J, 1.588 - L * .6, .012), .017, .019), .01)
    neck = U(.02, loft([(1.435, 0, -.006, .062 * q.neck, .058 * q.neck, .060 * q.neck), (1.50, 0, -.010, .053 * q.neck, .050 * q.neck, .054 * q.neck), (1.60, 0, -.012, .054 * q.neck, .046 * q.neck, .062 * q.neck)], 2.0, .02), pair(cap((.014, 1.462, .046 * q.neck), (.054, 1.612, -.018), .012, .017), .01))
    a = [cranium(), face, jaw, neck]
    if q.fat: a += [ell((0, 1.548, .035), (.062, .030, .056)), ell((0, 1.522, .022), (.074, .028, .060)), pair(ell((.052, 1.602, .050), (.030, .032, .032)), .02)]
    head = U(.018, *a)
    head = U(.016, head, pair(ell((.050, 1.641, .053 + .002 * q.bone), (.0265, .010 + .008 * q.bone, .0215 + .0015 * q.bone), rz=14), .01))
    if q.hollow: head = D(.022, head, pair(ell((.073, 1.606, .062), (.017 * q.hollow, .022, .024)), .01))
    fy = -.006 * q.frown
    head = U(.010, head, pair(chain([(.008, 1.692 + fy, .094), (.034, 1.696, .0895), (.060, 1.690, .069)], [.0085 * q.brow, .0095 * q.brow, .0075 * q.brow], .01), .008))
    b = q.bend; n = q.nose; tip = (b * .7, nz + .004, .108 + .010 * n)
    nose = U(.008, chain([(0, 1.688, .0885 + q.bridge), (b, 1.660, .098 + q.bridge + q.hump), tip], [.0085, .0085 * (n + q.nw) / 2, .0115 * n], .008), pair(ell((.0115 * q.nw * n, nz - .001, .099), (.0085 * q.nw, .0080 * n, .0115)), .004).move(b * .6, 0, 0))
    m = q.mouth; lp = q.lips; mz = .0885 + q.chin * .3 + (.006 if q.fat else 0)
    lips = U(.005, ell((0, mx + .0058, mz + .001), (.0215 * m, .0048 * (.6 + .4 * lp), .0085)), ell((0, mx - .0062, mz - .001), (.0185 * m, .0055 * (.5 + .5 * lp), .0085)))
    head = U(.012, head, ell((0, ch + .012, .080 + q.chin * 1.3 - q.soft * .003), (.017 * J, .012, .012)))
    e = q.ear; ear = D(.004, ell((.087, 1.655, -.012), (.0075, .029 * e, .018 * e), ry=-22, rx=-8), ell((.096, 1.658, -.006), (.008, .018 * e, .010 * e), ry=-22)); head = U(.006, head, pair(ear, 0))
    return head, NS(ey=ey, ex=q.ex, mx=mx, mz=mz, nz=nz, tip=tip, ch=ch)
MOODS = dict(calm=(0, 0), angry=(-.0110, .0060), scared=(.0110, -.0060), hurt=(.0060, -.0110))        # how far the inner and the outer end of a brow move
def brows(p, q, a, mood='calm', mat='hair.hair', col=.62, H=None, at=(0, 0, 0), k=1.):
    w = (1.15 if q.soft > .5 else 1.5) * (.65 + .35 * q.brow); fy = -.009 * q.frown + (.003 if q.soft else 0)
    line_ = [(.0105, 1.6925 + fy), (.0225, 1.6975 + fy * .5), (.0400, 1.7010 + .001 * q.soft), (.0610, 1.6910 - fy * .1)]; pts = []
    tilt = MOODS[mood]; line_ = [(x, y + tilt[0] + (tilt[1] - tilt[0]) * (x - .0105) / .0505) for x, y in line_]
    for x, y in line_:                                # laid on the skin
        z = np.linspace(.12, .04, 81); d = H(np.stack([np.full(81, x), np.full(81, y), z], 1).astype(F4)); pts.append((x, y, float(z[np.argmax(d < 0)]) + .0005))
    f = chain(pts, [.0046 * w, .0056 * w, .0052 * w, .0026 * w], .004)
    p.shell(f.size(k, at) if k != 1 else f, mat, 32, ('flat', 'z'), lambda P, N, t: grey(col) * (.8 + .4 * noise(P * V(1, .3, 1), 300))[:, None], sym=True, h=.0024, tile=.03, ao=.3)
def moods(name, q, a, **k):
    """brow/<head>_<mood>: the brows alone, the game changes them (dress.cpp)"""
    S = Set('brow' + name)
    for m in MOODS: brows(S.part('brow/%s_%s' % (name, m)), q, a, m, **k)
    S.finish()
def human(n):
    q = par(**FACES[n]); H, a = shape(q); S = Set('head' + n, (128, 128)); p = S.part('head/' + n); woman = n in '56'
    def rel(P):
        r = np.zeros(len(P)); x = np.abs(P[:, 0]); y = P[:, 1]
        if n in '1': r = r - .0035 * (line(y - 1.722 - .003 * np.cos(x * 60), .0022) + line(y - 1.735 - .003 * np.cos(x * 50), .0022) + line(y - 1.747, .002)) * step(.055, .035, x) * (P[:, 2] > .03)
        if n in '1247': r = r - 0 - .003 * line(seg(np.stack([x, y, P[:, 2]], 1), (.006, 1.690, .10), (.0075, 1.708, .097)), .0022)
        if n == '3': r = r - .004 * line(y - 1.548 - x * .5, .004) * (P[:, 2] > 0)
        if n == '2': r = r + .003 * line(seg(P, (-.050, 1.712, .080), (-.026, 1.682, .094)), .0026)
        if n == '6': r = r + .003 * line(seg(P, (.022, 1.725, .090), (.040, 1.640, .085)) , .0024) + .003 * line(seg(P, (.040, 1.640, .085), (.052, 1.605, .062)), .0022)
        return r
    def paint(P, N, t):
        x = np.abs(P[:, 0]); y = P[:, 1]; z = P[:, 2]; Q = np.stack([x, y, z], 1); fr = step(.02, .05, z); red = .45 * line(np.linalg.norm((Q - V(.050, 1.628, .070)) * V(1, 1.2, 1), axis=1), .020) + .5 * (x > .084) * step(1.70, 1.68, y)
        c = flesh(P, t, .93, np.clip(red * (1.35 if n in '37' else .8), 0, 1))
        so = np.linalg.norm((Q - V(a.ex, a.ey + .001, .092)) * V(1 / 1.55, 1, .4), axis=1); dk = {'4': .75, '1': .55, '2': .5, '5': .55, '6': .60}.get(n, .42)
        rim = np.abs(so - .0118 * q.eye) ; up = step(a.ey - .003, a.ey + .004, y)
        lp = 0 * y
        st = {'0': .10, '1': .22, '2': .45, '3': .25, '4': .32, '7': .5}.get(n, 0)
        if st:
            m = step(1.632, 1.612, y + x * -.25) * step(1.515, 1.545, y) * step(-.03, .01, z) * (1 - lp); c = c * (1 - st * (m * (.75 + .5 * noise(P, 420)))[:, None] * V(.72, .60, .50))
        front = step(.0, .03, z)
        if n == '7': e = band(y + x * .10 + .0015 * np.sin(P[:, 0] * 420), 1.648, 1.672, .0012) * front; c = mix(c, V(.60, .07, .05), e * (.80 + .2 * noise(P, 260)))
        if n == '5': e = (line(x - .034, .0042) + line(x - .049, .0032)) * band(y, 1.612 + (x - .034) * .6, 1.672, .0015) * front; c = mix(c, V(.10, .30, .42), np.clip(e, 0, 1) * .9)
        if n == '1': e = line(P[:, 0] + .030 - (y - 1.65) * .5, .0125) * band(y, 1.60, 1.70, .002) * front; c = mix(c, V(.86, .84, .78), e * .75)
        if n in '26': s = rel(P); c = mix(c, V(1.0, .66, .62), np.clip(s / .003, 0, 1) * .75)
        sc = step(1.728, 1.748, y + step(.03, -.06, z) * .13 + step(.055, .080, x) * .02 * (z > 0)); c = c * (1 - .10 * sc)[:, None]; return c
    p.shell(H, 'head%s.skin' % n, 390, ('face', .30, .012, 1.52, .42), paint, rel, h=.0042, dense=lambda P: .12 + 2. * step(.03, .075, P[:, 2]) * step(1.53, 1.56, P[:, 1]) * step(1.735, 1.70, P[:, 1]), sharp=55, light=.9, ao=.85)
    S.finish(); moods(n, q, a, H=H)
if __name__ == '__main__':
    ll.reset(); w = sys.argv[1:] or list(FACES)
    for n in w: human(n)
