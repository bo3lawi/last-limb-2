"""Things in the arena, second part: graves, statue, pillars, gate, war engines, tent, throne, bones, gallows, spectators."""
from props_parts import *
from props_props1 import coals, torch_head, CL, TR, OLD, PLANK
ST = (.62, .61, .60); STD = (.46, .46, .48); MOSS = (.36, .44, .24)
def stony(p, moss=.6, z1=.5, seed=0):
    """uneven stone: spots, moss from below and on top"""
    return p.paint(lambda q, n, c, w: mix(mul(c, 1 + .30 * nz(q, 5, seed) - .16 * (n.z < -.3)), MOSS, moss * smooth(-.05, .45, nz(q, 4, seed + 3) + .55 * (1 - smooth(0, z1, q[2])) + .25 * max(0, n.z) - .35)))
def block(c, s, col=ST, bev=.018, taper=1, mat='p_stone'):
    return box(c, s, mat, col, bev, taper, wear=.55)
def gravestone1():
    o = [(-.24, 0), (.24, 0), (.24, .60)] + [(cos(a) * .24, .62 + sin(a) * .21) for a in (.35, .9, pi / 2, pi - .9, pi - .35)] + [(-.24, .60)]; p = plate(o, -.07, .07, 'p_stone', ST).tr(Y0).bevel(.018, wear=.55)
    k = box((0, -.066, .60), (.045, .022, .26), 'p_stone', STD) + box((0, -.066, .645), (.17, .022, .045), 'p_stone', STD); t = P()
    for i, w in enumerate((.26, .20)): t + box((0, -.0665, .36 - i * .07), (w, .012, .022), 'p_stone', mul(STD, .8))
    return stony(p + k + t + block((0, 0, .05), (.62, .30, .11), STD)).rot(3, 'Y').rot(-3, 'X')
def gravestone2():                       # wheel cross
    p = P(); w = .07
    o = [(-.10, 0), (.10, 0), (.075, .62), (.30, .60), (.30, .76), (.075, .74), (.09, 1.02), (-.09, 1.02), (-.075, .74), (-.30, .76), (-.30, .60), (-.075, .62)]; p + plate(o, -w, w, 'p_stone', ST).tr(Y0).bevel(.015, wear=.55)
    r = loft([[(cos(a) * q, y, .68 + sin(a) * q) for a in [i * pi / 5 for i in range(10)]] for q, y in ((.165, -.045), (.225, -.045), (.225, .045), (.165, .045), (.165, -.045))], 'p_stone', STD, cap=(False, False), sharp=35).weld().box_uv(); b = lathe([(.05, -.02), (.045, .02), (0, .035)], 7, 'p_stone', STD, sharp=50).rot(90, 'X').move(0, -.07, .68)
    return stony(p + r + b + block((0, 0, .08), (.46, .36, .17), STD, .02, .85)).rot(-5, 'Y')
def gravestone3():                       # broken slab with a sword stuck in the ground
    o = [(-.26, 0), (.26, 0), (.26, .40), (.14, .47), (.08, .42), (-.03, .56), (-.12, .54), (-.26, .70)]; p = plate(o, -.065, .065, 'p_stone', ST).tr(Y0).bevel(.014, wear=.55); q = plate([(-.17, 0), (.15, -.03), (.19, .10), (.05, .20), (-.08, .16)], -.05, .05, 'p_stone', ST).bevel(.013, wear=.55).rot(8, 'X').rot(35).move(.12, -.32, .055)
    t = P()
    for i, w in enumerate((.30, .24, .12)): t + box((-.02 - .04 * (i == 2), -.0655, .34 - i * .075), (w, .012, .024), 'p_stone', mul(STD, .8))
    p = stony(p + t + q); s = P()
    s + box((0, 0, .36), (.045, .012, .72), 'p_steel', (.55, .50, .46), 0) + box((0, 0, .73), (.20, .028, .030), 'p_iron', IRON, .005) + lathe([(.017, .74), (.017, .87)], 6, 'p_wrap', LEATHER, wrap=1) + ball(.028, 'p_iron', IRON, 6, 3).move(0, 0, .895); return (p + s.rot(9, 'Y').rot(-6, 'X').move(-.42, -.18, 0)).rot(4, 'X')
