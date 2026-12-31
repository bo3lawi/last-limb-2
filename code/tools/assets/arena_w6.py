"""Story road 6, Crownsgate at night: back alleys, washing between the houses, a square with a stage, the gate of the arena. /tmp/bl/v/bin/python tools/assets/arena_w6.py [budget]"""
from way_lib import *
W = Way('w6', 'Crownsgate', rooms=[(-3.2, -22, 3.2, -8), (-7, -4.5, 6, 8), (-6, 12, 6, 24), (10, 11, 23, 25)], necks=[(-1.6, -9, 1.6, -3.5), (-3.0, 7, .2, 13), (5, 16.4, 11, 19.6)],
        mouths=[(2.7, -13, 5.6, -10.8), (-5.6, -18, -2.7, -15.8), (-9.4, 2.4, -6.5, 4.6), (5.5, -2.4, 8.4, -.2), (-8.4, 19, -5.5, 21.2), (1.6, 23.5, 3.8, 26.4), (15.4, 24.5, 17.6, 27.4), (22.5, 14, 25.4, 16.2)], seed=61)
a = W.a; STONE = (.56, .54, .56); PALE = (.68, .66, .66); BEAM = (.32, .22, .17); COB = (.52, .50, .54)
WALLS = [(.78, .68, .58), (.66, .58, .60), (.74, .62, .50), (.62, .64, .66)]; ROOFS = [(.42, .30, .34), (.50, .28, .24), (.34, .34, .46)]; SHUT = [(.30, .42, .36), (.50, .22, .24), (.30, .34, .52)]
MOON = norm([-.42, .80, .42]); a.sun(MOON, (.50, .66, 1), 2.6, .8); a.sky((.10, .15, .38), (.26, .22, .40), (.10, .09, .13), 1.0); a.expo = 1.5; a.sat = 1.08; a.sunover = ([-.42, .8, .4], [.74, .58, .52]); a.peoplek = 1.35; a.low = -9
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); e = W.edge(X, Z); c = np.array(COB) * (1 + .10 * n1(p) + .07 * n2(p) + .05 * n3(p))[..., None]; c = mix(c, np.array([.30, .28, .32]), .6 * step(.9, 0, e + .4 * n2(p))); c = mix(c, np.array([.26, .28, .36]), .7 * step(.55, .9, n1(p * 1.1 + 6) + .2 * n2(p)))
    r = np.hypot(X - 16.5, Z - 18); c = mix(c, np.array([.74, .62, .42]) * (1 + .1 * n2(p))[..., None], .8 * step(5.2, 4.6, r + .2 * n2(p)))
    for i in range(5): t = i * 1.257 - 1.57; d = np.abs((X - 16.5) * math.sin(t) - (Z - 18) * math.cos(t)); on = ((X - 16.5) * math.cos(t) + (Z - 18) * math.sin(t)) > 0; c = mix(c, np.array([.62, .16, .16]), .7 * step(.12, .06, d) * on * (r < 4.6))
    for x, z, s in ((.8, -14, .5), (-2, 3.6, .5), (2.0, 18.6, .5)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.28, .07, .08]), .75 * step(1, .5, q))
    return c
a.floorpaint = floor; W.floor('a_cobble', margin=1.6)
GL = (1, .66, .28)
def border(l, mouth):
    if mouth: a.box(-l / 2, -.1, -.4, l / 2, 5.5, -.02, 'a_bricks', STONE, skip='b'); a.box(-.8, 0, -.06, .8, 2.3, .06, 'a_planks', (.30, .20, .16), bevel=.02, skip='zb'); a.box(-.95, 2.25, -.06, .95, 2.45, .12, 'a_plain', BEAM, bevel=.02, skip='z'); return
    x = -l / 2
    while x < l / 2 - .05:
        w = a.r.uniform(3.9, 5.2); w = l / 2 - x if l / 2 - x < w + 1.6 else w; m = x + w / 2; d = W.room(m, 0, w, 5.0) if w >= 2.6 else 0
        if d >= 1.6 and w < 8: dd = min(d - .3, 4.6); W.take(m, w, dd + .3); 
        if d >= 1.6 and w < 8:
            with a.at(m, 0, -dd / 2 - .30): home(a, w, dd, a.r.uniform(2.6, 3.0), a.r.uniform(2.2, 3.2), a.r.uniform(1.8, 2.6), a.jit(STONE, .08), WALLS[a.r.integers(4)], a.jit(BEAM, .1), ROOFS[a.r.integers(3)], SHUT[a.r.integers(3)], GL if a.r.random() < .75 else None, a.r.random() < .35)
        else: panel(a, x, x + w, 0, 4.4, 'a_bricks', STONE, z=-.02); a.box(x, 4.4, -.45, x + w, 4.6, .10, 'a_plain', PALE, skip='b'); a.box(x, 0, -.02, x + w, .35, .10, 'a_stone', STONE, bevel=.03, skip='zb')
        x += w
