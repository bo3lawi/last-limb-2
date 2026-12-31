"""Story road 7, the castle: the entrance hall, the hall of four thousand arms, the ball that never ends, the anteroom of the throne. /tmp/bl/v/bin/python tools/assets/arena_w7.py [budget]"""
from way_lib import *
W = Way('w7', 'The Castle', rooms=[(-5, -23, 5, -10), (-9, -5.5, 8, 7), (12, -7, 25, 8), (11, 12, 24, 25)], necks=[(-1.7, -11, 1.7, -4.5), (7, .2, 13, 3.4), (16.6, 7, 20, 13)],
        mouths=[(-7.4, -18, -4.5, -15.6), (4.5, -14.6, 7.4, -12.2), (-11.4, -1, -8.5, 1.4), (-3, 6.5, -.6, 9.4), (24.5, -2, 27.4, .4), (16, -9.4, 18.4, -6.5), (23.5, 17, 26.4, 19.4), (8.6, 20, 11.5, 22.4)], seed=71)
a = W.a; STONE = (.72, .66, .62); PALE = (.84, .78, .70); DARK = (.44, .36, .34); WOODD = (.36, .23, .16); GOLD_ = (.86, .66, .28); RED_ = (.62, .10, .12); BLUE = (.20, .26, .50); H = 5.6
a.sky((.20, .22, .34), (.22, .22, .32), (.16, .14, .14), .9); a.expo = 1.45; a.sat = 1.08; a.sunover = ([.3, .8, -.3], [.86, .70, .54]); a.peoplek = 1.3; a.low = -9
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); e = W.edge(X, Z); t = (np.floor(X / 1.1) + np.floor(Z / 1.1)) % 2; c = np.where(t[..., None] > 0, np.array([.70, .64, .60]), np.array([.46, .36, .36])) * (1 + .06 * n1(p) + .04 * n2(p) + .03 * n3(p))[..., None]; c = mix(c, np.array([.40, .34, .34]), .5 * step(.7, 0, e))
    path = np.minimum(np.where(Z < 2, np.abs(X), 99), np.where((X > -.2) & (X < 18.4), np.abs(Z - 1.8), 99)); path = np.minimum(path, np.where(Z > 1.6, np.abs(X - 18.3), 99)); c = mix(c, np.array([.58, .10, .12]) * (1 + .06 * n2(p))[..., None], step(1.12, 1.08, path)); c = mix(c, np.array([.84, .64, .28]), step(.04, .02, np.abs(path - .98)))
    for x, z, s in ((1.0, -16, .5), (-4, 2.6, .6), (18.5, -3, .7), (15, 19, .5)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.26, .04, .05]), .75 * step(1, .5, q))
    return c
a.floorpaint = floor; W.floor('a_marble', margin=.6, cell=1.6, tile=2.4)
def fill(w, k):
    M = a.O[-1]; hall = -9.5 < M[0] < 8.5 and -6 < M[2] < 7.5
    panel(a, -w / 2, w / 2, .4, 1.5, 'a_planks', (.50, .33, .22), z=.04); a.box(-w / 2, 1.5, 0, w / 2, 1.62, .14, 'a_plain', WOODD, bevel=.02, skip='zxX')
    if hall:                                           # the arms, each with a label
        for y in (2.0, 2.95, 3.9):
            a.box(-w / 2, y + .62, 0, w / 2, y + .70, .10, 'a_plain', WOODD, skip='z')
            for i in range(int(w / .56)): x = -w / 2 + .28 + .56 * i; loose_arm(a, x, y + .58, .12, 0, a.jit(SKINS[a.r.integers(4)], .1), pitch=88); a.quad([x - .06, y + .36, .20], [x + .06, y + .36, .20], [x + .06, y + .45, .20], [x - .06, y + .45, .20], 'a_plain', (.92, .86, .70), fl=NOCAST)
    elif k % 3 == 1:                                   # a tall window, night behind it
        a.box(-.8, 1.9, 0, .8, 4.7, .06, 'a_plain', PALE, skip='z'); a.quad([-.65, 2.05, .07], [.65, 2.05, .07], [.65, 4.55, .07], [-.65, 4.55, .07], 'a_glow', (.24, .34, .66), fl=RAW | NOCAST); [a.box(x - .03, 2.05, .07, x + .03, 4.55, .10, 'a_plain', DARK, skip='z') for x in (-.22, .22)]; [a.box(-.65, y, .07, .65, y + .05, .10, 'a_plain', DARK, skip='z') for y in (2.8, 3.6)]
    elif k % 3 == 2: drape(a, 0, .05, 5.0, 2.0, min(1.5, w * .7), RED_ if k % 2 else BLUE, notch=.4, wave=.08)
    else: still(a, 'statue_knight', 0, 0, .55, 0, .95)
