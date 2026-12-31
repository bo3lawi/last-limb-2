"""A ruined courtyard high in the mountains: broken arches, a frozen fountain, a low yellow sun and long blue shadows. /tmp/bl/v/bin/python tools/assets/arena_snow.py [budget]"""
from arena_lib import *
a = Arena('snow', 61, half=8.8)
STONE = (.58, .60, .66); PALE = (.70, .72, .77); DARK = (.44, .47, .55)
SUN = norm([.80, .36, .52]); a.sun(SUN, (1, .80, .36), 7.6, 1.4); a.sky((.18, .48, 1), (.50, .68, .98), (.52, .66, .90), .66); a.expo = .92; a.sat = 1.10; a.low = -9
a.line('title The Frozen Ruin')
WX, ZN, ZS = 7.9, 7.6, -7.8
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); r = np.hypot(X, Z * .95); c = np.array(SNOW) * (1.0 + .035 * n1(p) + .035 * n2(p) + .02 * n3(p))[..., None]
    bare = step(-.10, .22, .62 * n1(p * 1.25 + 4) + .28 * n2(p * .8) + .10 * n3(p) + .42 * step(6.2, 2.2, r) - .42)      # where feet have cleared the stones
    row = np.floor(Z / .92); u = X / 1.18 + .5 * (row % 2) + .13 * np.sin(row * 7); k = np.floor(u); fu, fv = u - k, Z / .92 - row; e = np.minimum(np.minimum(fu, 1 - fu) * 1.18, np.minimum(fv, 1 - fv) * .92); t = np.sin(k * 12.9898 + row * 78.233) * 43758.5453; t = t - np.floor(t); st = np.array([.60, .59, .62]) * (.86 + .26 * t + .05 * n2(p * 1.5))[..., None]; st = mix(np.broadcast_to([.80, .83, .90], st.shape), st, step(.02, .075, e)); c = mix(c, st, .90 * bare)
    for x, z, s in ((1.4, -1.7, .32),): q = np.hypot((X - x) * .8, (Z - z) * 1.2) / s + .8 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.62, .20, .20]), .7 * step(1.0, .5, q))
    for (x0, z0, x1, z1) in ((-6.5, -5, -.6, -1.2), (5.8, 5.2, 1.0, .6), (.8, -6.6, .2, -2.4)):       # tracks of boots
        d = np.hypot(x1 - x0, z1 - z0); ux, uz = (x1 - x0) / d, (z1 - z0) / d; s = (X - x0) * ux + (Z - z0) * uz; o = (X - x0) * -uz + (Z - z0) * ux; i = np.floor(s / .42); f = (s / .42 - i - .5) * .42; q = np.maximum(np.abs(f) / .15, np.abs(o - .11 * (1 - 2 * (i % 2))) / .062); c = mix(c, np.array([.70, .76, .90]), .7 * step(1.15, .75, q) * (s > 0) * (s < d) * (1 - bare))
    return c
