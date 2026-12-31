"""Weapons, second part: flail in pieces, rapier, scimitar, falx, cleaver, club, scythe, bow, arrow, throwing weapons and the special ones."""
from props_parts import *

def flail_handle():                      # the chain hangs on the ring at .43
    s = shaft(-.13, .37, .0175, WOOD, 7, (.06, .32)); g = grip(-.085, .075, .0200, .0205, (.24, .22, .28), 7, swell=.05, rings=3)
    c = lathe([(.021, .300), (.0255, .306), (.0255, .372), (.018, .386), (.010, .398)], 7, 'p_iron', IRON, sharp=35).wear(.8, lambda f: abs(f.normal.z) > .35)
    r = tube([(0, sin(a * pi / 3) * .019, .413 + cos(a * pi / 3) * .019) for a in range(6)], .0058, 4, 'p_iron', (.50, .51, .56), up=(1, 0, 0), cap=(False, False), sharp=60, ph=.5); r = ringtube(.0195, .0060, 7, (.50, .51, .56)).tr(YZ).move(0, 0, .413)
    return weapon(s + g + c + r + band(.30, .318, .0285, 'p_iron', IRON, 7, .004, ph=0) + band(-.150, -.105, .0245, 'p_iron', IRON, 7, .007, ph=0))
def ringtube(R, r, n, col, m=4, mat='p_iron', sy=1):
    """closed ring in the xy plane"""
    V = []; F = []
    for i in range(n):
        a = i * 2 * pi / n
        for k in range(m):
            b = (k + .5) * 2 * pi / m; q = R + cos(b) * r; V.append((cos(a) * q, (sin(a) * q) * sy, sin(b) * r))
    for i in range(n):
        for k in range(m): F.append((i * m + k, ((i + 1) % n) * m + k, ((i + 1) % n) * m + (k + 1) % m, i * m + (k + 1) % m))
    return P().add(V, F, mat, col, None, 50).out()
def flail_link():                        # one link, along z, .056 long, the next one turned by 90 degrees
    return weapon(ringtube(.0145, .0052, 8, (.46, .47, .52)).scale(1, 1.62, 1).tr(YZ).rot(90, 'X').rot(90, 'Y').rot(90, 'X')) if False else weapon(ringtube(.0145, .0052, 8, (.46, .47, .52)).scale(1.62, 1, 1).rot(90, 'Y'))
def flail_ball():                        # middle of the ball at 0, the ring towards -z (the chain)
    b = ball(.062, 'p_iron', (.38, .39, .44), 9, 5, sharp=50); e = band(-.010, .010, .068, 'p_iron', (.50, .51, .56), 9, .004, ph=0); sp = P()
    ds = [(cos(a) * cos(h), sin(a) * cos(h), sin(h)) for a, h in [(i * pi / 3, 0) for i in range(6)] + [(i * 2 * pi / 3 + .5, .85) for i in range(3)] + [(i * 2 * pi / 3 + .5, -.80) for i in range(3)] + [(0, pi / 2)]]
    for d in ds: sp + between(lathe([(.0165, 0), (0, .050)], 5, 'p_steel', (.74, .76, .82), sharp=60).paint(lambda q, n, c, w: mul(c, .55 + .5 * smooth(.06, .105, Vector(q).length))), Vector(d) * .055, Vector(d))
    return weapon(b + e + sp + ringtube(.013, .0050, 6, (.50, .51, .56)).tr(YZ).move(0, 0, -.070))

def rapier():
    b = ridge([(.080, .0150, .0085, .3), (.24, .0145, .0080, .3), (.60, .0120, .0066, .3), (.92, .0090, .0052, .3)], tip=(0, 0, 1.06))
    cup = loft([ring(9, r, zz) for r, zz in ((.014, .078), (.040, .082), (.058, .066), (.062, .046), (.057, .046), (.050, .062), (.030, .073), (.012, .070))], 'p_gold', GOLD, sharp=32).wear(1, lambda f: f.calc_center_median().z < .05 and abs(f.normal.z) > .7)
    q = cross(.074, .105, .0085, .016, 'p_gold', GOLD, 1.7, 5); kb = tube([(0, .050, .050), (0, .062, .015), (0, .056, -.040), (0, .030, -.082), (0, .008, -.092)], [.0062, .0070, .0070, .0062, .005], 5, 'p_gold', GOLD, up=(1, 0, 0), sharp=50)
    pm = lathe([(.008, -.128), (.0195, -.116), (.0215, -.100), (.014, -.084)], 8, 'p_gold', GOLD, ph=.5, sharp=35).wear(.7, lambda f: f.normal.z < -.4)
    return weapon(b + cup + q + kb + pm + grip(-.088, .072, .0130, .0155, (.13, .13, .20)))
