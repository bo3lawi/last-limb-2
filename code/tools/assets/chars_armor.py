"""armor/<set>/<bone>: worn over body/man. Solids that are closed at the ends (painted dark there, so that a piece on the ground looks hollow).
plate dark gold share their shapes; leather mail gambeson rags gladiator are in chars_armor2.py."""
from chars_helm import *
def limb(): return U(.02, uarm().grow(.006), ell((.227, 1.398, 0), (.072, .075, .079)))
def below_():
    """the clothes of the man, what armour has to cover"""
    sk = loft([(.765, 0, -.002, .211, .186, .193), (.83, 0, -.002, .197, .162, .170), (.92, 0, -.001, .177, .132, .140), (.99, 0, 0, .156, .113, .113), (1.03, 0, 0, .150, .105, .103)], 2.2, .008); belt = loft([(1.0, 0, 0, .165, .119, .118), (1.048, 0, 0, .161, .116, .114)], 2.3, .007)
    top = loft([(.322, .102, -.003, .066, .060, .074), (.345, .102, -.003, .070, .063, .078), (.376, .102, -.003, .068, .062, .076)], 2.15, .008); gl = loft([(.868, .241, .003, .036, .041, .039), (.90, .240, .003, .042, .047, .045), (.945, .240, .002, .050, .054, .053)], 2.1, .005)
    return dict(chest=torso(), pelvis=sk | belt, uarm=limb(), farm=farm() | gl, hand=fist(), thigh=thigh().grow(.005), shin=shin().grow(.007) | foot(.002) | top)
B = below_(); _M = {}
POUCH = lambda c: ~((c[:, 0] > .115) & (c[:, 1] > .915) & (c[:, 1] < 1.0) & (c[:, 2] > .025))      # it may stick out
def real_below(bone):
    """the finished triangles of the man (if they are there), else the shapes"""
    if bone not in _M:
        n = 'body/man/' + bone + ('' if bone in ('chest', 'pelvis') else '_l'); _M[bone] = meshfield(n, POUCH if bone == 'pelvis' else None) if os.path.exists(os.path.join(ll.OUT, n + '.mesh')) else B[bone]
        if bone == 'pelvis': _M[bone] = _M[bone] | _M[bone].mirror()
    return _M[bone]
class Suit:
    def __init__(s, name, size=(256, 256)): s.name = name; s.S = Set('a' + name, size); s.k = 'a%s_' % name
    def part(s, bone, side='both'):
        n = 'armor/%s/%s' % (s.name, bone)
        s.p = s.S.part(n) if bone in ('chest', 'pelvis') else s.S.part(n + '_l' if side != 'r' else None, n + '_r' if side != 'l' else None); s.sym = bone in ('chest', 'pelvis'); s.bone = bone; s.ax = dict(uarm=((.226, 0, 0), (.234, 1, 0), 110), farm=((.24, 0, .002), (.237, 1, .002), 110), thigh=((.1, 0, 0), (.097, 1, 0), 240), shin=((.1, 0, 0), (.1, 1, 0), 240)).get(bone, ((0, 0, 0), (0, 1, 0))); return s
    def add(s, f, mat, tris, paint, **kw):
        """over=... is the man's clothes by default; ends: heights where the piece is closed by a flat dark lid"""
        kw.setdefault('sym', s.sym); kw.setdefault('h', .006); kw.setdefault('over', real_below(s.bone)); kw.setdefault('gap', .004); kw.setdefault('uv', ('top', 'cyl', *s.ax) if s.bone == 'chest' else ('cyl', *s.ax)); lid = kw.pop('lid', True)
        def pt(P, N, t):
            c = paint(P, N, t)
            return c * (1 - .80 * step(.80, .95, np.abs(N[:, 1])) * (lid if np.isscalar(lid) else lid(P)))[:, None] if lid is not False else c
        return s.p.shell(f, mat if kw.get('tile') else s.k + mat, tris, kw.pop('uv'), pt, **kw)
    def spike(s, c, d, L, r, mat="darksteel", col=(.55, .56, .62), n=4):
        """a cone, its foot a little inside"""
        c, d = V(*c), V(*d); d /= np.linalg.norm(d); a = np.cross(d, V(.3, .5, .8)); a /= np.linalg.norm(a); b = np.cross(d, a); g = np.arange(n) * 2 * np.pi / n; R = np.cos(g)[:, None] * a + np.sin(g)[:, None] * b; P = np.concatenate([c - d * .004 + R * r, [c + d * L]]); T = [(i, (i + 1) % n, n) for i in range(n)] + [(0, i + 1, i) for i in range(1, n - 1)]; T = np.array(T); X_ = P[T]; fn = np.cross(X_[:, 1] - X_[:, 0], X_[:, 2] - X_[:, 0]); inv = (fn * (X_.mean(1) - (c + d * L * .25))).sum(1) < 0; T[inv] = T[inv][:, ::-1]
        N = np.concatenate([R + d * (r / L), [d]]).astype(F4); NN = N[T]; e = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); e /= np.linalg.norm(e, axis=1, keepdims=True); NN[:n] = NN[:n] * .5 + e[:n, None] * .5; NN[n:] = -d; NN /= np.linalg.norm(NN, axis=2, keepdims=True); k = np.concatenate([np.full(n, .55), [1.35]]); s.p.solid(P, T, (P[T][..., [0, 1]] * 8) % 1., mat, NN, np.clip(k[T][..., None] * V(*col), 0, 1))
        if s.sym: P = P * V(-1, 1, 1); T2 = T[:, ::-1]; s.p.solid(P, T2, (P[T2][..., [0, 1]] * 8) % 1., mat, (NN * V(-1, 1, 1))[:, ::-1], np.clip(k[T2][..., None] * V(*col), 0, 1))
    def done(s): s.S.finish()