a.floorpaint = floor; a.quad([-8.7, 0, 8.7], [8.7, 0, 8.7], [8.7, 0, -8.7], [-8.7, 0, -8.7], 'a_snow', fl=FLOOR)
# north: three arches towards the valley
with a.at(z=ZN, yaw=180):                                  # local x = -x
    def pier(x, h, top=True):
        a.box(x - .62, 0, -.95, x + .62, .5, .30, 'a_plain', a.jit(PALE, .04), bevel=.07, skip='b'); a.box(x - .48, .5, -.8, x + .48, h, .14, 'a_stone', STONE, bevel=.05, skip='b')
        if top: a.box(x - .60, h - .3, -.92, x + .60, h, .26, 'a_plain', a.jit(PALE, .04), bevel=.06, skip='')
    for x, h in ((-7.5, 2.9), (-2.5, 2.9), (2.5, 2.9), (7.5, 2.9)): pier(x, h)
    a.archwall(-2.5, 2.5, 2.9, 5.7, 4.0, 2.9, -.8, .1, 'a_stone', STONE, n=12, point=.12, back=True); a.voussoirs(0, 2.9, 4.0, -.86, .22, col=PALE, n=13, th=.42, point=.12)
    a.box(-2.5, 5.7, -.86, 2.6, 6.0, .20, 'a_plain', PALE, bevel=.05, skip='b'); snowcap(a, -2.5, -.86, 2.6, .20, 6.0, .22, .08, 8); icicles(a, -2.4, 2.4, 5.68, .22, 9, .4); icicles(a, -1.8, 1.8, 4.95, .24, 5, .3)
    a.archwall(2.5, 7.5, 2.9, 5.4, 4.0, 2.9, -.8, .1, 'a_stone', STONE, n=12, point=.12, back=True); a.voussoirs(5, 2.9, 4.0, -.86, .22, col=PALE, n=13, th=.42, point=.12); ruin(a, 2.6, 8.3, (5.9, 6.3, 6.1, 5.5, 6.6, 7.0), -.8, .1, 5.4, col=STONE, out=3)
    a.voussoirs(-5, 2.9, 4.0, -.86, .22, col=PALE, n=13, th=.42, point=.12, part=(0, 4)); a.voussoirs(-5, 2.9, 4.0, -.86, .22, col=PALE, n=13, th=.42, point=.12, part=(10, 13))   # this one fell
    ruin(a, -3.08, -2.45, (5.5,), -.8, .1, 2.9, col=STONE, out=0); ruin(a, -3.5, -3.08, (4.5,), -.8, .1, 3.9, col=STONE, out=0); ruin(a, -8.3, -7.0, (4.3, 3.6), -.8, .1, 2.9, col=STONE, out=0); snowcap(a, -7.0, -.8, -6.9, .1, 3.3, .1) 
    # terrace and its rail
    a.box(-9, -.6, -3.6, 9, .0, -1.09, 'a_snow', SNOW, skip='b'); a.box(-9, 0, -3.75, 9, .22, -3.35, 'a_plain', PALE, bevel=.04, skip='b'); a.box(-9, .92, -3.8, 9, 1.10, -3.3, 'a_plain', PALE, bevel=.05, skip='b'); snowcap(a, -9, -3.8, 9, -3.3, 1.10, .16, .05, 22)
    for i in range(37): x = -8.8 + i * .49; a.lathe([(.07, .22), (.12, .42), (.05, .68), (.08, .92)], 5, 'a_plain', PALE, x, 0, -3.55, fl=FIX) if i % 6 else a.box(x - .2, .2, -3.78, x + .2, .95, -3.32, 'a_plain', PALE, bevel=.03, skip='bt')