W.walk(border)
for x, z, yaw, w in W.doors:
    with a.at(x, 0, z, yaw=yaw): doorway(a, w, 4.6, 'a_bricks', STONE, PALE); saddle(a, -w / 2 - .3, w / 2 + .3, -.6, .6, 4.6, .6, col=ROOFS[0]); drape(a, 0, .44, 4.3, 3.2, 1.0, (.60, .14, .16), notch=.3)
def wash(p, q, n):
    p, q = np.array(p, 'f8'), np.array(q, 'f8'); g = lambda t: p + (q - p) * t - np.array([0, .5 * 4 * t * (1 - t), 0]); [a.beam(g(i / 8), g((i + 1) / 8), .02, 'a_plain', (.5, .46, .4), caps=False, fl=NOCAST) for i in range(8)]; d = norm((q - p) * [1, 0, 1])
    for i in range(n): t = (i + .7) / (n + .4); c = g(t); w, h = a.r.uniform(.3, .5), a.r.uniform(.6, 1.0); a.quad(c - d * w - [0, h, 0], c + d * w - [0, h, 0], c + d * w, c - d * w, 'a_cloth', [(.84, .82, .78), (.62, .30, .28), (.40, .48, .62), (.80, .70, .46)][i % 4])
for i, (p, q) in enumerate((([-3.4, 5.0, -17], [3.4, 5.2, -16.2], ), ([-3.4, 4.8, -12.4], [3.4, 5.0, -13]), ([-7, 5.4, 0], [6.2, 5.2, 1.4]), ([-6, 5.2, 15], [6, 5.4, 14.6]))): wash(p, q, 6 if i < 2 else 9)
bunting(a, [-6, 5.3, 21], [6, 5.6, 22], .7, 14); bunting(a, [10.2, 5.4, 13], [22.8, 5.4, 13.6], .9, 16); bunting(a, [10.2, 5.4, 23], [22.8, 5.4, 22.4], .9, 16)
for x, z in ((-2.8, -19), (2.8, -14.6), (-2.8, -10), (-6.5, -3), (5.5, 4.2), (-5.4, 7.3), (5.4, 13), (-5.4, 16.6), (5.4, 22.6), (10.6, 14.2), (22.3, 19.4), (12.2, 24.4)): a.beam([x, 3.0, z], [x + (.5 if x < 8 and x > 0 or x > 20 else -.5), 3.0, z], .05, 'a_plain', IRON); a.torch(x, 2.6, z, .8, watt=95, col=(1, .62, .28))
# the square: a little stage with gallows humour, a cart, barrels
with a.at(3.6, 0, 5.6, yaw=215):
    a.box(-1.7, 0, -1.1, 1.7, .8, 1.1, 'a_planks', (.46, .34, .24), bevel=.03, skip='b'); [a.box(g * 1.6 - .06, .8, -1.0, g * 1.6 + .06, 3.2, -.88, 'a_plain', BEAM, skip='b') for g in (-1, 1)]; [a.quad([-1.6 + i * .53, .9, -.95], [-1.07 + i * .53, .9, -.95], [-1.07 + i * .53, 3.1, -.95], [-1.6 + i * .53, 3.1, -.95], 'a_cloth', (.66, .16, .18) if i % 2 else (.86, .76, .46)) for i in range(6)]