def coffin():                            # lies, the lid a little aside; length along x
    o = lambda k: [(-1.0 * k, -.22 * k), (-.45 * k, -.36 * k), (1.0 * k, -.20 * k), (1.0 * k, .20 * k), (-.45 * k, .36 * k), (-1.0 * k, .22 * k)]; w = (.40, .27, .18)
    b = plate(o(.95), 0, .34, 'p_wood', w, 38, o(1)); 
    for f in b.bm.faces:
        if f.normal.z > .9:
            r = bmesh.ops.inset_region(b.bm, faces=[f], thickness=.035, depth=0); bmesh.ops.inset_region(b.bm, faces=[f], thickness=.002, depth=-.24)
            for i in range(3): f[b.c[i]] = (.10, .07, .06)[i]
            f[b.w] = 0; break
    b.bm.normal_update(); b.grain(0); l = plate(o(1.02), 0, .055, 'p_wood', mul(w, 1.15), 38, o(.98)).bevel(.010).grain(0, (.3, .7, 0)); k = P()
    k + box((-.45, 0, .063), (.62, .070, .020), 'p_iron', IRON, .004) + box((-.55, 0, .063), (.070, .34, .020), 'p_iron', IRON, .004)
    for x, y in ((-.9, .16), (-.9, -.16), (-.42, .29), (-.42, -.29), (.9, .15), (.9, -.15), (.25, .23), (.25, -.23)): k + rivet((x, y, .055), (0, 0, 1), .017, 'p_iron', IRON)
    h = P()
    for x in (-.5, .45): h + hoop(.055, .011, 7, col=IRON).rot(80, 'X').move(x, -.345 + .06 * (x > 0), .20)
    return b + (l + k).rot(9).rot(3, 'Y').move(.05, .13, .355) + h
def statue_knight():                     # rests on his sword, 2.5 m with the plinth
    p = block((0, 0, .10), (.95, .95, .20), STD, .03) + block((0, 0, .36), (.74, .74, .34), ST, .025) + block((0, 0, .56), (.86, .86, .08), STD, .022) + box((0, -.375, .36), (.46, .03, .19), 'p_stone', STD, .010); z = .60; F = P(); c = (.66, .65, .64)
    L = lambda pr, sx, sy, x, y, n=8, **k: lathe(pr, n, 'p_stone', c, sx, sy, ph=.5, sharp=45, **k).move(x, y, z)
    for s in (1, -1):
        F + box((s * .125, -.05, z + .04), (.12, .26, .08), 'p_stone', c, .018, (.8, .7)) + L([(.062, .05), (.070, .28), (.060, .40), (.074, .46), (.080, .55), (.095, .82)], 1, 1.05, s * .12, 0, 7)
        F + tube([(s * .23, 0, z + 1.36), (s * .32, -.05, z + 1.14), (s * .10, -.235, z + 1.00)], [.075, .060, .050], 7, 'p_stone', c, sharp=60) + ball(.105, 'p_stone', c, 8, 4, 1.05, 1.05, .82).move(s * .235, 0, z + 1.39)
    F + L([(.20, .62), (.185, .84), (.165, .98), (.200, 1.18), (.215, 1.32), (.150, 1.44), (.075, 1.48)], 1, .72, 0, 0, 9) + L([(.225, .60), (.20, .86), (.17, .90)], 1, .78, 0, 0, 9) + L([(.172, .93), (.178, .95), (.172, .985)], 1, .74, 0, 0, 9)
    F + L([(.075, 1.46), (.105, 1.50), (.112, 1.62), (.108, 1.70), (.075, 1.785), (0, 1.81)], 1, 1.1, 0, 0, 9) + box((0, -.112, z + 1.645), (.14, .035, .016), 'p_soft', (.16, .16, .18)) + box((0, -.122, z + 1.57), (.018, .022, .13), 'p_stone', c) + box((0, 0, z + 1.80), (.022, .20, .07), 'p_stone', c, .008)
    cl = loft([[(x * .20, .10 + .045 * (1 - abs(x)), z + 1.42) for x in (-1, 0, 1)] + [(x * .20, .07, z + 1.42) for x in (1, 0, -1)], [(x * .26, .17 + .05 * (1 - abs(x)), z + .80) for x in (-1, 0, 1)] + [(x * .24, .12, z + .80) for x in (1, 0, -1)], [(x * .33, .22 + .05 * (1 - abs(x)), z + .03) for x in (-1, 0, 1)] + [(x * .30, .14, z + .03) for x in (1, 0, -1)]], 'p_stone', mul(c, .92), sharp=50).box_uv()
    sw = box((0, -.26, z + .47), (.075, .024, .90), 'p_stone', c, .008) + box((0, -.26, z + .93), (.30, .040, .045), 'p_stone', c, .010) + lathe([(.021, z + .93), (.021, z + 1.10)], 6, 'p_stone', c).move(0, -.26, 0) + ball(.038, 'p_stone', c, 7, 3).move(0, -.26, z + 1.13)
    return stony(p + F + cl + sw, .55, .9)