def lines(d, w=.003, k=.45): return (1 - k * line(d, w))[:, None]
def lame(y0, y1, c, g, tilt=0., f=None):
    """one hoop of a layered plate: the part of shape f between two heights, wider at the lower edge"""
    return F(lambda P: np.maximum.reduce([f(P) - g - .5 * np.clip(y1 - (Y(P) + (P[:, 0] - c) * tilt), 0, .05) * .22, y0 - (Y(P) + (P[:, 0] - c) * tilt), (Y(P) + (P[:, 0] - c) * tilt) - y1]))

NECK = ell((0, 1.500, .014), (.082, .062, .086))
def cuirass(g=0.):
    """a globose breastplate with a waist and a back plate"""
    b = loft([(1.018, 0, 0, .190 + g, .147 + g, .141 + g), (1.045, 0, 0, .181 + g, .138 + g, .132 + g), (1.080, 0, 0, .167 + g, .130 + g, .117 + g), (1.17, 0, .002, .182 + g, .152 + g, .122 + g), (1.27, 0, .004, .204 + g, .160 + g, .138 + g), (1.345, 0, 0, .212 + g, .144 + g, .138 + g), (1.405, 0, -.004, .182 + g, .112 + g, .120 + g), (1.452, 0, -.008, .124 + g, .084 + g, .096 + g)], 2.3, .012, wob=lambda a, y: 1 + .040 * np.exp(-(a / .22) ** 2) * step(1.05, 1.12, y) * step(1.40, 1.32, y))
    return D(.006, U(.022, b, pair(cap((.150, 1.412, -.008), (.050, 1.466, -.020), .054 + g, .060 + g), 0), pair(ell((.100, 1.325, -.078), (.100 + g, .118 + g, .064 + g)), 0)), NECK)
def armhole(P): return np.linalg.norm((P - V(0, 1.385, -.002)) * V(0, 1, .92) + 0, axis=1) * 0 + (np.linalg.norm((np.stack([X(P), Y(P), P[:, 2]], 1) - V(.235, 1.385, 0)) * V(.8, .9, 1), axis=1) - .088)

