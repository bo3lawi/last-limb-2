"""The fighting pit of a village in the late sun: a ring of logs sunk in the ground, people at the fence, thatched houses, a windmill. /tmp/bl/v/bin/python tools/assets/arena_pit.py [budget]"""
from arena_lib import *
a = Arena('pit', 51, half=7.9)
MUD = (.62, .48, .34); GREEN = (.52, .54, .22); LOG = (.60, .44, .32); OLDW = (.52, .41, .31); BEAM = (.40, .27, .18); THATCH = (.86, .66, .40); WALL = (.93, .82, .62); STONE = (.70, .62, .54); ORANGE = (.86, .48, .16)
SUN = norm([.74, .47, -.50]); a.sun(SUN, (1, .76, .46), 7.4, 1.2); a.sky((.38, .48, .86), (.92, .70, .62), (.46, .40, .34), .66); a.expo = 1.15; a.sat = 1.04; a.low = -9
a.line('title The Village Pit')
R, G = 7.35, 1.9                                       # ring of logs, height of the village
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); r = np.hypot(X, Z); g = 1.0 + .08 * n1(p) + .05 * n2(p) + .04 * n3(p); c = np.array(MUD) * g[..., None]; c = mix(c, np.array([.76, .60, .43]), .6 * step(4.6, 2.6, r + .7 * n2(p))); c = mix(c, np.array([.38, .27, .20]), .7 * step(5.9, 7.2, r + .5 * n2(p)))
    st = step(.55, 1.0, n1(p * 1.9 + 2) + .5 * n3(p * 1.6)) * step(6.8, 5.6, r); c = mix(c, np.array([.86, .68, .36]) * (1 + .16 * n3(p * 2.2))[..., None], .62 * st)
    rr = np.random.default_rng(12)
    for x, z, s in ((-3.3, 1.7, .62), (2.9, -3.0, .5), (4.4, 2.5, .45)):   # puddles with the sky in them
        th = np.arctan2(X - x, Z - z); q = np.hypot((X - x) * .8, (Z - z) * 1.25) / s * (1 + .28 * np.sin(3 * th + x) + .18 * np.sin(5 * th + z)) + .75 * n2(p * .8 + x) + .35 * n3(p * .5); c = mix(c, np.array([.36, .25, .19]), .75 * step(1.6, .9, q)); c = mix(c, np.array([.66, .58, .60]), .7 * step(.95, .7, q))
    for _ in range(8):                                 # old blood
        t, d = rr.random() * 6.28, 1 + 4.6 * rr.random() ** .6; x, z = d * math.sin(t), d * math.cos(t); s = rr.uniform(.2, .55); th = rr.random() * 6.28; U, V = (X - x) * math.cos(th) + (Z - z) * math.sin(th), (Z - z) * math.cos(th) - (X - x) * math.sin(th); q = np.hypot(U * .62, V * 1.5) / s + .9 * n3(p * .55 + x) + .35 * n2(p * 2 + z); c = mix(c, np.array([.40, .13, .09]), .6 * step(1.0, .45, q))
    return c
a.floorpaint = floor; a.disc(0, 0, 0, R + .25, 40, 'a_dirt', fl=FLOOR)
hill = Lump(9, 14, .02, .08); CW = 1.45                    # half width of the way up in the north
def land(x, z): r = np.hypot(x, z); return G + step(15, 60, r) * (2.6 + 4.2 * hill(np.stack([x, 0 * x, z], 1))) + .10 * n1(np.stack([x, 0 * x, z], 1)) * step(8, 11, r)
at = lambda x, z: float(land(np.array([float(x)]), np.array([float(z)]))[0])

# the ring of logs
N = 112
def log(x, z, yaw, h, r, tip=.26, y=-.05, col=LOG):
    with a.at(x, y, z, yaw=yaw): a.lathe([(r * 1.04, 0), (r * .96, h), (.02, h + tip)], 4, 'a_bark', a.jit(col, .13), 0, 0, 0, a0=-105, a1=105, uvr=1)
for i in range(N):
    d = i * 360 / N; w = abs((d + 180) % 360 - 180)
    if w * math.radians(1) * R < CW + .18 or abs(d - 180) * math.radians(1) * R < 1.35: continue
    p = pol(d, R + a.r.uniform(-.03, .05)); log(p[0], p[2], d + 180, G + a.r.uniform(.10, .40), .215 * a.r.uniform(.92, 1.10))
