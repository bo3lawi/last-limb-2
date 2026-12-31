"""Story road 5, the Long Bridge at sunset: four spans with gaps in the rail, gatehouses between them, papers in the wind. /tmp/bl/v/bin/python tools/assets/arena_w5.py [budget]"""
from way_lib import *
B = 4.7
W = Way('w5', 'The Long Bridge', rooms=[(-B, -30, B, -17), (-B, -12.5, B, .5), (-B, 5, B, 17.5), (-B, 22, B, 33)], necks=[(-1.7, -18, 1.7, -11.5), (-1.7, -.5, 1.7, 6), (-1.7, 16.5, 1.7, 23)],
        mouths=[(2.4, -12.4 - 2.2, 4.4, -11.5), (-4.4, -12.4 - 2.2, -2.4, -11.5), (2.4, 2.2, 4.4, 6), (-4.4, 2.2, -2.4, 6), (2.4, 19.2, 4.4, 23), (-4.4, 19.2, -2.4, 23)], seed=51)
a = W.a; STONE = (.66, .58, .55); PALE = (.78, .70, .65); FLAG = (.60, .54, .52); DARK = (.40, .36, .38); BEAM = (.38, .28, .22); BLUE = (.22, .30, .52); RED_ = (.66, .14, .14)
SUN = norm([.86, .33, .30]); a.sun(SUN, (1, .66, .34), 6.4, 1.5); a.sky((.20, .32, .80), (.56, .48, .68), (.30, .30, .42), .95); a.expo = 1.25; a.sat = 1.08; a.low = -99
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
GAPS = [(1, -25.5, 2.4), (-1, -20.6, 2.2), (1, -4.0, 2.6), (-1, -8.6, 2.4), (-1, -2.0, 2.0), (1, 9.0, 2.4), (-1, 13.2, 2.8), (1, 14.8, 2.0), (-1, 26.6, 2.6), (1, 29.0, 2.4)]
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); e = B - np.abs(X); c = np.array(FLAG) * (1 + .09 * n1(p) + .06 * n2(p) + .05 * n3(p))[..., None]; c = mix(c, np.array([.40, .37, .36]), .55 * step(.8, 0, e + .3 * n2(p))); c = mix(c, np.array([.74, .66, .58]), .45 * step(2.0, .6, np.abs(X) + .3 * n2(p)))
    for x, z, s in ((1.2, -23, .5), (-1.6, -5, .6), (1.4, 11, .6), (-1.2, 28, .5)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.32, .08, .07]), .75 * step(1, .5, q))
    return c
a.floorpaint = floor
for i in range(33): z = -32 + i * 2; [a.quad([x0, 0, z + 2], [x1, 0, z + 2], [x1, 0, z], [x0, 0, z], 'a_cobble', fl=FLOOR, tile=3.0) for x0, x1 in ((-B - .3, 0), (0, B + .3))]
for g, z, l in GAPS:
    a.line('hazard pit %.2f %.2f 1.3 %.2f 0' % (g * (B + .42), z, l)); a.line('bound box %.2f %.2f %.2f %.2f' % (min(g * (B - .4), g * (B + 1.5)), z - l / 2 + .15, max(g * (B - .4), g * (B + 1.5)), z + l / 2 - .15))
    for q in (-1, 1): a.rock(g * (B - .4), .1, z + q * (l / 2 + .1), .26, .18, .22, 'a_stone', PALE, sub=0, rough=.15)
def para(g, z0, z1, fl=0):
    n = max(1, round((z1 - z0) / 2.2))
    for i in range(n): p, q = z0 + (z1 - z0) * i / n, z0 + (z1 - z0) * (i + 1) / n; x0, x1 = sorted((g * (B - .02), g * (B + .42))); a.box(x0 - .04, -.35, p, x1 + .04, .22, q, 'a_plain', a.jit(PALE, .04), bevel=.04, skip='b', fl=fl); a.box(x0, .2, p, x1, .92, q, 'a_stone', a.jit(STONE, .05), skip='bt', fl=fl); a.box(x0 - .07, .90, p, x1 + .07, 1.08, q, 'a_plain', a.jit(PALE, .04), bevel=.05, skip='b', fl=fl)
for g in (1, -1):
    cuts = [-32]; [cuts.extend((z - l / 2, z + l / 2)) for q, z, l in sorted(GAPS, key=lambda k: k[1]) if q == g]; cuts.append(34)
    for i in range(0, len(cuts), 2): para(g, cuts[i], cuts[i + 1])
    for z0, z1 in ((-46, -32), (34, 52)): para(g, z0, z1, fl=FIX)
    a.quad(*[[g * (B + .3), y, z] for y, z in ((-1, 34), (-1, -32), (0, -32), (0, 34))][::g], 'a_stone', STONE)
