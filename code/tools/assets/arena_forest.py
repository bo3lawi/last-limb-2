"""The camp of the bandits at night: a clearing between old trees, a fire, tents that glow, the moon behind the trunks. /tmp/bl/v/bin/python tools/assets/arena_forest.py [budget]"""
from arena_lib import *
a = Arena('forest', 91, half=8.9)
EARTH = (.50, .41, .30); MOSS = (.33, .42, .20); BARK = (.42, .34, .29); LEAF = (.28, .42, .24); CANVAS = (.80, .70, .52); FIRE = (1, .50, .16)
FX, FZ = 2.3, 3.5                                      # the fire
MOON = norm([-.46, .56, .72]); a.sun(MOON, (.46, .66, 1), 3.4, .8); a.sky((.09, .16, .40), (.12, .19, .40), (.05, .07, .09), 1.0); a.expo = 1.45; a.sat = 1.02; a.sunover = ([.46, .42, .74], [.92, .60, .36]); a.peoplek = 1.25; a.low = -9
a.line('title The Bandit Camp')
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); r = np.hypot(X, Z); g = 1.0 + .09 * n1(p) + .06 * n2(p) + .05 * n3(p); c = np.array(EARTH) * g[..., None]; path = step(1.9, .9, np.abs(X + .8 * np.sin(Z * .35)) + .3 * n2(p)); k = step(-.25, .55, .8 * n1(p * 1.3 + 3) + .3 * n2(p) + 1.0 * step(4.0, 7.6, r) - .9 * path); c = mix(c, np.array(MOSS) * (1 + .18 * n3(p * 1.5) + .10 * n2(p))[..., None], .85 * k)
    q = np.hypot(X - FX, Z - FZ); c = mix(c, np.array([.24, .20, .19]), .85 * step(1.35, .75, q + .16 * n2(p) + .08 * n3(p)))
    rr = np.random.default_rng(14)                     # leaves on the ground
    for _ in range(330):
        x, z = rr.uniform(-8, 8, 2); s = rr.uniform(.035, .075); th = rr.random() * 3.14; i0, i1 = [int((v / a.half * .5 + .5) * 512) for v in (z, x)]
        if not (4 < i0 < 508 and 4 < i1 < 508) or X.shape != (512, 512): continue
        sl = (slice(i0 - 4, i0 + 5), slice(i1 - 4, i1 + 5)); U, V = X[sl] - x, Z[sl] - z; u, v = U * math.cos(th) + V * math.sin(th), V * math.cos(th) - U * math.sin(th); m = step(1.3, .6, np.hypot(u / s, v / s * 1.9)); c[sl] = mix(c[sl], np.array([(.72, .42, .16), (.62, .30, .13), (.74, .58, .24)][rr.integers(3)]), .85 * m)
    for x, z, s in ((-2.1, -1.7, .4), (1.2, -3.4, .3)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.30, .07, .06]), .7 * step(1, .5, q))
    return c
a.floorpaint = floor; a.disc(0, 0, 0, 8.6, 40, 'a_dirt', fl=FLOOR)
hill = Lump(9, 14, .03, .12)
def land(x, z): r = np.hypot(x, z); return -.02 + step(8, 26, r) * (1.5 + 1.6 * hill(np.stack([x, 0 * x, z], 1))) + .10 * n1(np.stack([x, 0 * x, z], 1)) * step(8.6, 11, r)
at = lambda x, z: float(land(np.array([float(x)]), np.array([float(z)]))[0])
ground(a, 8.5, 46, land, 'a_grass', lambda p: np.array(MOSS) * (1.0 + .16 * n1(p * .6) + .10 * n2(p * .5))[:, None], n=48, rings=8, pow_=1.7, tile=2.2)