def drum(z0, z1, r0, r1, n=12, col=ST):
    b = .022; return lathe([(r0 - b, z0), (r0, z0 + b), (r1, z1 - b), (r1 - b, z1)], n, 'p_stone:l', col, sharp=30).wear(.45, lambda f: .2 < abs(f.normal.z) < .95)
def base():
    return block((0, 0, .13), (1.10, 1.10, .26), STD, .035, mat='p_stone:l') + lathe([(.50, .25), (.53, .29), (.53, .36), (.46, .42)], 12, 'p_stone:l', ST, sharp=30)
def pillar():                            # 4.2 m high, .40 thick
    p = base() + drum(.40, 1.38, .425, .405) + drum(1.38, 2.42, .405, .39) + drum(2.42, 3.45, .39, .37); p + lathe([(.37, 3.42), (.43, 3.50), (.43, 3.57), (.40, 3.60), (.56, 3.86), (.56, 3.92)], 12, 'p_stone:l', ST, sharp=30) + block((0, 0, 4.05), (1.16, 1.16, .28), STD, .035, mat='p_stone:l')
    return stony(p, .5, 1.3)
def pillar_broken():
    p = base() + drum(.40, 1.38, .425, .405).move(0, 0, 0); q = drum(1.38, 2.35, .405, .39); k = Vector((.35, -.2, 1)).normalized(); r = bmesh.ops.bisect_plane(q.bm, geom=q.bm.verts[:] + q.bm.edges[:] + q.bm.faces[:], plane_co=(0, 0, 1.92), plane_no=k, clear_outer=True)
    e = [x for x in r['geom_cut'] if isinstance(x, bmesh.types.BMEdge)]; f = bmesh.ops.contextual_create(q.bm, geom=e)['faces']
    r = bmesh.ops.poke(q.bm, faces=f)
    for i, x in enumerate(r['faces']):
        x[q.m] = MAT.index('p_stone:l'); x[q.sm] = 15
        for c in range(3): x[q.c[c]] = (.72, .70, .67)[c]
    for v in r['verts']: v.co.z -= .16
    q.bm.normal_update(); d = drum(-.42, .42, .39, .385).rot(90, 'X').rot(28).move(1.0, -.45, .375); s = P()
    for x, y, a, c in ((.70, .35, .17, 1), (-.72, -.42, .13, 2), (-.55, .62, .10, 3), (.35, -.80, .12, 4)): s + ico(a, 'p_stone', ST, 1, 25).warp(lambda v, c=c: v * (1 + .5 * nz(v, 5, c))).move(x, y, a * .55)
    return stony(p + q + d + s, .5, 1.0)
def spikes():                            # palisade of sharpened stakes, 1.8 m wide, leaning towards -y
    p = P(); w = (.52, .36, .23)
    for i in range(7):
        x = -.78 + i * .26; h = 1.25 + .16 * nz((i * 1.7, 2, 3), 1.3); q = lathe([(.060, 0), (.055, h * .5), (.052, h - .24), (0, h)], 6, 'p_wood', mul(w, 1 + .2 * nz((i * 2.3, 0, 1), 1)), sharp=45); q.paint(lambda a, n, c, k, h=h: mix(mul(c, 1), (.86, .66, .42), 1 if n.z > .12 else 0)); p + q.rot(38, 'X').rot(8 * nz((i, 5, 2), 1.7), 'Y').move(x, .40, 0)
    p + pole((-.95, .06, .42), (.95, .06, .42), .052, 6, col=OLD); 
    for s in (1, -1): p + pole((s * .66, .45, .92), (s * .66, -.02, 0), .045, 6, col=OLD); 
    for i in range(7): p + hoop(.062, .012, 6, 'p_wrap', (.62, .50, .32), sq=2).rot(38, 'X').move(-.78 + i * .26, .075, .43) if i % 2 == 0 else None
    return p
