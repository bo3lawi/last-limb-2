"""Weapons, first part: longsword, axe, mace, spear, dagger, twin, torch, greatsword, halberd, warhammer."""
from props_parts import *

def longsword():
    b = blade([(.095, .0355, -.0355, .0115, .40, .34, .55), (.30, .0345, -.0345, .0110, .40, .32, .55), (.62, .0315, -.0315, .0098, .42, .28, .45), (.72, .0305, -.0305, .0090, .45, .10, 0), (.86, .0265, -.0265, .0076, .5, .08, 0)], tip=(0, 0, .98))
    g = grip(-.105, .082, .0150, .0185, (.50, .16, .13))
    return weapon(b + g + cross(.098, .118, .0125, .018) + pommel(-.132, .034))
def twin():
    b = blade([(.088, .0305, -.0305, .0105, .40, .34, .5), (.34, .0300, -.0300, .0098, .40, .32, .5), (.46, .0300, -.0300, .0092, .42, .12, 0), (.68, .0285, -.0275, .0078, .5, .10, 0)], tip=(0, .004, .825))
    g = grip(-.085, .076, .0145, .018, (.16, .24, .34))
    c = cross(.088, .085, .012, .030, 'p_iron', (.52, .54, .60), 1.4)
    pm = lathe([(.012, -.138), (.021, -.126), (.0255, -.110), (.021, -.094), (.014, -.086)], 8, 'p_iron', (.52, .54, .60), .85, 1, ph=.5, sharp=40).wear(.8, lambda f: f.normal.z < -.5)
    return weapon(b + g + c + pm)
def dagger():
    b = ridge([(.066, .0240, .0095, .34), (.17, .0255, .0090, .34), (.29, .0190, .0068, .4)], tip=(0, 0, .432))
    g = grip(-.060, .056, .0140, .0165, (.24, .17, .20), turns=4)
    c = lathe([(.030, .050), (.036, .055), (.036, .062), (.026, .070)], 8, 'p_gold', BRASS, .62, 1.12, ph=.5, sharp=30).wear(1, lambda f: .2 < abs(f.normal.z) < .95)
    q = lathe([(.016, -.090), (.028, -.085), (.030, -.076), (.026, -.069), (.015, -.060)], 8, 'p_gold', BRASS, .8, 1, ph=.5, sharp=30).wear(1, lambda f: f.normal.z < -.3)
    return weapon(b + g + c + q)

def axehead(rows, n=5, mat='p_steel', col=STEEL, edge=BRIGHT, sharp=20):
    """grows along +y. rows: (y, low z, high z, half thickness, bulge of the middle in y); thickness 0 = the edge"""
    R = []
    for y, a, b, t, k in rows:
        f = [(y + k * (1 - (2 * i / (n - 1) - 1) ** 2), a + (b - a) * i / (n - 1)) for i in range(n)]
        R.append([(t, yy, zz) for yy, zz in f] + [(-t, yy, zz) for yy, zz in f[::-1]])
    m = len(rows) - 2
    p = loft(R, mat, col, cap=(True, True), sharp=sharp, jc=lambda i, j: (edge if i == m else col, 1 if j in (n - 1, 2 * n - 1) else 0)).box_uv()
    ys = [r[0] for r in rows]; return p.weld(1e-4).paint(lambda q, n, c, w: mul(c, .72 + .28 * smooth(ys[0], ys[-3], abs(q[2]))))
def axe():
    s = shaft(-.205, .965, .0175, WOOD, 7, (.42, .72, .765, .925), sy=1.15)
    head = band(.762, .932, .031, 'p_iron', IRON, 8, .006, 1.15); cap = lathe([(.022, .955), (.026, .963), (.020, .985), (0, 1.02)], 8, 'p_iron', IRON, ph=.5, sharp=30).wear(.5)
    h = P()
    for d in (0, 180):
        h + axehead([(.020, .785, .910, .0145, 0), (.080, .775, .920, .0125, .0), (.135, .735, .958, .0095, .012), (.158, .712, .980, .0080, .026), (.182, .694, 1.0, 0, .034)]).rot(d)
    r = P()
    for z0 in (.80, .894):
        for sx in (1, -1): r + rivet((sx * .029, 0, z0), (sx, 0, 0), .0085)
    g = grip(-.165, .055, .0195, .0225, LEATHER, 7, swell=.05, rings=3) + grip(-.02 + .24, .40, .0190, .0220, LEATHER, 7, swell=.05, rings=3)
    return weapon(s + head + cap + h + r + g + band(-.215, -.170, .0235, 'p_iron', IRON, 7, .005, 1.1, ph=0))
