"""body/man and body/woman: tunic, trousers, belt, boots, gloved fists."""
from chars_anat import *
def man(set_='man', woman=False):
    S = Set(set_, (512, 256))
    B = 'body/%s/' % set_; mc, ms, ml, mm = set_ + '_cloth', set_ + '_skin.skin', set_ + '_leather', set_ + '_metal'
    T = torso(); H = hips(); A = uarm(); FA = farm(); TH = thigh(); SH = shin()
    if woman:
        T = U(.03, loft([(1.0, 0, 0, .122, .088, .086), (1.08, 0, 0, .122, .090, .084), (1.17, 0, .002, .138, .102, .094), (1.27, 0, .004, .162, .112, .108), (1.345, 0, 0, .176, .106, .106), (1.41, 0, -.004, .150, .082, .088), (1.45, 0, -.008, .096, .060, .070)], 2.2, .03), pair(ell((.066, 1.268, .083), (.066, .062, .052)), .015), pair(cap((.175, 1.408, -.008), (.03, 1.468, -.020), .038, .046)), pair(ell((.200, 1.392, -.002), (.062, .060, .064))))
        H = U(.03, loft([(.84, 0, -.004, .140, .088, .108), (.91, 0, -.004, .160, .104, .120), (.98, 0, 0, .146, .100, .106), (1.09, 0, 0, .125, .092, .086)], 2.2, .03))
    # ---- chest: tunic with a laced opening
    vee = lambda g: F(lambda P: np.maximum.reduce([(np.abs(P[:, 0]) - (P[:, 1] - 1.352) * .40) * .93 - g, 1.352 - g - P[:, 1], P[:, 1] - 1.50, .03 - P[:, 2]]))      # the slit under the chin follows the chest
    neck = ell((0, 1.485, .012), (.074, .062, .074)); nk = U(.010, neck, F(lambda P: np.maximum(vee(0)(P), -(T(P) + .013))))
    tun = D(.006, T, nk)
    p = S.part(B + 'chest')
    def rel(P): d = P[:, 1] - 1.06; k = step(.20, .0, d); return folds(P, (0, 1, 0), 62, .006, .8, 8, 1.4) * (.25 + .75 * k) + folds(P, (.9, -1, 0), 46, .006, .7, 7, 2) * step(1.24, 1.36, P[:, 1]) * .8 + .0025 * line(np.abs(np.abs(P[:, 0]) - .150 - (P[:, 1] - 1.3) * .1), .004)
    def pt(P, N, t):
        c = cloth(P, t, .80); e = nk(P); c = mix(c, c * .62, band(e, -1, .013) * .8); c = mix(c, c * 1.2, stitch(P, e - .010, .002, .012, P[:, 1] + P[:, 0]) * .8)
        sm = np.abs(P[:, 0] - (.168 - (1.40 - P[:, 1]) * .14)); c = c * (1 - .35 * line(sm, .003) * step(1.24, 1.30, P[:, 1]))[:, None]; return c
    p.shell(tun, mc + '.cloth', 214, ('top', 'cyl', (0, 0, 0), (0, 1, 0)), pt, rel, sym=True, h=.0060, dense=lambda P: (1 + 9 * step(.018, .004, np.abs(nk(P)))) * np.where((neck(P) < -.012) & (P[:, 2] < .06), .15, 1.), occ=ell((0, 1.52, .01), (.055, .06, .055)))
    def sk(P, N, t): r = band(np.abs(P[:, 0]), .0, .003) * .2; c = flesh(P, t, .88); lace = np.min([np.abs(P[:, 1] - y - k * P[:, 0] * .6) for y, k in ((1.385, 1), (1.385, -1), (1.408, 1), (1.408, -1))], axis=0); return mix(c * (1 - r[:, None]), V(.55, .42, .3), line(lace, .0030) * (P[:, 1] < 1.425))
    p.shell(T.grow(-.0055) & U(.01, ell((0, 1.45, .02), (.082, .055, .090)), vee(.007)), ms, 44, ('flat', 'z'), sk, sym=False, h=.007, res=.9)
    # ---- hips: belt with buckle, pouch, skirt of the tunic in folds
    p = S.part(B + 'pelvis'); wx, wz = (.150, .105) if not woman else (.132, .096)
    skirt = loft([(.765, 0, -.002, .200, .176, .182), (.83, 0, -.002, .186, .152, .160), (.92, 0, -.001, .170, .124, .132), (.99, 0, 0, wx + .006, wz + .008, wz + .008), (1.03, 0, 0, wx, wz, wz - .002)], 2.2, .008, wob=lambda a, y: 1 + .055 * np.cos(a * 8) * step(.98, .78, y))
    def rs(P): a = np.arctan2(P[:, 0], P[:, 2]); return (.010 * (.5 + .5 * np.cos(a * 8)) + .004 * np.cos(a * 17 + 1)) * step(1.0, .84, P[:, 1])
    def ps(P, N, t): c = cloth(P, t, .80, .765); a = np.arctan2(P[:, 0], P[:, 2]); return c * (.80 + .24 * (.5 + .5 * np.cos(a * 8)) * step(1., .85, P[:, 1]) + .10 * step(.85, 1., P[:, 1]))[:, None]
    p.shell(skirt, mc + '.cloth', 100, ('cyl', (0, 0, 0), (0, 1, 0)), ps, rs, sym=True, h=.0075, ao=.7)
    hem = loft([(.748, 0, -.002, .209, .184, .191), (.782, 0, -.002, .202, .175, .182)], 2.2, .005, wob=lambda a, y: 1 + .055 * np.cos(a * 8))
    def ph(P, N, t): c = cloth(P, t, .74, .72); u = np.arctan2(P[:, 0], P[:, 2]) * .19; z = np.abs(((u / .034) % 1) - .5) * .034; return mix(c, c * .55, line(np.abs(P[:, 1] - .765) + z - .009, .0025))
    p.shell(hem, mc + '.trim', 56, ('cyl', (0, 0, 0), (0, 1, 0)), ph, sym=True, h=.0065, ao=.6)
    belt = loft([(1.0, 0, 0, wx + .015, wz + .014, wz + .013), (1.048, 0, 0, wx + .011, wz + .011, wz + .009)], 2.3, .007)
    def pb(P, N, t): c = leather(P, t, BROWN); e = np.minimum(np.abs(P[:, 1] - 1.008), np.abs(P[:, 1] - 1.040)); return mix(c, TAN, stitch(P, e, .0018, .012, np.arctan2(P[:, 0], P[:, 2]) * .15) * .7)
    p.shell(belt, ml, 44, ('cyl', (0, 0, 0), (0, 1, 0)), pb, sym=True, h=.006)
    bz = wz + .016; bk = box((0, 1.024, bz), (.030, .029, .007), .004) - box((0, 1.024, bz + .008), (.019, .018, .007), .002) | box((.004, 1.024, bz + .003), (.020, .0035, .005), .002)
    p.shell(bk, mm, 26, ('flat', 'z'), lambda P, N, t: V(1.0, .80, .46) * steel(P, t, .95) , h=.0035, res=1.6)
    pouch = U(.006, box((.148, .958, .058), (.030, .036, .024), .014, ry=60), box((.152, .980, .060), (.032, .018, .027), .010, ry=60))
    def pp(P, N, t): c = leather(P, t, BROWN * .9); return mix(c, c * .5, line(P[:, 1] - .962, .003) * step(.0, .02, P[:, 0]))
    p.shell(pouch, ml, 30, ('cyl', (.13, 0, .05), (.13, 1, .05)), pp, h=.0055, res=.8)
    # ---- arms
    k = .93 if woman else 1.
    def thin(f, j, m=k):
        if m == 1: return f
        j = V(*j); return F(lambda P: f((P - j * V(1, 0, 1)) / V(m, 1, m) + j * V(1, 0, 1)) * m)
    A = thin(A, J['uarm']); FA = thin(FA, J['farm']); W = thin(fist(), (.24, 0, .008), .9 if woman else 1)
    p = S.part(B + 'uarm_l', B + 'uarm_r')
    sl = U(.02, A.grow(.006) & above(1.262), ell((.227, 1.398, 0), (.072 * k, .075, .079 * k)))
    def ra(P): return folds(P, (-.5, 1, .15), 95, .006, .6, 10, 1.5) * step(1.42, 1.30, P[:, 1]) + .002 * line(P[:, 1] - 1.385 - (P[:, 0] - .22) * .4, .004)
    def pa(P, N, t): c = cloth(P, t, .80); return c * (1 - .3 * line(P[:, 1] - 1.372 - (P[:, 0] - .22) * .5, .003))[:, None]
    p.shell(sl, mc + '.cloth', 84, ('cyl', (.226, 0, 0), (.234, 1, 0), 110), pa, ra)
    cuff = loft([(1.226, .234, .001, .0605 * k, .066 * k, .061 * k), (1.245, .234, .001, .065 * k, .071 * k, .066 * k), (1.268, .2335, .001, .0635 * k, .070 * k, .065 * k)], 2.1, .007)
    p.shell(cuff, mc + '.trim', 30, ('cyl', (.234, 0, 0), (.234, 1, 0), 110), lambda P, N, t: cloth(P, t, .74) * (1 - .4 * line(P[:, 1] - 1.250, .003))[:, None], h=.006, res=.8)
    def pm(P, N, t): c = flesh(P, t, .90); return c
    def rm(P): return .0035 * line(P[:, 0] - .234 - .012 * np.sin((P[:, 1] - 1.13) * 25), .010) * step(-.02, .03, P[:, 2]) * -1
    p.shell(A & below(1.25), ms, 66, ('cyl', (.235, 0, 0), (.234, 1, 0), 110), pm, rm if not woman else None, h=.0055)
    p = S.part(B + 'farm_l', B + 'farm_r')
    def rf(P): return .003 * (np.sin((P[:, 0] - .235) * 170 + (P[:, 1] - 1) * 30) * .5) * step(1.12, 1.05, P[:, 1]) * step(.93, 1.0, P[:, 1]) * (0 if woman else 1)
    p.shell(FA & above(.89), ms, 84, ('cyl', (.24, 0, 0), (.236, 1, 0), 110), pm, rf, h=.0055)
    gl = loft([(.868, .241, .003, .036 * k, .041 * k, .039 * k), (.90, .240, .003, .042 * k, .047 * k, .045 * k), (.945, .240, .002, .050 * k, .054 * k, .053 * k)], 2.1, .005)
    def pg(P, N, t): c = leather(P, t, BROWN * 1.05); e = np.abs(P[:, 1] - .934); c = mix(c, TAN, stitch(P, e, .0018, .010, np.arctan2(P[:, 0] - .24, P[:, 2]) * .05) * .8); return mix(c, c * .45, line(P[:, 1] - .892, .005) * .8)
    p.shell(gl, ml, 32, ('cyl', (.24, 0, .002), (.24, 1, .002), 110), pg, h=.0055)
    def pf(P, N, t):
        c = leather(P, t, BROWN * 1.05, .9); z = P[:, 2] - .008; lo = step(.846, .826, P[:, 1]) * step(.264, .252, P[:, 0] + (P[:, 1] < .80) * .05); g = np.min([np.abs(z - q * 1.12) for q in (.0212, -.0003, -.0212)], axis=0); c = mix(c, c * .28, line(g, .0036) * np.maximum(lo, step(.795, .780, P[:, 1])))
        kn = np.min([np.linalg.norm(P - V(.268, .776, .008 + q * 1.12), axis=1) for q in (.032, .0105, -.011, -.0315)], axis=0); return mix(c, c * 1.5, line(kn, .012) * .7)
    p.shell(W, ml, 134, ('flat', 'x'), pf, h=.0042, res=1.5, ao=.8)
    # ---- legs: trousers, boots
    TH = thin(TH, J['thigh'], .96 if woman else 1); SH = thin(SH, J['shin'], .94 if woman else 1)
    p = S.part(B + 'thigh_l', B + 'thigh_r')
    def rt(P): a = np.arctan2(P[:, 0] - .098, P[:, 2]); return folds(P, (.35, 1, .3), 75, .006, .8, 9, 1.6) * (step(.66, .55, P[:, 1]) + .5 * step(.74, .84, P[:, 1])) + .004 * np.cos(a * 3 + 9 * P[:, 1]) * .5
    def pq(P, N, t): c = cloth(P, t, .62, None, 5.); return c * (1 - .35 * line((P[:, 2] + .004) + (P[:, 1] - .7) * .05, .003) * (P[:, 0] > .1))[:, None]
    p.shell(TH & below(.90), mc + '.trim', 86, ('cyl', (.1, 0, 0), (.097, 1, 0), 150 + 90), pq, rt)
    flap = U(.02, TH.grow(.005) & above(.795), ell((.095, .935, -.002), (.092, .092, .098)))
    p.shell(flap, mc + '.cloth', 64, ('cyl', (.096, 0, 0), (.096, 1, 0), 240), lambda P, N, t: cloth(P, t, .72), lambda P: folds(P, (1, .1, 1), 60, .006, .5), res=.6)
    p = S.part(B + 'shin_l', B + 'shin_r')
    p.shell(SH & above(.335), mc + '.trim', 56, ('cyl', (.1, 0, 0), (.1, 1, 0), 240), pq, lambda P: folds(P, (.2, 1, .2), 90, .006, .8, 9, 1.6))
    b = U(.018, SH.grow(.007) & below(.372) & above(.06), foot(.002)); sole = lambda P: P[:, 1] < .014
    def rb(P): return folds(P, (0, 1, .5), 130, .005, .5, 12, 2) * band(P[:, 1], .07, .17, .03) + .003 * band(P[:, 1], .125, .150, .003) + .004 * band(P[:, 2] + P[:, 1] * .4, .085, .110, .003) * (P[:, 1] < .10)
    def pb2(P, N, t):
        c = leather(P, t, BROWN * .86, .8); s1 = band(P[:, 1], .125, .150, .002); s2 = band(P[:, 2] + P[:, 1] * .4, .085, .110, .002) * (P[:, 1] < .1); c = mix(c, DARKB * .9, np.maximum(s1, s2) * .75); c = mix(c, c * .5, line(P[:, 1] - .016, .003)); c = mix(c, DARKB * .75, P[:, 1] < .014)
        mud = step(.13, .0, P[:, 1] + .08 * (fbm(P, 24) - .5)); return mix(c, V(.40, .33, .25) * (.8 + .4 * fbm(P, 40)[:, None]), mud * .6)
    p.shell(b, ml, 140, ('cyl', (.1, 0, .01), (.1, 1, .01), 240), pb2, rb, h=.006)
    top = loft([(.322, .102, -.003, .066, .060, .074), (.345, .102, -.003, .070, .063, .078), (.376, .102, -.003, .068, .062, .076)], 2.15, .008)
    p.shell(top, ml, 34, ('cyl', (.1, 0, 0), (.1, 1, 0), 240), lambda P, N, t: mix(leather(P, t, BROWN * 1.25), DARKB, line(P[:, 1] - .330, .004) * .6), h=.006, res=.8)
    S.finish()
if __name__ == '__main__':
    ll.reset(); w = sys.argv[1:] or ['man', 'woman']
    for x in w: man(x, x == 'woman')