def portcullis():                        # moving part: 2.6 wide, 3.0 high, the points at 0
    p = P(); W, H = 2.6, 3.0
    for i in range(7):
        x = -W / 2 + .13 + i * (W - .26) / 6; p + box((x, 0, H / 2 + .13), (.085, .070, H - .26), 'p_iron', IRON, .010) + loft([ring(4, .058, .27, ph=.5), ring(4, .066, .20, ph=.5), [(x * 0, 0, 0)]], 'p_iron', (.52, .53, .58), sharp=30).move(x, 0, 0)
    for z in (.55, 1.12, 1.69, 2.26, 2.83):
        p + box((0, -.030, z), (W, .040, .085), 'p_iron', DARK, .008)
        for i in range(7): p + rivet((-W / 2 + .13 + i * (W - .26) / 6, -.048, z), (0, -1, 0), .022, 'p_iron', (.52, .53, .58), n=4)
    return p
def gate_frame():                        # opening 2.7 wide, 3.1 high to the top of the arch
    p = P(); w = 1.35; bz = [(0, .62), (.62, 1.18), (1.18, 1.80)]
    for s in (1, -1):
        for i, (a, b) in enumerate(bz): t = .62 if i % 2 == 0 else .50; p + block((s * (w + t / 2), 0, (a + b) / 2), (t, .72, b - a - .012), mul(ST, 1 + .08 * nz((i, s, 1), 2.1)), .028, mat='p_stone:l')
        p + block((s * (w + .32), 0, 1.90), (.76, .80, .19), STD, .028, mat='p_stone:l')
    n = 9; zc = 2.0; R = lambda a, r: (cos(a) * r, zc + sin(a) * r * .82)
    for i in range(n):
        a, b = i * pi / n + .012, (i + 1) * pi / n - .012; k = i == n // 2; r1 = 1.88 if not k else 2.02; o = [R(a, 1.35 if not k else 1.30), R(b, 1.35 if not k else 1.30), R(b, r1), R(a, r1)]
        p + plate(o, -.36 if not k else -.42, .36, 'p_stone:l', mul(ST if not k else STD, 1 + .10 * nz((i, 3, 1), 1.9))).tr(Y0).bevel(.028, wear=.55)
    stony(p, .5, 1.5); sk = skull().scale(1.75).rot(8, 'X').move(0, -.50, 3.18); return p + sk
def skull(jaw=True, low=False):
    """looks towards -y, middle at 0, .2 high"""
    c = BONE
    if low:                                      # one of many: the same shape without the small bevels
        p = lathe([(.050, -.055), (.086, .020), (.076, .080), (0, .118)], 7, 'p_bone', c, .92, 1.12, ph=.5, sharp=75).move(0, .012, 0) + box((0, -.055, -.045), (.092, .075, .070), 'p_bone', c, 0, (1.12, 1.0))
        return p
    p = lathe([(.045, -.055), (.072, -.02), (.086, .030), (.080, .075), (.048, .108), (0, .118)], 8, 'p_bone', c, .92, 1.12, ph=.5, sharp=70).move(0, .012, 0); f = box((0, -.055, -.045), (.092, .075, .070), 'p_bone', c, .012, (1.12, 1.0)); p + f
    if jaw: p + box((0, -.050, -.098), (.080, .070, .030), 'p_bone', mul(c, .92), .010)
    return p
def skullpile():
    p = P()
    at = [(0, -.30, .09, 0, 0), (.24, -.20, .09, 40, 6), (-.24, -.22, .09, -30, -5), (.30, .08, .09, 100, 0), (-.30, .06, .09, -80, 8), (.02, .26, .09, 170, 0), (.12, -.12, .255, 14, -8), (-.13, -.10, .255, -22, 5), (.0, .10, .255, 160, 0), (0, -.04, .42, 4, -4)]
    for x, y, z, a, b in at: p + skull(z > .3, z < .3 and not (x == 0 and z < .1)).rot(b, 'Y').rot(a).move(x, y, z)
    for a, x, y in ((25, .16, -.44), (-50, -.32, -.40), (80, .46, -.12)):
        q = lathe([(.013, -.13), (.013, .13)], 5, 'p_bone', BONE, sharp=60, cap=(False, False))
        for s in (1, -1): q + ball(.022, 'p_bone', BONE, 5, 1).move(.012, 0, s * .135) + ball(.022, 'p_bone', BONE, 5, 1).move(-.012, 0, s * .135)
        p + q.rot(90, 'Y').rot(a).move(x, y, .026)
    return p.paint(lambda q, n, c, w: mix(c, (.42, .30, .20), .5 * smooth(-.1, .5, nz(q, 9, 2) + .4 * (1 - smooth(0, .25, q[2])))))
