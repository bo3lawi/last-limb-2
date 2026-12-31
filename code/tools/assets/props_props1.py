"""Things in the arena, first part. z is up, they stand on z = 0, the front looks towards -y (the viewer)."""
from props_parts import *
PLANK = (.56, .37, .21); OLD = (.44, .33, .24)

def barrel(boom=False):
    n = 12; pr = [(.235, .0), (.285, .22), (.300, .44), (.285, .66), (.235, .88)]; f = lambda z_: .300 - .065 * abs((z_ - .44) / .44) ** 2.2
    w = (.50, .32, .18) if not boom else (.60, .13, .09)
    def stave(i, j): return (mul(w, (.90, 1.08, .98, 1.14, .86, 1.03)[j % 6]), 0)
    p = loft([ring(n, r, z_) for r, z_ in pr] + [ring(n, .205, .88), ring(n, .205, .835)], 'p_plank', w, sharp=32, wrap=3, jc=lambda i, j: stave(i, j) if i < 4 else (mul(w, 1.25), .7) if i == 4 else (mul(w, .7), 0))
    h = P()
    for z_, d in ((.075, .034), (.265, .034), (.615, .034), (.805, .034)):
        h + lathe([(f(z_ - d) + .001, z_ - d - .004), (f(z_ - d) + .013, z_ - d), (f(z_ + d) + .013, z_ + d), (f(z_ + d) + .001, z_ + d + .004)], n, 'p_iron', IRON, sharp=30, cap=(False, False)).wear(1, lambda f: abs(f.normal.z) > .5)
    if not boom:
        b = lathe([(.030, -.02), (.030, .012), (.022, .020)], 7, 'p_wood', LWOOD); between(b, (0, -.290, .44), (0, -1, .44)); return p + h + b
    # painted sign: a flame on a dark round field
    m = P(); fl = [(0, .335), (.052, .352), (.070, .400), (.050, .445), (.042, .420), (.026, .480), (-.010, .535), (-.012, .470), (-.040, .440), (-.052, .470), (-.070, .400), (-.052, .352)]
    for a in (0, 120, 240):
        k = plate([(cos(i * pi / 5) * .112, .43 + sin(i * pi / 5) * .122) for i in range(10)], .285, .305, 'p_soft', (.16, .10, .10)); q = plate(fl, .30, .311, 'p_soft', (1, .66, .16)).paint(lambda q, n, c, w: mix((1, .86, .36), (1, .42, .10), smooth(.36, .52, q[2])))
        m + (k + q).tr(Matrix(((1, 0, 0, 0), (0, 0, -1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))).rot(a + 15)
    fu = tube([(0, 0, .83), (.01, .0, .90), (.035, .01, .96), (.075, .0, .985)], .012, 5, 'p_cloth', (.75, .68, .52)); tip = ico(.022, 'p_glow', (1, .62, .2), 0).move(.082, 0, .985)
    pw = lathe([(.05, .83), (.04, .862), (0, .868)], 7, 'p_soft', (.16, .15, .16), cap=(True, False))
    return p + h + m + fu + tip + pw
def barrel_boom(): return barrel(True)

def crate(S=.60, w=(.60, .42, .25)):
    """a cube of boards in frames, one closed solid"""
    p = box((0, 0, S / 2), (S, S, S), 'p_wood', w, .012); big = [f for f in p.bm.faces if len(f.verts) == 4 and f.calc_area() > S * S * .5]
    for f in big:
        r = bmesh.ops.inset_region(p.bm, faces=[f], thickness=.072, depth=0); fr = r['faces']
        for q in fr: q[p.w] = 0
        r = bmesh.ops.inset_region(p.bm, faces=[f], thickness=.004, depth=-.022)
        for q in r['faces']: q[p.w] = -.25
        f[p.m] = MAT.index('p_plank:m'); f[p.un] = 0
        for i in range(3): f[p.c[i]] = w[i] * .86
        n = f.normal
        if abs(n.z) < .5:
            for q in fr:
                c = q.calc_center_median() - Vector((0, 0, S / 2)); hor = abs(c.z) > .2; u = Vector((-n.y, n.x, 0))
                for l in q.loops: k = l.vert.co; a, b = k.dot(u), k.z; l[p.uv].uv = (b, a) if hor else (a, b)
    p.bm.normal_update(); t = P(); L = S / 2 - .078
    for a in range(4): t + plate([(-L, .012 + S / 2 - L - .012), (-L + .075, S / 2 - L), (L, S / 2 + L - .075), (L, S / 2 + L), (L - .075, S / 2 + L), (-L, S / 2 - L + .075)], S / 2 - .024, S / 2 - .005, 'p_wood', mul(w, .95)).tr(Y0).rot(a * 90)
    for f in p.bm.faces: f[p.sm] = 25
    return p + t
def table():
    p = P(); W, D, H = 1.5, .75, .78
    for i in range(4): p + box((nz((i, 3, 1), 3.3) * .03, (i - 1.5) * D / 4, H - .028), (W + .02 * (i % 2), D / 4 - .008, .056), 'p_wood', mul(PLANK, (1, .88, 1.08, .94)[i]), .009)
    for x in (-1, 1):
        for y in (-1, 1): p + beam((x * (W / 2 - .16), y * (D / 2 - .10), H - .05), (x * (W / 2 - .10), y * (D / 2 - .06), 0), .085, .085, col=OLD, bev=.012, taper=.8)
        p + box((x * (W / 2 - .15), 0, H - .10), (.07, D - .12, .09), 'p_wood', OLD, .008) + box((x * (W / 2 - .12), 0, .20), (.05, D - .16, .07), 'p_wood', OLD, .008)
    return p + box((0, 0, .20), (W - .22, .06, .06), 'p_wood', OLD, .008)
def stool():
    p = lathe([(.150, .395), (.175, .405), (.175, .440), (.160, .452)], 10, 'p_plank:s', PLANK, sharp=30).wear(.8, lambda f: .2 < abs(f.normal.z) < .95)
    for i in range(3): a = i * 2 * pi / 3 + pi / 6; p + pole((cos(a) * .100, sin(a) * .100, .40), (cos(a) * .165, sin(a) * .165, 0), .024, 6, col=OLD, r1=.019)
    for i in range(3): a = i * 2 * pi / 3 + pi / 6; b = a + 2 * pi / 3; p + pole((cos(a) * .137, sin(a) * .137, .17), (cos(b) * .137, sin(b) * .137, .17), .0125, 5, col=mul(OLD, .9))
    return p
def bench():
    p = P(); W, H = 1.5, .45
    for y in (-.085, .085): p + box((0, y, H - .025), (W, .160, .05), 'p_wood', mul(PLANK, 1 + y), .010)
    for x in (-.58, .58): p + box((x, 0, (H - .05) / 2), (.06, .28, H - .05), 'p_wood', OLD, .010, (1, .75)) + box((x, 0, H - .07), (.09, .30, .05), 'p_wood', OLD, .006)
    return p + box((0, 0, .17), (1.24, .045, .08), 'p_wood', OLD, .008)
def haybale():
    S = (1.0, .52, .46); p = box((0, 0, S[2] / 2), S, 'p_straw', (.93, .76, .38), .045, wear=.45, sharp=60)
    for x in (-.25, .25): p.cut((x, 0, 0), (1, 0, 0))
    p.warp(lambda v: v + Vector((0, nz(v, 4, 1) * .02, nz(v, 4, 2) * .025 * (v.z > .1)))); r = P()
    for x in (-.25, .25): r + loft([[(x + d, y * (S[1] / 2 + o), S[2] / 2 + z_ * (S[2] / 2 + o)) for y, z_ in ((-1, -.98), (-1, .82), (-.84, 1), (.84, 1), (1, .82), (1, -.98))] for d, o in ((-.018, -.004), (-.010, .014), (.010, .014), (.018, -.004))], 'p_wrap', (.52, .36, .20), sharp=60, cap=(True, True)).box_uv()
    t = P()
    for i in range(12):
        x = -.46 + .92 * ((i * 7) % 12) / 11; s = 1 if i % 2 else -1; t + between(plate([(-.012, 0), (.012, 0), (0, .10 + .05 * (i % 3))], -.004, .004, 'p_straw', (1, .86, .46)).rot(90, 'X'), (x, s * .24, .44 if i % 3 else .06), (x + .06 * s, s * .40, .50 if i % 3 else .05))
    return p + r + t
STRAW = (.95, .78, .42); SACK = (.72, .58, .38)
def dummy_post():
    p = pole((0, 0, 0), (0, 0, 1.52), .045, 7, col=OLD) + box((0, 0, .045), (.62, .13, .09), 'p_wood', OLD, .010) + box((0, 0, .050), (.13, .62, .09), 'p_wood', OLD, .010)
    for i in range(4): p + beam(Vector((.24, 0, .08)), Vector((.03, 0, .38)), .05, .05, col=mul(OLD, .9), bev=0).rot(i * 90)
    return p
def dummy_body():                        # straw sack with a painted target, a hip rope and a skirt of straw
    p = lathe([(.10, .74), (.155, .78), (.150, .92), (.135, 1.02), (.175, 1.18), (.205, 1.32), (.175, 1.42), (.085, 1.475)], 10, 'p_cloth', SACK, 1, .72, sharp=70, cap=(True, True)).warp(lambda v: v + Vector((nz(v, 7, 1), nz(v, 7, 4), 0)) * .016)
    s = lathe([(.120, .80), (.225, .60), (.175, .585), (.08, .76)], 11, 'p_straw', STRAW, 1, .8, sharp=50).warp(lambda v: v + Vector((0, 0, .035 * sin(math.atan2(v.y, v.x) * 7) * (v.z < .65))))
    r = lathe([(.150, .865), (.172, .885), (.170, .905), (.148, .92)], 10, 'p_wrap', (.45, .30, .18), 1, .74, sharp=60, wrap=3); c = lathe([(.085, 1.44), (.120, 1.475), (.135, 1.52), (.05, 1.50)], 9, 'p_straw', STRAW, sharp=40)
    for q, m, y in ((.110, (.72, .14, .11), .150), (.072, (.93, .88, .74), .155), (.034, (.72, .14, .11), .160)): p + plate([(cos(i * pi / 5) * q, sin(i * pi / 5) * q) for i in range(10)], .06, y, 'p_soft', m, 30).tr(Y0).rot(12, 'X').move(0, .012, 1.24)
    st = P()
    for z_ in (1.03, 1.06): st + box((.06, -.104, z_), (.05, .012, .012), 'p_soft', (.30, .20, .12))
    return p + s + r + c
def dummy_arms():
    p = pole((-.52, 0, 1.33), (.52, 0, 1.33), .032, 6, col=OLD)
    for s in (1, -1):
        p + tube([(s * .19, 0, 1.33), (s * .30, 0, 1.335), (s * .43, 0, 1.33)], [.068, .080, .062], 8, 'p_cloth', SACK, sharp=70) + tube([(s * .40, 0, 1.33), (s * .47, 0, 1.33), (s * .56, 0, 1.32)], [.056, .064, .085], 8, 'p_straw', STRAW, sharp=60) + tube([(s * .405, 0, 1.33), (s * .435, 0, 1.33)], [.068, .068], 8, 'p_wrap', (.45, .30, .18), wrap=2, sharp=60)
    return p
def dummy_head():
    p = ball(.125, 'p_cloth', SACK, 9, 5, .92, .92, 1.12).move(0, 0, 1.655).warp(lambda v: v + Vector((nz(v, 9, 1), nz(v, 9, 4), 0)) * .012)
    h = lathe([(.062, 1.765), (.090, 1.79), (.035, 1.775)], 8, 'p_wrap', (.45, .30, .18), sharp=60, wrap=2)
    t = P()
    for i in range(6): a = i * pi / 3; t + between(lathe([(.030, 0), (.036, .05), (0, .13 + .03 * (i % 2))], 4, 'p_straw', STRAW, sharp=60), (cos(a) * .03, sin(a) * .03, 1.77), (cos(a) * .11, sin(a) * .11, 1.88))
    return p + h + t
def target():
    p = P(); C = 1.15
    for q, z_, m in ((.42, 0, (.93, .88, .74)), (.32, .012, (.72, .14, .11)), (.215, .024, (.93, .88, .74)), (.115, .036, (.72, .14, .11)), (.045, .048, (.96, .76, .26))): p + lathe([(q, z_ - .02), (q, z_ + .006), (q - .008, z_ + .012)], 14 if q > .3 else 10, 'p_paint', m, sharp=30)
    p + lathe([(.455, -.09), (.475, -.07), (.475, -.01), (.445, .012), (.415, .012)], 14, 'p_straw', STRAW, sharp=35, ph=0); p.rot(90, 'X').rot(-10, 'X').move(0, -.06, C)
    for x in (-1, 1): p + beam((x * .40, -.16, 0), (x * .10, .10, 1.78), .06, .06, col=OLD)
    return p + beam((0, .62, 0), (0, .10, 1.72), .055, .055, col=OLD) + beam((-.36, -.09, .52), (.36, -.09, .52), .05, .05, col=PLANK) 
def ribbed(r, n, prof, mat, col, dent):
    p = lathe([(a * r, b) for a, b in prof], 2 * n, mat, col, sharp=55); return p.warp(lambda v: Vector((v.x * (1 - dent * (round(math.atan2(v.y, v.x) / (pi / n)) % 2)), v.y * (1 - dent * (round(math.atan2(v.y, v.x) / (pi / n)) % 2)), v.z)))
def pumpkin():
    p = ribbed(.19, 8, ((0, .03), (.45, .0), (.86, .05), (1, .14), (.88, .235), (.50, .285), (0, .262)), 'p_soft', (.93, .47, .11), .10); p.paint(lambda q, n, c, w: mul(mix(c, (.98, .66, .20), smooth(.16, .28, q[2])), .72 + .30 * smooth(.150, .19, Vector((q[0], q[1])).length) + .25 * smooth(.20, .28, q[2])))
    s = tube([(0, 0, .25), (.006, 0, .30), (.030, .01, .345), (.060, .01, .355)], [.042, .024, .022, .026], 6, 'p_wood', (.42, .46, .20), sharp=50); return p + s + leaf(.13, .055).rot(12, 'X').rot(130).move(-.01, 0, .285)
def leaf(l, w, col=(.30, .48, .16)):
    from props_items import leaf as f
    return f(l, w, col)
def melon():
    n = 14; p = lathe([(0, 0), (.09, .012), (.150, .07), (.168, .15), (.150, .23), (.09, .288), (0, .300)], n, 'p_wet', (.20, .42, .15), sharp=80).scale(1.18, 1, 1)
    p.paint(lambda q, n, c, w: (.62, .74, .36) if round(math.atan2(q[1], q[0] / 1.18) / (2 * pi / 14)) % 2 else c); return p + tube([(0, 0, .295), (.01, 0, .32), (.035, 0, .33)], [.011, .008, .009], 5, 'p_wood', (.45, .42, .22), sharp=60)
def cabbage():
    p = ball(.105, 'p_soft', (.62, .76, .38), 8, 4, sharp=70).move(0, 0, .125); L = P()
    for i in range(9):
        o = i >= 5; a = (i * 72 + (36 if o else 0)) if not o else i * 90 + 20; r = 1.0 if not o else 1.32; up = .20 if not o else .125
        q = loft([[(-.03, 0, 0), (.03, 0, 0), (.03, .008, 0), (-.03, .008, 0)], [(-.088, .062 * r, .050), (.088, .062 * r, .050), (.075, .040 * r, .062), (-.075, .040 * r, .062)], [(-.085, .100 * r, .55 * up + .03), (.085, .100 * r, .55 * up + .03), (.070, .078 * r, .55 * up + .04), (-.070, .078 * r, .55 * up + .04)], [(-.030, .096 * r + .02 * o, up), (.030, .096 * r + .02 * o, up), (.028, .082 * r + .02 * o, up), (-.028, .082 * r + .02 * o, up)]], 'p_soft', (.36, .56, .24) if o else (.50, .68, .30), sharp=50)
        L + q.rot(a)
    L.paint(lambda q, n, c, w: mix(c, (.80, .88, .56), .7 * smooth(.09, .0, q[2]) + .35 * smooth(.14, .2, q[2]))); return p + L
def log():
    n = 11; b = (.42, .29, .20); r = .115
    p = lathe([(r * 1.10, 0), (r * 1.02, .06), (r, .5), (r * .98, 1.0), (r, 1.385), (r * .90, 1.40), (r * .50, 1.401), (0, 1.401)], n, 'p_wood', b, sharp=40, cap=(True, False)).warp(lambda v: v + Vector((nz((v.x, v.y, v.z * .25), 9, 1), nz((v.x, v.y, v.z * .25), 9, 4), 0)) * .022)
    p.paint(lambda q, n, c, w: ((.90, .72, .46) if Vector((q[0], q[1])).length < .08 else (.98, .84, .58)) if n.z > .5 else (.62, .44, .28) if n.z > .05 else mul(c, 1 + .5 * nz((q[0] * 3, q[1] * 3, q[2]), 8, 3)))
    k = P(); 
    for a, z_, l in ((40, 1.02, .10), (200, .46, .07)): d = Vector((cos(math.radians(a)), sin(math.radians(a)), .7)); k + between(lathe([(.034, 0), (.026, .05), (.024, l)], 6, 'p_wood', b, sharp=50), (d.x * .08, d.y * .08, z_), Vector((d.x * .08, d.y * .08, z_)) + d)
    for f in k.bm.faces:
        if f.normal.dot(Vector((0, 0, 1))) > .3 and len(f.verts) > 4:
            for q in range(3): f[k.c[q]] = (.92, .76, .50)[q]
    return p + k
def candle():
    p = lathe([(.030, .012), (.031, .10), (.027, .135), (.020, .140), (.012, .134), (0, .134)], 8, 'p_soft', (.95, .89, .74), sharp=45, cap=(True, False)); d = P()
    for a, l in ((.4, .050), (2.2, .075), (4.1, .035)): d + lathe([(.004, .132 - l), (.0075, .137 - l), (.005, .138)], 5, 'p_soft', (.98, .93, .80), sharp=60).move(cos(a) * .029, sin(a) * .029, 0)
    s = lathe([(.030, 0), (.060, .006), (.070, .020), (.064, .021), (.052, .012), (.030, .011)], 9, 'p_gold', BRASS, sharp=35).wear(.8, lambda f: Vector(f.calc_center_median()).xy.length > .064); h = hoop(.018, .0045, 7, 'p_gold', BRASS).rot(90, 'X').move(.082, 0, .018)
    f = lathe([(0, .150), (.0085, .160), (.0095, .170), (.004, .190), (0, .204)], 6, 'p_glow', (1, .74, .30), sharp=80).paint(lambda q, n, c, w: mix((1, .56, .16), (1, .92, .60), smooth(.150, .185, q[2]))); return p + d + s + h + f + lathe([(.003, .132), (.0028, .158)], 4, 'p_soft', INK)
def coals(z_, r, n=9, seed=0):
    p = P()
    for i in range(n): a = i * 2.4; k = r * (i / n) ** .5 * .92; p + ico(r * .24, 'p_glow' if i % 3 else 'p_soft', (1, .40 + .25 * ((i * 5) % 3) / 2, .10) if i % 3 else (.14, .11, .11), 0).rot(i * 77, 'X').rot(i * 50).move(cos(a) * k, sin(a) * k, z_ + .02 * (1 - k / r) + .008 * (i % 2))
    return p
def brazier():
    n = 10; b = lathe([(.10, .70), (.20, .74), (.285, .84), (.315, .955), (.335, .965), (.335, .985), (.300, .985), (.268, .88), (0, .84)], n, 'p_iron', IRON, sharp=32, cap=(True, False)).wear(1, lambda f: f.calc_center_median().z > .955 and Vector(f.calc_center_median()).xy.length > .27); l = P()
    for i in range(3):
        a = i * 2 * pi / 3 + pi / 6; c, d = cos(a), sin(a); l + tube([(c * .33, d * .33, .945), (c * .235, d * .235, .70), (c * .155, d * .155, .42), (c * .22, d * .22, .15), (c * .34, d * .34, .015)], [.022, .024, .020, .022, .026], 4, 'p_iron', DARK, up=(-d, c, 0), sharp=30, ph=.5) + ball(.030, 'p_iron', IRON, 6, 3).move(c * .335, d * .335, 1.0)
    return b + l + hoop(.165, .014, 9, col=DARK, sq=1.5).move(0, 0, .42) + coals(.945, .27, 13)
def torch_head(z_):
    h = lathe([(.030, z_), (.052, z_ + .03), (.058, z_ + .09), (.050, z_ + .15), (.034, z_ + .185)], 7, 'p_cloth', (.20, .13, .10), sharp=80); e = lathe([(.049, z_ + .145), (.038, z_ + .185), (.018, z_ + .21), (0, z_ + .215)], 7, 'p_glow', (1, .55, .16), cap=(False, False), sharp=80).paint(lambda q, n, c, w: mix((1, .30, .06), (1, .80, .32), smooth(z_ + .14, z_ + .21, q[2])))
    c = band(z_ + .012, z_ + .038, .056, 'p_iron', DARK, 7, .005) + band(z_ + .100, z_ + .122, .066, 'p_iron', DARK, 7, .004)
    for i in range(4): a = (i + .5) * pi / 2; u, v = cos(a), sin(a); c + tube([(u * r, v * r, z_ + q) for r, q in ((.050, .015), (.066, .09), (.062, .165), (.052, .225))], [.007, .007, .006, .003], 4, 'p_iron', DARK, up=(-v, u, 0), sharp=30)
    return h + e + c
def torch_wall():                        # the wall is at y = 0; the fire at 0 .50 of the height, .21 in front
    p = plate([(-.06, -.17), (.06, -.17), (.085, -.10), (.085, .10), (.06, .17), (0, .21), (-.06, .17), (-.085, .10), (-.085, -.10)], 0, .026, 'p_iron', IRON).bevel(.006).tr(Y0); a = tube([(0, -.02, -.06), (0, -.10, -.09), (0, -.165, -.03)], .016, 5, 'p_iron', DARK, sharp=40, up=(1, 0, 0)) + tube([(0, -.02, .10), (0, -.13, .12)], .014, 5, 'p_iron', DARK, sharp=40, up=(1, 0, 0))
    s = lathe([(.0, -.17), (.018, -.14), (.024, .26)], 7, 'p_wood', DWOOD, sharp=60); r = hoop(.034, .010, 8, col=IRON, sq=1.6).move(0, 0, .02) + hoop(.036, .010, 8, col=IRON, sq=1.6).move(0, 0, .14); t = (s + r + torch_head(.24)).rot(12, 'X').move(0, -.165, .02); rv = P()
    for x, z_ in ((0, .165), (0, -.13)): rv + rivet((x, -.026, z_), (0, -1, 0), .015, 'p_iron', (.55, .56, .62))
    return p + a + t + rv
def torch_stand():
    p = lathe([(.030, .05), (.026, .10), (.021, .85), (.030, 1.36), (.020, 1.40)], 7, 'p_iron', DARK, sharp=60); l = P()
    for i in range(3): a = i * 2 * pi / 3 + pi / 6; c, d = cos(a), sin(a); l + tube([(c * .015, d * .015, .34), (c * .12, d * .12, .20), (c * .245, d * .245, .015)], [.017, .018, .021], 4, 'p_iron', IRON, up=(-d, c, 0), sharp=30, ph=.5)
    k = ball(.040, 'p_iron', IRON, 7, 3).move(0, 0, .86) + lathe([(.03, 1.30), (.075, 1.36), (.088, 1.43), (.080, 1.43), (.05, 1.38)], 8, 'p_iron', IRON, sharp=35).wear(1, lambda f: f.normal.z > .8); return p + l + k + torch_head(1.36)
CL = slot('p_cloth:l', 'cloth'); TR = slot('p_cloth:l', 'trim')
def hanging(w, h, z0, tails=2, n=6, m=5, fold=.030, t=.006, pattern=None):
    """cloth hanging from z0 downwards, closed and thin; tails: how the lower end is cut"""
    F = []; B = []
    def zlow(u): return h - (.16 * h * (1 - abs((u * tails * 2) % 2 - 1)) if tails else 0)
    pt = lambda i, j: ((i / n - .5) * w * (1 - .04 * sin(pi * j / m)), sin(i / n * pi * 3.0 + .6) * fold * (.35 + .65 * j / m), z0 - zlow(i / n) * j / m)
    V = [Vector(pt(i, j)) + Vector((0, s * t / 2, 0)) for s in (-1, 1) for j in range(m + 1) for i in range(n + 1)]; k = (n + 1) * (m + 1); q = lambda s, i, j: s * k + j * (n + 1) + i; fs = []; tag = []
    for j in range(m):
        for i in range(n): fs += [(q(0, i, j), q(0, i + 1, j), q(0, i + 1, j + 1), q(0, i, j + 1)), (q(1, i, j), q(1, i, j + 1), q(1, i + 1, j + 1), q(1, i + 1, j))]
    rim_ = [(i, 0) for i in range(n)] + [(n, j) for j in range(m)] + [(i, m) for i in range(n, 0, -1)] + [(0, j) for j in range(m, 0, -1)]
    for a in range(len(rim_)): b = rim_[(a + 1) % len(rim_)]; fs.append((q(0, *rim_[a]), q(1, *rim_[a]), q(1, *b), q(0, *b)))
    p = P().add(V, fs, CL, (.95, .95, .95), None, 70).out().box_uv()
    for f in p.bm.faces:
        c = f.calc_center_median(); x = c.x / w
        if pattern and pattern(x, (z0 - c.z) / h): f[p.m] = MAT.index(TR)
    f_ = lambda q, n, c, w_: mul(c, .82 + .24 * sin((q[0] / w + .5) * pi * 3.0 + .6) * (.4 + .6 * min(1, (z0 - q[2]) / h)) * (-1 if n.y < 0 else 1) + .10); return p.paint(f_)
def lion(s, x, z_, y0, mat=None):
    """emblem of the banner: crown over a sword"""
    k = P(); mat = mat or TR; q = lambda o: [(x + a * s, z_ + b * s) for a, b in o]
    k + plate(q([(-.5, .30), (.5, .30), (.58, .95), (.27, .62), (0, 1.05), (-.27, .62), (-.58, .95)]), y0, y0 + .008, mat, (1, 1, 1)).tr(Y0) + plate(q([(-.12, .10), (.12, .10), (.12, -1.0), (0, -1.35), (-.12, -1.0)]), y0, y0 + .008, mat, (1, 1, 1)).tr(Y0) + plate(q([(-.42, -.02), (.42, -.02), (.42, -.18), (-.42, -.18)]), y0, y0 + .0095, mat, (1, 1, 1)).tr(Y0); return k
def banner():                            # hangs on a wall or beam: top at 0, 1.9 long
    p = hanging(.80, 1.75, -.03, 1, 6, 6, .028, pattern=lambda x, d: abs(x) > .334); b = pole((-.50, 0, 0), (.50, 0, 0), .022, 7, col=DWOOD); e = P()
    for s in (1, -1): e + ball(.036, 'p_gold', GOLD, 7, 3).move(s * .51, 0, 0) + tube([(s * .30, 0, -.0), (s * .15, 0, .16), (0, 0, .24)], .008, 4, 'p_wrap', (.60, .45, .25), sharp=60)
    r = P()
    for i in range(5): r + tube([(-.32 + i * .16 - .022, 0, -.012), (-.32 + i * .16 + .022, 0, -.012)], .032, 7, TR, (.92, .92, .92), sharp=60)
    return p + b + e + r + lion(.24, 0, -.62, .026)
def flagpole():
    n = 7; p = lathe([(.055, 0), (.050, .10), (.036, 4.0)], n, 'p_wood', WOOD, sharp=60) + lathe([(.10, 0), (.12, .05), (.075, .14), (.060, .16)], 8, 'p_iron', IRON, sharp=35).wear(.8, lambda f: f.normal.z > .4) + lathe([(.034, 3.98), (.055, 4.01), (.062, 4.06), (.045, 4.10), (0, 4.24)], 7, 'p_gold', GOLD, sharp=40)
    w, h, N, M = 1.25, .72, 6, 3; V = []; q = lambda s, i, j: s * (N + 1) * (M + 1) + j * (N + 1) + i; fs = []
    pt = lambda i, j: (.04 + w * i / N, sin(i / N * 6.0 + j * .3) * .10 * (i / N) ** .6, 3.88 - h * j / M * (1 - .25 * i / N) - .10 * (i / N) ** 1.5 - (.0 if i < N else .0) )
    for s in (-1, 1):
        for j in range(M + 1):
            for i in range(N + 1):
                x, y, z_ = pt(i, j)
                if i == N and j in (1, 2): x -= .28
                V.append((x, y + s * .004, z_))
    for j in range(M):
        for i in range(N): fs += [(q(0, i, j), q(0, i + 1, j), q(0, i + 1, j + 1), q(0, i, j + 1)), (q(1, i, j), q(1, i, j + 1), q(1, i + 1, j + 1), q(1, i + 1, j))]
    rm = [(i, 0) for i in range(N)] + [(N, j) for j in range(M)] + [(i, M) for i in range(N, 0, -1)] + [(0, j) for j in range(M, 0, -1)]
    for a in range(len(rm)): b = rm[(a + 1) % len(rm)]; fs.append((q(0, *rm[a]), q(1, *rm[a]), q(1, *b), q(0, *b)))
    f = P().add(V, fs, CL, (.95, .95, .95), None, 70).out().box_uv()
    for c in f.bm.faces:
        z_ = c.calc_center_median(); u = (3.88 - z_.z) / h
        if .33 < u + .12 * (z_.x / w) ** 1.5 * -1 < .60 and abs(c.normal.y) > .5: c[f.m] = MAT.index(TR)
    f.paint(lambda q, n, c, w_: mul(c, .86 + .22 * cos(q[0] / w * 6.0) * (-1 if n.y < 0 else 1))); r = P()
    for z_ in (3.86, 3.20): r + hoop(.052, .010, 7, col=IRON).move(0, 0, z_)
    return p + f + r
def weaponrack():
    W, p = 1.5, P()
    for x in (-.72, .72): p + beam((x, .02, 0), (x, .02, 1.45), .09, .09, col=OLD, bev=.014) + box((x, 0, .05), (.12, .56, .10), 'p_wood', OLD, .014) + beam((x, .24, .08), (x, .04, .50), .05, .05, col=OLD, bev=0)
    for z_, y in ((.42, -.04), (1.12, -.04)): p + box((0, y, z_), (W + .06, .055, .10), 'p_wood', PLANK, .010)
    for z_ in (.42, 1.12):
        for i in range(5): p + tube([(-.58 + i * .29, -.05, z_ + .0), (-.58 + i * .29, -.14, z_ + .01), (-.58 + i * .29, -.155, z_ + .05)], [.013, .012, .010], 4, 'p_iron', IRON, up=(1, 0, 0), sharp=40)
    return p
def weaponrack_full():                   # with light copies of weapons, only to look at
    p = weaponrack(); S = Matrix.Identity(4)
    def put(q, x, z_, tilt=0): p + q.rot(90, 'Z').rot(tilt, 'X').move(x, -.115, z_)
    sw = lambda c: loft([[(.034, 0, .10), (0, .007, .10), (-.034, 0, .10), (0, -.007, .10)], [(.028, 0, .72), (0, .006, .72), (-.028, 0, .72), (0, -.006, .72)], [(0, 0, .86)]], 'p_steel', STEEL, sharp=12).box_uv() + box((0, 0, .09), (.17, .024, .024), 'p_gold', GOLD) + lathe([(.017, -.08), (.017, .08)], 6, 'p_wrap', c, wrap=1) + ball(.026, 'p_gold', GOLD, 6, 2).move(0, 0, -.10)
    sh = lambda L: lathe([(.017, 0), (.016, L)], 6, 'p_wood', WOOD, sharp=60)
    for x, c in ((-.58, RED), (.29, (.16, .24, .34))): p + sw(c).rot(180, 'X').move(x, -.125, 1.27)
    ax = P()
    for s in (1, -1): ax + loft([[(s * .012, .013, 1.14), (s * .012, .013, 1.26), (s * .012, -.013, 1.26), (s * .012, -.013, 1.14)], [(s * .10, .009, 1.09), (s * .10, .009, 1.31), (s * .10, -.009, 1.31), (s * .10, -.009, 1.09)], [(s * .155, 0, 1.06), (s * .155, 0, 1.34), (s * .155, 0, 1.34), (s * .155, 0, 1.06)]], 'p_steel', STEEL, sharp=20, jc=lambda i, j: (BRIGHT if i == 1 else STEEL, 0)).weld().box_uv()
    p + (sh(1.33) + ax + band(1.12, 1.28, .026, 'p_iron', IRON, 6, .004)).rot(5, 'X').move(-.29, -.25, .02)
    p + (sh(1.55) + ridge([(1.55, .012, .010, .3), (1.62, .042, .010, .35)], tip=(0, 0, 1.82)).rot(90) + band(1.50, 1.56, .022, 'p_gold', GOLD, 6, .003)).rot(4, 'X').move(0, -.25, .02)
    m = sh(.62) + lathe([(.03, .60), (.075, .66), (.085, .72), (.06, .78), (0, .81)], 6, 'p_iron', IRON, sharp=30); p + m.rot(180, 'X').move(.58, -.125, 1.22); return p
def wheelp(R=.42, w=.07, n=12, hub=.075, sp=8, bands=True):
    """in the xz plane, axle along y, middle at 0"""
    p = loft([[(cos(a) * r, sin(a) * r, z_) for a in [i * 2 * pi / n for i in range(n)]] for r, z_ in ((R - .075, -w / 2), (R - .012, -w / 2), (R - .012, w / 2), (R - .075, w / 2), (R - .075, -w / 2))], 'p_wood', PLANK, cap=(False, False), sharp=35).weld(); t = loft([[(cos(a) * r, sin(a) * r, z_) for a in [i * 2 * pi / n for i in range(n)]] for r, z_ in ((R - .014, -w / 2 + .006), (R, -w / 2 + .006), (R, w / 2 - .006), (R - .014, w / 2 - .006), (R - .014, -w / 2 + .006))], 'p_iron', IRON, cap=(False, False), sharp=35).weld()
    s = P()
    for i in range(sp // 2): a = (i + .5) * 2 * pi / sp; s + beam((-cos(a) * (R - .06), -sin(a) * (R - .06), 0), (cos(a) * (R - .06), sin(a) * (R - .06), 0), .034, .034, col=OLD, bev=0)
    h = lathe([(.030, -w * .95), (hub * .8, -w * .9), (hub, -w * .5), (hub, w * .5), (hub * .8, w * .9), (.030, w * .95)], 8, 'p_wood', PLANK, sharp=35).wear(.7, lambda f: .1 < abs(f.normal.z) < .95)
    if bands: h + band(-w * .62, -w * .42, hub * 1.06, 'p_iron', IRON, 8, .003) + band(w * .42, w * .62, hub * 1.06, 'p_iron', IRON, 8, .003)
    return (p + t + s + h).rot(90, 'X')
def wheel(): return wheelp().rot(-8, 'X', (0, 0, -.42)).move(0, 0, .42)
def cart():
    p = P(); L, W, z0 = 1.7, .92, .62
    p + box((0, 0, z0), (L, W, .05), 'p_plank:m', PLANK, .008)
    for s in (1, -1):
        for k, z_ in ((0, .13), (1, .29)): p + box((0, s * (W / 2 - .02), z0 + z_), (L, .035, .135), 'p_wood', mul(PLANK, 1.05 - .12 * k), .008)
        for x in (-.72, 0, .72): p + box((x, s * (W / 2 + .015), z0 + .17), (.06, .04, .46), 'p_wood', OLD, 0)
        p + wheelp(.44, .065, 12, .07, 8, False).move(-.08, s * (W / 2 + .13), .44) + beam((.70, s * (W / 2 - .12), z0 - .04), (1.95, s * .30, .52), .055, .055, col=OLD, bev=0)
    for z_ in (.13, .29): p + box((-L / 2 + .02, 0, z0 + z_), (.035, W - .08, .135), 'p_wood', PLANK, 0)
    p + pole((-.08, -W / 2 - .16, .44), (-.08, W / 2 + .16, .44), .032, 6, col=OLD) + box((-.08, 0, .54), (.14, W - .06, .12), 'p_wood', OLD, 0) + pole((1.92, -.34, .525), (1.92, .34, .525), .024, 6, col=OLD) + beam((.78, 0, z0 - .02), (.86, 0, 0), .05, .05, col=OLD, bev=0)
    return p.move(-.2, 0, 0)
def anvil():
    st = lathe([(.215, 0), (.205, .04), (.195, .36), (.185, .37)], 9, 'p_wood', (.46, .32, .21), sharp=40).paint(lambda q, n, c, w: (.80, .62, .40) if n.z > .7 else mul(c, 1 + .4 * nz((q[0] * 3, q[1] * 3, q[2]), 7))) + band(.27, .315, .206, 'p_iron', IRON, 9, .005, ph=0); I = (.42, .43, .48)
    sec = lambda z_, x0, x1, d: [(x0, -d, z_), (x1, -d, z_), (x1, d, z_), (x0, d, z_)]
    b = loft([sec(.365, -.15, .15, .105), sec(.405, -.14, .14, .095), sec(.45, -.080, .080, .055), sec(.51, -.075, .080, .052), sec(.565, -.17, .13, .075), sec(.655, -.18, .135, .080)], 'p_iron', I, sharp=30).box_uv().bevel(.009, 25); h = loft([[(.12, y, z_) for y, z_ in ((-.066, .575), (.066, .575), (.074, .652), (-.074, .652))], [(.23, y, z_) for y, z_ in ((-.040, .600), (.040, .600), (.056, .650), (-.056, .650))], [(.34, 0, .648)]], 'p_iron', I, sharp=30).box_uv(); return st + b + h
def cage():                              # hangs on a chain, floor at 0; middle of the ring at 2.02
    n = 8; R = .42; p = lathe([(R + .03, 0), (R + .04, .02), (R + .04, .06), (R + .01, .07)], n, 'p_iron', IRON, sharp=30).wear(.9, lambda f: .3 < f.normal.z < .95) + lathe([(R - .02, .068), (R - .02, .075)], n, 'p_plank:m', OLD, cap=(False, True)); b = P()
    for i in range(n): a = i * 2 * pi / n; c, d = cos(a), sin(a); b + tube([(c * R, d * R, .05), (c * R * 1.04, d * R * 1.04, .8), (c * R, d * R, 1.42), (c * R * .62, d * R * .62, 1.74), (c * .03, d * .03, 1.90)], .0155, 4, 'p_iron', DARK, up=(-d, c, 0), sharp=30, ph=.5)
    for z_, k in ((.80, 1.05), (1.42, 1.01)): b + hoop(R * k, .020, n, col=IRON, sq=1.5).move(0, 0, z_)
    lk = box((R * 1.05, 0, .80), (.05, .09, .12), 'p_iron', (.44, .45, .50), .008); return (p + b).rot(22.5) + lk + ball(.06, 'p_iron', IRON, 7, 3).move(0, 0, 1.90) + hoop(.055, .014, 8, col=IRON).rot(90, 'X').move(0, 0, 2.0)

GROUND = dict(ao=.30, strength=.85, ground=0); AIR = dict(ao=.25, strength=.85)
if __name__ == '__main__':
    todo = [barrel, barrel_boom, crate, table, stool, bench, haybale, dummy_post, dummy_body, dummy_arms, dummy_head, target, pumpkin, melon, cabbage, log, candle, brazier, torch_wall, torch_stand, banner, flagpole, weaponrack, weaponrack_full, wheel, cart, anvil, cage]; pick = sys.argv[1:]
    air = (torch_wall, banner, dummy_arms, dummy_head, dummy_body, cage)
    for f in todo:
        if pick and f.__name__ not in pick: continue
        k = dict(AIR if f in air else GROUND)
        if f in (pumpkin, melon, cabbage, candle, crate): k['ao'] = .10 if f is not crate else .16
        ship('prop/' + f.__name__, f(), **k)
    if not pick: report('props1')
    k = len(SHOWN); sheet('props1.png' if not pick else 'one.png', cols=min(5, k) if k < 27 else 6, size=(1300, 1080) if not pick else (1250, 420 * -(-k // 5)), samples=8)