def scimitar():
    st = [((.021, .085), (-.020, .085), .0095, .5), ((.026, .25), (-.017, .25), .0090, .5), ((.024, .45), (-.024, .455), .0086, .52), ((.011, .62), (-.050, .635), .0082, .55), ((-.022, .77), (-.088, .765), .0074, .6), ((-.072, .875), (-.112, .835), .0056, .7)]
    b = sabre(st, tip=(-.150, .930)); g = grip(-.075, .070, .0145, .0175, (.10, .30, .28))
    pm = tube([(0, .002, -.066), (0, .004, -.092), (0, .018, -.118), (0, .040, -.124)], [.016, .021, .019, .009], 7, 'p_gold', GOLD, up=(1, 0, 0), sharp=45)
    c = cross(.082, .078, .0115, .022, 'p_gold', GOLD, 1.5); L = P()
    for k in (1, -1): L + dplate([(-.016, .086), (.016, .086), (.012, .125), (0, .150), (-.012, .125)], .006, .003, 'p_gold', GOLD, .002).tr(YZ).move(k * .0098, 0, 0) + gem((k * .016, 0, .083), (k, 0, 0), .010, (.10, .62, .52))
    return weapon(b + g + pm + c + L)
def falx():
    st = [((.022, .335), (-.022, .335), .0115, .42), ((.024, .52), (-.022, .53), .0110, .42), ((.036, .70), (-.012, .725), .0104, .45), ((.070, .86), (.026, .900), .0095, .5), ((.128, .985), (.094, 1.040), .0080, .55)]
    b = sabre(st, tip=(.225, 1.085)); s = shaft(-.42, .345, .0180, DWOOD, 7, (-.35, .1, .27), sy=1.15)
    so = lathe([(.021, .250), (.0255, .258), (.0245, .350), (.016, .375)], 7, 'p_iron', IRON, .9, 1.2, sharp=35).wear(.8, lambda f: abs(f.normal.z) > .3)
    return weapon(b + s + so + grip(-.085, .085, .0205, .0235, (.40, .30, .20), 7, rings=3) + grip(-.375, -.20, .0205, .0235, (.40, .30, .20), 7, rings=3) + band(-.44, -.395, .0235, 'p_iron', IRON, 7, .006, 1.1, ph=0))
def cleaver():
    p = [(-.024, .088), (.030, .088), (.082, .120), (.088, .250), (.084, .395), (.040, .425), (-.030, .405), (-.026, .22)]
    R = lambda x, q: [(x, y, zz) for y, zz in q]; i = [(-.022, .092), (.024, .092), (.055, .126), (.060, .250), (.057, .385), (.036, .405), (-.026, .392), (-.023, .22)]
    b = loft([R(-.0075, i), R(0, p), R(.0075, i)], 'p_steel', (.62, .64, .68), sharp=18, jc=lambda a, j: (BRIGHT if j in (2, 3) else (.70, .72, .76), 0)).box_uv()
    b.paint(lambda q, n, c, w: mix(mul(c, .9 + .2 * nz(q, 12, 3)), (.42, .10, .09), .55 * smooth(.02, .4, nz(q, 11, 8) + .9 * smooth(.055, .09, q[2]) - .25)))
    h = lathe([(.012, -.0085), (.012, .0085)], 7, 'p_soft', (.07, .06, .07)).rot(90, 'Y').move(0, -.004, .372)
    s = loft([[(x * w, y + o, zz) for x, y in ((.012, -.016), (.012, .016), (-.012, .016), (-.012, -.016))] for zz, w, o in ((-.115, 1.1, .004), (-.09, 1.25, .006), (-.03, 1.0, 0), (.04, 1.1, 0), (.078, 1.15, 0))], 'p_wood', (.42, .24, .14), sharp=30).box_uv().bevel(.004, wear=.6)
    rv = P()
    for k in (1, -1):
        for zz in (-.06, .035): rv + rivet((k * .0125, .002, zz), (k, 0, 0), .0075, 'p_gold', BRASS)
    return weapon(b + h + s + rv + band(.068, .094, .0225, 'p_iron', IRON, 8, .004, 1.35, .85))
