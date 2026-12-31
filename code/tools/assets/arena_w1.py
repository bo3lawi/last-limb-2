"""Story road 1, Lower Turnip on tax day: a village street in the first light, carts, a market with a well, the field behind the last houses. /tmp/bl/v/bin/python tools/assets/arena_w1.py [budget]"""
from way_lib import *
W = Way('w1', 'Lower Turnip', rooms=[(-4.5, -22, 4.5, -8), (-6, -4, 7, 8), (11, -5, 22, 8), (10, 12, 23, 24)], necks=[(-1.7, -9, 1.7, -3), (6, .5, 12, 3.9), (14.5, 7, 18, 13)],
        mouths=[(-7, -14.5, -4, -12), (4, -19, 7, -16.6), (-8.6, 3, -5.5, 5.4), (0, 7.5, 2.6, 10.4), (21.5, -2, 24.6, .6), (15.5, -8, 18, -4.6), (22.5, 16, 25.4, 18.6), (12, 23.5, 14.6, 26.4)], seed=11)
a = W.a
STONE = (.70, .65, .58); PALE = (.80, .75, .66); DIRT = (.64, .50, .36); GREEN = (.44, .52, .22); BEAM = (.36, .25, .18); OLD_ = (.52, .42, .32)
WALLS = [(.90, .82, .66), (.86, .74, .60), (.88, .82, .72), (.90, .78, .56), (.80, .72, .62)]; ROOFS = [(.66, .32, .22), (.55, .30, .24), (.60, .38, .24), (.50, .42, .34)]; SHUT = [(.30, .42, .36), (.34, .44, .50), (.56, .24, .20), (.62, .50, .26)]
SUN = norm([.62, .42, .66]); a.sun(SUN, (1, .74, .44), 6.6, 1.2); a.sky((.36, .46, .84), (.90, .70, .62), (.46, .40, .32), .86); a.expo = 1.34; a.sat = 1.05
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); e = W.edge(X, Z); g = 1.0 + .08 * n1(p) + .05 * n2(p) + .04 * n3(p); c = np.array(DIRT) * g[..., None]; c = mix(c, np.array([.76, .62, .45]), .5 * step(1.4, 3.6, e + .6 * n2(p))); c = mix(c, np.array([.42, .31, .24]), .5 * step(.35, 1.2, n1(p * 1.6 + 9)))
    for o in (-.62, .62):                              # ruts of carts, down the street and to the market
        q = np.exp(-((X - o - .25 * np.sin(Z * .3)) / .10) ** 2) * step(3, 0, Z); q = np.maximum(q, np.exp(-((Z - 2.2 - o - .2 * np.sin(X * .4)) / .10) ** 2) * step(0, 3, X)); q = np.maximum(q, np.exp(-((X - 16.2 - o) / .10) ** 2) * step(2, 5, Z)); c = mix(c, np.array([.34, .25, .19]), .55 * np.clip(q * (.8 + .5 * n2(p)), 0, 1))
    pl = step(5.2, 4.2, np.hypot(X - 16.5, Z - 1.5) + .5 * n2(p)); cob = np.array([.66, .60, .54]) * (1 + .10 * n3(p * 1.4) + .05 * n2(p))[..., None]; c = mix(c, cob, .8 * pl)
    k = step(.9, -.1, e + .45 * n2(p) + .25 * n1(p)) * .9; k = np.maximum(k, .9 * step(-.1, .9, n1(p * .7) + .5 * n2(p) + .8 * step(14, 19, Z) - .5)); c = mix(c, np.array(GREEN) * (1 + .12 * n1(p + 3) + .10 * n2(p) + .10 * n3(p * 1.5))[..., None], k)
    for x, z, s in ((1.6, -12.4, .5), (-2.2, 1.8, .42), (18.6, 4.6, .6), (14.0, 18.2, .5), (0.3, -18.0, .3)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.32, .08, .07]), .75 * step(1, .5, q))
    return c
a.floorpaint = floor; W.floor('a_dirt')

def stonewall(x0, x1, h=1.5):
    a.box(x0, -.1, -.45, x1, h, -.02, 'a_stone', a.jit(STONE, .06), bevel=.05, skip='b'); a.box(x0 - .02, h, -.52, x1 + .02, h + .12, .05, 'a_plain', PALE, bevel=.04, skip='b')
