"""Story road 3, under Saint Nobody's: catacombs with niches full of bones, a hospital nobody left, the chapel of the arms. /tmp/bl/v/bin/python tools/assets/arena_w3.py [budget]"""
from way_lib import *
W = Way('w3', "Saint Nobody's", rooms=[(-4, -21, 4, -9), (-8, -5, 7, 7), (11, -6, 21, 8), (9, 12, 24, 25)], necks=[(-1.5, -10, 1.5, -4), (6, .2, 12, 3.2), (14.5, 7, 17.5, 13)],
        mouths=[(-6.4, -14.5, -3.5, -12.2), (3.5, -18.5, 6.4, -16.2), (-10.4, .8, -7.5, 3.1), (-3, 6.5, -.7, 9.4), (20.5, -1, 23.4, 1.3), (13, -8.4, 15.3, -5.5), (23.5, 17, 26.4, 19.4), (6.6, 20, 9.5, 22.3)], seed=31)
a = W.a; STONE = (.56, .55, .60); PALE = (.68, .66, .68); DARK = (.42, .41, .48); FLAG = (.56, .55, .58); BONE = (.80, .74, .62); H = 4.4
a.sky((.05, .07, .14), (.06, .08, .15), (.05, .05, .08), .9); a.expo = 1.9; a.sat = 1.1; a.sunover = ([.3, .8, .3], [.46, .42, .50]); a.peoplek = 1.5
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); g = .98 + .07 * n1(p) + .05 * n2(p) + .03 * n3(p); c = np.array(FLAG) * g[..., None]; e = W.edge(X, Z); c = mix(c, np.array([.32, .30, .34]), .7 * step(1.3, .1, e + .4 * n2(p))); c = mix(c, np.array([.34, .40, .32]), .5 * step(.4, 1.1, n1(p * 1.3 + 5)))
    c = mix(c, np.array([.50, .42, .34]), .6 * step(.3, 1.0, n1(p * .9 + 11) + .3 * n2(p)))
    for x, z, s in ((1.0, -13, .6), (-3.0, 1.0, .5), (16.5, 2.4, .8), (17.4, -3.0, .5), (14.0, 20.0, .5)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.28, .09, .09]), .75 * step(1, .5, q))
    r = np.hypot(X - 16.5, Z - 18.5); ring = np.exp(-((r - 3.1) / .10) ** 2) + np.exp(-((r - 3.5) / .05) ** 2); c = mix(c, np.array([.60, .12, .10]), .6 * np.clip(ring * (.8 + .4 * n2(p)), 0, 1)); return c
a.floorpaint = floor; W.floor('a_stone', margin=.6, cell=1.6, tile=2.6)
def skulls(x0, x1, y, z, n):
    for i in range(n): skull(a, x0 + (x1 - x0) * (i + .5) / n, y, z, .10, a.r.uniform(-25, 25), a.jit(BONE, .1))