# the fire with stones, logs to sit on, a spit
with a.at(FX, 0, FZ):
    for i in range(10): p = pol(i * 36 + a.r.uniform(-6, 6), .72); a.rock(p[0], .08, p[2], .17, .13, .15, 'a_plain', a.jit((.52, .49, .48), .1), sub=0, rough=.15)
    for i in range(6): p = pol(i * 60 + 12, .50); a.tube([p + [0, .04, 0], [p[0] * -.05, .50, p[2] * -.05]], [.075, .055], 5, 'a_bark', (.26, .18, .14), caps=True)
    a.disc(0, .05, 0, .46, 8, 'a_glow', (1, .42, .10), fl=RAW | FIX | NOCAST)
    for i, (r, s) in enumerate(((0, 1.9), (.18, 1.3), (.2, 1.1), (.22, 1.2))): p = pol(i * 120, r); flame(a, p[0], .10, p[2], s)
    for t in (0, 90): d = pol(t + 20, 1.5); a.puff([0, .75, 0], d, [0, 1.35, 0], np.array([.36, .16, .05]))
    a.puff([0, .06, 0], [2.6, 0, 0], [0, 0, -2.6], np.array([.20, .08, .02]), 'a_mist')
    for g in (-1, 1): a.tube([[g * 1.0, -.05, 0], [g * .98, 1.35, 0]], [.05, .04], 5, 'a_bark', BARK); [a.tube([[g * .98, 1.28, 0], [g * (.98 + q * .12), 1.52, 0]], [.035, .02], 4, 'a_bark', BARK) for q in (-1, 1)]
    a.tube([[-1.3, 1.36, 0], [1.3, 1.36, 0]], .028, 5, 'a_plain', IRON); a.lathe([(0, 0), (.20, .04), (.27, .18), (.24, .36), (.27, .40), (.22, .40), (.20, .30)], 9, 'a_plain', (.24, .22, .24), 0, .72, 0); [a.beam([g * .24, 1.08, 0], [0, 1.36, 0], .018, 'a_plain', IRON, caps=False, fl=NOCAST) for g in (-1, 1)]
a.torch(FX, .30, FZ, 2.6, watt=0); a.lamp(FX, .85, FZ, FIRE, 330, .30); a.lamp(FX, 1.9, FZ, (1, .56, .24), 260, .4); a.line('hazard fire %.2f %.2f 1.10 1.10 0' % (FX, FZ)); a.line('light %.2f 1.0 %.2f 1.0 .50 .18 7' % (FX, FZ))
for x, z, yaw, l in ((FX + 2.0, FZ + .4, 8, 1.8), (FX - .2, FZ + 2.0, 92, 2.0)):
    with a.at(x, 0, z, yaw=yaw): a.tube([[0, .24, -l / 2], [0, .24, l / 2]], [.25, .23], 9, 'a_bark', a.jit(BARK, .1), caps=False); [a.add([[[0, .24, g * l / 2], [math.sin(t) * .24, .24 + math.cos(t) * .24, g * l / 2], [math.sin(t + .698 * g) * .24, .24 + math.cos(t + .698 * g) * .24, g * l / 2]][::1 if g < 0 else 1] for t in np.arange(9) * .698], 'a_plain', (.78, .60, .40)) for g in (-1, 1)]

# trees: a near ring, one or two inside, then rank after rank into the dark
NEAR = [(8.1, 1.6, .62), (7.4, -4.4, .55), (4.4, -8.0, .60), (-1.9, -8.9, .55), (-6.2, -6.6, .66), (-8.6, -1.6, .60), (-8.2, 3.4, .52), (-5.0, 7.6, .70), (-1.2, 9.4, .56), (3.4, 9.0, .62), (7.4, 6.6, .56)]
INSIDE = [(-4.55, 1.5, .44), (4.9, -2.4, .40)]
for x, z, r in NEAR + INSIDE: trunk(a, x, z, r, 10.5, at(x, z) if abs(x) + abs(z) > 9 else 0, col=BARK, n=8, roots=5)
for x, z, r in INSIDE: a.line('block %.2f %.2f %.2f 5' % (x, z, r * 1.15))
for x, z, r in NEAR: a.line('block %.2f %.2f %.2f 5' % (x, z, r * 1.2))
rr = np.random.default_rng(7); PT = [(x, z) for x, z, _ in NEAR]
for ring, (r0, r1, n) in enumerate(((11.5, 15.5, 22), (16.5, 25, 34))):
    for i in range(n):
        d = i * 360 / n + rr.uniform(-6, 6); R = rr.uniform(r0, r1)
        if abs((d - 327 + 180) % 360 - 180) < 7: continue        # the moon looks through here
        p = pol(d, R)
        if min(math.hypot(p[0] - q[0], p[2] - q[1]) for q in PT) < 2.0: continue
        PT.append((p[0], p[2])); trunk(a, p[0], p[2], rr.uniform(.32, .6), 12.5, at(p[0], p[2]), col=np.array(BARK) * (.9 if ring == 0 else .8), n=6 if ring == 0 else 5, roots=3 if ring == 0 else 0, fl=FIX if ring else 0)
