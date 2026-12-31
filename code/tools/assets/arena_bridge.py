"""The great bridge in the evening: a broad deck over a deep gorge, parapets with gaps, castle and waterfall behind. /tmp/bl/v/bin/python tools/assets/arena_bridge.py [budget]"""
from arena_lib import *
a = Arena('bridge', 81, half=9.6)
STONE = (.66, .60, .60); PALE = (.78, .71, .68); DARK = (.46, .42, .47); FLAG = (.60, .62, .57); ROCK = (.54, .48, .50); GREEN = (.40, .44, .24); WOODD = (.42, .29, .21); BLU = (.42, .44, .58)
SUN = norm([.86, .33, .30]); a.sun(SUN, (1, .66, .34), 6.4, 1.5); a.sky((.20, .32, .80), (.56, .48, .68), (.30, .30, .42), .82); a.expo = 1.18; a.sat = 1.08; a.low = -99
a.line('title The Long Bridge')
W, L = 6.0, 9.4                                        # half width and half length of the part one fights on
GAPS = {1: [(-1.9, 1.9)], -1: [(-6.2, -3.2), (3.0, 6.0)]}  # where the parapet is gone: side: from z to z
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def edge(g, z):
    """how far the deck goes out on side g"""
    e = np.full(np.shape(z), W)
    for z0, z1 in GAPS[g]: k = step(z0 - .1, z0 + .5, z) * step(z1 + .1, z1 - .5, z); e = e - k * (.55 + .30 * np.sin(z * 5.1 + g) + .16 * np.sin(z * 11.3))
    return e
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); g = 1.0 + .06 * n1(p) + .05 * n2(p) + .03 * n3(p); c = np.array(FLAG) * g[..., None]; c = mix(c, np.array([.74, .71, .64]), .5 * step(2.6, 1.0, np.abs(X) + .5 * n2(p))); c = mix(c, np.array([.42, .42, .36]), .6 * step(4.0, 5.6, np.abs(X) + .5 * n1(p * 1.5)))
    for x in (-3.55, 3.55): c = mix(c, np.array([.40, .36, .38]), .8 * step(.09, .05, np.abs(X - x - .02 * n2(p))))
    r = np.hypot(X, Z); c = mix(c, np.array([.42, .37, .40]), .7 * (np.exp(-((r - 2.5) / .07) ** 2) + np.exp(-((r - 2.2) / .04) ** 2))); t = np.arctan2(X, Z); star = np.abs(((t / (np.pi / 4)) % 1) - .5) * 2; c = mix(c, np.array([.86, .72, .56]), .55 * step(.03, -.03, r - (.75 + 1.3 * star ** 2.2)))
    for x, z, s in ((1.6, 3.4, .45), (-2.9, -1.3, .35), (3.2, -4.2, .3)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.40, .09, .08]), .7 * step(1, .5, q))
    return c
a.floorpaint = floor
zs = np.linspace(-L, L, 41); T = []
for i in range(40):
    z0, z1 = zs[i], zs[i + 1]; l0, l1, r0, r1 = edge(1, z0), edge(1, z1), -edge(-1, z0), -edge(-1, z1); P = lambda x, z: [x, 0, z]
    for (x0, x1, y0, y1) in ((r0, 0, r1, 0), (0, l0, 0, l1)): T += [[P(y0, z1), P(y1, z1), P(x1, z0)], [P(y0, z1), P(x1, z0), P(x0, z0)]]
    for g, e0, e1 in ((1, l0, l1), (-1, r0, r1)):     # broken edge of the deck
        q = [[e0, -1.0, z0], [e1, -1.0, z1], [e1, 0, z1], [e0, 0, z0]]; a.quad(*(q[::-1] if g > 0 else q), 'a_stone', a.jit(STONE, .1))