def fill(w, k):
    if k % 3 == 1:                                     # shelves with the dead
        for y in (.75, 1.55, 2.35):
            a.box(-w / 2, y - .10, 0, w / 2, y, .40, 'a_stone', a.jit(DARK, .06), skip='z'); a.quad([-w / 2, y, .012], [w / 2, y, .012], [w / 2, y + .62, .012], [-w / 2, y + .62, .012], 'a_plain', (.12, .11, .15))
            if a.r.random() < .6: skulls(-w / 2 + .1, w / 2 - .1, y, .22, max(2, int(w / .62)))
            else: [a.tube([[-w * .35 + a.r.uniform(-.1, .1), y + .06 + .07 * (i // 3), .12 + .09 * (i % 3)], [w * .35, y + .06 + .07 * (i // 3), .12 + .09 * (i % 3)]], .032, 4, 'a_plain', a.jit(BONE, .1)) for i in range(4)]
    elif k % 3 == 2:                                   # an arch with a coffin stood upright
        a.box(-.55, 0, 0, .55, 2.3, .34, 'a_planks', a.jit((.42, .30, .22), .1), bevel=.05, skip='zb'); a.box(-.07, .7, .34, .07, 2.0, .38, 'a_plain', PALE, skip='z'); a.box(-.32, 1.5, .34, .32, 1.64, .38, 'a_plain', PALE, skip='z'); cobweb(a, [w / 2, 3.2, .1], [-.8, 0, 0], [0, -.8, 0])
    else: candles(a, 0, 0, .5, n=4, r=.24, h=.34, watt=16, torch=None)
indoors(W, H, STONE, DARK, PALE, 'a_stone', every=2.9, fill=fill, ceil=('a_bricks', (.44, .43, .48)), beams=PALE, watt=95)
for x, z in ((-4, -1.6), (3, -1.6), (-4, 3.6), (3, 3.6), (12.6, 15.6), (20.4, 15.6), (12.6, 21.4), (20.4, 21.4)): still(a, 'pillar', x, 0, z, 0, 1.03, tint=PALE); a.line('block %.2f %.2f .48 4' % (x, z))
# the hospital: beds, a table with saws, hooks with arms
for x, z, y in ((12.2, -3.6, 90), (12.2, 6.2, 90), (19.8, 5.6, 270), (19.8, -4.6, 270)):
    with a.at(x, 0, z, yaw=y): a.box(-.5, .34, -.95, .5, .46, .95, 'a_planks', (.44, .32, .22), bevel=.02); [a.box(i * .44 - .05, 0, j * .88 - .05, i * .44 + .05, .9 if j < 0 else .36, j * .88 + .05, 'a_plain', (.36, .25, .18), skip='b') for i in (-1, 1) for j in (-1, 1)]; a.box(-.44, .46, -.85, .44, .58, .85, 'a_cloth', (.74, .70, .60), bevel=.05); a.box(-.3, .5, -.2, .3, .60, .5, 'a_plain', (.42, .10, .09), bevel=.05)
    a.line('block %.2f %.2f .75 .8' % (x, z))
a.prop('prop/table', 16.0, 0, 1.0, 20, 1.1, 'solid'); [loose_arm(a, 15.6 + .25 * i, .93, .8 + .1 * i, 30 * i + 100, SKINS[i % 4]) for i in range(4)]
for i in range(9): x = 12.4 + i * .95; z = 3.6 - .3 * (i % 2); y = 2.9 + .2 * (i % 3); chain(a, [x, H - .2, z], [x, y, z], w=.09); loose_arm(a, x, y, z, 40 * i, SKINS[i % 4], pitch=80)
# the last room: a hole in the roof with moonlight, a grave, the throne of the dead
a.lamp(16.5, 3.9, 18.5, (.42, .62, 1), 260, .5); a.quad([15.5, H - .01, 17.6], [17.5, H - .01, 17.6], [17.5, H - .01, 19.4], [15.5, H - .01, 19.4], 'a_glow', (.50, .66, .92), fl=RAW | NOCAST); a.shaft([16.5, 4.35, 18.5], [.02, -1, .02], 4.3, 1.0, 1.7, np.array([.07, .11, .20]), cross=True)
a.prop('prop/coffin', 16.5, 0, 23.4, 0, 1.1, 'solid'); [still(a, 'gravestone%d' % (1 + i % 3), x, 0, z, y, 1) for i, (x, z, y) in enumerate(((10.4, 13.2, 40), (22.6, 13.4, -40), (10.6, 24.0, 130), (22.4, 24.0, 220), (-6.9, 6.0, 140), (5.9, -4.2, -50)))]
still(a, 'skullpile', 14.6, 0, 24.2, 0, 1); still(a, 'skullpile', 18.6, 0, 24.2, 60, 1); still(a, 'skullpile', -6.8, 0, -4.0, 60, .9)
for n, x, z, y in (('barrel', -3.2, -20.0, 0), ('crate', 3.2, -10.3, 20), ('crate', -7.0, 5.4 - 9, 0), ('barrel', 6.0, 6.2, 0), ('barrel_boom', -7.2, -.8, 0), ('barrel_boom', 20.2, -2.6 + .4, 0), ('barrel', 23.0, 21.0, 0)): a.prop('prop/' + n, x, 0, z, y, 1, 'break')
for x, z in ((0, -15), (0, 1), (16, 1), (16.5, 15)): a.lamp(x, 3.6, z, (.42, .50, .80), 60, 1.0)
for i in range(12): r = W.rooms[i % 4]; a.puff([a.r.uniform(r[0] + 1, r[2] - 1), .14, a.r.uniform(r[1] + 1, r[3] - 1)], [2.4, 0, 0], [0, 0, -2.4], np.array([.035, .045, .07]), 'a_mist')
a.line('fog 6 34 .08 .09 .16'); a.line('grade night .35'); a.line('air dust .6'); a.line('sound crypt')
with a.far(): a.dome([(-14, (.05, .06, .10)), (90, (.05, .06, .10))], np.array([0, 1, 0]))
a.line('spawn player 0 -19.6 0'); a.line('spawn player -1.5 -20 0'); a.line('view menu 2.6 1.6 -19.5 -.8 1.7 -10 54')
if __name__ == '__main__': W.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 34000)