later = []
def border(l, mouth):
    if mouth:                                          # a yard door with a lantern
        a.box(-l / 2, -.1, -.5, l / 2, 3.2, -.02, 'a_stone', a.jit(STONE, .06), skip='b'); a.box(-.8, 0, -.06, .8, 2.3, .06, 'a_planks', (.36, .24, .17), bevel=.02, skip='zb'); a.box(-.95, 2.25, -.06, .95, 2.45, .12, 'a_plain', BEAM, bevel=.02, skip='z'); a.box(-l / 2, 3.2, -.7, l / 2, 3.34, .25, 'a_plain', BEAM, skip=''); return
    x = -l / 2
    while x < l / 2 - .05:
        w = a.r.uniform(4.6, 6.2); w = l / 2 - x if l / 2 - x < w + 1.4 else w; m = x + w / 2; d = W.room(m, 0, w, 5.4) if w >= 3.4 else 0
        if d >= 3.2 and w < 8.5:
            dd = min(d - .35, 5.0); W.take(m, w, dd + .4); ww = w - .5; h1, h2 = a.r.uniform(2.4, 2.7), a.r.uniform(1.6, 2.3); two = a.r.random() < .75
            with a.at(m, 0, -dd / 2 - .36): home(a, ww, dd, h1, h2, a.r.uniform(2.0, 2.7), a.jit(STONE, .08), WALLS[a.r.integers(5)], a.jit(BEAM, .12), ROOFS[a.r.integers(4)], SHUT[a.r.integers(4)], (1, .62, .26) if a.r.random() < .4 else None, a.r.random() < .25, two)
            stonewall(x, x + .3, 1.5); stonewall(x + w - .3, x + w, 1.5)
            if a.r.random() < .5: q = a.r.choice([-1, 1]) * ww * .33; a.box(q - .5, 0, -.36, q + .5, .42, -.02, 'a_planks', (.46, .33, .22), bevel=.02, skip='zb'); [a.rock(q + a.r.uniform(-.34, .34), .48, -.18, .12, .11, .12, 'a_plain', (.86, .74, .82), sub=0, rough=.1) for _ in range(5)]
        else:
            stonewall(x, x + w, a.r.uniform(1.6, 2.1)); dd = W.room(m, 0, w, 4)
            for i in range(int(w / 1.3)):
                if dd > 1.2: later.append((a.O[-1] + a.M[-1] @ np.array([x + (i + .5) * 1.3, .4, -.45 - min(dd, 2) * .5]), a.r.uniform(.6, .95), 0))
            if dd > 2.4: later.append((a.O[-1] + a.M[-1] @ np.array([m, 0, -1.9]), a.r.uniform(5, 6.5), a.r.uniform(1.4, 1.9)))
        x += w
W.walk(border)
for p, s, r in later:                                  # what grows behind the walls, where no house stands now
    if any(q[0] - .9 - r * .8 < p[0] < q[2] + .9 + r * .8 and q[1] - .9 - r * .8 < p[2] < q[3] + .9 + r * .8 for q in W.used): continue
    if r: tree(a, p[0], 0, p[2], s, r, col=a.jit((.42, .50, .20), .12), blobs=4)
    else: bush(a, *p, s, n=1)
# arches over the necks: a beam gate with a shield, the door itself is the program's
for x, z, yaw, w in W.doors:
    with a.at(x, 0, z, yaw=yaw):
        for g in (-1, 1): a.box(g * (w / 2) - .22, 0, -.24, g * (w / 2) + .22, 3.4, .24, 'a_stone', a.jit(STONE, .05), bevel=.05, skip='b')
        a.box(-w / 2 - .5, 3.3, -.26, w / 2 + .5, 3.62, .26, 'a_planks', BEAM, bevel=.03); saddle(a, -w / 2 - .6, w / 2 + .6, -.62, .62, 3.62, .62, col=ROOFS[0])
        a.box(-.5, 2.62, -.05, .5, 3.32, .05, 'a_planks', (.60, .14, .12), bevel=.02); a.box(-.07, 2.7, -.08, .07, 3.24, .08, 'a_plain', GOLD, bevel=.01)
# the king's cart with what he has collected, posters, a well in the market
def arm(x, y, z, yaw, col):
    with a.at(x, y, z, yaw=yaw): a.tube([[0, 0, 0], [0, .03, .30], [0, 0, .56]], [.055, .05, .035], 5, 'a_plain', col); a.box(-.045, -.03, .54, .045, .03, .72, 'a_plain', col, bevel=.015); a.box(-.03, -.03, -.02, .03, .03, .002, 'a_plain', (.5, .08, .07))