a.add(np.array(T), 'a_cobble', fl=FLOOR, tile=3.0)
# the deck goes on to both ends
for z0, z1 in ((L, 23.5), (-15.5, -L)): a.quad([-W, 0, z1], [W, 0, z1], [W, 0, z0], [-W, 0, z0], 'a_cobble', FLAG, tile=3.0)
# parapets, posts with lamps and flags
def para(g, z0, z1, fl=0):
    n = max(1, round((z1 - z0) / 1.1)); x0, x1 = sorted((g * (W - .05), g * (W + .38))); a.box(x0 - .04, -.35, z0, x1 + .04, .22, z1, 'a_plain', a.jit(PALE, .04), bevel=.04, skip='b', fl=fl); a.box(x0, .2, z0, x1, .92, z1, 'a_stone', a.jit(STONE, .05), skip='bt', fl=fl); a.box(x0 - .07, .90, z0, x1 + .07, 1.08, z1, 'a_plain', a.jit(PALE, .04), bevel=.05, skip='b', fl=fl)
def post(g, z, lamp=True, flag=None, fl=0):
    x = g * (W + .16); a.box(x - .38, -.6, z - .38, x + .38, 1.38, z + .38, 'a_stone', a.jit(PALE, .05), bevel=.06, skip='b', fl=fl); a.box(x - .46, 1.36, z - .46, x + .46, 1.54, z + .46, 'a_plain', PALE, bevel=.06, skip='', fl=fl)
    if lamp: a.lathe([(.08, 1.5), (.10, 1.62), (.05, 1.7), (.05, 1.95), (.26, 2.10), (.30, 2.28), (.24, 2.26)], 8, 'a_plain', IRON, x, 0, z, smooth=False, fl=fl); a.torch(x, 2.24, z, 1.25, watt=34, out=(-g, 0, 0)) if not fl else flame(a, x, 2.25, z, 1.2)
    if flag is not None: a.tube([[x, 1.5, z], [x, 5.0, z]], [.05, .035], 5, 'a_plain', WOODD, fl=fl); a.lathe([(0, 0), (.08, .06), (0, .22)], 5, 'a_plain', GOLD, x, 5.0, z, fl=fl | FIX); pennant(a, x, 4.9, z, 2.0, .85, flag, yaw=248, fl=fl)
for g in (1, -1):
    cuts = [-L]; [cuts.extend(k) for k in GAPS[g]]; cuts.append(L)
    for i in range(0, len(cuts), 2):
        z0, z1 = cuts[i], cuts[i + 1]; k = max(1, round((z1 - z0) / 2.4)); s = np.linspace(z0, z1, k + 1)
        for j in range(k): para(g, s[j], s[j + 1])
    for z0, z1 in GAPS[g]:                               # stones that hang on at the ends of a gap
        for z, d in ((z0, 1), (z1, -1)): a.box(*sorted((g * (W - .05), g * (W + .36)))[:1], -.3, min(z, z + d * .35), max(g * (W - .05), g * (W + .36)), .50, max(z, z + d * .35), 'a_stone', a.jit(STONE, .08), bevel=.04, skip='b'); a.rock(g * (W - .55), .1, z + d * a.r.uniform(.5, .9), .22, .15, .18, 'a_stone', PALE, sub=0, rough=.15)
        a.line('hazard pit %.2f %.2f %.2f %.2f 0' % (g * (W + .25), (z0 + z1) / 2, 1.3, z1 - z0)); a.line('bound box %.2f %.2f %.2f %.2f' % (min(g * 5.3, g * 7.0), z0 + .15, max(g * 5.3, g * 7.0), z1 - .15))
for z, f in ((-7.8, RED), (7.6, RED)): post(1, z, True, None); post(-1, z, True, None)
for g, z, f in ((1, -4.0, BLUE), (1, 4.2, RED), (-1, -1.0, RED)): post(g, z, False, f)
for g in (1, -1):                                       # the way to the castle and back
    for z in (12.2, 16.2, 20.2): post(g, z, z != 16.2, RED if z == 16.2 else None, fl=FIX)
    for z0, z1 in ((L, 12.2), (12.2, 16.2), (16.2, 20.2), (20.2, 23.4), (-15.4, -L)): para(g, z0, z1, fl=FIX)
