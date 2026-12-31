"""Story road 2, the Crooked Wood at dusk: a path between giants, the bandits' stakes, Nan's cart and her cage, the ford of the Twins. /tmp/bl/v/bin/python tools/assets/arena_w2.py [budget]"""
from way_lib import *
W = Way('w2', 'The Crooked Wood', rooms=[(-4.5, -21, 4.5, -8), (-7, -4, 7, 8), (-24, -5, -11, 8), (-24, 12, -10, 25)], necks=[(-1.7, -9, 1.7, -3), (-12, .5, -6, 3.7), (-19.5, 7, -16.1, 13)],
        mouths=[(-7, -13, -4, -10.8), (4, -17.5, 7, -15.2), (6.5, 1, 9.4, 3.2), (-2.6, 7.5, -.4, 10.4), (-26.4, -1, -23.5, 1.4), (-15.6, -7.6, -13.4, -4.5), (-10.5, 17, -7.4, 19.4), (-26.6, 20, -23.5, 22.4)], seed=21)
a = W.a; EARTH = (.52, .42, .30); MOSS = (.36, .46, .20); BARK = (.42, .33, .27); LEAF = (.46, .46, .18); CANVAS = (.80, .70, .52)
SUN = norm([-.70, .40, .58]); a.sun(SUN, (1, .60, .28), 9.5, 1.0); a.sky((.22, .34, .50), (.40, .44, .40), (.12, .14, .08), 1.1); a.expo = 1.75; a.sat = 1.06; a.sunover = ([-.6, .55, .55], [1.0, .74, .46]); a.peoplek = 1.3; a.low = -9
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
rr = np.random.default_rng(14); LV = [(rr.uniform(-27, 10), rr.uniform(-23, 27), rr.uniform(.05, .10), rr.random() * 3.14, rr.integers(3)) for _ in range(900)]
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); e = W.edge(X, Z); g = 1.0 + .10 * n1(p) + .07 * n2(p) + .05 * n3(p); c = np.array(EARTH) * g[..., None]; k = step(1.9, .1, e + .7 * n2(p) + .4 * n1(p)); k = np.maximum(k, .8 * step(.3, 1.1, n1(p * .8 + 7) + .4 * n2(p))); c = mix(c, np.array(MOSS) * (1 + .14 * n2(p) + .1 * n3(p))[..., None], .9 * k)
    if X.ndim == 2:
        n = X.shape[0]; h = W.half; cx, cz = a.centre
        for x, z, s, th, q in LV:
            i0, i1 = int(((z - cz) / h * .5 + .5) * n), int(((x - cx) / h * .5 + .5) * n)
            if not (4 < i0 < n - 4 and 4 < i1 < n - 4): continue
            sl = (slice(i0 - 3, i0 + 4), slice(i1 - 3, i1 + 4)); U, V = X[sl] - x, Z[sl] - z; u, v = U * math.cos(th) + V * math.sin(th), V * math.cos(th) - U * math.sin(th); m = step(1.3, .6, np.hypot(u / s, v / s * 1.9)); c[sl] = mix(c[sl], np.array([(.78, .44, .16), (.66, .30, .12), (.80, .62, .24)][q]), .85 * m)
    for x, z, s in ((1.4, -12, .5), (-2.4, 3.6, .5), (-17, 1.0, .5), (-14, 19, .6)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.30, .08, .06]), .75 * step(1, .5, q))
    w = step(1.5, .9, np.abs(Z - 20.6 - .6 * np.sin(X * .5)) + .2 * n2(p)); return mix(c, np.array([.26, .34, .32]) * (1 + .12 * n3(p * 2))[..., None], .85 * w)        # the ford
a.floorpaint = floor; W.floor('a_dirt', margin=3.0)
a.quad([-70, -.08, 70], [50, -.08, 70], [50, -.08, -70], [-70, -.08, -70], 'a_grass', np.array(MOSS) * .7, fl=FIX)
T = []
def grow(x, z, r, near=True):
    if W.dist(np.array(x), np.array(z)) < r * 1.15 or any(math.hypot(x - q[0], z - q[1]) < r + q[2] + (.25 if near else 1.2) for q in T): return False
    T.append((x, z, r)); trunk(a, x, z, r, 11 if near else 12.5, 0, col=a.jit(np.array(BARK) * (1 if near else .8), .1), n=8 if near else 5, roots=4 if near else 0, fl=0 if near else FIX); return True