def club():
    w = (.47, .31, .19)
    b = lathe([(.020, -.135), (.024, -.125), (.0185, -.10), (.0190, .08), (.027, .28), (.044, .46), (.056, .60), (.057, .70), (.044, .765), (.016, .79)], 8, 'p_wood', w, sharp=50, ph=.5).warp(lambda v: v + Vector((nz(v, 5, 3) * .010, nz(v, 5, 9) * .012, 0)) * smooth(.15, .4, v.z))
    b.paint(lambda q, n, c, w: mul(c, 1.0 + .25 * nz(q, 16, 2)))
    st = P()
    for i in range(11):
        a = i * 2.4; zz = .47 + .025 * i; d = Vector((cos(a), sin(a), .1)); st + between(lathe([(.012, -.004), (.010, .006), (0, .030)], 5, 'p_iron', (.55, .56, .61), sharp=50), d * (.044 + .013 * smooth(.45, .6, zz) - .01 * smooth(.70, .76, zz)) + Vector((0, 0, zz)), d * 2 + Vector((0, 0, zz)))
    return weapon(b + st + grip(-.09, .075, .0215, .0215, (.36, .24, .17), 7, rings=3) + band(.43, .458, .050, 'p_iron', IRON, 8, .006) + band(.700, .722, .0605, 'p_iron', IRON, 8, .005))
def scythe():
    w = shaft(-.52, 1.12, .0170, DWOOD, 6, (-.3, .1, .4, .8, 1.02)); w.warp(lambda v: (v.x, v.y - .045 * sin((v.z + .52) / 1.64 * 2 * pi), v.z))
    st = [((.020, 1.035), (.004, 1.130), .0100, .35), ((.150, 1.062), (.140, 1.150), .0090, .4), ((.290, 1.040), (.300, 1.118), .0080, .45), ((.410, .975), (.440, 1.035), .0066, .5), ((.495, .885), (.530, .920), .0052, .55)]
    b = sabre(st, tip=(.560, .770)).tr(Matrix.Identity(4)); h = lathe([(.0205, 1.02), (.0260, 1.028), (.0260, 1.135), (.015, 1.155)], 7, 'p_iron', IRON, sharp=35).move(0, .001, 0).wear(.8, lambda f: abs(f.normal.z) > .3)
    off = lambda zz: -.045 * sin((zz + .52) / 1.64 * 2 * pi)
    k = tube([(0, off(.36), .36), (0, off(.36) + .075, .372), (0, off(.36) + .115, .376)], [.013, .012, .015], 6, 'p_wood', WOOD, up=(1, 0, 0), sharp=60); r = band(.342, .378, .0215, 'p_iron', IRON, 6, .004, ph=0).move(0, off(.36), 0)
    g = grip(-.08, .08, .0195, .0195, (.20, .17, .19), 6, rings=3).move(0, off(0), 0) + grip(-.40, -.24, .0195, .0195, (.20, .17, .19), 6, rings=3).move(0, off(-.32), 0)
    sk = ball(.030, 'p_bone', BONE, 7, 3, .85, 1, 1.1, sharp=50).move(0, -.012, 1.165)
    ey = P()
    for sx in (1, -1): ey + ball(.0085, 'p_soft', INK, 5, 2).move(sx * .022, -.030, 1.160)
    return weapon(w + b + h + k + r + g + sk + ey)