# arches below
for g, yaw in ((1, 90), (-1, 270)):
    with a.at(g * W, 0, 0, yaw=yaw):
        for c in (-22, -11, 0, 11, 22): a.archwall(c - 5.5, c + 5.5, -26, -.95, 8.2, -7.5, -3.0, -.02, 'a_stone', STONE, n=10, incol=DARK, fl=FIX); a.voussoirs(c, -7.5, 8.2, -.2, .16, col=PALE, n=13, th=.6, fl=FIX)
        for c in (-16.5, -5.5, 5.5, 16.5): a.convex([[[c - 1.3, -26, 0], [c, -26, 1.5], [c, -4.2, 1.5], [c - 1.3, -4.2, 0]], [[c + 1.3, -26, 0], [c, -26, 1.5], [c, -4.2, 1.5], [c + 1.3, -4.2, 0]], [[c - 1.3, -4.2, 0], [c, -4.2, 1.5], [c + 1.3, -4.2, 0], [c, -2.6, 0]]], 'a_stone', STONE, fl=FIX)
        a.box(-27, -1.1, -.02, 27, -.78, .22, 'a_plain', PALE, skip='zxX', fl=FIX)
# cliffs, river, land
cliff(a, (75, 27), (-75, 24), -36, 0, 5, 36, 7, 3.4, .16, col=ROCK, top=GREEN); cliff(a, (-75, -16), (75, -18), -36, 0, 15, 30, 6, 3.0, .16, col=ROCK, top=GREEN)
a.quad([-190, -34, 60], [190, -34, 60], [190, -34, -50], [-190, -34, -50], 'a_water', (.62, .50, .58), fl=FIX)
hill = Lump(9, 14, .02, .09)
def land(x, z): d = np.maximum(0, np.abs(z - 4) - 21); return -.2 + d * .13 + step(0, 26, d) * 5 * hill(np.stack([x, 0 * x, z], 1)) + .012 * np.maximum(0, np.abs(x) - 14) ** 1.35
lc = lambda p: mix(np.array(GREEN), np.array([.56, .48, .28]), step(-.3, 1.1, n1(p * .2))) * (1 + .1 * n2(p * .3))[:, None]
a.patch(lambda u, v: (lambda x, z: np.stack([x, land(x, z), z], 1))(75 - 150 * u, 24.6 + 48 * v ** 1.5), 24, 7, 'a_grass', lc, smooth=True, tile=4, fl=FIX); a.patch(lambda u, v: (lambda x, z: np.stack([x, land(x, z), z], 1))(-75 + 150 * u, -16.6 - 40 * v ** 1.5), 16, 4, 'a_grass', lc, smooth=True, tile=4, fl=FIX)
at = lambda x, z: float(land(np.array([float(x)]), np.array([float(z)]))[0])
# the waterfall, right of the castle
FX = -19.5
with a.at(FX, 0, 25.6, yaw=180):
    a.convex([[[-6.5, -30, -1], [-3.6, -30, 1.4], [-3.0, 5.4, .8], [-6.5, 6.2, -1]], [[-3.6, -30, 1.4], [-3.0, -30, -1], [-2.7, 5.4, -1], [-3.0, 5.4, .8]]], 'a_rock', ROCK, tile=5, fl=FIX); a.convex([[[6.5, -30, -1], [3.6, -30, 1.4], [3.0, 6.4, .8], [6.5, 7.8, -1]], [[3.6, -30, 1.4], [3.0, -30, -1], [2.7, 6.4, -1], [3.0, 6.4, .8]]], 'a_rock', ROCK, tile=5, fl=FIX); a.quad([-3.6, -30, -.6], [3.6, -30, -.6], [3.6, 5.4, -.6], [-3.6, 5.4, -.6], 'a_rock', DARK, tile=5, fl=FIX)
    for x, w, y, z, c in ((0, 5.6, 4.6, .0, (.56, .58, .82)), (-1.3, 1.5, 4.7, .5, (.86, .78, .92)), (1.2, 1.9, 4.65, .35, (.78, .72, .90)), (.1, .8, 4.7, .7, (1, .90, .96))): flow(a, [[x, y, z - 2.4], [x, y + .02, z + .2], [x, y - .8, z + .9], [x, y - 5, z + 1.3], [x, -14, z + 1.9], [x, -33, z + 2.6]], [w, w, w * 1.02, w * 1.08, w * 1.2, w * 1.4], 'a_water', c, fl=RAW | FIX | NOCAST)
    for i in range(9): x = a.r.uniform(-4, 4); s = a.r.uniform(3, 6); a.puff([x, -31 + s * .5 + a.r.uniform(0, 5), 3 + a.r.uniform(0, 3)], [s, 0, 0], [0, s, 0], np.array([.20, .17, .24]), 'a_mist')
    for y, s in ((3.6, 1.6), (0, 2.4), (-8, 3.2)): a.puff([0, y, 2.6], [3.6, 0, 0], [0, s, 0], np.array([.13, .11, .15]), 'a_mist')
    a.rock(-3.3, 5.0, .6, 1.2, 1.0, 1.1, 'a_rock', ROCK, cut=False, fl=FIX); a.rock(3.3, 5.2, .5, 1.3, 1.1, 1.2, 'a_rock', ROCK, cut=False, fl=FIX); a.rock(-.4, 4.5, .1, .55, .5, .6, 'a_rock', DARK, cut=False, fl=FIX)