for x, z, r in NEAR:                                    # branches and leaves above
    d = norm(np.array([-x, 0, -z])); s = np.array([d[2], 0, -d[0]]); y = a.r.uniform(4.6, 6.2)
    for k in range(2): q = d * a.r.uniform(1.2, 2.6) * (1 if k == 0 else .4) + s * a.r.uniform(1.2, 2.6) * (1 if k == 0 else -1); branch(a, [x, y + k, z], np.array([x, y + k + a.r.uniform(.4, 1.2), z]) + q, r * .34, BARK)
    L = [(np.array([x, 8.2, z]) + d * a.r.uniform(-.5, 1.6) + s * g * a.r.uniform(1.0, 1.9) + [0, a.r.uniform(-.5, .8), 0], a.r.uniform(1.5, 2.1)) for g in (-1, 0, 1)]; crown(a, L, np.array([x, 6.0, z]), LEAF, .55, 1.15, 1.4, fl=FIX)
for i in range(16): p = pol(i * 22.5 + a.r.uniform(-8, 8), a.r.uniform(12.5, 16)); crown(a, [(p + [0, a.r.uniform(7.6, 9.6), 0], a.r.uniform(2.6, 3.4))], p + [0, 5, 0], np.array(LEAF) * .85, .5, 1.1, 1.8, fl=FIX)

# tents
for x, z, yaw, w, l, h, c, st, gl in ((6.3, 7.0 + .6, 214, 2.6, 3.4, 2.0, CANVAS, None, (1, .62, .26)), (-6.4, 5.4, 128, 2.5, 3.2, 1.9, (.62, .36, .26), (.80, .68, .48), (1, .62, .26)), (-7.2, -4.4 + .2, 62, 2.4, 3.0, 1.8, (.52, .56, .44), None, None), (7.6, -1.6 + .2, 282, 2.4, 3.0, 1.8, CANVAS, (.46, .50, .42), (1, .62, .26))):
    with a.at(x, max(0, at(x, z)), z, yaw=yaw): aframe(a, w, l, h, c, st, gl)
still(a, 'tent', -1.6 + 1.7, at(.1, 12.4) - .05, 12.6, 180, 1.05); a.lamp(.1, 1.8, 12.4, (1, .62, .26), 60, .3)
# a look out in the tree on the right with a ladder, a cage, lanterns on ropes
x, z, r = -5.0, 7.6, .7
with a.at(x, 0, z, yaw=147):
    a.box(-1.5, 3.55, -1.3, 1.5, 3.70, 1.5, 'a_planks', (.52, .39, .28), skip=''); [a.beam([g * 1.2, 3.55, 1.2], [g * .4, 2.2, .45], .13, 'a_plain', WOOD, caps=False) for g in (-1, 1)]; [a.beam([g * 1.4, 3.7, 1.4], [g * 1.4, 4.65, 1.4], .09, 'a_plain', WOOD) for g in (-1, 0, 1)]; a.beam([-1.5, 4.55, 1.4], [1.5, 4.55, 1.4], .08, 'a_plain', WOOD); a.beam([-1.5, 4.12, 1.4], [1.5, 4.12, 1.4], .06, 'a_plain', WOOD)
    [a.beam([g * .22 + .85, 0, 2.05], [g * .22 + .85, 3.75, 1.55], .06, 'a_plain', WOOD) for g in (-1, 1)]; [a.beam([.60, .35 + i * .42, 2.0 - i * .056], [1.10, .35 + i * .42, 2.0 - i * .056], .045, 'a_plain', WOOD) for i in range(8)]; drape(a, -.35, 1.45, 3.72, 2.35, 1.0, (.16, .13, .15), mark=(.80, .74, .62), notch=.35, sign=False); skull(a, -.35, 2.93, 1.58, .17, 0)
    a.crowd([-.9, 3.7, .5], [.9, 3.7, .5], 2, True)