for y in (.75, 1.65):                                  # iron bands
    n = 48
    for i in range(n):
        d0, d1 = i * 360 / n, (i + 1) * 360 / n; m = (d0 + d1) / 2; w = abs((m + 180) % 360 - 180)
        if w < 13 or abs(m - 180) < 12: continue
        p, q = pol(d0, R - .23, y), pol(d1, R - .23, y); a.beam(p, q, .05, 'a_plain', (.34, .28, .26), h=.10, caps=False)
# spikes that lean into the pit
for c in (62, 298):
    for i in range(6):
        d = c + (i - 2.5) * 6.4; p = pol(d, R - .30, .15); q = pol(d + a.r.uniform(-1, 1), R - 1.12, 1.02 + a.r.uniform(-.08, .1)); a.tube([p, p + (q - p) * .62, q], [.085, .07, .004], 6, 'a_plain', lambda v, p=p, q=q: mix(np.array((.58, .43, .29)), np.array([.50, .13, .09]), step(.60, .95, np.linalg.norm(v - p, axis=1) / np.linalg.norm(q - p))))
    p, q = pol(c - 20, R - .42, .34), pol(c + 20, R - .42, .34); m = pol(c, R - .30, .34); a.tube([p, m, q], .09, 6, 'a_bark', OLDW, caps=True); p = pol(c, R - .55); a.line('hazard spikes %.2f %.2f %.2f %.2f %.0f' % (p[0], p[2], 4.6, .95, c))
# the way up in the north, gate posts with horns
with a.at(z=0):
    Z1 = 14.2; a.patch(lambda u, v: np.stack([(u * 2 - 1) * -(CW + .1), G * step(.0, 1.0, v) - .0 + .003, R - .3 + (Z1 + .4 - R) * v], 1), 3, 8, 'a_dirt', lambda p: np.array(MUD) * (1.05 + .08 * n2(p))[:, None])
    for g in (-1, 1):
        z = R + .35
        while z < Z1 - .8: h = G * (1 - step(R - .3, Z1 + .1, z)); log(g * (CW + .16), z, -90 * g, h + a.r.uniform(.12, .40), .215 * a.r.uniform(.92, 1.1), y=G - h - .05); z += .40
        a.tube([[g * 1.62, -.1, R - .10], [g * 1.58, 3.9, R - .10]], [.24, .19], 8, 'a_bark', LOG, caps=True); a.tube([[g * 1.62, -.05, R - .10], [g * 1.62, .4, R - .10]], .29, 8, 'a_plain', IRON); a.torch(g * 1.62, 2.35, R - .55, .9, watt=5, out=(0, 0, -1)); a.beam([g * 1.6, 2.1, R - .2], [g * 1.62, 2.28, R - .55], .06, 'a_plain', IRON); a.cyl(g * 1.62, 2.18, R - .55, .06, .12, .18, 7, 'a_plain', IRON)
    a.tube([[-2.25, 3.62, R - .1], [0, 3.72, R - .12], [2.25, 3.62, R - .1]], [.17, .20, .17], 7, 'a_bark', LOG, caps=True); skull(a, 0, 3.62, R - .42, .24, 180, pitch=-10)
    for g in (-1, 1): a.tube([[g * .16, 3.92, R - .42], [g * .52, 4.02, R - .45], [g * .78, 4.30, R - .5], [g * .80, 4.62, R - .55]], [.08, .075, .05, .005], 6, 'a_plain', (.86, .80, .68)); chain(a, [g * .9, 3.6, R - .12], [g * .9, 2.9, R - .12])
    with a.at(z=R - .26, yaw=180): [drape(a, g * .92, 0, 3.55, 2.55, .62, RED, mark=GOLD, notch=.2, wave=.04) for g in (-1, 1)]