# west (right): the wall of the hall, warm in the sun, empty windows
with a.at(-WX, 0, 0, yaw=90):                              # local x = -z
    xs = (-8.2, -3.1, 1.6, 6.3, 8.4); top = 5.6
    a.archwall(xs[0], xs[1], 0, top, 1.7, 3.0, -.9, 0, 'a_stone', STONE, n=8, point=.5, y00=1.5, back=True); a.archwall(xs[1], xs[2], 0, top, 1.9, 1.9, -.9, 0, 'a_stone', STONE, n=9, point=.25, incol=DARK); a.archwall(xs[2], xs[3], 0, top, 1.7, 3.0, -.9, 0, 'a_stone', STONE, n=8, point=.5, y00=1.5, back=True); a.quad([xs[3], 0, 0], [xs[4], 0, 0], [xs[4], top, 0], [xs[3], top, 0], 'a_stone', STONE)
    for cx in ((xs[0] + xs[1]) / 2, (xs[2] + xs[3]) / 2):
        a.voussoirs(cx, 3.0, 1.7, -.05, .14, col=PALE, n=9, th=.26, point=.5); a.box(cx - 1.1, 1.34, -.9, cx + 1.1, 1.52, .16, 'a_plain', PALE, bevel=.04, skip='z'); snowcap(a, cx - .84, -.7, cx + .84, .12, 1.52, .14, .02); a.box(cx - .06, 1.5, -.5, cx + .06, 4.0, -.36, 'a_plain', PALE, skip='b', fl=FIX); icicles(a, cx - .9, cx + .9, 1.36, .15, 6, .28)
        for g in (-1, 1): t = np.linspace(math.pi, 0, 6); q = np.stack([cx + g * .43 + .40 * np.cos(t), 3.2 + .55 * np.sin(t), 0 * t - .43], 1); [a.beam(q[i], q[i + 1], .08, 'a_plain', PALE, caps=False, fl=FIX) for i in range(5)]
    cx = (xs[1] + xs[2]) / 2; a.voussoirs(cx, 1.9, 1.9, -.05, .16, col=PALE, n=9, th=.32, point=.25); a.quad([cx - 1, 0, -.88], [cx + 1, 0, -.88], [cx + 1, 3.3, -.88], [cx - 1, 3.3, -.88], 'a_plain', (.10, .11, .18)); a.line('gate %.2f 0 %.2f 90' % (-WX - .5, -cx)); a.box(cx - 1.25, 3.42, 0, cx + 1.25, 3.58, .34, 'a_plain', PALE, bevel=.05, skip='z'); snowcap(a, cx - 1.2, .02, cx + 1.2, .32, 3.58, .14, .03); icicles(a, cx - 1.2, cx + 1.2, 3.44, .30, 7, .3)
    ruin(a, xs[0], xs[4], (6.1, 6.6, 7.2, 7.4, 6.8, 6.9, 7.8, 8.4, 8.0, 7.1, 6.3, 6.5, 5.9, 6.2), -.9, 0, top, col=STONE, out=8)
    for x in (xs[0] + .2, xs[1], xs[2], xs[3]): a.box(x - .42, 0, -.05, x + .42, 3.6, .75, 'a_stone', STONE, bevel=.06, skip='zb'); a.convex([[[x - .42, 3.6, .75], [x + .42, 3.6, .75], [x + .42, 4.7, 0], [x - .42, 4.7, 0]], [[x - .42, 3.6, 0], [x - .42, 3.6, .75], [x - .42, 4.7, 0]], [[x + .42, 3.6, 0], [x + .42, 3.6, .75], [x + .42, 4.7, 0]]], 'a_stone', PALE); a.patch(lambda u, v, x=x: np.stack([x + (u - .5) * .94, 3.62 + 1.1 * v + .12 * np.sin(np.pi * np.clip(v * 1.0, 0, 1)) ** .5 + .05, .78 - .75 * v], 1), 2, 4, 'a_snow', SNOW, smooth=True)
    a.blockwall(-8, 8, .3, 5.2, 0, col=STONE, n=16, face=False, avoid=[((xs[i] + xs[i + 1]) / 2 - 1.5, (xs[i] + xs[i + 1]) / 2 + 1.5, 0, 5) for i in range(3)])
# east (left): what is left of the wall, sun and wind come in
with a.at(WX, 0, 0, yaw=270):                              # local x = z
    ruin(a, -8.3, -4.4, (3.4, 2.9, 2.2, 1.7, .9), -.8, 0, col=STONE, out=6); ruin(a, -1.6, 1.8, (.7, 1.3, 1.5, .8), -.8, 0, col=STONE, out=3); ruin(a, 4.3, 7.6, (1.0, 2.0, 2.5, 3.1), -.8, 0, col=STONE, out=5)
    for x, z, s in ((-3.6, -.2, .4), (-2.7, .25, .28), (2.6, -.3, .42), (3.4, .2, .3), (-3.1, -.9, .33)): a.rock(x, s * .3, z, s * 1.25, s * .8, s, 'a_stone', PALE, sub=0, rough=.15); drift(a, x, z, s * .9, s * .7, s * .3, y=s * .85, n=7)
# south: a gate tower, half standing
with a.at(z=ZS):
    a.archwall(-3.1, 3.1, 0, 5.2, 2.6, 2.0, -1.6, 0, 'a_stone', STONE, n=9, point=.15, incol=DARK); a.voussoirs(0, 2.0, 2.6, -.05, .18, col=PALE, n=11, th=.38, point=.15); a.quad([-1.4, 0, -1.55], [1.4, 0, -1.55], [1.4, 3.7, -1.55], [-1.4, 3.7, -1.55], 'a_plain', (.10, .11, .18)); ruin(a, -3.1, 3.1, (5.7, 6.2, 6.0, 7.0, 7.6, 7.2), -1.6, 0, 5.2, col=STONE, out=4); ruin(a, -8.6, -3.1, (4.6, 4.9, 4.2, 4.4, 5.0), -.9, -.2, col=STONE, out=8); ruin(a, 3.1, 8.6, (4.4, 3.8, 4.1, 3.6, 3.2), -.9, -.2, col=STONE, out=8)
    for g in (-1, 1): a.box(g * 2.55 - .5, 0, -.05, g * 2.55 + .5, 4.2, .5, 'a_stone', PALE, bevel=.07, skip='zb'); snowcap(a, g * 2.55 - .5, 0, g * 2.55 + .5, .5, 4.2, .2)
    drape(a, -5.6, -.16, 3.6, 1.6, 1.1, (.30, .34, .50), mark=(.72, .72, .76), notch=.5); a.prop('prop/portcullis', 0, 1.15, ZS - .5, 0, 1, 'solid'); a.line('gate 0 0 %.2f 0' % (ZS - 1.0))