SK = [(.90, .70, .56), (.80, .58, .44), (.94, .78, .64), (.62, .42, .32)]
for cx, cz, cy in ((3.0, -12.9, 20), (12.8, 5.8, 70)):
    a.prop('prop/cart', cx, 0, cz, cy, 1.05, 'solid')
    with a.at(cx, 0, cz, yaw=cy): [arm(a.r.uniform(-.4, .4), .95 + .07 * (i // 5), a.r.uniform(-.6, .3), a.r.uniform(0, 360), SK[i % 4]) for i in range(15)]
with a.at(16.5, 0, 1.5):
    a.lathe([(1.05, 0), (1.05, .8), (1.12, .8), (1.12, .95), (.80, .95), (.80, .1)], 12, 'a_stone', STONE, crease=True); a.disc(0, .35, 0, .8, 12, 'a_plain', (.10, .16, .20)); [a.box(g * 1.0 - .09, .5, -.09, g * 1.0 + .09, 2.5, .09, 'a_planks', BEAM, skip='b') for g in (-1, 1)]; a.tube([[-1.1, 2.1, 0], [1.1, 2.1, 0]], .08, 6, 'a_bark', BEAM); saddle(a, -1.35, 1.35, -.9, .9, 2.45, .8, col=ROOFS[1]); a.beam([0, 2.1, 0], [0, 1.2, 0], .025, 'a_plain', OLD_, caps=False)
a.line('block 16.5 1.5 1.12 1.0')
for x, z, yaw, c in ((13.2, -3.6, 0, (.72, .20, .16)), (20.0, -3.4, 0, (.26, .40, .46)), (20.6, 5.8, 180, (.80, .62, .22))):       # market stalls
    with a.at(x, 0, z, yaw=yaw):
        a.box(-1.1, 0, -.4, 1.1, .85, .4, 'a_planks', a.jit(OLD_, .1), bevel=.03, skip='b'); [a.box(g * 1.15 - .05, 0, f - .05, g * 1.15 + .05, 2.2 + .3 * (f < 0), f + .05, 'a_plain', BEAM, skip='b') for g in (-1, 1) for f in (-.6, .6)]
        for i in range(6): x0 = -1.3 + i * .434; a.quad([x0, 2.12, .9], [x0 + .434, 2.12, .9], [x0 + .434, 2.62, -.75], [x0, 2.62, -.75], 'a_cloth', c if i % 2 else (.90, .85, .74)); a.quad([x0, 1.9, .9], [x0 + .434, 1.9, .9], [x0 + .434, 2.12, .9], [x0, 2.12, .9], 'a_cloth', c if i % 2 else (.90, .85, .74))
        for i in range(14): a.rock(a.r.uniform(-1, 1), .93, a.r.uniform(-.3, .3), .11, .10, .11, 'a_plain', [(.88, .76, .84), (.80, .40, .24), (.52, .62, .26)][i % 3], sub=0, rough=.1)
    a.line('block %.2f %.2f .75 1.0' % (x, z))
# the field: rows of turnips, a scarecrow with one arm, posts with notices
for i in range(7):
    for k in range(5):
        x, z = 19.4 + .55 * k, 13.6 + i * .52
        if W.edge(np.array(x), np.array(z)) > .3: a.rock(x, .06, z, .12, .10, .12, 'a_plain', a.jit((.84, .66, .78), .08), sub=0, rough=.1); tuft(a, x, .10, z, .26, 4, col=(.36, .52, .20))
with a.at(20.9, 0, 21.6, yaw=205): a.beam([0, 0, 0], [0, 1.9, 0], .08, 'a_bark', OLD_); a.beam([0, 1.45, 0], [.75, 1.5, 0], .07, 'a_bark', OLD_); a.lathe([(.05, .8), (.28, .85), (.24, 1.4), (.10, 1.55)], 7, 'a_cloth', (.44, .34, .26)); a.rock(0, 1.8, 0, .19, .20, .19, 'a_plain', (.86, .58, .22), sub=1, rough=.05); a.lathe([(.36, 1.92), (.17, 1.96), (.14, 2.2), (0, 2.24)], 8, 'a_hay', (.70, .56, .30))
for x, z, yaw in ((-3.9, -10.2, 70), (5.9, 7.2, 215), (11.6, 7.3, 140)):
    with a.at(x, 0, z, yaw=yaw): a.box(-.06, 0, -.06, .06, 2.0, .06, 'a_plain', BEAM, skip='b'); a.box(-.42, 1.15, .05, .42, 1.95, .09, 'a_planks', OLD_, bevel=.01); a.quad([-.28, 1.24, .10], [.28, 1.24, .10], [.28, 1.86, .10], [-.28, 1.86, .10], 'a_plain', (.90, .84, .68)); [a.quad([-.2, 1.3 + i * .09, .105], [.2 - .1 * (i == 0), 1.3 + i * .09, .105], [.2 - .1 * (i == 0), 1.33 + i * .09, .105], [-.2, 1.33 + i * .09, .105], 'a_plain', (.34, .24, .20)) for i in range(4)]; arm(-.08, 1.76, .11, 90, (.55, .12, .10))
for n, x, z, y in (('barrel', -3.8, -16.6, 0), ('barrel', -3.9, -17.5, 40), ('crate', 3.9, -9.6, 10), ('barrel', -5.2, -2.6, 0), ('crate', -5.3, 1.4, 25), ('barrel', 5.8, -3.0, 0), ('barrel_boom', 6.2, 6.6, 0), ('crate', 11.8, -4.0, 15), ('barrel', 21.2, 3.2, 0), ('barrel_boom', 21.3, 4.2, 0), ('crate', 22.0, 13.2, 0), ('barrel', 10.8, 15.5, 0)): a.prop('prop/' + n, x, 0, z, y, 1, 'break')
for x, z, y in ((-5.0, 6.9, 30), (-4.0, 7.3, 100), (11.0, 20.4, 80), (11.2, 21.8, 100)): a.prop('prop/haybale', x, 0, z, y, 1, 'loose')
bunting(a, [-4.6, 4.4, -1], [6.6, 4.6, 2.5], .7, 14); bunting(a, [11.2, 4.2, 6.8], [21.8, 4.4, -2.6], .9, 16)
for x, z in ((4.3, -14.6), (-5.8, -.6), (21.7, 2.0)): lantern(a, x, 2.5, z, .16, watt=20)
for i in range(170):
    x, z = a.r.uniform(-8, 25), a.r.uniform(-24, 27); e = float(W.edge(np.array(x), np.array(z)))
    if -.4 < e < .55 or (e > 0 and z > 14 and x > 11): tuft(a, x, 0, z, a.r.uniform(.14, .32), 4)
for x, z, y, s in ((-15, 6, 0, 1), (30, -6, 0, 1), (4, 18, 0, 1), (-3, 24, 0, 1), (28, 32, 0, 1), (-14, -16, 0, 1), (14, -17, 0, 1), (6, -26, 0, 1), (-8, 14, 0, 1)): tree(a, x, 0, z, a.r.uniform(6.5, 9), a.r.uniform(2.5, 3.6), col=a.jit((.42, .48, .20), .12), blobs=4, fl=FIX)
with a.at(2, 0, 34, yaw=200): windmill(a, fl=FIX)
ground(a, W.half - 2, 90, lambda x, z: -.05 + 0 * x + 5 * step(30, 85, np.hypot(x, z)), 'a_grass', lambda p: np.array(GREEN) * (1 + .15 * n1(p * .3))[:, None], n=40, rings=6, fl=FIX) if False else None
a.quad([-60, -.06, 70], [80, -.06, 70], [80, -.06, -70], [-60, -.06, -70], 'a_grass', GREEN, fl=FIX)
a.line('fog 16 100 .95 .76 .60'); a.line('grade gold .4'); a.line('air leaves .3'); a.line('sound yard')
with a.far():
    HZ = (.99, .80, .60); a.dome([(-14, (.70, .52, .36)), (0, HZ), (6, (.98, .74, .60)), (15, (.82, .66, .72)), (34, (.46, .52, .80)), (90, (.22, .30, .64))], SUN, (1, .88, .56), wide=34, disc=(1, .95, .8), dsize=3.6)
    a.ridge(92, 17, 41, (.70, .58, .62), (.48, .42, .58), HZ, .5, n=44, sundir=SUN); a.ridge(80, 8, 43, (.60, .52, .36), (.40, .38, .36), HZ, .4, n=44, sundir=SUN)
    for az, el, s in ((12, 16, 8), (70, 24, 6), (130, 20, 8), (200, 25, 7), (300, 18, 7)): a.cloud(az, el, s, (1, .92, .80), (.72, .60, .70), haze=HZ, hz=.15)
a.line('spawn player 0 -20.4 0'); a.line('spawn player -1.5 -20.8 0')
a.line('view menu 2.6 1.6 -20.5 -.8 1.7 -10 54')
if __name__ == '__main__': W.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 34000)