for x, z, yaw, l in W.edges:                           # a wall of trees along the way, thickets between them
    d, s = pol(yaw, 1), pol(yaw + 90, 1); n = max(1, round(l / 1.75))
    for i in range(n):
        u = (i + .5) / n * l - l / 2 + a.r.uniform(-.25, .25); r = a.r.uniform(.42, .72); o = a.r.uniform(.5, 1.0) + r * .5; p = np.array([x, 0, z]) + s * u - d * o; grow(p[0], p[2], r)
        q = np.array([x, 0, z]) + s * (u + .8) - d * .55
        if W.dist(np.array(q[0]), np.array(q[2])) > .3:
            if a.r.random() < .5: bush(a, q[0], .2, q[2], a.r.uniform(.6, 1.0), col=a.jit((.30, .40, .17), .15), n=1)
            else: a.rock(q[0], .3, q[2], a.r.uniform(.5, .8), a.r.uniform(.4, .8), .5, 'a_rock', a.jit((.44, .47, .42), .1), sub=1, rough=.25)
        if a.r.random() < .8: f = np.array([x, 0, z]) + s * (u + a.r.uniform(-.6, .6)) + d * a.r.uniform(-.1, .35); fern(a, f[0], 0, f[2], a.r.uniform(.45, .8), 5, col=a.jit((.34, .44, .18), .15))
for _ in range(420):
    x, z = a.r.uniform(-34, 17), a.r.uniform(-30, 34); d = float(W.dist(np.array(x), np.array(z)))
    if 2.2 < d < 9: grow(x, z, a.r.uniform(.35, .6), False)
for x, z, r in list(T)[::2]:                           # leaves above
    if W.dist(np.array(x), np.array(z)) < 3: v = np.array([x, 0, z]); crown(a, [(v + [a.r.uniform(-1, 1), a.r.uniform(7.4, 8.6), a.r.uniform(-1, 1)], a.r.uniform(1.7, 2.4))], v + [0, 5.5, 0], a.jit(LEAF, .15), .55, 1.2, 1.6, fl=FIX)
    else: v = np.array([x, 0, z]); crown(a, [(v + [0, a.r.uniform(7.6, 9.6), 0], a.r.uniform(2.6, 3.4))], v + [0, 5, 0], np.array(LEAF) * .7, .5, 1.1, 1.8, fl=FIX)
# gates of stakes
for x, z, yaw, w in W.doors:
    with a.at(x, 0, z, yaw=yaw):
        for g in (-1, 1):
            a.tube([[g * (w / 2 + .05), -.1, 0], [g * (w / 2 + .12), 3.9, 0]], [.2, .16], 7, 'a_bark', BARK); a.lathe([(.16, 0), (0, .4)], 6, 'a_plain', (.68, .52, .36), g * (w / 2 + .12), 3.9, 0, smooth=False); skull(a, g * (w / 2 + .1), 3.15, .22, .12, 0)
            for i in range(3): a.tube([[g * (w / 2 + .45 + .3 * i), -.1, .1], [g * (w / 2 + .5 + .3 * i), 2.5 - .2 * i, .0]], [.14, .11], 5, 'a_bark', a.jit(BARK, .12)); a.lathe([(.11, 0), (0, .3)], 5, 'a_plain', (.68, .52, .36), g * (w / 2 + .5 + .3 * i), 2.5 - .2 * i, 0, smooth=False)
        a.tube([[-w / 2 - .5, 3.35, 0], [w / 2 + .5, 3.35, 0]], .13, 6, 'a_bark', BARK); [a.beam([u, 3.3, .1], [u, 2.8, .12], .02, 'a_plain', (.5, .42, .3), caps=False) for u in (-.5, 0, .5)]; [loose_arm(a, u, 2.85, .12, 0, SKINS[i], pitch=85) for i, u in enumerate((-.5, 0, .5))]
# Nan's wagon, tents, fire, cage, the price list
a.prop('prop/cart', 3.6, 0, 4.6, 200, 1.1, 'solid')
for x, z, yaw, c, st, gl in ((-21.8, 5.6, 130, CANVAS, None, (1, .62, .26)), (-21.9, -2.6, 60, (.62, .36, .26), (.80, .68, .48), (1, .62, .26)), (-12.6, 6.6, 210, (.52, .56, .44), None, None)):
    with a.at(x, 0, z, yaw=yaw): aframe(a, 2.5, 3.0, 1.9, c, st, gl)
    a.line('block %.2f %.2f 1.25 1.8' % (x, z))
with a.at(-17.4, 0, 2.0):
    for i in range(9): p = pol(i * 40, .66); a.rock(p[0], .08, p[2], .17, .13, .15, 'a_plain', a.jit((.52, .49, .48), .1), sub=0, rough=.15)
    for i in range(5): p = pol(i * 72 + 12, .46); a.tube([p + [0, .04, 0], [p[0] * -.05, .50, p[2] * -.05]], [.075, .055], 5, 'a_bark', (.26, .18, .14), caps=True)