indoors(W, H, STONE, DARK, PALE, 'a_plaster', every=3.0, fill=fill, ceil=('a_planks', (.46, .32, .23)), beams=WOODD, watt=100)
for r in W.rooms:
    x, z = (r[0] + r[2]) / 2, (r[1] + r[3]) / 2; still(a, 'chandelier', x, 3.9, z, 20, 1.4); chain(a, [x, H - .2, z], [x, 3.9, z], w=.10); a.lamp(x, 3.4, z, (1, .68, .36), 260, .6); a.lamp(x, 2.2, z, (1, .72, .46), 60, .8)
for x, z in ((-5.4, -2.4), (4.4, -2.4), (-5.4, 4.2), (4.4, 4.2), (14.2, 14.6), (21.6, 14.6), (14.2, 22.2), (21.6, 22.2)):
    a.lathe([(.55, 0), (.55, .2), (.42, .34), (.34, .5), (.32, 4.6), (.46, 4.9), (.60, 5.1), (.60, H)], 10, 'a_plain', PALE, x, 0, z, crease=True); [a.lathe([(.36, y), (.38, y + .06), (.36, y + .12)], 10, 'a_plain', GOLD_, x, 0, z) for y in (1.3, 4.4)]; a.line('block %.2f %.2f .5 4' % (x, z))
# the ball: tables with the feast of last spring, a wine lake
a.prop('prop/table', 13.4, 0, -3.6, 90, 1.2, 'solid'); a.prop('prop/table', 23.6, 0, 5.0, 90, 1.2, 'solid'); a.prop('prop/bench', 14.8, 0, -3.6, 90, 1, 'loose'); a.prop('prop/bench', 22.2, 0, 5.0, 90, 1, 'loose')
for x, z in ((13.4, -4.2), (13.4, -3.0), (23.6, 4.4), (23.6, 5.6)): a.lathe([(.0, 0), (.24, .02), (.26, .06), (.1, .05)], 9, 'a_plain', GOLD_, x, .95, z); a.rock(x, 1.08, z, .17, .12, .14, 'a_plain', (.62, .34, .20), sub=0, rough=.1); candles(a, x, .94, z + .45, n=3, r=.10, h=.3, watt=10)
with a.at(18.3, 0, 24.7, yaw=180): a.box(-2.4, 0, -.1, 2.4, H, .3, 'a_stone', PALE, bevel=.05, skip='zbt'); a.box(-1.5, 0, .28, 1.5, 3.9, .36, 'a_planks', (.42, .24, .16), skip='zb'); a.voussoirs(0, 2.5, 3.0, .25, .52, col=GOLD_, n=13, th=.4); [a.tube([[g * .35 + .13 * math.sin(t), 1.45 + .13 * math.cos(t), .42] for t in np.linspace(0, 6.283, 9)], .025, 4, 'a_plain', GOLD_, fl=FIX) for g in (-1, 1)]; [drape(a, g * 2.0, .32, 5.2, 3.0, .7, RED_) for g in (-1, 1)]
for x, z, yaw in ((15.2, 24.2, 180), (21.4, 24.2, 180)): still(a, 'statue_knight', x, 0, z, yaw, 1.2); a.line('block %.2f %.2f .7 2.4' % (x, z))
for n, x, z, y in (('barrel', -4.2, -22, 0), ('crate', 4.2, -21.6, 20), ('barrel_boom', 6.9, 5.8, 0), ('crate', -8, -4.6, 10), ('barrel', 24.0, -6.0, 0), ('barrel', 23.2, -6.3, 0), ('barrel_boom', 13.0, 6.9, 0), ('crate', 12.2, 13.2, 0), ('barrel', 23.0, 13.0, 0)): a.prop('prop/' + n, x, 0, z, y, 1, 'break')
a.line('fog 12 70 .22 .16 .16'); a.line('grade rich .3'); a.line('air dust .5'); a.line('sound hall')
with a.far(): a.dome([(-14, (.08, .08, .14)), (90, (.08, .10, .22))], np.array([0, 1, 0]))
a.line('spawn player 0 -21.4 0'); a.line('spawn player -1.5 -21.8 0'); a.line('view menu 2.6 1.6 -21 -.8 1.7 -10 54')
if __name__ == '__main__': W.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 34000)