for y0, x, z, s in ((-22, 9, 6, 12), (-24, -10, 2, 13), (-20, 26, 4, 14), (-21, -28, 8, 14), (-25, 0, 10, 12)): a.puff([x, y0, z], [s, 0, 0], [0, 0, -s * .7], np.array([.12, .085, .12]), 'a_mist')
# the castle
def wing(x, z, w, d, h, y=0, c=STONE, crown=True): a.box(x - w / 2, y - 2, z - d / 2, x + w / 2, y + h, z + d / 2, 'a_stone', c, skip='bZ', tile=3.4, fl=FIX); a.box(x - w / 2 - .25, y + h - .9, z - d / 2 - .25, x + w / 2 + .25, y + h, z + d / 2, 'a_stone', PALE, skip='Z', tile=3.4, fl=FIX); [a.box(x - w / 2 - .25 + (w + .5) * (i + .2) / k, y + h, z - d / 2 - .25, x - w / 2 - .25 + (w + .5) * (i + .8) / k, y + h + .8, z - d / 2 + .35, 'a_stone', PALE, skip='b', tile=3.4, fl=FIX) for k in (max(2, round(w / 1.6)),) for i in range(k)]
GL = (1, .70, .30); ROOFC = (.34, .34, .52)
def lit(x, y, z, w=.5, h=.95): a.box(x - w / 2 - .12, y - .12, z - .10, x + w / 2 + .12, y + h + .12, z + .05, 'a_plain', PALE, skip='Z', fl=FIX); a.quad([x + w / 2, y, z - .11], [x - w / 2, y, z - .11], [x - w / 2, y + h, z - .11], [x + w / 2, y + h, z - .11], 'a_glow', GL, fl=RAW | FIX)
with a.at(z=23.5, yaw=180):                              # gatehouse
    a.archwall(-3.6, 3.6, -1, 9.2, 4.0, 3.0, -4, 0, 'a_stone', STONE, n=12, point=.25, y00=0, incol=DARK, tile=3.0); a.voussoirs(0, 3.0, 4.0, -.1, .25, col=PALE, n=13, th=.55, point=.25); a.quad([-2, 0, -3], [2, 0, -3], [2, 6, -3], [-2, 6, -3], 'a_plain', (.30, .16, .10)); a.box(-3.8, 8.6, -4, 3.8, 9.3, .4, 'a_stone', PALE, skip='bz', tile=3.0); a.merlons(-3.8, 3.8, 9.3, -.2, .4, 5, .8, col=PALE); drape(a, 0, .05, 8.3, 5.9, 1.9, RED, notch=.6, wave=.05); a.lamp(0, 2.2, 24.6, (1, .55, .2), 160, .3)
    for i in range(6): a.box(-1.9 + i * .76 - .05, 1.3, -.55, -1.9 + i * .76 + .05, 5.8, -.45, 'a_plain', IRON, skip='bt', fl=FIX)
    for y in (2.2, 3.4, 4.6): a.box(-2, y, -.56, 2, y + .1, -.44, 'a_plain', IRON, skip='xX', fl=FIX)