def bowframe(draw):
    """limbs along the edge axis, it shoots towards the tip side; draw 0..1 pulls the string to the archer"""
    pts = [(-.0, .012), (.10, .014), (.26, .0 - .012 * draw), (.44, -.055 - .075 * draw), (.56, -.080 - .20 * draw), (.62, -.045 - .235 * draw)]
    if draw: pts = [(y * (1 - .13 * (y / .62) ** 2), zz) for y, zz in pts]
    r = [.0230, .0215, .0205, .0175, .0135, .0095]; path = [(0, -y, zz) for y, zz in pts[:0:-1]] + [(0, y, zz) for y, zz in pts]; rr = r[:0:-1] + r
    b = tube(path, rr, 6, 'p_wood', (.56, .33, .17), up=(1, 0, 0), sharp=50, sx=1.15, sy=.85); y1, z1_ = pts[-1]; tips = P()
    for k in (1, -1): tips + tube([(0, k * (y1 - .025), z1_ - .014), (0, k * (y1 + .004), z1_ + .004), (0, k * (y1 + .012), z1_ + .022)], [.013, .014, .007], 5, 'p_bone', BONE, up=(1, 0, 0), sharp=50); tips + tube([(0, k * .125, .0155), (0, k * .150, .0145)], .0255, 6, 'p_wrap', RED, up=(1, 0, 0), wrap=1, sharp=70)
    g = tube([(0, -.062, .014), (0, 0, .010), (0, .062, .014)], [.0255, .0285, .0255], 7, 'p_wrap', LEATHER, up=(1, 0, 0), wrap=1, sharp=70)
    m = (0, 0, -.045 - .47 * draw); s = P(); s0 = (0, -(y1 - .008), z1_ - .006); s1 = (0, y1 - .008, z1_ - .006); m = (0, 0, z1_ - .006 - .40 * draw)
    s = tube([s0, m, s1], .0036, 4, 'p_soft', (.86, .82, .70), up=(1, 0, 0), sharp=60)
    return b + tips + g + s
def bow(): return weapon(bowframe(0))
def bow_drawn(): return weapon(bowframe(1))
def arrow():                             # notch at 0, point at .78
    s = lathe([(.0058, 0), (.0058, .70)], 5, 'p_wood', LWOOD, sharp=70); h = ridge([(.695, .0055, .0055, .3), (.715, .0175, .0055, .4)], tip=(0, 0, .785)); f = P()
    for i in range(3): f + plate([(.004, .025), (.030, .012), (.032, .085), (.004, .150)], -.0016, .0016, 'p_cloth', (RED, (.88, .84, .74), RED)[i]).tr(YZ).rot(i * 120)
    return weapon(s + h + f + band(.150, .165, .0078, 'p_wrap', RED, 5, .001, ph=0))
def throwknife():
    b = ridge([(.045, .0135, .0065, .3), (.110, .0205, .0068, .36), (.165, .0205, .0064, .4)], tip=(0, 0, .265)); h = box((0, 0, 0), (.011, .021, .10), 'p_wrap', (.22, .20, .24)); h.bevel(.003, wear=.4)
    return weapon(b + h + ringtube(.015, .0050, 7, (.60, .62, .67), mat='p_steel').tr(YZ).move(0, 0, -.062))
def throwaxe():
    s = shaft(-.12, .345, .0135, WOOD, 6, (.08, .26), sy=1.35); hd = axehead2([(-.045, .285, .325, .0125, 0), (.014, .272, .338, .0145, 0), (.055, .262, .345, .0100, .0), (.098, .222, .368, .0065, .006), (.118, .205, .378, 0, .016)])
    t = P()
    for k in (0, .5): t + tube([(0, -.018, -.10), (.012 * (1 - 2 * k), -.034 - .02 * k, -.150), (0, -.040 - .03 * k, -.215)], [.0045, .0060, .004], 4, 'p_leather', RED, sharp=60)
    return weapon(s + hd + grip(-.085, .065, .0158, .0195, LEATHER, 7, rings=3) + t)
def axehead2(rows):
    from props_weapons1 import axehead
    return axehead(rows, 5)

# --------------------------------------------------------------------------------------- rewards
def crack(pts, w, t, col=(1, .55, .14)):
    """glowing crack along points (y, z), pushed through the whole blade"""
    n = len(pts); a = []; b = []
    for i, (y, zz) in enumerate(pts):
        d = (Vector(pts[min(i + 1, n - 1)]) - Vector(pts[max(i - 1, 0)])).normalized(); k = w * (0 if i in (0, n - 1) else (1, .55, .85)[i % 3]); a.append((y - d.y * k, zz + d.x * k)); b.append((y + d.y * k, zz - d.x * k))
    o = [a[0]] + b[1:-1] + [a[-1]] + a[-2:0:-1]; return plate(o, -t, t, 'p_glow', col).tr(YZ)