A = [np.array([8.1, 4.4, 1.6]), np.array([7.4, 4.6, 6.6]), np.array([3.4, 4.5, 9.0]), np.array([-1.2, 4.6, 9.4]), np.array([-5.0, 4.8, 7.6])]
for i in range(4):
    p, q = A[i], A[i + 1]; sag = .75; n = 8; t = np.linspace(0, 1, n + 1); pt = p + (q - p) * t[:, None] - np.array([0, 1, 0]) * (sag * 4 * t * (1 - t))[:, None]; [a.beam(pt[k], pt[k + 1], .02, 'a_plain', (.40, .32, .24), caps=False, fl=NOCAST) for k in range(n)]
    for k in (2, 4, 6): lantern(a, pt[k][0], pt[k][1] - .38, pt[k][2], .15, watt=9, lamp=k == 4)
branch(a, [8.1, 5.2, 1.6], [5.6, 5.3, 1.0], .22, BARK, up=.35); chain(a, [5.95, 5.5, 1.1], [5.95, 4.15, 1.1], w=.10); still(a, 'cage', 5.95, 1.95, 1.1, 30, 1.05)
# the wall of stakes and the way in
for x0, z0, x1, z1 in ((-3.4, -8.9, -6.4, -8.2), (3.0, -9.0, 1.2, -9.6), (8.7, -2.6, 9.2, .2)):
    k = int(math.hypot(x1 - x0, z1 - z0) / .30)
    for i in range(k): t = i / k; x, z = x0 + (x1 - x0) * t, z0 + (z1 - z0) * t; h = a.r.uniform(1.7, 2.3); a.tube([[x, -.1, z], [x + a.r.uniform(-.06, .06), h, z]], [.13, .11], 5, 'a_bark', a.jit(BARK, .15)); a.lathe([(.11, 0), (0, .32)], 5, 'a_plain', (.66, .50, .34), x, h, z, smooth=False)
# loot and what lies about
with a.at(4.3, 0, 6.5, yaw=200):                          # chest
    a.box(-.48, 0, -.30, .48, .42, .30, 'a_planks', (.52, .34, .20), bevel=.03, skip='b'); a.box(-.50, .40, -.32, .50, .62, .10, 'a_planks', (.56, .37, .22), bevel=.08); [a.box(x - .04, 0, -.33, x + .04, .635, .325, 'a_plain', (.62, .47, .22), skip='b') for x in (-.34, .34)]
[skull(a, x, y, z, .10, w) for x, y, z, w in ((-3.3, 0, 7.0, 190), (-3.52, 0, 7.12, 150), (-3.4, .15, 7.08, 175))]
a.prop('prop/barrel', 5.6, 0, 5.2, 0, 1, 'break'); a.prop('prop/barrel', 6.2, 0, 4.7, 50, 1, 'break'); a.prop('prop/barrel_boom', -5.8, 0, 3.4, 0, 1, 'break'); a.prop('prop/crate', -6.0, 0, -2.3, 20, 1, 'break'); a.prop('prop/crate', -6.35, 0, -1.6, 50, 1, 'break'); a.prop('prop/weaponrack_full', -3.0, 0, 6.3, 160, 1, 'solid'); a.prop('prop/stool', .7, 0, 4.4, 0, 1, 'loose'); a.prop('prop/target', 3.6, 0, -7.0, 330, 1, 'solid')
for _ in range(34):
    d, r = a.r.uniform(0, 360), a.r.uniform(7.2, 12.5); p = pol(d, r); fern(a, p[0], max(0, at(p[0], p[2])), p[2], a.r.uniform(.45, .85), 6)
for _ in range(120):
    d, r = a.r.uniform(0, 360), 7 + 5 * a.r.random() ** 1.5 - 1.6 * (a.r.random() < .3); p = pol(d, r); tuft(a, p[0], max(0, at(p[0], p[2])), p[2], a.r.uniform(.14, .32), 4, col=(.36, .46, .20))
