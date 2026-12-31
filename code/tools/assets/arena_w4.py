"""Story road 4, Cold Shoulder: a pass between rock walls, boulders come down it, a soldiers' camp, the smith's yard, the ice hall. /tmp/bl/v/bin/python tools/assets/arena_w4.py [budget]"""
from way_lib import *
W = Way('w4', 'Cold Shoulder', rooms=[(-3.6, -25, 3.6, -9), (-7, -5, 7, 7), (-7, 11, 6, 22), (-22, 9, -11, 23)], necks=[(-1.7, -10, 1.7, -4), (.5, 6, 3.9, 12), (-12, 15, -6, 18.2)],
        mouths=[(-6, -12.6, -3.1, -10.4), (6.5, .6, 9.4, 2.8), (-9.4, -2.6, -6.5, -.4), (5.5, 16.6, 8.4, 18.8), (-3.4, 21.5, -1.2, 24.4), (-24.4, 13, -21.5, 15.2), (-17.6, 22.5, -15.4, 25.4)], seed=41)
a = W.a; ROCK = (.52, .53, .60); STONE = (.58, .60, .66); PALE = (.70, .72, .77); BEAM = (.38, .29, .24)
SUN = norm([.55, .60, -.58]); a.sun(SUN, (1, .86, .62), 5.2, 1.4); a.sky((.22, .48, .98), (.56, .70, .96), (.54, .66, .88), .85); a.expo = .98; a.sat = 1.08; a.low = -9
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9); h1, h2 = Lump(9, 14, .10, .35), Lump(10, 14, .5, 1.6)
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); e = W.edge(X, Z); c = np.array(SNOW) * (1.0 + .04 * n1(p) + .035 * n2(p) + .02 * n3(p))[..., None]; k = step(.0, .5, .5 * n1(p * 1.2 + 4) + .3 * n2(p) + .55 * step(.6, 2.6, e) - .35); st = np.array([.60, .57, .57]) * (1 + .12 * n2(p * 1.3) + .1 * n3(p))[..., None]; c = mix(c, st, .62 * k)
    ice = step(.15, .5, .6 * n1(p * .8 + 2) + step(8, 3, np.hypot(X + 16.5, Z - 16)) - .2); c = mix(c, np.array([.58, .74, .88]) * (1 + .05 * n3(p))[..., None], .75 * ice)
    for x, z, s in ((1.2, -14, .4), (2.4, 1.6, .5), (-3, 17, .5), (-17, 19.4, .4)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.60, .16, .16]), .75 * step(1, .5, q))
    return c