def catapult_far():                      # to be seen from far away
    p = P(); w = OLD
    for s in (1, -1):
        p + beam((s * .75, -1.7, .45), (s * .75, 1.7, .45), .20, .24, col=w, bev=.02) + beam((s * .72, -.95, .50), (s * .62, .05, 2.05), .16, .16, col=w, bev=0) + beam((s * .72, 1.0, .50), (s * .62, .05, 2.05), .16, .16, col=w, bev=0)
        for y in (-1.25, 1.25): p + lathe([(.42, -.07), (.45, -.05), (.45, .05), (.42, .07)], 10, 'p_wood', PLANK, sharp=35).rot(90, 'Y').move(s * .98, y, .45) + lathe([(.10, -.11), (.10, .11)], 6, 'p_iron', IRON).rot(90, 'Y').move(s * .98, y, .45)
    for y in (-1.6, 0, 1.6): p + beam((-.8, y, .45), (.8, y, .45), .18, .18, col=w, bev=0)
    p + beam((-.85, .05, 2.08), (.85, .05, 2.08), .20, .20, col=w, bev=.02) + pole((-.85, .15, .72), (.85, .15, .72), .15, 8, 'p_wrap', (.62, .50, .32)) + beam((0, .15, .70), (0, 1.75, 2.55), .16, .18, col=PLANK, bev=.02, taper=.7)
    c = lathe([(.10, 0), (.30, .08), (.38, .24), (.33, .24), (.0, .10)], 9, 'p_wood', PLANK, sharp=35, cap=(True, False)).rot(-50, 'X').move(0, 1.78, 2.60) + ico(.25, 'p_stone', ST, 1, 20).move(0, 1.63, 2.80); return p + c
def tent():                              # round pavilion, 3.4 wide, 3.6 high, open to -y
    n = 12; R = 1.6; H = 1.75; p = P(); fs = P()
    def strip(prof, th, shut=lambda j: True):
        q = P()
        for j in range(n):
            if not shut(j): continue
            a, b = [(j + k - .5) * 2 * pi / n - pi / 2 for k in (0, 1)]; w = loft([[(cos(t) * (r - d), sin(t) * (r - d), z_) for t, d in ((a, 0), (b, 0), (b, th), (a, th))] for r, z_ in prof], CL if j % 2 else TR, (.95, .95, .95), sharp=30).box_uv(); q + w
        return q
    p + strip([(R, 0), (R * .985, H)], .02, lambda j: j != 0) + strip([(R * 1.05, H - .02), (R * .60, H + .72), (R * .22, H + 1.42), (.05, H + 1.75)], .02) + strip([(R * 1.055, H - .24), (R * 1.055, H + .01)], .02)
    fl = P()
    for s in (1, -1): fl + loft([[(s * .42, -R * .96, 0), (s * .42, -R * .96 + .02, 0), (s * .78, -R * 1.22, 0), (s * .78, -R * 1.22 - .02, 0)], [(s * .42, -R * .96, H * .55), (s * .42, -R * .96 + .02, H * .55), (s * .62, -R * 1.10, H * .55), (s * .62, -R * 1.10 - .02, H * .55)], [(s * .30, -R * .97, H), (s * .30, -R * .97 + .02, H), (s * .42, -R * .98, H), (s * .42, -R * .98 - .02, H)]], CL, (.9, .9, .9), sharp=60).box_uv()
    p.paint(lambda q, n_, c, w: mul(c, .84 + .22 * smooth(0, H, q[2]) + .10 * nz(q, 2.2))); p + fl + pole((0, 0, 0), (0, 0, H + 1.95), .045, 6, col=OLD) + lathe([(.035, H + 1.93), (.075, H + 1.99), (.035, H + 2.06), (0, H + 2.18)], 7, 'p_gold', GOLD, sharp=40)
    for j in range(0, n, 2): a = (j + .5) * 2 * pi / n - pi / 2; p + pole((cos(a) * R * 1.03, sin(a) * R * 1.03, H - .05), (cos(a) * R * 1.45, sin(a) * R * 1.45, 0), .010, 4, 'p_wrap', (.70, .60, .42)) + beam((cos(a) * R * 1.45, sin(a) * R * 1.45, 0), (cos(a) * R * 1.50, sin(a) * R * 1.50, .18), .04, .04, col=OLD, bev=0)
    return p