# the door in the south
with a.at(z=-R + .02):
    a.box(-1.25, 0, -.12, 1.25, 2.35, .02, 'a_planks', (.52, .36, .23), skip='zb'); [a.box(-1.2, y, .02, 1.2, y + .16, .10, 'a_plain', IRON, bevel=.02, skip='z') for y in (.35, 1.75)]; a.beam([-1.2, .5, .06], [1.2, 1.8, .06], .16, 'a_planks', BEAM, h=.08, up=(0, 0, 1), caps=False)
    for g in (-1, 1): a.tube([[g * 1.42, -.1, .04], [g * 1.40, 3.1, .04]], [.22, .18], 8, 'a_bark', LOG, caps=True)
    a.tube([[-1.75, 2.72, .04], [1.75, 2.72, .04]], .16, 7, 'a_bark', LOG, caps=True)
# fence for the people
pts = [d for d in np.arange(15, 361, 15) if 15 <= d <= 345]
for i, d in enumerate(pts):
    p = pol(d, R + .62, G - .1); a.tube([p, p + [0, .98, 0]], [.075, .06], 5, 'a_bark', a.jit(OLDW, .1), caps=True)
    if i + 1 < len(pts):
        q = pol(pts[i + 1], R + .62, G - .1); a.tube([p + [0, .86, 0], q + [0, .86 + a.r.uniform(-.04, .04), 0]], .05, 5, 'a_bark', a.jit(OLDW, .1))
# the land above, open for the way up
def lf(u, v):
    r = R + .02 + (86 - R) * v ** 2.1; w = np.where(r < Z1 + .2, np.arcsin(np.minimum((CW + .02) / r, 1)), 0); t = w + (1 - u) * (2 * np.pi - 2 * w); x, z = np.sin(t) * r, np.cos(t) * r; return np.stack([x, land(x, z), z], 1)
def lcol(p):
    r = np.hypot(p[:, 0], p[:, 2]); c = mix(np.array(GREEN) * 1.0, np.array([.74, .62, .28]), step(-.3, 1.1, n1(p * .22) + .8 * step(20, 45, r))) * (1 + .1 * n2(p * .3))[:, None]; return mix(c, np.array([.66, .50, .34]), .85 * step(11.5, 9.0, r + .8 * n2(p * .5)))
a.patch(lf, 72, 12, 'a_grass', lcol, smooth=True, tile=2.4)

# onlookers: at the fence, on the stand, on a cart
for i in range(24):
    d0, d1 = i * 15 + 1.2, (i + 1) * 15 - 1.2; m = (d0 + d1) / 2
    if m < 15 or m > 345: continue
    west = 246 < m < 294; p, q = pol(d0, R + 1.05, G), pol(d1, R + 1.05, G); a.crowd(p, q, 2 + (i % 3 == 0), True)
    if not west and 25 < m < 335 and i % 2 == 0: p, q = pol(d0, R + 1.95, G + .02), pol(d1, R + 1.95, G + .02); a.crowd(p, q, 2, True)
with a.at(-9.3, G, 0, yaw=90):                             # stand of the elder, looks along +x
    y = 1.0
    for x in (-3.0, -1.0, 1.0, 3.0): [a.beam([x, -.2, z], [x, y, z], .16, 'a_planks', BEAM, caps=False) for z in (.9, -.9)]; a.beam([x, y, -.95], [x, y + 3.3, -.95], .13, 'a_planks', BEAM, caps=False); a.beam([x, y, .95], [x, y + 2.25, .95], .13, 'a_planks', BEAM, caps=False)
    a.box(-3.2, y - .1, -1.1, 3.2, y + .05, 1.15, 'a_planks', (.66, .50, .34), skip=''); a.beam([-3.1, y + .95, 1.0], [3.1, y + .95, 1.0], .10, 'a_planks', OLDW); [a.beam([x, .1, .9], [x + 2, y - .1, .9], .09, 'a_plain', BEAM, caps=False) for x in (-3, 1)]
    for q in range(12):
        x0, x1 = -3.35 + q * .558, -3.35 + (q + 1) * .558; cc = CREAM if q % 2 else (.76, .20, .15); a.patch(lambda u, v, x0=x0: np.stack([x0 + .558 * u, y + 2.2 + 1.35 * v - .16 * 4 * v * (1 - v), 1.25 - 2.45 * v], 1), 1, 3, 'a_cloth', cc); a.add([[[x0, y + 2.2, 1.25], [(x0 + x1) / 2, y + 1.88, 1.25], [x1, y + 2.2, 1.25]]], 'a_cloth', cc)
    still(a, 'bench', -1.9, y + .05, -.1, 0, 1.0); still(a, 'bench', 1.9, y + .05, -.1, 0, 1.0); a.box(-.42, y, -.75, .42, y + 1.75, -.58, 'a_planks', BEAM, bevel=.05); a.box(-.40, y, -.6, .40, y + .5, .05, 'a_plain', (.60, .16, .13), bevel=.05); a.crowd([-2.7, y + .05, .1], [2.7, y + .05, .1], 5); drape(a, 0, 1.16, y + .02, -.55, 1.6, (.76, .20, .15), mark=GOLD)