a.floorpaint = floor; W.floor('a_snow', margin=1.6)
def border(l, mouth):
    M, O = a.M[-1], a.O[-1]; H = 6.4 if not mouth else 5.0; n = max(4, round(l / .9)); back = 0
    def f(u, v):
        x = (u * 2 - 1) * l / 2; y = -.15 + (H + .15) * v; en = step(0, 1.1, l / 2 - np.abs(x)); w = np.stack([x, 0 * x, 0 * x], 1) @ M.T + O; k = np.stack([w[:, 0], y * .7, w[:, 2]], 1); d = -.10 - .55 * v - 1.0 * np.abs(h1(k)) - .30 * h2(k) * (v > .05); d = np.minimum(d, -.02) * en; return np.stack([x, y + .5 * h1(np.stack([k[:, 0], 0 * y, k[:, 2]], 1) * 1.5) * (v > .9), d], 1)
    def col(p): k = p @ M.T + O; s = step(.15, .6, h2(k * 1.2) + .9 * step(H * .72, H, p[:, 1]) + .8 * step(.7, 0, p[:, 1])); return np.clip(mix(np.array(ROCK) * (1 + .16 * h2(k * .8))[:, None], np.array(SNOW), .92 * s), 0, 1)
    a.patch(f, n, 7, 'a_rock', col, tile=5)
    a.patch(lambda u, v: np.stack([(u * 2 - 1) * (l / 2 + 2 * v), H - .2 + 1.2 * v + 0 * u, -.05 - 5 * v], 1), max(2, n // 2), 1, 'a_snow', SNOW, fl=FIX)
    if mouth: a.lathe([(1.15, 0), (1.05, 1.4), (.7, 2.2), (0, 2.5)], 8, 'a_plain', (.05, .06, .10), 0, 0, -.35, fl=RAW | FIX); [a.box(g * 1.1 - .12, 0, -.2, g * 1.1 + .12, 2.4, .1, 'a_planks', BEAM, bevel=.03, skip='b') for g in (-1, 1)]; a.box(-1.35, 2.3, -.22, 1.35, 2.58, .12, 'a_planks', BEAM, bevel=.03); return
    for i in range(int(l / 2.4)):
        x = a.r.uniform(-l / 2 + .4, l / 2 - .4)
        if a.r.random() < .55: drift(a, x, .15, a.r.uniform(.8, 1.4), .7, a.r.uniform(.25, .5), n=9)
        else: a.rock(x, .15, .0, a.r.uniform(.35, .6), a.r.uniform(.3, .55), .4, 'a_rock', ROCK, sub=1, rough=.2)
        icicles(a, x - .7, x + .7, a.r.uniform(3.4, 4.4), -.45, 4, .7)
W.walk(border)
for x, z, yaw, w in W.doors:
    with a.at(x, 0, z, yaw=yaw):
        for g in (-1, 1): a.box(g * (w / 2) - .3, 0, -.4, g * (w / 2) + .3, 3.3, .4, 'a_stone', a.jit(STONE, .05), bevel=.06, skip='b')
        a.box(-w / 2 - .5, 3.2, -.45, w / 2 + .5, 3.7, .45, 'a_stone', PALE, bevel=.05); snowcap(a, -w / 2 - .5, -.45, w / 2 + .5, .45, 3.7, .24, .08, 5); icicles(a, -w / 2, w / 2, 3.2, .4, 7, .4); drape(a, 0, .47, 3.55, 2.1 + .5, .8, (.16, .26, .46), notch=.3)
for i in range(3): a.rock((-2.6, 2.7, -2.4)[i], .3, (-22.5, -18, -14)[i], .7, .65, .6, 'a_rock', ROCK, sub=1, rough=.2); a.line('block %.2f %.2f .7 1.1' % ((-2.6, 2.7, -2.4)[i], (-22.5, -18, -14)[i]))
# the camp: tents, soup, a wall of beer barrels
for x, z, yaw, c in ((-5.2, 4.8, 135, (.40, .44, .56)), (5.2, 5.0, 220, (.40, .44, .56)), (5.3, -3.2, 300, (.56, .24, .22))):
    with a.at(x, 0, z, yaw=yaw): aframe(a, 2.4, 2.9, 1.9, c, (.86, .84, .80), None); snowcap(a, -.3, -1.4, .3, 1.4, 1.86, .12, .05, 3)
    a.line('block %.2f %.2f 1.2 1.8' % (x, z))
still(a, 'campfire', -1.0, 0, 3.8, 0, 1); a.torch(-1.0, .25, 3.8, 1.5, watt=60); a.line('hazard fire -1.0 3.8 .7 .7 0')
for i in range(5): a.prop('prop/barrel', -3.4 + i * .85, 0, -.6 + .1 * (i % 2), i * 40, 1, 'break')
# the smith's yard: anvil, furnace, hooks he had to forge
with a.at(-5.9, 0, 20.9, yaw=135): a.box(-1.1, 0, -.7, 1.1, 1.5, .5, 'a_stone', STONE, bevel=.08, skip='b'); a.box(-.8, 1.5, -.5, .8, 5.2, .3, 'a_stone', STONE, bevel=.06, skip='b'); a.box(-.6, .35, .42, .6, 1.15, .52, 'a_glow', (1, .46, .12), fl=RAW); a.line('light -5.2 1.0 20.2 1.0 .46 .14 6')
a.lamp(-5.0, .9, 20.0, (1, .48, .16), 260, .3); a.line('block -5.9 20.9 1.2 3'); a.prop('prop/anvil', -3.6, 0, 19.4, 30, 1, 'solid'); a.prop('prop/weaponrack_full', 2.6, 0, 21.4, 180, 1, 'solid')
for i in range(6): a.beam([-1.0 + i * .5, 2.6, 21.6], [-1.0 + i * .5, 2.1, 21.6], .03, 'a_plain', IRON, caps=False); loose_arm(a, -1.0 + i * .5, 2.15, 21.6, 0, SKINS[i % 4], pitch=85) if i % 2 else None
a.beam([-1.4, 2.6, 21.6], [2.0, 2.6, 21.6], .10, 'a_planks', BEAM); [a.beam([x, 0, 21.6], [x, 2.6, 21.6], .11, 'a_planks', BEAM, caps=False) for x in (-1.4, 2.0)]
# the ice hall before the ruin: pillars of ice, frozen men
for x, z in ((-19.4, 12.2), (-13.4, 12.0), (-19.6, 20.2), (-13.2, 20.4)): a.lathe([(.62, 0), (.48, .6), (.40, 2.0), (.46, 3.6), (.72, 4.6), (.3, 5.2)], 7, 'a_plain', lambda p: np.array(ICE) * (.92 + .10 * h2(p))[:, None], x, 0, z, smooth=False); a.line('block %.2f %.2f .55 4' % (x, z)); drift(a, x, z, 1.0, 1.0, .3)
for x, z, y in ((-20.8, 16.8, 90), (-12.0, 21.8, 230), (-20.6, 10.2, 40)): still(a, 'statue_knight', x, 0, z, y, 1.0, tint=ICE); a.rock(x, 1.0, z, .75, 1.35, .7, 'a_plain', (.70, .86, .98), sub=1, rough=.15) if False else None; a.line('block %.2f %.2f .6 2.4' % (x, z)); snowcap(a, x - .4, z - .4, x + .4, z + .4, .45, .12, .05, 2)
for n, x, z, y in (('barrel', 3.0, -10.6, 0), ('crate', -6.0, -4.0, 20), ('barrel_boom', 6.1, -.8, 0), ('crate', 4.8, 12.0, 0), ('barrel_boom', -6.2, 12.2, 0), ('barrel', 5.2, 20.9, 0), ('crate', -11.9, 9.9, 15), ('barrel', -21.0, 22.2, 0)): a.prop('prop/' + n, x, 0, z, y, 1, 'break')
for x, z, h in ((-16, -8, 9), (14, -14, 10), (16, 4, 9), (13, 14, 10), (-3, 30, 10), (-28, 6, 9), (-30, 20, 10), (-14, -18, 9), (10, 26, 9)): a.pine(x, 5, z, h, 2.4, col=(.22, .34, .30), n=7, layers=4, snow=SNOW, fl=FIX)
a.line('fog 16 95 .78 .84 .94'); a.line('grade cold .3'); a.line('air snow .7'); a.line('sound snow')
with a.far():
    HZ = (.92, .92, .94); a.dome([(-14, (.70, .74, .88)), (0, HZ), (8, (.80, .87, .97)), (20, (.56, .72, .95)), (40, (.30, .52, .88)), (90, (.12, .30, .70))], SUN, (1, .96, .84), wide=30)
    a.ridge(92, 30, 61, (.90, .90, .94), (.52, .62, .84), HZ, .4, n=44, sundir=SUN, snow=((1, .98, .94), (.68, .78, .96)), snowline=.3)
    for az, el, s in ((20, 34, 7), (95, 30, 8), (170, 36, 6), (260, 31, 8), (330, 38, 6)): a.cloud(az, el, s, (1, .99, .96), (.70, .78, .92), haze=HZ, hz=.1)
a.line('spawn player 0 -23.4 0'); a.line('spawn player -1.5 -23.8 0'); a.line('view menu 2.6 1.6 -23.5 -.8 1.7 -12 54')
if __name__ == '__main__': W.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 34000)