def mace():
    core = lathe([(.024, .52), (.030, .535), (.030, .70), (.021, .722), (0, .790)], 7, 'p_iron', IRON, sharp=35).wear(.6, lambda f: abs(f.normal.z) > .3)
    fl = P(); poly = [(.018, .532), (.070, .572), (.092, .630), (.078, .690), (.018, .712)]
    for i in range(6): fl + dplate(poly, .022, .009, 'p_iron', (.44, .45, .50), 0, col2=(.80, .82, .87)).tr(Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))).rot(i * 60 + 30)
    sh = lathe([(.0165, .055), (.0155, .40), (.0190, .525)], 7, 'p_iron', DARK, sharp=60); rg = band(.40, .43, .0225, 'p_gold', GOLD, 7, .005, ph=0)
    g = grip(-.10, .062, .0165, .0185, (.30, .20, .16), 7); c = band(.055, .078, .029, 'p_gold', GOLD, 8, .006); q = band(-.145, -.095, .029, 'p_gold', GOLD, 8, .010)
    return weapon(core + fl + sh + rg + g + c + q)
def spear():
    s = shaft(-.52, 1.20, .0160, WOOD, 7, (-.45, .12, .60, 1.08), r1=.0145)
    b = ridge([(1.250, .015, .0125, .3), (1.305, .054, .0120, .36), (1.350, .055, .0115, .36), (1.45, .034, .0095, .42)], tip=(0, 0, 1.560))
    k = lathe([(.0195, 1.125), (.0205, 1.135), (.0165, 1.25), (.013, 1.285)], 7, 'p_iron', IRON, sharp=40); w = band(1.150, 1.172, .0245, 'p_gold', GOLD, 7, .004, ph=0)
    wings = plate([(.012, 1.180), (.060, 1.212), (.072, 1.244), (.050, 1.238), (.012, 1.222)], -.005, .005, 'p_iron', IRON).bevel(.0022).tr(Matrix(((0, 0, 1, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))); wings + wings.copy().rot(180)
    cl = lathe([(.0175, 1.045), (.023, 1.060), (.0225, 1.105), (.0175, 1.122)], 7, 'p_wrap', RED, wrap=1, sharp=80)
    tails = P()
    for a, l in ((40, .11), (190, .14), (300, .09)):
        t = plate([(-.011, 0), (.011, 0), (.013, -l), (.004, -l * .86), (-.010, -l * 1.08)], -.0022, .0022, 'p_cloth', RED).rot(90, 'X').rot(9, 'X').move(0, -.0195, 1.058); tails + t.rot(a)
    g = grip(-.075, .075, .0185, .0185, LEATHER, 7, swell=.05, rings=3) + grip(-.375, -.225, .0185, .0185, LEATHER, 7, swell=.05, rings=3)
    butt = lathe([(0, -.585), (.012, -.565), (.020, -.545), (.021, -.49), (.017, -.482)], 7, 'p_iron', IRON, sharp=35).wear(.6, lambda f: f.normal.z < -.3)
    return weapon(s + b + k + w + wings + cl + tails + g + butt)
def torch():
    s = shaft(-.14, .44, .0165, DWOOD, 7, (.05, .37), r1=.021)
    g = grip(-.085, .075, .0195, .0195, (.45, .33, .22), 7, swell=.06, rings=3)
    head = lathe([(.022, .385), (.040, .415), (.046, .47), (.043, .53), (.030, .565)], 7, 'p_cloth', (.20, .13, .10), sharp=80).paint(lambda q, n, c, w: mix(c, (.42, .20, .10), smooth(.50, .57, q[1]) * .9))
    em = lathe([(.041, .525), (.034, .560), (.018, .585), (0, .592)], 7, 'p_glow', (1, .55, .16), cap=(False, False), sharp=80).paint(lambda q, n, c, w: mix((1, .30, .06), (1, .80, .32), smooth(.54, .59, q[1])))
    cage = band(.395, .418, .0455, 'p_iron', DARK, 7, .005) + band(.485, .503, .0525, 'p_iron', DARK, 7, .004)
    for i in range(4):
        a = (i + .5) * pi / 2; c, d = cos(a), sin(a); cage + tube([(c * r, d * r, z_) for r, z_ in ((.040, .40), (.053, .47), (.050, .545), (.041, .600))], [.0055, .0055, .005, .003], 4, 'p_iron', DARK, up=(-d, c, 0), sharp=30)
    return weapon(s + g + head + em + cage + band(-.155, -.128, .0205, 'p_iron', DARK, 7, .004, ph=0))
def greatsword():
    b = blade([(.17, .024, -.024, .0125, .30, .40, .35), (.275, .024, -.024, .0122, .30, .40, .35), (.30, .0385, -.0385, .0118, .36, .34, .5), (.62, .0365, -.0365, .0108, .38, .32, .5), (.95, .0335, -.0335, .0096, .42, .14, 0), (1.18, .0290, -.0290, .0080, .5, .1, 0)], tip=(0, 0, 1.335))
    lug = P()
    for k in (1, -1): lug + plate([(0, .232), (.030, .240), (.060, .262), (.036, .262), (0, .262)], -.0055, .0055, 'p_steel', STEEL).bevel(.0024).tr(Matrix(((0, 0, 1, 0), (k, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1))))
    g = grip(-.345, .150, .0165, .0205, (.18, .17, .22), 8, rings=6, swell=.05); r = band(-.105, -.085, .0235, 'p_gold', BRASS, 8, .004, sx=.86)
    pm = lathe([(.010, -.440), (.022, -.428), (.036, -.400), (.030, -.370), (.018, -.350), (.022, -.342), (.016, -.335)], 8, 'p_gold', BRASS, .8, 1, ph=.5, sharp=35).wear(.8, lambda f: f.normal.z < -.45)
    return weapon(b + lug + g + r + pm + cross(.160, .165, .0145, .012, 'p_gold', BRASS, 1.5))
def halberd():
    s = shaft(-.62, 1.30, .0170, DWOOD, 7, (-.55, .1, .70, 1.12), sq=.4)
    yz = Matrix(((0, 0, 1, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))
    a = axehead([(.012, 1.125, 1.240, .0150, 0), (.080, 1.105, 1.255, .0120, 0), (.145, 1.045, 1.300, .0085, .008), (.180, 1.010, 1.335, 0, .024)], 5)
    h = dplate([(-.012, 1.225), (-.012, 1.145), (-.090, 1.155), (-.180, 1.085), (-.120, 1.210)], .016, .010, 'p_steel', STEEL, .002, col2=BRIGHT).tr(yz)
    b = ridge([(1.285, .014, .0125, .3), (1.335, .032, .0120, .35), (1.47, .024, .0100, .4)], tip=(0, 0, 1.660))
    sock = lathe([(.022, 1.100), (.026, 1.112), (.026, 1.250), (.020, 1.275), (.013, 1.300)], 8, 'p_iron', IRON, ph=.5, sharp=35).wear(.8, lambda f: abs(f.normal.z) > .3)
    lang = P()
    for k in (1, -1): lang + box((k * .0185, 0, .99), (.006, .020, .27), 'p_iron', IRON, .002) + rivet((k * .021, 0, .90), (k, 0, 0), .007) + rivet((k * .021, 0, 1.05), (k, 0, 0), .007)
    g = grip(-.075, .075, .0200, .0200, LEATHER, 7, swell=.05, rings=3) + grip(-.42, -.25, .0200, .0200, LEATHER, 7, swell=.05, rings=3)
    return weapon(s + a + h + b + sock + lang + g + band(-.645, -.585, .0225, 'p_iron', IRON, 8, .006))
def warhammer():
    s = shaft(-.36, .80, .0175, WOOD, 7, (-.3, .1, .45, .70), sy=1.1)
    head = box((0, 0, .80), (.066, .088, .084), 'p_iron', (.40, .41, .46), .010)
    ham = P()
    for y0, y1, w0, w1 in ((.040, .085, .052, .052), (.080, .128, .080, .088)):
        ham + loft([[(sx * w0 / 2, y0, .80 + sz * w0 / 2) for sx, sz in ((1, -1), (1, 1), (-1, 1), (-1, -1))], [(sx * w1 / 2, y1, .80 + sz * w1 / 2) for sx, sz in ((1, -1), (1, 1), (-1, 1), (-1, -1))]], 'p_steel', (.58, .60, .66)).box_uv().bevel(.008)
    beak = loft([[(x * w, y, zz + z_ * h) for x, z_ in ((1, -1), (1, 1), (-1, 1), (-1, -1))] for y, w, h, zz in ((-.036, .022, .030, .800), (-.095, .017, .024, .797), (-.150, .010, .015, .782))] + [[(0, -.205, .752)]], 'p_steel', STEEL, sharp=30).box_uv().wear(.6, lambda f: abs(f.normal.z) > .7)
    top = loft([ring(4, r, zz, ph=.5) for r, zz in ((.020, .838), (.016, .870))] + [[(0, 0, .960)]], 'p_steel', STEEL, sharp=30); side = P()
    for k in (1, -1): side + box((k * .0205, 0, .66), (.007, .024, .20), 'p_iron', IRON, .0025) + rivet((k * .0235, 0, .60), (k, 0, 0), .0075) + rivet((k * .033, 0, .80), (k, 0, 0), .016, h=.45)
    g = grip(-.10, .075, .0200, .0220, LEATHER, 7, swell=.05, rings=3) + grip(-.335, -.16, .0200, .0220, LEATHER, 7, swell=.05, rings=3)
    return weapon(s + head + ham + beak + top + side + g + band(-.385, -.335, .0245, 'p_iron', IRON, 8, .006))

if __name__ == '__main__':
    todo = [longsword, axe, mace, spear, dagger, twin, torch, greatsword, halberd, warhammer]; pick = sys.argv[1:]
    for f in todo:
        if not pick or f.__name__ in pick: ship('weapon/' + f.__name__, f(), ao=.06, strength=.8)
    report('weapons1'); sheet('weapons1.png' if not pick else 'one.png', cols=1 if pick else 2, size=(1000, 900) if not pick else (1000, 220 * len(pick)), angle=(58, 0), rot=('Z', -76))