def campfire():
    p = P()
    for i in range(10): a = i * 2 * pi / 10; k = .085 + .02 * nz((i, 1, 1), 1.7); p + ico(k, 'p_stone', mul(ST, .8 + .1 * (i % 3)), 1, 25).warp(lambda v, i=i: v * (1 + .5 * nz(v, 7, i))).scale(1.2, 1, .85).move(cos(a) * .40, sin(a) * .40, k * .6)
    for i in range(5): a = i * 72 + 10; q = pole((.33, 0, .035), (-.06, .02, .34), .045, 6, col=(.34, .23, .16), r1=.038); q.paint(lambda c_, n, c, w: mix(c, (.95, .34, .08), .85 * smooth(.16, .34, c_[2]) * (n.z < .3)) if True else c); p + q.rot(a)
    return p + lathe([(.36, .0), (.30, .025), (0, .035)], 9, 'p_soft', (.13, .11, .11), cap=(True, False), sharp=60) + coals(.055, .22, 9)
def throne():
    p = P(); S = (.40, .39, .42); D = (.30, .29, .33)
    p + block((0, 0, .09), (1.5, 1.35, .18), D, .025) + block((0, .06, .26), (1.18, 1.10, .16), S, .022) + block((0, .06, .55), (.84, .74, .44), S, .022)
    o = [(-.46, 0), (.46, 0), (.50, 1.25), (.33, 1.42), (.22, 1.66), (0, 1.92), (-.22, 1.66), (-.33, 1.42), (-.50, 1.25)]; p + plate(o, -.10, .10, 'p_stone', S).tr(Y0).bevel(.022, wear=.55).move(0, .44, .34)
    for s in (1, -1):
        p + block((s * .46, .04, .72), (.17, .78, .78), D, .020) + box((s * .46, -.02, 1.135), (.21, .84, .07), 'p_gold', GOLD, .014) + ball(.085, 'p_gold', GOLD, 8, 4).move(s * .46, -.44, 1.16)
        p + loft([ring(4, .075, 1.55, ph=.5), ring(4, .065, 2.05, ph=.5), [(0, 0, 2.38)]], 'p_gold', GOLD, sharp=30).move(s * .50, .44, 0)
    c = plate([(-.30, .76), (.30, .76), (.30, 1.45), (0, 1.70), (-.30, 1.45)], -.32, -.27, CL, (.95, .95, .95), 30, [(-.27, .79), (.27, .79), (.27, 1.44), (0, 1.66), (-.27, 1.44)]).tr(Y0).tr(Matrix.Translation((0, 0, 0))); c.paint(lambda q, n, k, w: mul(k, .82 + .25 * abs(sin(q[0] * 12)) * abs(cos(q[2] * 9)) + .05)); p + c + box((0, -.02, .81), (.70, .72, .11), CL, (.95, .95, .95), .028, wear=.25)
    k = P()
    for i in range(3):
        for j in range(3): k + rivet((-.16 + i * .16, .318, .98 + j * .19), (0, -1, 0), .016, 'p_gold', GOLD, n=5)
    cr = plate([(-.17, 0), (.17, 0), (.21, .22), (.09, .11), (0, .27), (-.09, .11), (-.21, .22)], .0, .05, 'p_gold', GOLD).bevel(.008).tr(Y0).move(0, .345, 1.86); return p + k + cr + skull().scale(.95).rot(-6, 'X').move(.46, -.40, 1.335) if False else p + k + cr
def bell():                              # hangs from its ring at 0; .85 high, swings around x
    p = lathe([(.05, -.10), (.16, -.13), (.205, -.22), (.225, -.42), (.275, -.62), (.360, -.76), (.365, -.80), (.320, -.80), (.24, -.60), (.18, -.40), (.15, -.20), (0, -.16)], 12, 'p_gold', (.70, .50, .24), sharp=42, cap=(True, False)); r = P()
    for z, q in ((-.25, .212), (-.60, .272), (-.705, .332)): r + lathe([(q - .004, z - .018), (q + .012, z - .012), (q + .010, z + .010), (q - .012, z + .016)], 12, 'p_gold', (.80, .60, .30), sharp=50, cap=(False, False)).wear(.6)
    c = lathe([(0, -.90), (.050, -.87), (.055, -.82), (.022, -.77), (.016, -.30)], 7, 'p_iron', DARK, sharp=50); return p + r + c + hoop(.060, .020, 8, 'p_iron', IRON).rot(90, 'X').move(0, 0, -.04)