# the frozen fountain
FX, FZ = 0, 5.15
with a.at(FX, 0, FZ):
    a.lathe([(1.62, 0), (1.62, .16), (1.42, .24), (1.36, .30), (1.36, .56), (1.52, .62), (1.52, .76), (1.24, .76), (1.24, .5)], 12, 'a_plain', PALE, smooth=False, phase=15); a.disc(0, .62, 0, 1.27, 12, 'a_plain', ICE, phase=15); a.lathe([(.30, .55), (.26, 1.2), (.34, 1.5), (.80, 1.74), (.84, 1.86), (.60, 1.84)], 10, 'a_plain', PALE, smooth=False); a.disc(0, 1.82, 0, .66, 10, 'a_plain', ICE); a.lathe([(.15, 1.8), (.12, 2.3), (.18, 2.42), (.38, 2.55), (.40, 2.62), (.1, 2.66)], 8, 'a_plain', PALE, smooth=False)
    k = Lump(8, 8, 1, 4)
    for i in range(13): t = i * 27.7 + a.r.uniform(-6, 6); p = pol(t, .80, 1.80); l = a.r.uniform(.45, 1.10); a.lathe([(.01, -l), (.05, -l * .5), (.085, 0), (.05, .06)], 5, 'a_plain', a.jit((.72, .87, .96), .05), *p, fl=NOCAST | FIX)
    for i in range(8): t = i * 45 + a.r.uniform(-9, 9); p = pol(t, .36, 2.56); l = a.r.uniform(.3, .62); a.lathe([(.01, -l), (.035, -l * .5), (.055, 0), (.03, .05)], 4, 'a_plain', a.jit((.72, .87, .96), .05), *p, fl=NOCAST | FIX)
    drift(a, 0, 0, .33, .33, .22, y=2.62, n=8); drift(a, .55, .75, .8, .5, .22, 30, y=.70, n=8); drift(a, -1.35, -.9, .9, .8, .34); drift(a, 1.3, -.95, .8, .7, .30)
a.line('block %.2f %.2f 1.62 .8' % (FX, FZ))
# fallen things
with a.at(5.2, 0, 5.6, yaw=28): [a.rock(*p, s * 1.2, s * .8, s, 'a_plain', a.jit(PALE, .06), sub=0, rough=.12) for p, s in (((0, .22, 0), .42), ((.9, .16, .3), .34), ((-.7, .14, .5), .30), ((.3, .12, -.8), .28), ((1.4, .1, -.5), .22))]; drift(a, .1, .1, 1.5, 1.1, .22)
with a.at(-5.7, 0, -5.3, yaw=62): a.tube([[-1.2, .36, 0], [1.1, .36, 0]], .42, 10, 'a_stone', PALE, caps=True); drift(a, 0, .1, 1.35, .7, .30, y=.30); a.tube([[1.7, .3, .5], [2.2, .28, .8]], .40, 10, 'a_stone', PALE, caps=True); drift(a, 1.9, .6, .6, .5, .2, y=.42)
still(a, 'statue_knight', -6.75, 0, 4.9, 125, 1.3); drift(a, -6.75, 4.9, 1.0, 1.0, .35); a.line('block -6.75 4.9 .65 3')
for x, z, rx_, rz_, h, yaw in ((-7.4, 1.9, .8, 2.2, .55, 0), (-7.2, -2.6, .9, 1.8, .45, 0), (7.3, -6.3, 1.1, 1.8, .7, 0), (7.4, .2, .8, 2.4, .5, 0), (7.2, 6.4, 1.4, 1.6, .8, 0), (-7.0, 7.0, 1.6, 1.2, .8, 0), (-4.8, -7.4, 2.4, .9, .6, 0), (4.6, -7.5, 2.2, .8, .55, 0), (2.5, 7.1, 1.3, .7, .4, 0), (-2.5, 7.1, 1.3, .7, .45, 0), (-7.1, -7.0, 1.4, 1.4, .8, 0)): drift(a, x, z, rx_, rz_, h, yaw, n=14)
# mountainside: up in the south and west, down in the north and east
hill = Lump(9, 14, .03, .12)
def land(x, z):
    r = np.hypot(x, z); d = (x * .80 + z * .60) / np.maximum(r, 1); e = np.maximum(0, r - 11.2); return -.03 + np.where(d > -.15, -(d + .15) * e * .62, -(d + .15) * e * .85) + hill(np.stack([x, 0 * x, z], 1)) * step(12, 30, r) * 2.6