def plates(style):
    """plate: bright steel with brass edges; dark: black, spiked, blood red; gold: gilded, engraved"""
    pl, dk, go = style == 'plate', style == 'dark', style == 'gold'; S = Suit(style); M = dict(plate='steel.metal', dark='dark', gold='gold')[style]; M2 = dict(plate='steel.metal', dark='dark', gold='steel')[style]
    def base(P, t, v=1.):
        if pl: return steel(P, t, .82 * v, .8)
        if dk: return steel(P, t, .40 * v, 1.2, 0, (1., .98, 1.04)) * (1 + .5 * t.edge)[:, None]
        n = fbm(P, 34, 2); return V(1., .84, .52) * ((.80 + .22 * n) * v * (1 - .25 * t.cave))[:, None]
    def base2(P, t, v=1.): return base(P, t, v) if not go else steel(P, t, .88 * v, .5)
    TR = dict(plate=lambda P, t: steel(P, t, .95) * V(1, .82, .52), dark=lambda P, t: V(.50, .075, .06) * (.8 + .4 * fbm(P, 40, 2))[:, None], gold=lambda P, t: V(1., .92, .72) * (.92 + .1 * fbm(P, 40, 2))[:, None])[style]
    def trim(c, P, t, d, w=.009):
        """an edge strip where d (metres from the edge, inwards) is below w"""
        return mix(c * lines(d - w - .0015, .0024, .5), TR(P, t), step(w, w - .0015, d))
    rt = lambda d, w=.009: .003 * step(w, w - .0015, d)
    def scroll(P, k=1.):                             # engraving of the gilded armour
        a = P[:, 1] * 110; return line(np.sin(a + 3.2 * np.sin(np.abs(P[:, 0]) * 130 + P[:, 2] * 60)) * .5, .16) * k
    # ---- chest
    S.part('chest'); C = cuirass(); wa = lambda P: Y(P) - 1.020; nk = lambda P: NECK(P)
    sunk = lambda P: np.abs(np.hypot(P[:, 0], Y(P) - 1.285) - .036) * (P[:, 2] > 0) + 9 * (P[:, 2] <= 0)
    fl = lambda P: np.abs(X(P) - .040 - (Y(P) - 1.05) * .42) * (P[:, 2] > 0) + 9 * (P[:, 2] <= 0)      # flutes
    rv = lambda P: np.min([np.linalg.norm(np.stack([X(P), Y(P), P[:, 2]], 1) - V(*q), axis=1) for q in ((.080, 1.418, .078), (.105, 1.432, .040), (.183, 1.18, .02), (.183, 1.12, .02), (.120, 1.435, -.08))], axis=0)
    def rc(P):
        r = rt(nk(P)) + rt(wa(P), .012) + rt(armhole(P)) + studs(P, rv(P), .0065) - .003 * line(P[:, 2], .003) * (Y(P) < 1.33)
        if pl: r = r - .003 * line(fl(P), .0035) * band(Y(P), 1.09, 1.335, .02) + .0035 * line(P[:, 0], .005) * (P[:, 2] > 0) * (Y(P) < 1.36)
        if dk: r = r + .006 * line(P[:, 0], .010) * (P[:, 2] > 0) - .004 * line(((Y(P) - 1.08 - X(P) * .75) / .055 % 1 - .5) * .055, .0035) * (Y(P) < 1.29) * (P[:, 2] > 0) * (X(P) < .13)
        if go: q = np.arctan2(P[:, 0], Y(P) - 1.285); R = np.hypot(P[:, 0], Y(P) - 1.285); r = r + (P[:, 2] > 0) * (.004 * step(.026, .022, R) + .004 * band(R, .030, .030 + .034 * (np.abs(((q / (2 * np.pi) * 12) % 1) - .5) * 2) + .004, .003)) + .002 * scroll(P) * step(.045, .02, np.minimum(np.abs(Y(P) - 1.13), 1)) * (R > .07)
        return r
    def pc(P, N, t):
        c = base(P, t); c = c * lines(P[:, 2], .003, .5 * 1) if 0 else c * (1 - .5 * line(P[:, 2], .0028) * (Y(P) < 1.33))[:, None]
        if pl: c = c * (1 - .28 * line(fl(P) - .003, .003) * band(Y(P), 1.09, 1.335, .02))[:, None]
        if dk: c = c * (1 - .5 * line(((Y(P) - 1.08 - X(P) * .75) / .055 % 1 - .5) * .055, .0035) * (Y(P) < 1.29) * (P[:, 2] > 0) * (X(P) < .13))[:, None]
        if go: q = np.arctan2(P[:, 0], Y(P) - 1.285); R = np.hypot(P[:, 0], Y(P) - 1.285); ray = np.maximum(step(.026, .024, R), band(R, .030, .034 + .034 * (np.abs(((q / (2 * np.pi) * 12) % 1) - .5) * 2), .0015)) * (P[:, 2] > 0); c = mix(c, V(1., .95, .80), ray * .9); c = c * (1 - .30 * scroll(P) * step(.045, .02, np.abs(Y(P) - 1.13)) * (R > .07))[:, None]; c = c * (1 - .4 * line(R - .0285, .002) * (P[:, 2] > 0))[:, None]
        c = trim(c, P, t, nk(P)); c = trim(c, P, t, wa(P), .012); c = trim(c, P, t, armhole(P)); return studpaint(c, rv(P), .0065)
    S.add(C, M, 204, pc, relief=rc, lid=lambda P: (Y(P) < 1.03) * 1.); gor = D(.004, loft([(1.440, 0, -.008, .098, .092, .096), (1.468, 0, -.008, .088, .086, .090), (1.505, 0, -.008, .090, .090, .092)], 2.05, .005), loft([(1.490, 0, -.010, .080, .080, .082), (1.56, 0, -.010, .084, .084, .086)], 2.05, .003))
    S.add(gor, M2, 54, lambda P, N, t: trim(base2(P, t, .92), P, t, 1.505 - Y(P), .007) * (1 - .6 * step(.7, .9, np.abs(N[:, 1])) * (Y(P) < 1.497))[:, None], over=None, lid=False, res=.8)
    # ---- hips: three lames over the skirt
    S.part('pelvis'); fk = [(.800, 0, -.002, .224, .198, .202), (.86, 0, -.002, .208, .172, .178), (.93, 0, -.001, .190, .146, .150), (1.00, 0, 0, .176, .130, .128), (1.044, 0, 0, .169, .123, .121)]; an = lambda P: np.arctan2(P[:, 0], P[:, 2])
    dip = lambda P: .030 * np.abs(np.sin(an(P))) - .018 * line(P[:, 0], .035) * (P[:, 2] > 0) if not dk else .036 * np.abs(((an(P) / np.pi * 4) % 1) - .5) * 2
    lj = lambda P: Y(P) - dip(P) * step(1.02, .85, Y(P)); ys = (.812, .868, .922, .976)
    def stepk(P): d = [lj(P) - y for y in ys]; return np.min([np.where(e >= 0, e, 9) for e in d], axis=0)
    fau = D(.003, F(lambda P: loft(fk, 2.2, .006)(P) - .010 * np.clip(1 - stepk(P) / .054, 0, 1)), F(lambda P: (lj(P) - ys[0]) * .9)); rv2 = lambda P: np.hypot(((X(P) * 1. - .035) % .07 - .035) * 1., stepk(P) - .012) * 1.
    S.add(fau, M, 184, lambda P, N, t: trim(base(P, t, .97 if not dk else .60) * (1 - .55 * step(.046, .056, stepk(P)) - .4 * line(stepk(P) - .0005, .002))[:, None], P, t, stepk(P) + 9 * (lj(P) > .87) * (0 if go else 1), .008), relief=lambda P: -.004 * step(.040, .056, stepk(P)), lid=lambda P: (Y(P) < .87) * 1.)
    # ---- shoulder and upper arm
    S.part('uarm'); sh = ell((.232, 1.398, 0), (.094, .092, .100)); up_ = lambda P: Y(P) + (P[:, 0] - .23) * .55; ln = [(1.352, 1.60, .000), (1.318, 1.362, -.004), (1.284, 1.328, -.010)]; can = loft([(1.150, .2345, .0, .0625, .069, .066), (1.20, .234, .001, .066, .073, .068), (1.31, .232, .001, .073, .080, .076)], 2.1, .006)
    core = U(.02, ell((.232, 1.398, 0), (.094, .092, .100)), cap((.238, 1.36, 0), (.242, 1.30, 0), .088, .080)); lam = [F(lambda P, a=a, b=b, g=g: np.maximum.reduce([core(P) - g - .20 * np.clip(.020 - (up_(P) - a), 0, .02), (a - up_(P)) * .9, (up_(P) - b) * .9])) for a, b, g in ln]; sho = lam[0] | lam[1] | lam[2]
    ed = lambda P: np.min([np.where(up_(P) >= a - .0005, up_(P) - a, 9) for a, _, _ in ln], axis=0); inn = lambda P: X(P) < .155; rs = lambda P: np.min([np.linalg.norm(P - V(*q), axis=1) for q in ((.300, 1.352, .040), (.300, 1.352, -.040), (.318, 1.385, 0), (.268, 1.385, .088), (.268, 1.385, -.088))], axis=0)
    def ps(P, N, t):
        c = base(P, t); c = c * (1 - .55 * step(.030, .036, ed(P)) * (up_(P) < 1.355))[:, None]; e = ed(P)
        if go: c = c * (1 - .30 * scroll(P) * (up_(P) > 1.375))[:, None]
        if pl: c = c * (1 - .35 * line(np.linalg.norm((P - V(.25, 1.44, 0)) * V(.8, .3, 1), axis=1) - .052, .0028) * (up_(P) > 1.36))[:, None]
        return studpaint(trim(c, P, t, e, .009), rs(P), .006, None)
    S.add(sho, M, 132, ps, relief=lambda P: rt(ed(P)) + studs(P, rs(P), .006), lid=lambda P: (up_(P) < 1.30) * 1., h=.0055)
    S.add(can, M2, 40, lambda P, N, t: trim(base2(P, t, .92), P, t, Y(P) - 1.151, .008), res=.7, relief=lambda P: rt(Y(P) - 1.151, .008))
    if dk:
        for c, d, L in (((.300, 1.440, .010), (.7, .8, .05), .075), ((.262, 1.482, -.004), (.25, 1, 0), .062), ((.318, 1.392, .012), (1, .28, .1), .060)): S.spike(c, d, L, .0155)
    # ---- elbow, lower arm, gauntlet
    S.part('farm'); cou = U(.012, ell((.238, 1.128, -.003), (.0640, .058, .0660)), ell((.292, 1.128, .002), (.014, .046, .044)), cap((.24, 1.128, -.05), (.243, 1.126, -.074), .020, .006)); vam = loft([(.905, .240, .003, .053, .058, .056), (.95, .240, .002, .0585, .063, .0615), (1.03, .240, .002, .0640, .066, .0640), (1.095, .239, 0, .0625, .062, .0600)], 2.15, .006); cuf = loft([(.848, .2405, .003, .0500, .0560, .0540), (.875, .2405, .003, .0525, .0590, .0570), (.945, .240, .002, .0710, .0770, .0750)], 2.1, .005)
    rc_ = lambda P: np.linalg.norm(P - V(.306, 1.128, .002), axis=1)
    S.add(cou, M, 74, lambda P, N, t: studpaint(trim(base(P, t), P, t, np.minimum(np.abs(Y(P) - 1.079), np.abs(Y(P) - 1.177)) + .001, .006), rc_(P), .0075), relief=lambda P: studs(P, rc_(P), .0075, .004) + .004 * line(P[:, 0] - .238, .004) * (P[:, 2] < 0), lid=.6, h=.0055)
    S.add(vam, M2, 38, lambda P, N, t: base2(P, t, .95) * (1 - .45 * line(P[:, 2], .0026))[:, None] * (1 - .3 * line(Y(P) - 1.02, .0025))[:, None], res=.8)
    S.add(cuf, M, 44, lambda P, N, t: trim(base(P, t), P, t, .945 - Y(P), .009), relief=lambda P: rt(.945 - Y(P)), res=.9, lid=lambda P: (Y(P) > .90) * 1.)
    hand = fist().grow(.0055); fz = lambda P: np.min([np.abs((P[:, 2] - .008) - q * 1.12) for q in (.0212, -.0003, -.0212)], axis=0); kn = lambda P: np.min([np.linalg.norm(P - V(.270, .783, .008 + q * 1.12), axis=1) for q in (.032, .0105, -.011, -.0315)], axis=0)
    def pg(P, N, t):
        out = step(.236, .250, P[:, 0]); c = base2(P, t, .95); y = Y(P); lam_ = np.abs(((y - .80) / .0195 % 1) - .5) * .0195; c = c * (1 - .5 * line(lam_, .0022) * (y > .795) * (y < .86))[:, None]; lo = step(.846, .826, y) * step(.264, .252, P[:, 0] + (y < .80) * .05); c = c * (1 - .7 * line(fz(P), .0034) * np.maximum(lo, step(.795, .780, y)))[:, None]; c = mix(c, TR(P, t), step(.0075, .0062, kn(P))); return mix(leather(P, t, DARKB), c, np.maximum(out, step(-.030, -.038, y * 0 - .04)) * out)
    S.add(hand, M2, 94, pg, uv=('flat', 'x'), h=.0045, res=1.25, over=real_below('farm'), gap=.0025, lid=False, relief=lambda P: studs(P, kn(P), .0070, .003))
    if dk: S.spike((.302, 1.128, .002), (1, .1, 0), .062, .0140); S.spike((.242, 1.126, -.066), (.05, -.1, -1), .045, .0125)
    # ---- thigh
    S.part('thigh'); cu = loft([(.555, .099, .004, .073, .080, .070), (.62, .099, .005, .080, .092, .080), (.74, .098, .005, .094, .106, .099), (.835, .096, .002, .101, .109, .110)], 2.2, .008); la = F(lambda P: (Y(P) - .800 + (P[:, 0] - .1) * -.22 - .02 * np.abs(P[:, 2]) * 10 * .1) * .95); y2 = lambda P: -la(P)
    S.add(cu & la, M2, 92, lambda P, N, t: trim(base2(P, t, .95) * (1 - (.30 * line(P[:, 0] - .1 - .025 * (P[:, 2] > 0) * 0, .003) * (P[:, 2] > 0) + .5 * line(P[:, 2] + .004, .0026)))[:, None], P, t, y2(P)), relief=lambda P: rt(y2(P)) + .004 * line(P[:, 0] - .1, .006) * (P[:, 2] > 0), h=.0065)
    # ---- knee, greave, shoe
    S.part('shin'); po = U(.012, ell((.1, .500, .006), (.0780, .062, .0800)), ell((.176, .500, -.002), (.013, .048, .046)), cap((.1, .500, .05), (.1, .506, .088), .026, .009)); gr = loft([(.075, .1, -.006, .060, .062, .066), (.12, .1, -.004, .058, .060, .066), (.20, .101, -.002, .064, .062, .074), (.33, .102, 0, .078, .073, .087), (.40, .102, .001, .076, .071, .083), (.455, .101, .002, .068, .068, .072)], 2.15, .006, wob=lambda a, y: 1 + .06 * np.exp(-(a / .30) ** 2)); rk = lambda P: np.linalg.norm(P - V(.189, .5, -.002), axis=1)
    S.add(po, M, 74, lambda P, N, t: studpaint(trim(base(P, t), P, t, np.minimum(np.abs(Y(P) - .446), np.abs(Y(P) - .556)) + .001, .007), rk(P), .008), relief=lambda P: studs(P, rk(P), .008, .004) + .004 * line(P[:, 0] - .1, .005) * (P[:, 2] > 0), lid=.6, h=.0055)
    S.add(gr, M2, 58, lambda P, N, t: trim(base2(P, t, .95) * (1 - .5 * line(P[:, 2] + .004, .0026))[:, None], P, t, Y(P) - .076, .009), relief=lambda P: rt(Y(P) - .076) + .004 * line(P[:, 0] - .101, .005) * (P[:, 2] > 0), lid=lambda P: (Y(P) > .40) * 1.)
    toe = U(.03, foot(.0085), cap((.105, .022, .14), (.106, .016, .196 if not go else .180), .024, .008)) & above(-.001) & below(.115); ls = lambda P: P[:, 2] + Y(P) * .55
    S.add(toe, M, 80, lambda P, N, t: mix(base(P, t, .97) * (1 - .55 * line(np.abs(((ls(P) - .02) / .030 % 1) - .5) * .030, .0026) * (ls(P) > .02) * (Y(P) > .012))[:, None], DARKB * .7, (Y(P) < .011)[:, None] * 1.), relief=lambda P: .003 * ((ls(P) - .02) / .030 % 1) * (ls(P) > .02), lid=False, gap=.003, h=.006)
    if dk: S.spike((.1, .505, .084), (0, .12, 1), .055, .0145); S.spike((.186, .5, -.002), (1, .1, 0), .045, .0125)
    S.done()
if __name__ == '__main__':
    ll.reset()
    for x in sys.argv[1:] or ('plate', 'dark', 'gold'): plates(x)