def emberblade():
    b = blade([(.095, .037, -.037, .0120, .30, .20, 0), (.24, .034, -.036, .0118, .30, .20, 0), (.40, .038, -.034, .0112, .32, .20, 0), (.58, .034, -.037, .0106, .32, .20, 0), (.76, .036, -.031, .0096, .36, .20, 0), (.88, .029, -.029, .0080, .42, .2, 0)], tip=(0, 0, 1.01), col=(.24, .20, .21), edge=(.95, .42, .16), full=(.22, .17, .18), mat='p_iron', dirt=0)
    b.paint(lambda q, n, c, w: mul(c, .85 + .35 * nz(q, 20, 1)))
    k = crack([(0, .10), (.007, .16), (-.009, .24), (.010, .33), (-.006, .41), (.009, .50), (-.010, .59), (.006, .68), (-.004, .77), (.002, .88)], .0085, .0128)
    for y, zz, s in ((.007, .33, 1), (-.006, .24, -1), (.008, .50, 1), (-.008, .59, -1), (.004, .69, 1), (-.004, .43, -1)): k + crack([(y, zz), (y + s * .008, zz + .022), (y + s * .015, zz + .030), (y + s * .021, zz + .055)], .0050, .0124)
    k.paint(lambda q, n, c, w: mix((1, .36, .08), (1, .82, .36), smooth(-.2, .5, nz(q, 9, 5))))
    c = P(); 
    for s in (1, -1): c + tube([(0, 0, .092), (0, s * .055, .086), (0, s * .100, .100), (0, s * .128, .145)], [.0190, .0150, .0120, 0], 6, 'p_iron', (.30, .25, .26), up=(1, 0, 0), sharp=40)
    co = lathe([(.012, -.146), (.024, -.134), (.027, -.118), (.020, -.102), (.014, -.096)], 7, 'p_iron', (.30, .25, .26), sharp=35).wear(.7, lambda f: f.normal.z < -.3); e = P()
    for s in (1, -1): e + gem((s * .017, 0, .094), (s, 0, 0), .012).color((1, .62, .20), mat='p_glow') + gem((s * .024, 0, -.118), (s, 0, 0), .009).color((1, .62, .20), mat='p_glow')
    return weapon(b + k + c + co + e + grip(-.098, .078, .0155, .0190, (.26, .11, .09)))
def frostbrand():
    I = (.62, .84, .98); E = (.93, .99, 1)
    b = ridge([(.095, .032, .0130, .35), (.20, .044, .0140, .34, .004), (.27, .033, .0125, .36, -.002), (.44, .043, .0128, .36, -.005), (.52, .032, .0112, .4, .002), (.70, .037, .0104, .42, .005), (.77, .026, .0090, .45, .001)], tip=(0, .002, 1.0), mat='p_ice', col=I, edge=E, sharp=8)
    b.paint(lambda q, n, c, w: mix(c, (.34, .58, .90), .75 * (1 - smooth(.10, .55, q[1]))))
    sh = P()
    for y, zz, dy, dz, l, r in ((.030, .13, .7, .7, .080, .010), (-.030, .15, -.7, .7, .070, .009), (.026, .34, .55, .85, .070, .009), (-.026, .36, -.6, .8, .060, .0085), (.02, .58, .5, .85, .055, .008), (-.02, .60, -.5, .85, .05, .0075)):
        sh + between(lathe([(r, 0), (r * .8, l * .4), (0, l)], 5, 'p_ice', E, sharp=20), (0, y, zz), (0, y + dy, zz + dz))
    c = P()
    for s in (1, -1):
        c + tube([(0, 0, .088), (0, s * .060, .094), (0, s * .105, .080)], [.0185, .0130, .0100], 6, 'p_steel', (.60, .70, .82), up=(1, 0, 0), sharp=40)
        for y, l, r in ((.105, .060, .0125), (.080, .040, .009), (.052, .030, .008)): c + between(lathe([(r, 0), (r * .8, l * .35), (0, l)], 5, 'p_ice', E, sharp=20), (0, s * y, .090), (0, s * (y + (.6 if y > .1 else .15)), .09 - 1 * (y < .1) + (.5 if y > .1 else 0)))
    pm = lathe([(0, -.170), (.020, -.135), (.026, -.115), (.016, -.094)], 6, 'p_ice', I, sharp=20)
    return weapon(b + sh + c + pm + grip(-.095, .076, .0150, .0185, (.17, .27, .44)))