a.line('block 3.6 5.6 1.5 .9'); a.prop('prop/cart', -5.4, 0, -2.4, 40, 1.05, 'solid'); [loose_arm(a, -5.4 + a.r.uniform(-.3, .3), .97, -2.4 + a.r.uniform(-.4, .3), a.r.uniform(0, 360), SKINS[i % 4]) for i in range(8)]
a.prop('prop/table', -3.6, 0, 21.4, 20, 1.1, 'solid'); a.prop('prop/bench', -3.4, 0, 22.5, 20, 1, 'solid'); a.prop('prop/stool', -2.2, 0, 20.4, 0, 1, 'loose'); a.prop('prop/stool', -4.9, 0, 20.0, 30, 1, 'loose')
# before the arena: statues, targets, the great door
for x, z, y in ((12.0, 12.6, 40), (21.2, 12.6, -40)): still(a, 'statue_knight', x, 0, z, y, 1.1, tint=PALE); a.line('block %.2f %.2f .7 2.4' % (x, z))
with a.at(23, 0, 20.4, yaw=270): a.box(-2.2, 0, -.1, 2.2, 6.4, .3, 'a_stone', PALE, bevel=.05, skip='zb'); a.box(-1.3, 0, .28, 1.3, 3.6, .36, 'a_planks', (.36, .22, .17), skip='zb'); a.voussoirs(0, 2.3, 2.6, .25, .50, col=PALE, n=11, th=.4); still(a, 'throne', 0, 4.0, .0, 0, .5) if False else None; drape(a, -1.75, .32, 6.0, 3.0, .7, (.60, .14, .16)); drape(a, 1.75, .32, 6.0, 3.0, .7, (.22, .30, .52))
for n, x, z, y in (('barrel', 2.6, -20.6, 0), ('crate', -2.6, -12.8, 20), ('barrel_boom', 5.2, 1.6, 0), ('crate', -6.2, 6.6, 0), ('barrel', -6.2, 5.9, 0), ('barrel', 5.3, 15.2, 0), ('barrel_boom', -5.2, 13.0, 0), ('crate', 11.0, 21.0, 10), ('barrel', 22.2, 24.2, 0), ('barrel', 11.0, 23.0, 0)): a.prop('prop/' + n, x, 0, z, y, 1, 'break')
for r in W.rooms: a.lamp((r[0] + r[2]) / 2, 5.5, (r[1] + r[3]) / 2, (.42, .50, .92), 170, 2.0)
a.quad([-60, -.06, 70], [70, -.06, 70], [70, -.06, -70], [-60, -.06, -70], 'a_dirt', (.22, .20, .26), fl=FIX)
a.line('fog 12 70 .17 .15 .30'); a.line('grade night .3'); a.line('air dust .3'); a.line('sound hall')
with a.far():
    HZ = (.34, .26, .46); a.dome([(-14, (.10, .09, .18)), (0, HZ), (10, (.22, .22, .46)), (28, (.12, .17, .42)), (90, (.04, .07, .22))], MOON, (.62, .76, .98), wide=22, disc=(.98, .99, 1), dsize=4.4); a.stars(80, low=14)
    for i in range(40):                                # roofs and towers of the city against the sky
        d = i * 9 + a.r.uniform(-3, 3); R = a.r.uniform(60, 80); p, s = pol(d, R), pol(d + 90, 1); w, h = a.r.uniform(3, 6), a.r.uniform(6, 13) * (1.7 if i % 7 == 0 else 1); c = (.10, .09, .20) if R < 70 else (.17, .14, .29); a.quad(p + s * w - [0, 8, 0], p - s * w - [0, 8, 0], p - s * w + [0, h, 0], p + s * w + [0, h, 0], 'a_sky', c, fl=SKY | RAW); a.add([[p + s * w * 1.1 + [0, h, 0], p - s * w * 1.1 + [0, h, 0], p + [0, h + w * 1.1, 0]]], 'a_sky', c, fl=SKY | RAW)
        for k in range(2): q = p * .99 + s * a.r.uniform(-w * .6, w * .6) + [0, a.r.uniform(1, h - 1), 0]; a.quad(q + s * .35, q - s * .35, q - s * .35 + [0, 1.0, 0], q + s * .35 + [0, 1.0, 0], 'a_sky', (1, .70, .32), fl=SKY | RAW)
a.line('spawn player 0 -20.6 0'); a.line('spawn player -1.5 -21 0'); a.line('view menu 2.4 1.6 -20.5 -.8 1.7 -10 54')
if __name__ == '__main__': W.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 34000)