# houses
for x, z, yaw, w, d, h1, h2, rh, wc, rm, rc, sd in ((8.8, 19.5, 206, 9.5, 6, 2.6, 2.4, 3.4, WALL, 'a_roof', (.74, .36, .24), 'Zx'), (-9.4, 18.6, 158, 6.6, 5, 2.3, .55, 3.6, (.94, .84, .68), 'a_hay', THATCH, 'ZX'), (-19.5, 9.5, 118, 7, 5.4, 2.3, .55, 3.7, (.86, .72, .54), 'a_hay', THATCH, 'ZX'), (18.5, 7.5, 246, 6.4, 5, 2.3, .55, 3.5, (.94, .86, .72), 'a_hay', THATCH, 'Zx'), (0.6, 27, 184, 7, 5.4, 2.4, 2.1, 3.2, (.90, .76, .58), 'a_roof', (.62, .34, .26), 'Zx'), (-17.5, -9.5, 60, 6.4, 5, 2.3, .55, 3.5, WALL, 'a_hay', THATCH, 'Z'), (17, -11, 305, 7, 5, 2.4, 2.2, 3.0, WALL, 'a_roof', (.70, .34, .24), 'Z')):
    with a.at(x, at(x, z) - .1, z, yaw=yaw):
        house(a, w, d, h1, h2, rh, base=STONE, wall=wc, wood=a.jit(BEAM, .1), roof=rc, roofm=rm, rth=.30 if rm == 'a_hay' else .1, sides=sd, over=.25 if h2 > 1 else .12, shut=(.34, .42, .30), fl=FIX if abs(x) > 12 or z > 25 else 0); a.box(-w * .30, h1, -.5, -w * .30 + .8, h1 + h2 + rh + .5, .3, 'a_stone', STONE, skip='b', fl=FIX)
        if w > 9: a.beam([w * .43, 3.3, d / 2 + .2], [w * .43, 3.3, d / 2 + 1.5], .10, 'a_plain', BEAM); a.box(w * .43 - .04, 2.35, d / 2 + .75, w * .43 + .04, 3.1, d / 2 + 1.45, 'a_planks', ORANGE, bevel=.02); lantern(a, w * .16, 2.2, d / 2 + .7, watt=7)
with a.at(-26, at(-26, 33), 33, yaw=150): windmill(a, 11, 3.0, 24, wall=WALL, cap=(.62, .36, .24), fl=FIX)
for x, z, h, r in ((-13.8, -6.8, 7.5, 3.2), (15.4, 15.5, 7, 3.0), (-4, 34, 9, 4), (24, 24, 9, 4), (12, 36, 9, 4), (25, -1, 8, 3.4), (-27, 18, 8, 3.6), (-15.5, -1.5 - 1.5, 6.5, 2.7), (13.5, -2.0, 6.0, 2.5)): tree(a, x, at(x, z), z, h, r, col=a.jit((.60, .54, .18) if a.r.random() < .6 else (.78, .46, .15), .10), blobs=5, fl=FIX if abs(x) > 14 or z > 20 else 0)
for x, z in ((-14, 26), (20, 30), (-24, -2), (22, 14)): y = at(x, z); a.lathe([(1.3, -.2), (1.45, .7), (.9, 1.7), (0, 2.5)], 8, 'a_hay', (.90, .70, .36), x, y, z, fl=FIX)
# poles with flags across the pit, lanterns
PP = [pol(d, 9.9, G) for d in (38, 128, 205, 322)]
for p in PP: a.tube([p - [0, .3, 0], p + [0, 3.9, 0]], [.11, .08], 6, 'a_bark', OLDW, caps=True)
top = [p + [0, 3.75, 0] for p in PP]
for i, j, s in ((0, 3, 1.0), (0, 1, 1.1), (3, 2, 1.1)): bunting(a, top[i], top[j], s, 16, size=.36)
bunting(a, top[0], [9.5, G + 5.0, 17.4], .5, 8); bunting(a, top[3], [-8.6, G + 4.2, 17.4], .5, 8)
for p in PP[:1] + PP[3:]: q = p * [.965, 1, .965]; a.beam(p + [0, 3.2, 0], q + [0, 3.2, 0], .06, 'a_plain', OLDW); lantern(a, q[0], G + 2.75, q[2], .17, watt=4)
still(a, 'cart', 6.6, G + .05, 10.6, 160, 1.1); a.crowd(*[a.O[-1] + v for v in ([5.7, G + 1.05, 10.3], [7.3, G + 1.05, 10.9])], 2, True)
for x, z in ((-4.7, 9.8), (-5.3, 10.3), (-4.6, 10.6)): still(a, 'barrel', x, G, z, a.r.uniform(0, 360))
for _ in range(110):
    d, r = a.r.uniform(18, 342), a.r.uniform(8.0, 15); p = pol(d, r); y = at(p[0], p[2])
    if not (p[0] < -7.5 and abs(p[2]) < 3.6): tuft(a, p[0], y, p[2], a.r.uniform(.16, .34), 4, col=(.58, .56, .22))