for x, z, s in ((-7.0, .8, .55), (6.7, -6.0, .6), (-2.6, -7.4, .5), (1.6, 7.9, .5), (9.4, 4.4, .8), (-9.3, 6.4, .9)): a.rock(x, max(0, at(x, z)) + s * .15, z, s * 1.25, s * .8, s, 'a_rock', (.46, .47, .48), sub=1, rough=.25, cut=False)
# light: moon between the trunks, mist on the ground, a cold glow all round
a.area([-.6, 6.6, -2.2], [.05, -1, .1], 9, 9, (.24, .46, 1), 210, 170)
for x, y, z, w in ((-3.5, 4.5, -3.5, 34), (3.5, 5, -5, 26), (-6, 4, 2, 24), (0, 5.4, 6, 20)): a.lamp(x, y, z, (.20, .44, 1), w, 1.2)
for x, z, w in ((-6.6, 8.6, .5), (-3.2, 10.4, .6), (-8.4, 5.6, .5), (-1.6, 8.0, .4), (-5.2, 4.4, .4)): a.shaft([x, 7.6, z], -MOON, 11.5, w * .8, w * 1.7, np.array([.065, .10, .18]) * a.r.uniform(.8, 1.2), cross=False)
for x, z, s in ((-5, -3, 3.4), (-6, 6, 3.2), (0, 9.5, 4), (6, -5, 3.2), (-10, 11, 6), (8, 13, 6), (-13, 0, 6), (12, 0, 6), (0, -11, 5)): a.puff([x, max(0, at(x, z)) + .16, z], [s, 0, 0], [0, 0, -s], np.array([.045, .07, .12]), 'a_mist')
a.line('gate 0 0 -9.6 0'); a.line('gate -2.6 0 10.2 170'); a.line('gate 9.8 0 3.9 250'); a.line('gate -9.6 0 .9 95')
[a.line('block ' + b) for b in ('4.30 3.90 .50 .5', '1.40 5.50 .40 .5', '2.10 5.50 .40 .5', '2.80 5.50 .40 .5', '7.70 -1.40 1.30 1.8', '-6.70 5.60 1.30 1.8', '-7.40 -4.30 1.20 1.8')]          # logs to sit on, tents
a.line('bound circle 0 0 6.7'); a.line('fog 9 40 .08 .14 .30'); a.line('grade night .4'); a.line('air fireflies .5')
with a.far():
    HZ = (.16, .27, .50); MD = norm([MOON[0], .30, MOON[2]]); a.dome([(-14, (.05, .08, .17)), (0, (.12, .20, .40)), (12, HZ), (26, (.10, .17, .40)), (90, (.03, .06, .19))], MD, (.56, .74, .98), wide=24, disc=(.98, .99, 1), dsize=4.6)
    a.stars(70, low=20)
    for k, (R, n, c, w) in enumerate(((78, 60, (.10, .17, .34), 1.5), (56, 44, (.055, .10, .22), 1.5))):       # trunks far away against the glow
        for i in range(n):
            d = i * 360 / n + rr.uniform(-2.5, 2.5); p = pol(d, R); s = pol(d + 90, 1); r = w * rr.uniform(.6, 1.2); H = 60; t = s * rr.uniform(-3, 3); q = [p - s * r * 1.5 + [0, -14, 0], p + s * r * 1.5 + [0, -14, 0], p + s * r * .7 + t + [0, H, 0], p - s * r * .7 + t + [0, H, 0]]; a.add([[q[0], q[2], q[1]], [q[0], q[3], q[2]]], 'a_sky', c, fl=RAW | SKY)
    a.ridge(86, 7, 33, (.12, .20, .36), (.08, .14, .28), HZ, .3, n=40, sundir=MD); a.cloud(-50, 34, 6, (.40, .52, .78), (.14, .20, .40), sundir=MD); a.cloud(-12, 30, 5, (.40, .52, .78), (.14, .20, .40), sundir=MD)
a.line('spawn player 0 -4.4 0'); a.line('spawn player -1.6 -4.8 0'); a.line('spawn enemy 0 2.2 180'); a.line('spawn enemy 3.4 .6 210'); a.line('spawn enemy -2.6 3.4 160'); a.line('spawn enemy .2 5.4 180'); a.line('spawn enemy -5.6 -.6 100')
a.line('view menu -3.6 1.4 -4.6 1.4 1.9 4.2 56'); a.line('view fire -1.4 1.2 .6 3.4 1.5 5.6 54'); a.line('view tree 3.8 1.8 -3.8 -4.2 2.8 6.0 54'); a.line('sound forest')
if __name__ == '__main__': a.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 22500, near=9); a.save()