for g in (1, -1): tower(a, g * 5.6, 25.2, 2.5, 13.5, -1, col=STONE, trim=PALE, roof=ROOFC, rh=6.0, slits=(180, 200 if g < 0 else 160), flag=RED, n=12, fl=FIX); lit(g * 5.6, 8.3, 22.66)
wing(13, 27.5, 13, 5, 7.5); wing(-11.2, 27.5, 7.5, 5, 7.5); wing(0, 36, 17, 9, 16, 0, (.62, .56, .58)); wing(8, 40, 8, 8, 22, 0, (.62, .56, .58)); tower(a, 20, 28.5, 2.9, 12.5, -1, col=STONE, trim=PALE, roof=ROOFC, rh=6.5, slits=(185,), n=12, fl=FIX); tower(a, -8.2, 37, 2.6, 24, -1, col=STONE, trim=PALE, roof=ROOFC, rh=8, slits=(180,), flag=GOLD, n=12, fl=FIX); tower(a, 14, 38, 2.2, 19, -1, col=STONE, trim=PALE, roof=ROOFC, rh=7, slits=(180,), n=10, fl=FIX); tower(a, 1.5, 41, 3.0, 27, -1, col=STONE, trim=PALE, roof=ROOFC, rh=9, slits=(180,), flag=RED, n=12, fl=FIX)
with a.at(0, 16.8, 36.4): a.gable(-7.5, 7.5, -3.6, 3.6, 0, 5.0, .3, col=ROOFC, endcol=STONE, fl=FIX)
for x, y in ((-5.6, 10.6), (-3.2, 10.6), (3.2, 10.6), (5.6, 10.6), (-5.6, 13.2), (0, 13.2), (3.2, 13.2)): lit(x, y, 31.45, .6, 1.3)
for x, y in ((9.5, 3.4), (12.5, 3.4), (15.5, 3.4), (-10, 3.4), (-12.5, 3.4)): lit(x, y, 24.95)
lit(-8.2, 17.5, 34.35); lit(-8.2, 13.5, 34.35); lit(1.5, 20.6, 37.9); lit(8, 18.6, 35.95, .7, 1.3); lit(20, 7.6, 25.5)
for x, z, h, r in ((26, 30, 9, 2.3), (30, 27, 7.5, 2.0), (35, 33, 10, 2.6), (-27, 29, 9, 2.3), (-31, 33, 10, 2.6), (-14.6, 32, 9, 2.2), (-36, 28, 8, 2.1), (42, 30, 9, 2.4), (12, -21, 9, 2.4), (-13, -21, 10, 2.5), (18, -24, 9, 2.4), (-20, -25, 9, 2.4)): a.pine(x, at(x, z), z, h, r, col=(.22, .30, .22), n=5, layers=4, fl=FIX)
# south end: a small gate tower
with a.at(z=-13.6):
    a.archwall(-7.2, 7.2, -1, 7.0, 3.8, 2.6, -2.2, 0, 'a_stone', STONE, n=11, point=.2, y00=0, incol=DARK); a.voussoirs(0, 2.6, 3.8, -.05, .22, col=PALE, n=13, th=.46, point=.2); a.quad([-2, 0, -2.1], [2, 0, -2.1], [2, 5.4, -2.1], [-2, 5.4, -2.1], 'a_planks', (.36, .25, .20)); a.box(-7.4, 6.7, -2.2, 7.4, 7.1, .35, 'a_plain', PALE, bevel=.06, skip='bz'); a.merlons(-7.4, 7.4, 7.1, -.2, .35, 9, .8, col=STONE)
    for g in (-1, 1): a.box(g * 2.9 - .45, 0, -.05, g * 2.9 + .45, 5.9, .45, 'a_stone', PALE, bevel=.07, skip='zb'); drape(a, g * 4.9, .04, 5.7, 2.9, 1.3, BLUE, notch=.4); a.torch(g * 2.9, 2.5, -13.6 + .72, 1.0, watt=26, out=(0, 0, 1)); a.cyl(g * 2.9, 2.3, .72, .06, .13, .22, 7, 'a_plain', IRON)