def gallows():
    p = P(); H = 1.0
    for i in range(6): p + box((0, -.80 + i * .32, H - .03), (2.2, .31, .06), 'p_wood', mul(PLANK, (.95, 1.05, .88, 1, .92, 1.08)[i]), .008)
    for x in (-1, 1):
        for y in (-.82, .82): p + box((x, y, (H - .06) / 2), (.13, .13, H - .06), 'p_wood', OLD, 0)
        p + beam((x, -.82, .08), (x, .82, H - .12), .07, .07, col=OLD, bev=0) + box((x, 0, H - .11), (.10, 1.8, .10), 'p_wood', OLD, 0)
    p + beam((.80, .55, 0), (.80, .55, 3.35), .18, .18, col=OLD, bev=.018) + beam((1.0, .55, 3.18), (-.55, .55, 3.18), .16, .16, col=OLD, bev=.018) + beam((.78, .55, 2.45), (.12, .55, 3.12), .10, .10, col=OLD, bev=0)
    r = (.78, .66, .42); p + tube([(-.32, .55, 3.10), (-.32, .55, 2.42)], .018, 5, 'p_wrap', r, sharp=60) + lathe([(.026, 2.28), (.038, 2.31), (.038, 2.42), (.024, 2.46)], 6, 'p_wrap', r, wrap=2, sharp=50).move(-.32, .55, 0) + hoop(.120, .017, 9, 'p_wrap', r).scale(1, 1.25, 1).rot(90, 'X').move(-.32, .55, 2.15)
    for x in (-.32,): p + lathe([(.090, 3.09), (.090, 3.27)], 6, 'p_wrap', r).rot(0).move(x, .55, 0)
    for i in range(3): p + box((-1.25 - i * .27, -.45, H - .24 - i * .27), (.30, .72, .055), 'p_wood', PLANK, .008)
    for y in (-.80, -.10): p + beam((-1.08, y, H - .12), (-2.05, y, .02), .055, .18, col=OLD, bev=0)
    return p
def chandelier():                        # hangs from 0; ring at -1.0
    p = P(); z = -1.0
    p + loft([[(cos(a) * r, sin(a) * r, z_) for a in [i * 2 * pi / 12 for i in range(12)]] for r, z_ in ((.48, z - .035), (.58, z - .035), (.58, z + .035), (.48, z + .035), (.48, z - .035))], 'p_wood', PLANK, cap=(False, False), sharp=35).weld() + hoop(.585, .012, 12, col=IRON, sq=2.5).move(0, 0, z)
    for i in range(2): p + beam((-.52, 0, z), (.52, 0, z), .06, .05, col=OLD, bev=0).rot(i * 90)
    for i in range(4): a = i * pi / 2 + pi / 4; p + tube([(cos(a) * .53, sin(a) * .53, z), (0, 0, -.12)], .010, 4, 'p_iron', DARK, sharp=60)
    for i in range(6):
        a = i * pi / 3; x, y = cos(a) * .53, sin(a) * .53; p + lathe([(.02, z + .03), (.060, z + .045), (.062, z + .058)], 6, 'p_iron', IRON).move(x, y, 0) + lathe([(.026, z + .05), (.026, z + .15), (.018, z + .155)], 6, 'p_soft', (.95, .89, .74), sharp=50).move(x, y, 0) + lathe([(0, z + .165), (.012, z + .185), (0, z + .235)], 5, 'p_glow', (1, .80, .36), sharp=80).move(x, y, 0)
    return p + hoop(.045, .013, 7, col=IRON).rot(90, 'X').move(0, 0, -.045) + ball(.045, 'p_iron', IRON, 6, 3).move(0, 0, -.12)