for x, z, yaw in ((-5.6, 3.4, 40), (5.35, -3.6, 110)): a.prop('prop/haybale', x, 0, z, yaw, 1, 'loose')
a.prop('prop/barrel', 5.9, 0, .7, 0, 1, 'break'); a.prop('prop/crate', -6.1, 0, -.9, 24, 1, 'break'); a.prop('prop/stool', -4.6, 0, -4.5, 0, 1, 'loose'); a.prop('prop/wheel', 4.05, 0, 5.75, 205, 1.1, 'solid')
a.line('gate 0 .55 9.6 180'); a.line('gate 0 0 -7.0 0')
for i in range(20):
    p, q = pol(i * 18 + 9, R - .15), pol(i * 18 + 27, R - .15)
    if i != 19: a.line('wall %.2f %.2f %.2f %.2f 2.3' % (p[0], p[2], q[0], q[2]))
a.line('bound circle 0 0 6.75'); a.line('fog 18 105 .96 .76 .58'); a.line('grade gold .4'); a.line('air leaves .35')
for d in (118, 128, 138): p = pol(d, R + 1.0, G + 1.6); a.shaft(p, -SUN, 8, .7, 1.2, np.array([.13, .085, .035]), cross=False)
with a.far():
    HZ = (.99, .80, .58); a.dome([(-14, (.70, .52, .36)), (0, HZ), (6, (.98, .74, .60)), (15, (.82, .66, .72)), (34, (.46, .52, .80)), (90, (.22, .30, .64))], SUN, (1, .88, .56), wide=34)
    a.ridge(92, 15, 21, (.80, .58, .52), (.46, .40, .58), HZ, .55, n=44, sundir=SUN); a.ridge(80, 8, 23, (.66, .54, .28), (.36, .34, .36), HZ, .36, n=44, sundir=SUN)
    for az, el, s in ((14, 17, 8), (50, 25, 6), (100, 19, 8), (170, 24, 8), (225, 18, 7), (290, 25, 7), (335, 21, 6)): a.cloud(az, el, s, (1, .86, .66), (.66, .50, .66), haze=HZ, hz=.12)
a.line('spawn player 0 -3.6 0'); a.line('spawn player -1.5 -4.0 0'); a.line('spawn enemy 0 3.4 180'); a.line('spawn enemy 2.5 3.8 200'); a.line('spawn enemy -2.5 3.8 160'); a.line('spawn enemy 4.6 .9 260'); a.line('spawn enemy -4.6 .9 100')
a.line('view menu 3.7 1.5 -4.4 -1.8 2.5 4.6 54'); a.line('view mill -2.2 3.3 -6.4 .4 2.4 5 54'); a.line('view stand 2.4 1.8 -1.6 -8 3.0 .6 52'); a.line('sound crowd_small')
if __name__ == '__main__': a.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 22000, near=8); a.save()