a.line('gate 0 0 -14.4 0'); a.line('gate 0 0 12.5 180')
# what is left of a barricade
a.prop('prop/cart', 4.3, 0, 7.4, 205, 1.05, 'solid'); a.prop('prop/barrel', 4.9, 0, -8.2, 0, 1, 'break'); a.prop('prop/barrel', 4.2, 0, -8.5, 60, 1, 'break'); a.prop('prop/crate', -4.9, 0, -8.3, 14, 1, 'break'); a.prop('prop/crate', -4.6, 0, 7.9, 40, 1.1, 'break'); a.prop('prop/barrel_boom', -5.1, 0, 1.2, 0, 1, 'break'); a.prop('prop/spikes', -1.9, 0, 9.3, 180, 1.1, 'solid'); a.prop('prop/spikes', 1.0, 0, 9.5, 174, 1.1, 'solid')
a.line('block 4.3 7.4 1.0 1')
for x, z in ((3.9, -6.4), (-5.2, 3.3), (5.1, 6.4), (-5.0, -6.0)): [arrow(a, [x + a.r.uniform(-.8, .8), 0, z + a.r.uniform(-.8, .8)], [a.r.uniform(-.4, .4), -1, a.r.uniform(-.4, .4)], .62) for _ in range(3)]
for g in (1, -1):
    c = [-L]; [c.extend(k) for k in GAPS[g]]; c.append(L); [a.line('wall %.2f %.2f %.2f %.2f 1.1' % (g * W, c[i], g * W, c[i + 1])) for i in range(0, len(c), 2)]
a.line('bound box -5.4 -8.9 5.4 8.5'); a.line('fog 22 150 .74 .50 .52'); a.line('grade evening .4'); a.line('air mist .4')
with a.far():
    SD = norm([SUN[0], .10, SUN[2]]); HZ = (.98, .60, .44); a.dome([(-14, (.42, .30, .42)), (0, (.90, .54, .50)), (6, (.84, .50, .56)), (15, (.56, .42, .64)), (32, (.28, .30, .60)), (90, (.10, .14, .40))], SD, (1, .74, .36), wide=38, disc=(1, .90, .58), dsize=3.6)
    a.stars(34, low=26); a.ridge(94, 22, 21, (.84, .46, .42), (.32, .28, .50), HZ, .42, n=44, sundir=SUN); a.ridge(84, 11, 27, (.62, .36, .36), (.22, .20, .38), HZ, .24, n=48, sundir=SUN)
    for az, el, s in ((30, 17, 8), (58, 11, 7), (95, 15, 8), (130, 22, 7), (-30, 26, 7), (-75, 18, 8), (180, 20, 8)): a.cloud(az, el, s, (1, .66, .44), (.42, .32, .54), sundir=SD, haze=HZ, hz=.08)
a.line('spawn player 0 -5.0 0'); a.line('spawn player -1.6 -5.4 0'); a.line('spawn enemy 0 2.8 180'); a.line('spawn enemy 2.5 3.4 200'); a.line('spawn enemy -2.5 3.4 160'); a.line('spawn enemy 3.6 -.4 260'); a.line('spawn enemy -3.6 -.4 100')
a.line('view menu 3.4 1.6 -7.4 -1.6 3.4 6.0 56'); a.line('view fall 4.8 2.2 -4.0 -9 1.2 14 56'); a.line('view sun -4.6 1.7 -4.6 6.6 1.9 3.0 56'); a.line('sound gorge')
if __name__ == '__main__': a.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 22000, near=10); a.save()