# ------------------------------------------------------------------ the crowd: seen from far, a few hundred of them
SK = slot('p_soft', 'skin'); HA = slot('p_soft', 'hair'); CO = slot('p_soft', 'cloth'); CT = slot('p_soft', 'trim')
def person(sit, arms, hat=0, wide=1.0, seed=0):
    """feet at 0 (sitting: the seat at 0, .45 above the feet); under 120 triangles"""
    p = P(); y = -.45 if sit else 0; z = .02 if sit else .88; g = (.95, .95, .95)
    # two legs, closer to people than one block
    for q in (1, -1):
        if sit: p + loft([[(q * .085 + x * .072, yy, zz) for x, yy, zz in R_] for R_ in ([(-1, .09, z), (1, .09, z), (1, .07, z + .13), (-1, .07, z + .13)], [(-1, -.37, z + .01), (1, -.37, z + .01), (1, -.40, z + .15), (-1, -.40, z + .15)], [(-.8, -.33, -.45), (.8, -.33, -.45), (.8, -.46, -.45), (-.8, -.46, -.45)])], CT, (.55, .52, .50), sharp=50, cap=(False, True))
        else: p + loft([[(q * (.085 + (.02 if zz == 0 else 0)) + x * k, y_ * k * 1.1, zz) for x, y_ in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for zz, k in ((0, .060), (.93, .064))], CT, (.55, .52, .50), sharp=50, cap=(True, False))
    p + lathe([(.185 * wide, z + (.03 if sit else -.02)), (.165 * wide, z + .20), (.205 * wide, z + .46), (.075, z + .60)], 6, CO, g, 1.05, .70, sharp=70, ph=.5)
    h = z + .72; hd = ball(.115, SK, (.97, .95, .93), 6, 3, .92, 1, 1.15).move(0, -.005, h); p + hd
    if hat == 0: p + lathe([(.126, h + .005), (.118, h + .09), (0, h + .150)], 6, HA, (.95, .95, .95), .95, 1.05, sharp=70).move(0, .022, 0)
    elif hat == 1: p + lathe([(.215, h + .055), (.120, h + .07), (.095, h + .155), (0, h + .165)], 7, CT, (.72, .70, .66), sharp=50)
    elif hat == 2: p + lathe([(.140, h - .13), (.138, h + .05), (0, h + .19)], 6, CO, (.72, .72, .74), .95, .92, sharp=70).move(0, .062, 0)
    s0 = z + .47
    for s in (1, -1):
        k = arms if arms != 'one' else ('up' if s > 0 else 'down'); A = (s * .19 * wide, 0, s0)
        B = {'up': (s * .30, -.05, s0 + .52), 'down': (s * .25, -.08, s0 - .42), 'clap': (s * .035, -.36, s0 - .02), 'lap': (s * .10, -.30, s0 - .30)}[k]
        p + tube([A, B], [.060, .040], 4, CO, g, sharp=50, cap=(True, False)) + between(lathe([(.044, 0), (.048, .05), (0, .10)], 4, SK, (.97, .95, .93), cap=(True, False)), B, Vector(B) * 2 - Vector(A))
    return p.paint(lambda q, n, c, w: mul(c, .80 + .25 * smooth(z - .5, z + .7, q[2])))
def spectator_0(): return person(True, 'lap')
def spectator_1(): return person(True, 'clap', 1, 1.12)
def spectator_2(): return person(True, 'one', 2)
def spectator_3(): return person(False, 'up')
def spectator_4(): return person(False, 'clap', 2, 1.1)
def spectator_5(): return person(False, 'one', 1)

GROUND = dict(ao=.40, strength=.85, ground=0); AIR = dict(ao=.25, strength=.85)
if __name__ == '__main__':
    todo = [gravestone1, gravestone2, gravestone3, coffin, statue_knight, pillar, pillar_broken, spikes, portcullis, gate_frame, catapult_far, tent, campfire, throne, bell, skullpile, gallows, chandelier, spectator_0, spectator_1, spectator_2, spectator_3, spectator_4, spectator_5]; pick = sys.argv[1:]
    for f in todo:
        if pick and f.__name__ not in pick: continue
        k = dict(AIR if f in (portcullis, bell, chandelier) or 'spect' in f.__name__ else GROUND)
        if f in (campfire, skullpile): k['ao'] = .12
        ship('prop/' + f.__name__, f(), **k)
    if not pick: report('props2')
    k = len(SHOWN); sheet('props2.png' if not pick else 'one.png', cols=min(5, k) if k < 24 else 6, size=(1300, 1000) if not pick else (1250, 420 * -(-k // 5)), samples=8)