for z in (-28.6, -22, -10, -6.4, 7.0, 11.4, 24.2, 31.4):
    for g in (1, -1):
        if any(q == g and abs(z - k) < l / 2 + .5 for q, k, l in GAPS): continue
        x = g * (B + .20); a.box(x - .36, -.6, z - .36, x + .36, 1.38, z + .36, 'a_stone', a.jit(PALE, .05), bevel=.06, skip='b'); a.lathe([(.08, 1.38), (.10, 1.62), (.05, 1.7), (.05, 1.95), (.26, 2.10), (.30, 2.28), (.24, 2.26)], 8, 'a_plain', IRON, x, 0, z, smooth=False)
        if z in (-28.6, -6.4, 11.4, 31.4): a.torch(x, 2.24, z, 1.2, watt=34, out=(-g, 0, 0))
        else: a.tube([[x, 1.5, z], [x, 5.0, z]], [.05, .035], 5, 'a_plain', BEAM); pennant(a, x, 4.9, z, 2.0, .85, BLUE if g > 0 else RED_, yaw=248)
for z in (-46, 34): a.quad([-B, 0, z + (14 if z < 0 else 18)], [B, 0, z + (14 if z < 0 else 18)], [B, 0, z], [-B, 0, z], 'a_cobble', FLAG, tile=3.0, fl=FIX)
# gatehouses: a tower across the bridge, a passage in the middle, stairs with dark doors on both sides
for (x, z, yaw, w), (z0, z1) in zip(W.doors, ((-16.8, -12.7), (.7, 4.8), (17.7, 21.8))):
    H = 7.2; zm = (z0 + z1) / 2
    for g in (-1, 1): a.box(min(g * 1.7, g * (B + .7)), -3, z0, max(g * 1.7, g * (B + .7)), H, z0 + 1.9, 'a_stone', a.jit(STONE, .04), skip='b')
    for g in (-1, 1): a.box(min(g * 1.7, g * 2.4), 0, z0 + 1.9, max(g * 1.7, g * 2.4), H, z1, 'a_stone', STONE, skip='b'); a.box(min(g * 4.4, g * (B + .7)), -3, z0 + 1.9, max(g * 4.4, g * (B + .7)), H, z1, 'a_stone', STONE, skip='b'); a.box(min(g * 2.4, g * 4.4), 2.6, z0 + 1.9, max(g * 2.4, g * 4.4), H, z1, 'a_stone', STONE, skip=''); a.quad([g * 3.4 - 1, 0, z0 + 1.92], [g * 3.4 + 1, 0, z0 + 1.92], [g * 3.4 + 1, 2.6, z0 + 1.92], [g * 3.4 - 1, 2.6, z0 + 1.92], 'a_plain', (.05, .04, .07), fl=RAW)
    a.box(-1.7, 3.3, z0, 1.7, H, z1, 'a_stone', STONE, skip='xX')
    for q, zz in ((-1, z0), (1, z1)):
        with a.at(0, 0, zz, yaw=180 if q < 0 else 0):
            a.box(-B - .9, H, -.25, B + .9, H + .3, .25, 'a_plain', PALE, bevel=.05, skip='b'); a.merlons(-B - .9, B + .9, H + .3, -.2, .2, 9, .75, col=STONE); a.voussoirs(0, 2.0, 3.4, .0, .16, col=PALE, n=9, th=.4); drape(a, 0, .06, 6.8, 2.6, 1.5, RED_ if q < 0 else BLUE, notch=.35)
            for g in (-1, 1): a.box(g * 3.4 - .25, 4.2, 0, g * 3.4 + .25, 5.4, .03, 'a_plain', (.10, .08, .12), skip='z'); a.torch(*(a.O[-1] + a.M[-1] @ np.array([g * 2.2, 2.7, .42])), .9, watt=40, out=a.M[-1] @ np.array([0, 0, 1.])); a.cyl(g * 2.2, 2.42, .42, .06, .12, .22, 7, 'a_plain', IRON)
    a.quad([-B - .9, H, z1], [B + .9, H, z1], [B + .9, H, z0], [-B - .9, H, z0], 'a_stone', PALE)
# a customs desk with a long queue of nobody, stalls of fish, barricade
with a.at(-3.2, 0, -19.4, yaw=60): a.box(-.9, 0, -.4, .9, .95, .4, 'a_planks', BEAM, bevel=.03, skip='b'); [a.box(-.7 + .3 * i, .95, -.2, -.45 + .3 * i, 1.0 + .06 * (i % 3), .15, 'a_plain', (.90, .85, .70), skip='b') for i in range(5)]
a.line('block -3.2 -19.4 .8 1')
for x, z, yaw, c in ((3.6, 6.6 + 4.2, 270, (.28, .44, .52)), (-3.7, 9.4, 90, (.80, .62, .24))):
    with a.at(x, 0, z, yaw=yaw):
        a.box(-1.1, 0, -.4, 1.1, .85, .4, 'a_planks', a.jit((.52, .42, .32), .1), bevel=.03, skip='b'); [a.box(g * 1.15 - .05, 0, f - .05, g * 1.15 + .05, 2.2 + .3 * (f < 0), f + .05, 'a_plain', BEAM, skip='b') for g in (-1, 1) for f in (-.6, .6)]
        for i in range(6): x0 = -1.3 + i * .434; a.quad([x0, 2.12, .9], [x0 + .434, 2.12, .9], [x0 + .434, 2.62, -.75], [x0, 2.62, -.75], 'a_cloth', c if i % 2 else (.90, .85, .74))
        for i in range(8): u = -.85 + .24 * i; a.lathe([(.0, -.2), (.06, -.08), (.05, .10), (.02, .16), (.07, .24)], 5, 'a_plain', a.jit((.62, .68, .72), .1), 0, 0, 0) if False else a.rock(u, .92, .05 * (i % 3), .07, .05, .22, 'a_plain', a.jit((.62, .68, .72), .1), sub=0, rough=.1)
    a.line('block %.2f %.2f .75 1.0' % (x, z))