a.torch(-17.4, .25, 2.0, 2.2, watt=0); a.lamp(-17.4, 1.1, 2.0, (1, .50, .16), 420, .3); a.line('hazard fire -17.4 2.0 1.0 1.0 0'); a.line('light -17.4 1.0 2.0 1.0 .50 .18 7')
still(a, 'cage', -13.2, 0, -2.6, 20, 1.1); a.line('block -13.2 -2.6 .9 2.2'); still(a, 'skullpile', -20.6, 0, 1.4, 60, .9)
with a.at(-22.6, 0, 1.4, yaw=95): a.box(-.9, .9, -.05, .9, 2.3, .05, 'a_planks', (.52, .40, .28), bevel=.02); [a.box(g * .7 - .06, 0, -.05, g * .7 + .06, 2.4, .05, 'a_plain', BARK, skip='b') for g in (-1, 1)]; [loose_arm(a, -.65 + .32 * i, 2.1, .10, 0, SKINS[i % 4], pitch=88) for i in range(5)]
# the ford: stepping stones, a fallen giant, two graves already dug
for i in range(9): x = -22.6 + i * 1.5; a.rock(x, .02, 20.6 + .6 * math.sin(x * .5) + (.5 if i % 2 else -.5), .42, .12, .36, 'a_rock', (.52, .54, .50), sub=1, rough=.15)
a.tube([[-24.8, .5, 14.4], [-21.5, .55, 13.2]], [.5, .42], 9, 'a_bark', BARK, caps=True); a.line('wall -24.6 14.3 -21.5 13.2 1.0')
for x in (-12.6, -11.4): pit_ = [x, 23.4]; a.box(x - .42, 0, 22.6, x + .42, .22, 24.4, 'a_dirt', (.44, .34, .25), bevel=.12, skip='b'); a.prop('prop/gravestone1' if x < -12 else 'prop/gravestone2', x, 0, 24.7, 180, .9)
for n, x, z, y in (('barrel', -3.8, -9.0, 0), ('crate', 3.7, -19.4, 25), ('barrel', 5.9, -3.2, 0), ('barrel_boom', -6.0, 6.8, 0), ('crate', -6.2, -2.8, 10), ('barrel', -11.8, 4.2, 0), ('barrel_boom', -12.0, -.6, 0), ('crate', -22.8, 7.2 - 4.2, 0), ('barrel', -10.9, 13.0, 0), ('barrel', -23.0, 24.2, 0)): a.prop('prop/' + n, x, 0, z, y, 1, 'break')
a.prop('prop/weaponrack_full', -16.8, 0, 7.4, 180, 1, 'solid')
for x, z in ((-1.6, -6), (-9, .7), (-20.0, 10)): lantern(a, x, 2.5, z, .16, watt=26)
for i in range(16): r = W.rooms[i % 4]; x, z = a.r.uniform(r[0], r[2]), a.r.uniform(r[1], r[3]); a.shaft([x, 7.6, z], -SUN, 10, .5, 1.0, np.array([.13, .085, .035]) * a.r.uniform(.7, 1.2), cross=False); a.puff([x, .16, z], [2.8, 0, 0], [0, 0, -2.8], np.array([.05, .045, .03]), 'a_mist')
for r in W.rooms: a.lamp((r[0] + r[2]) / 2, 6, (r[1] + r[3]) / 2, (.80, .74, .50), 150, 2.0)
a.line('fog 9 48 .46 .38 .22'); a.line('grade gold .35'); a.line('air leaves .6'); a.line('sound forest')
with a.far():
    HZ = (.70, .56, .32); a.dome([(-14, (.18, .16, .09)), (0, (.46, .36, .20)), (12, HZ), (30, (.52, .52, .44)), (90, (.26, .34, .46))], SUN, (1, .80, .46), wide=34)
    for k, (R, n, c, w) in enumerate(((78, 56, (.38, .30, .17), 1.5), (56, 40, (.24, .19, .11), 1.5))):
        for i in range(n):
            d = i * 360 / n + rr.uniform(-2.5, 2.5); p = pol(d, R); s = pol(d + 90, 1); r = w * rr.uniform(.6, 1.2); H = 60; t = s * rr.uniform(-3, 3); q = [p - s * r * 1.5 + [0, -14, 0], p + s * r * 1.5 + [0, -14, 0], p + s * r * .7 + t + [0, H, 0], p - s * r * .7 + t + [0, H, 0]]; a.add([[q[0], q[2], q[1]], [q[0], q[3], q[2]]], 'a_sky', c, fl=SKY | RAW)
a.line('spawn player 0 -19.6 0'); a.line('spawn player -1.5 -20 0'); a.line('view menu 2.6 1.6 -19.5 -.8 1.7 -10 54')
if __name__ == '__main__': W.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 34000)