def kingsword():
    b = blade([(.110, .039, -.039, .0120, .38, .40, .5), (.34, .0365, -.0365, .0114, .38, .38, .5), (.66, .0335, -.0335, .0100, .40, .34, .4), (.74, .0325, -.0325, .0094, .44, .1, 0), (.90, .0275, -.0275, .0078, .5, .1, 0)], tip=(0, 0, 1.03), col=(.80, .82, .87), full=(.80, .56, .20), dirt=0)
    c = P(); G = (.90, .66, .28)
    for s in (1, -1):
        w = [(0, .080), (.055, .084), (.100, .070), (.150, .092), (.128, .100), (.146, .122), (.112, .116), (.118, .142), (.084, .122), (.040, .122), (.028, .150), (0, .138)]
        c + dplate([(s * y, zz) for y, zz in w], .026, .0065, 'p_gold', G, 0, col2=(1, .84, .46)).tr(YZ)
    for s in (1, -1): c + gem((s * .012, 0, .106), (s, 0, 0), .0190, (.88, .08, .12), 7, .6) + gem((s * .012, .062, .100), (s, 0, 0), .0085, (.20, .42, .95), 4) + gem((s * .012, -.062, .100), (s, 0, 0), .0085, (.20, .42, .95), 4)
    pm = lathe([(.014, -.096), (.028, -.106), (.033, -.122), (.028, -.138), (.018, -.146)], 9, 'p_gold', G, sharp=35).wear(.8, lambda f: abs(f.normal.z) > .45); cr = P()
    for i in range(5): cr + between(lathe([(.0085, 0), (0, .028)], 4, 'p_gold', G, sharp=30), Vector((cos(i * pi * .4) * .022, sin(i * pi * .4) * .022, -.138)), Vector((cos(i * pi * .4) * .030, sin(i * pi * .4) * .030, -.165)))
    return weapon(b + c + pm + cr + ball(.011, 'p_glass', (.88, .08, .12), 5, 2).move(0, 0, -.150) + grip(-.100, .082, .0160, .0195, (.20, .12, .38)))
def bonesaw():
    W = (.90, .84, .70); core = loft([[(x * t, y * h + o, zz) for x, y in ((1, .55), (.45, 1), (-.45, 1), (-1, .55), (-1, -.55), (-.45, -1), (.45, -1), (1, -.55))] for zz, t, h, o in ((.075, .013, .020, 0), (.13, .0165, .032, 0), (.34, .0140, .026, .004), (.58, .0130, .026, -.003), (.76, .0125, .030, 0), (.83, .009, .018, .002))], 'p_bone', W, sharp=35)
    core.paint(lambda q, n, c, w: mix(c, (.45, .30, .20), .7 * smooth(.05, .5, nz(q, 13, 2) + .3 * (1 - smooth(.08, .2, q[1])))))
    te = P()
    for s in (1, -1):
        for i in range(8):
            zz = .170 + i * .083 + (.03 if s < 0 else 0); k = 1 + .25 * ((i * 7) % 3 - 1) - .02 * i; te + plate([(s * .010, zz - .044), (s * (.062 * k + .008), zz + .030), (s * .010, zz + .036)], -.0065, .0065, 'p_steel', (.72, .73, .77), top=None).warp(lambda v: (v.x, v.y, v.z * (.15 if abs(v.x) > .02 else 1))).paint(lambda q, n, c, w: mul(c, .62 + .6 * smooth(.02, .06, abs(q[2])))).tr(YZ)
    tp = ridge([(.80, .021, .0100, .35), (.86, .026, .0095, .4)], tip=(0, .006, .985)); tw = P()
    for zz in (.112, .795): tw + lathe([(1, zz - .013), (1.08, zz), (1, zz + .013)], 8, 'p_wrap', (.50, .16, .13), .0190, .0355 if zz < .5 else .031, wrap=2, sharp=80)
    kn = ball(.0225, 'p_bone', W, 7, 3).move(0, .014, -.118) + ball(.0205, 'p_bone', W, 7, 3).move(0, -.016, -.114) + ball(.0215, 'p_bone', W, 7, 3).move(0, .018, .078) + ball(.0205, 'p_bone', W, 7, 3).move(0, -.018, .078)
    return weapon(core + te + tp + tw + kn + grip(-.098, .070, .0155, .0175, (.45, .30, .20)))