for n, x, z, y in (('barrel', 3.9, -29.0, 0), ('crate', 3.7, -18.0, 20), ('barrel', -3.8, -10.4, 0), ('barrel_boom', 3.8, -7.4, 0), ('crate', 3.9, -1.0 + .8, 0), ('barrel_boom', -3.8, 16.2, 0), ('barrel', 3.8, 16.8, 0), ('crate', -3.9, 23.4, 0), ('barrel', 3.9, 23.6, 0), ('crate', -3.8, 6.6, 30)): a.prop('prop/' + n, x, 0, z, y, 1, 'break')
a.prop('prop/cart', -3.0, 0, 30.6, 20, 1.05, 'solid')
# below: piers, river, cliffs
for g, yaw in ((1, 90), (-1, 270)):
    with a.at(g * (B + .3), 0, 0, yaw=yaw):
        for c in (-33, -22, -11, 0, 11, 22, 33): a.archwall(c - 5.5, c + 5.5, -26, -.95, 8.2, -7.5, -3.0, -.02, 'a_stone', STONE, n=8, incol=DARK, fl=FIX)
        for c in (-27.5, -16.5, -5.5, 5.5, 16.5, 27.5): a.box(c - 1.3, -26, 0, c + 1.3, -3.5, 1.3, 'a_stone', STONE, skip='bz', fl=FIX)
cliff(a, (75, 53), (-75, 50), -36, 0, 5, 30, 6, 3.4, .16, col=(.52, .44, .46), top=(.44, .46, .26)); cliff(a, (-75, -45), (75, -47), -36, 0, 15, 30, 6, 3.0, .16, col=(.52, .44, .46), top=(.44, .46, .26))
a.quad([-190, -34, 60], [190, -34, 60], [190, -34, -60], [-190, -34, -60], 'a_water', (.62, .50, .58), fl=FIX)
with a.at(0, 0, 52): a.box(-9, -4, 0, 9, 13, 6, 'a_stone', STONE, skip='bZ', tile=3.4, fl=FIX); [tower(a, g * 9, 3, 3, 18, -4, col=STONE, trim=PALE, roof=(.34, .34, .52), rh=6.5, slits=(180,), n=10, fl=FIX) for g in (-1, 1)]; a.quad([2.2, 0, -.05], [-2.2, 0, -.05], [-2.2, 5, -.05], [2.2, 5, -.05], 'a_planks', (.30, .18, .12), fl=FIX); [a.quad([x + .35, y, -.06], [x - .35, y, -.06], [x - .35, y + 1.1, -.06], [x + .35, y + 1.1, -.06], 'a_glow', (1, .70, .30), fl=RAW | FIX) for x, y in ((-6, 7), (-3, 8), (3, 8), (6, 7))]
for x, z, h in ((14, 58, 10), (-15, 57, 11), (22, 62, 12), (-24, 60, 10), (12, -52, 10), (-13, -51, 9), (20, -54, 11)): a.pine(x, 0, z, h, 2.5, col=(.22, .30, .22), n=7, layers=4, fl=FIX)
a.line('fog 22 150 .74 .50 .52'); a.line('grade evening .4'); a.line('air mist .4'); a.line('sound gorge')
with a.far():
    SD = norm([SUN[0], .10, SUN[2]]); HZ = (.98, .60, .44); a.dome([(-14, (.42, .30, .42)), (0, (.90, .54, .50)), (6, (.84, .50, .56)), (15, (.56, .42, .64)), (32, (.28, .30, .60)), (90, (.10, .14, .40))], SD, (1, .74, .36), wide=38, disc=(1, .90, .58), dsize=3.6)
    a.ridge(92, 16, 31, (.72, .44, .48), (.36, .28, .46), HZ, .45, n=44, sundir=SD); a.ridge(80, 8, 33, (.50, .32, .40), (.28, .22, .38), HZ, .3, n=44, sundir=SD)
    for az, el, s in ((30, 14, 8), (70, 20, 7), (110, 12, 8), (190, 18, 8), (260, 22, 7), (320, 16, 8)): a.cloud(az, el, s, (1, .70, .56), (.50, .34, .54), haze=HZ, hz=.15)
a.line('spawn player 0 -28.6 0'); a.line('spawn player -1.5 -29 0'); a.line('view menu 2.6 1.6 -28.5 -.8 1.7 -18 54')
if __name__ == '__main__': W.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 34000)