at = lambda x, z: float(land(np.array([float(x)]), np.array([float(z)]))[0])
def lcol(p): return mix(np.broadcast_to(SNOW, p.shape), np.array([.50, .52, .60]), .8 * step(.75, 1.2, n1(p * .35) + .3 * n2(p * .3)))
ground(a, 8.6, 74, land, 'a_snow', lcol, n=56, rings=11, shape=boxshape(8.65, 8.65, 8.6), pow_=1.8, tile=5)
for x, z, h, r in ((11.6, -2.6, 6.5, 1.7), (13.5, 2.4, 7.5, 1.9), (12.0, 8.4, 6, 1.6), (18, -5, 8, 2.1), (19, 7, 8, 2.1), (-14, -6, 9, 2.3), (-13.5, 4, 9, 2.3), (-18, 0, 10, 2.5), (-12, 12, 8, 2.1), (-8, 14.5, 7, 1.8), (6, -14, 8, 2.1), (-6, -14, 9, 2.2), (0, -17, 9, 2.3), (12, -12, 8, 2.1), (9, 17, 7, 1.9), (16, 14, 7, 1.9), (-17, 9, 9, 2.4)): a.pine(x, at(x, z), z, h, r, col=(.24, .38, .33), n=6, layers=4, snow=SNOW, fl=FIX)
for x, z, s in ((14, -8, 2.0), (10.8, 5.6, .9), (-3, 13.6, 1.1), (5, 14, 1.5), (-15, -12, 2.6), (10.5, -6, 1.1)): y = at(x, z); a.rock(x, y + s * .1, z, s, s * .8, s, 'a_rock', (.52, .52, .60), sub=1, rough=.3, cut=False, fl=FIX); drift(a, x, z, s * .75, s * .75, s * .35, y=y + s * .72, n=8, fl=FIX)
for x, z in ((3.8, 1.2), (-4.4, -1.4), (2.0, -5.0)): drift(a, x, z, .7, .55, .10, 30, n=10)
# props
a.prop('prop/brazier', 6.3, 0, 2.9, 0, 1, 'solid'); a.torch(6.3, 1.0, 2.9, 1.1, watt=30); a.prop('prop/brazier', -6.2, 0, -2.9, 0, 1, 'solid'); a.torch(-6.2, 1.0, -2.9, 1.1, watt=30); a.prop('prop/barrel', 6.6, 0, -3.6, 0, 1, 'break'); a.prop('prop/crate', 6.9, 0, -4.4, 15, 1, 'break')
a.line('block 6.3 2.9 .4 1'); a.line('block -6.2 -2.9 .4 1')
for x0, z0, x1, z1, h in ((-7.9, 7.6, 7.9, 7.6, 1.1), (-7.9, -7.8, 7.9, -7.8, 5), (-7.9, -7.8, -7.9, 7.6, 6), (7.9, -7.8, 7.9, 7.6, 1.4)): a.line('wall %g %g %g %g %g' % (x0, z0, x1, z1, h))
a.line('bound box -7.0 -6.9 7.0 6.7'); a.line('fog 16 95 .78 .80 .90'); a.line('grade cold .3'); a.line('air snow .6'); a.line('block 5.4 5.6 .95 .6'); a.line('block -5.4 -5.9 .55 .8'); a.line('block -6.05 -4.7 .55 .8'); a.line('block -4.2 -6.7 .5 .7')
for x, z, y in ((8.2, 3.2, 3.0), (8.2, -3.0, 2.6), (5.2, 7.9, 3.6), (8.2, .2, 3.0)): a.shaft([x, y, z], -SUN, 9, .7, 1.2, np.array([.16, .115, .05]), cross=False)
with a.far():
    HZ = (.99, .86, .66); a.dome([(-14, (.70, .74, .88)), (-3, (.92, .84, .80)), (0, HZ), (6, (.92, .82, .76)), (15, (.68, .74, .90)), (34, (.36, .54, .88)), (90, (.14, .30, .68))], norm([SUN[0], .20, SUN[2]]), (1, .90, .58), wide=32, disc=(1, .98, .84), dsize=3.4)
    SN = ((1, .90, .72), (.44, .56, .88)); a.ridge(94, 34, 21, (.80, .66, .60), (.40, .46, .66), HZ, .30, n=44, sundir=SUN, snow=SN, snowline=.18, pow_=1.5, f=(2.5, 7)); a.ridge(84, 17, 27, (.74, .62, .60), (.34, .42, .64), HZ, .16, n=48, sundir=SUN, snow=SN, snowline=.22, pow_=1.5, f=(3, 10))
    for az, el, s in ((100, 21, 6), (150, 26, 7), (-40, 24, 7), (-90, 20, 7), (20, 30, 5)): a.cloud(az, el, s, (1, .93, .78), (.58, .64, .86), sundir=SUN, haze=HZ, hz=.10)
    for az, el, s in ((-14, -5, 11), (14, -6, 12), (40, -5.5, 12), (68, -5, 13)): a.cloud(az, el, s, (1, .92, .78), (.70, .74, .90), r=78, sundir=SUN, haze=HZ, hz=.30, flat=.7)       # the sea of clouds below
    c = pol(-9, 74, 4.5)                               # a castle on a crag
    with a.at(*c, yaw=171):
        rk = lambda p: mix(np.array([.46, .48, .64]), (.86, .72, .62), np.clip((p @ (np.linalg.inv(ry(171)) @ SUN)) / np.maximum(np.linalg.norm(p, axis=1), 1) * .5 + .4, 0, 1)); a.lathe([(9, -14), (6.0, -5), (3.6, 0), (3.0, .2)], 9, 'a_sky', rk, smooth=False, fl=RAW | SKY)
        for x, z, r, h in ((-1.7, 0, .9, 4.6), (1.6, .4, .8, 3.8), (.1, -.8, 1.1, 6.6), (.3, 1.4, .6, 2.6)):
            tc = lambda p, x=x, z=z: mix(np.array([.52, .52, .68]), (.96, .82, .66), np.clip((p[:, 0] - x) * -.5 + .4, 0, 1)); a.lathe([(r, 0), (r * .94, h)], 7, 'a_sky', tc, x, 0, z, smooth=False, fl=RAW | SKY); a.lathe([(r * 1.3, h), (0, h + r * 2.6)], 7, 'a_sky', lambda p, x=x: mix(np.array([.34, .38, .58]), (.72, .62, .62), np.clip((p[:, 0] - x) * -.5 + .4, 0, 1)), x, 0, z, smooth=False, fl=RAW | SKY)
        a.box(-2.2, 0, -.6, 2.2, 2.2, .8, 'a_sky', (.62, .58, .70), fl=RAW | SKY)
a.line('spawn player 0 -4.2 0'); a.line('spawn player -1.6 -4.6 0'); a.line('spawn enemy 0 2.6 180'); a.line('spawn enemy 2.6 3.0 200'); a.line('spawn enemy -2.6 3.0 160'); a.line('spawn enemy 5.2 .2 260'); a.line('spawn enemy -5.2 .2 100')
a.line('view menu -4.2 1.5 -5.0 1.6 2.2 4.6 54'); a.line('view hall 5.4 1.8 -3.8 -5.0 2.5 2.6 54'); a.line('view fountain 2.9 1.3 1.3 -1.2 1.9 6.4 54'); a.line('sound snow')
if __name__ == '__main__': a.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 22500, near=9); a.save()