def fish():
    B = (.34, .52, .66); L = (.86, .92, .95); n = 10
    def rg(zz, w, h, o=0): return [(sin(a) * w, cos(a) * h + o, zz) for a in [(i + .0) * 2 * pi / n for i in range(n)]]
    b = loft([rg(-.075, .012, .020), rg(.02, .017, .024), rg(.10, .025, .036), rg(.24, .046, .078, .004), rg(.42, .060, .112, .006), rg(.58, .062, .116, .004), rg(.70, .056, .100, 0), rg(.79, .044, .072, -.008), rg(.845, .028, .040, -.018)], 'p_wet', B, sharp=60)
    b.paint(lambda q, n, c, w: mul(mix(mix(B, (.18, .30, .44), smooth(.02, .09, q[2])), L, smooth(-.005, -.06, q[2])) if q[1] < .69 else mix((.42, .56, .66), (.90, .86, .84), smooth(.0, -.05, q[2])), 1 + .22 * (nz((q[0], q[1] * 1.6, q[2]), 17, 3)) - .18 * (abs(q[1] - .695) < .02)))
    mo = lathe([(.017, 0), (.022, .016), (.015, .017), (.010, -.002)], 7, 'p_soft', (.86, .52, .50), 1.0, 1.25).move(0, -.020, .840)
    F = (.24, .40, .56); f = P(); fp = lambda q, n, c, w: mix(c, (.72, .88, .98), .5 * smooth(-.1, .4, nz((q[0], q[1] * 3, q[2]), 12, 1)))
    f + dplate([(.012, -.070), (.030, -.110), (.105, -.215), (.050, -.185), (0, -.150), (-.050, -.185), (-.105, -.215), (-.030, -.110), (-.012, -.070)], .012, .012, 'p_wet', F, .003).tr(YZ).paint(fp)
    f + dplate([(.095, .30), (.165, .36), (.180, .43), (.150, .47), (.160, .53), (.112, .60)], .011, .010, 'p_wet', F, .003).tr(YZ).paint(fp) + dplate([(-.080, .28), (-.135, .27), (-.120, .35), (-.095, .38)], .010, .008, 'p_wet', F, .003).tr(YZ).paint(fp)
    ey = P()
    for s in (1, -1):
        f + dplate([(-.01, .64), (-.055, .56), (-.070, .50), (-.030, .52), (.005, .58)], .008, .007, 'p_wet', F, .002).tr(YZ).rot(s * 28, 'Z', (0, 0, 0)).move(s * .052, 0, 0).paint(fp)
        ey + between(lathe([(.021, -.006), (.019, .004), (.010, .009)], 8, 'p_wet', (.96, .92, .70), sharp=60), (s * .043, .022, .762), (s * 1.2, .10, .85)) + between(lathe([(.0105, .000), (.008, .0055)], 7, 'p_wet', INK, sharp=60), (s * .0505, .0225, .7650), (s * 1.2, .10, .85))
    ic = P()
    for y, zz, r, l in ((.112, .30, .010, .045), (-.105, .44, .011, .060), (-.108, .50, .013, .075), (-.100, .56, .009, .045), (-.085, .655, .010, .055), (-.045, -.17, .008, .05)):
        s = 1 if y > 0 else -1; ic + between(lathe([(r, 0), (r * .75, l * .4), (0, l)], 5, 'p_ice', (.86, .96, 1), sharp=20), (0, y - s * .012, zz), (0, y + s, zz))
    return weapon(b + mo + f + ey + ic)

if __name__ == '__main__':
    todo = [flail_handle, flail_link, flail_ball, rapier, scimitar, falx, cleaver, club, scythe, bow, bow_drawn, arrow, throwknife, throwaxe, emberblade, frostbrand, kingsword, bonesaw, fish]; pick = sys.argv[1:]
    for f in todo:
        if not pick or f.__name__ in pick: ship('weapon/' + f.__name__, f(), ao=.06, strength=.8)
    report('weapons2') if not pick else 0; k = len(SHOWN); sheet('weapons2.png' if not pick else 'one.png', cols=1 if k < 4 else 3, size=(1200, 1050) if not pick else (1000, 250 * -(-k // (1 if k < 4 else 3))), angle=(58, 0), rot=('Z', -76))
