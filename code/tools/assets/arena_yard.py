"""The training yard of the castle at noon: straw butts under a roof, barracks with weapon racks, an old oak, the village behind the wall. /tmp/bl/v/bin/python tools/assets/arena_yard.py [budget]"""
from arena_lib import *
a = Arena('yard', 21, half=9.6)
STONE = (.74, .69, .61); PALE = (.84, .79, .69); WALL = (.90, .82, .66); DIRT = (.74, .58, .41); GREEN = (.47, .58, .23); ROOF = (.70, .33, .22); BEAM = (.40, .27, .18)
SUN = norm([.56, .92, -.50]); a.sun(SUN, (1, .93, .78), 4.4, 1.0); a.sky((.42, .60, .98), (.74, .82, .92), (.50, .52, .40), .95)
a.line('title The Training Yard'); a.expo = 1.12
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def green(X, Z):
    """how much grass: at the borders and under the oak, worn away where people walk"""
    p = np.stack([X, 0 * X, Z], -1); e = np.maximum(np.maximum(X - 6.3, -X - 7.4), np.maximum(Z - 5.6, -Z - 6.9)); oak = 2.1 - np.hypot(X - 7.6, Z + 4.2); return step(-.35, .45, np.maximum(e, oak) + .5 * n2(p) + .35 * n1(p) + .16 * n3(p))
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); r = np.hypot(X, Z); g = 1.0 + .07 * n1(p) + .04 * n2(p) + .035 * n3(p); c = np.array(DIRT) * g[..., None]; c = mix(c, np.array([.84, .70, .51]), .55 * step(4.6, 3.2, r + .5 * n2(p)))
    c = mix(c, np.array([.50, .37, .27]), .45 * step(.35, 1.2, n1(p * 1.6 + 9))); ring = np.exp(-((r - 4.35 - .05 * n2(p)) / .085) ** 2); c = mix(c, np.array([.95, .90, .80]), .62 * np.clip(ring * (.75 + .5 * n2(p * 1.3)), 0, 1))
    for g in (-1, 1): q = np.exp(-((Z - g * 1.1 - .03 * n2(p)) / .06) ** 2) * step(.62, .55, np.abs(X)); c = mix(c, np.array([.95, .90, .80]), .6 * np.clip(q * (.8 + .4 * n2(p * 2)), 0, 1))
    k = green(X, Z); gr = np.array(GREEN) * (1 + .10 * n1(p + 3) + .08 * n2(p) + .10 * n3(p * 1.5))[..., None]; return mix(c, gr, .92 * k)
a.floorpaint = floor; a.quad([-9.4, 0, 9.4], [9.4, 0, 9.4], [9.4, 0, -9.4], [-9.4, 0, -9.4], 'a_dirt', fl=FLOOR)

# north: curtain wall with a wall walk, in front the butts
with a.at(z=9.3, yaw=180):
    a.quad([-12, .4, 0], [12, .4, 0], [12, 3.9, 0], [-12, 3.9, 0], 'a_stone', lambda p: mix(np.array(STONE) * [.80, .80, .74], STONE, step(.2, 1.6, p[:, 1])))
    a.box(-12, 0, -.2, 12, .5, .20, 'a_stone', np.array(STONE) * .84, bevel=.06, skip='zbxX'); a.blockwall(-11, 11, .8, 3.8, 0, col=STONE, n=16, face=False)
    for i in range(16): x = -11.6 + i * 1.55; a.box(x - .16, 3.55, -.1, x + .16, 3.92, .30, 'a_plain', PALE, bevel=.05, skip='z')
    a.box(-12, 3.9, -2.0, 12, 4.12, .42, 'a_plain', PALE, bevel=.05, skip='bxX'); a.box(-12, 4.12, .06, 12, 4.75, .36, 'a_stone', STONE, skip='bxX'); a.merlons(-12, 12, 4.75, .06, .36, 14, .72, col=STONE)
    # the roof over the butts
    X0, X1 = -5.9, 2.7; Y0, Y1 = 2.25, 3.2; zf, zb = 1.75, .02
    for x in np.linspace(X0 + .2, X1 - .2, 5): a.beam([x, 0, zf - .15], [x, Y0 + .08, zf - .15], .16, 'a_planks', BEAM, bevel=0); a.beam([x, Y0 - .1, zf], [x, Y1 - .08, zb], .12, 'a_planks', BEAM, caps=False); [a.beam([x, Y0 - .55, zf - .15], [x + g * .5, Y0 - .02, zf - .15], .09, 'a_plain', BEAM, caps=False) for g in (-1, 1)]
    a.beam([X0 - .1, Y0 + .05, zf - .15], [X1 + .1, Y0 + .05, zf - .15], .16, 'a_planks', BEAM); a.quad([X0, 0, .04], [X1, 0, .04], [X1, Y1, .04], [X0, Y1, .04], 'a_planks', (.60, .46, .33))
    a.patch(lambda u, v: np.stack([X0 - .3 + (X1 - X0 + .6) * u, Y0 - .05 + (Y1 + .08 - Y0) * v + .05 * np.sin(u * 23) * (v < .5) + .15, zf + .32 + (zb - zf - .32) * v], 1), 14, 2, 'a_hay', lambda p: np.array((.80, .64, .36)) * (.9 + .1 * np.sin(p[:, :1] * 5)), smooth=False); a.patch(lambda u, v: np.stack([X0 - .3 + (X1 - X0 + .6) * u, Y0 - .10 + .22 * v + .05 * np.sin(u * 23) - .04 * (np.round(u * 14) % 2) * (1 - v), 0 * u + zf + .32], 1), 14, 1, 'a_hay', (.70, .54, .29))
    a.quad([X1 + .3, Y0 + .02, zf + .3], [X0 - .3, Y0 + .02, zf + .3], [X0 - .3, Y1, zb], [X1 + .3, Y1, zb], 'a_plain', (.38, .29, .18))
    for x in (-4.75, -2.65, -.55, 1.55):              # straw wall behind each target
        for k in range(3):
            for i in (-1, 1): a.box(x + i * .5 - .49, k * .5, .08, x + i * .5 + .49, k * .5 + .49, .62, 'a_hay', a.jit((.86, .70, .38), .08), bevel=.06, skip='z')
    for _ in range(26): x = a.r.choice([-4.75, -2.65, -.55, 1.55]) + a.r.normal() * .42; y = a.r.uniform(.45, 1.45); a.arrow = arrow(a, [x, y, .60], [a.r.normal() * .12, a.r.uniform(-.25, .05), -1], .62, col=(.90, .30, .24) if a.r.random() < .4 else (.94, .90, .82))
    for _ in range(7): arrow(a, [a.r.uniform(X0, X1), a.r.uniform(1.2, 2.0), .05], [a.r.normal() * .2, a.r.uniform(-.3, 0), -1], .62)
    drape(a, 4.6, .24, 3.45, 1.35, 1.05, RED); drape(a, -8.4, .24, 3.45, 1.35, 1.05, BLUE)
for x in (4.75, 2.65, .55, -1.55): a.prop('prop/target', x, 0, 8.25, 180, 1, 'solid')

tower(a, 11.2, 11.4, 2.7, 9.6, col=STONE, trim=PALE, roof=ROOF, rh=5.2, slits=(215, 250), flag=RED, n=14)
# the keep, behind on the right
with a.at(-11, 0, 25, yaw=196):
    K = np.array(STONE) * [1.02, 1, .98]; a.box(-5, -1, -5, 5, 16, 5, 'a_stone', K, skip='b', tile=3.6, fl=FIX); a.box(-5.4, 15.2, -5.4, 5.4, 16.6, 5.4, 'a_stone', K, bevel=.1, skip='b', tile=3.6)
    for yaw in (0, 90, 270):
        with a.at(yaw=yaw): a.merlons(-5.4, 5.4, 16.6, 4.7, 5.4, 6, 1.2, col=K); [a.box(x - .55, 0, 4.8, x + .55, 15.2, 5.35, 'a_stone', K, bevel=.08, skip='zbt', tile=3.6) for x in (-4.5, 0, 4.5)]; [window(a, x, y, 5.02, .8, 1.5, frame=PALE) for x in (-2.25, 2.25) for y in (7, 11.5)]
    a.lathe([(1.7, 14), (1.7, 21), (2.1, 21.6), (2.1, 22.6)], 10, 'a_stone', K, -3.4, 0, -3.4, smooth=False); a.lathe([(2.6, 22.5), (0, 27.5)], 10, 'a_roof', ROOF, -3.4, 0, -3.4, smooth=False); a.tube([[-3.4, 27, -3.4], [-3.4, 30, -3.4]], .09, 5, 'a_plain', GOLD); a.patch(lambda u, v: np.stack([-3.4 + u * 3.4, 29.9 - 1.3 * v * (1 - u * .5) - .4 * u * .5, -3.4 + .3 * np.sin(u * 5)], 1), 5, 1, 'a_cloth', RED)

# west (right): barracks with a porch
with a.at(-11.9, 0, .4, yaw=90):
    house(a, 11.5, 5.2, 2.7, 2.3, 2.9, base=STONE, wall=WALL, wood=BEAM, roof=ROOF, door=False, sides='Zz', shut=(.30, .42, .36))
    with a.at(z=2.6):
        a.box(-.6, 0, 0, .6, 2.15, .10, 'a_plain', BEAM, bevel=.03, skip='zb'); a.box(-.48, 0, .05, .48, 2.03, .14, 'a_planks', (.50, .31, .20), skip='zb')
        for x in (-3.9, 3.9): window(a, x, 1.05, 0, .8, .85, frame=BEAM, shut=(.30, .42, .36))
        for x in np.linspace(-5.4, 5.4, 5): a.box(x - .22, 0, 1.18, x + .22, .3, 1.62, 'a_stone', PALE, bevel=.05, skip='b'); a.beam([x, .3, 1.4], [x, 2.35, 1.4], .18, 'a_planks', BEAM, caps=False); [a.beam([x, 1.75, 1.4], [x + g * .55, 2.32, 1.4], .10, 'a_plain', BEAM, caps=False) for g in (-1, 1) if abs(x + g * .5) < 5.6]
        a.beam([-5.7, 2.38, 1.4], [5.7, 2.38, 1.4], .18, 'a_planks', BEAM); q = np.array([[-5.95, 2.32, 1.85], [5.95, 2.32, 1.85], [5.95, 2.98, 0], [-5.95, 2.98, 0]]); a.quad(*q, 'a_roof', ROOF, uv=np.array([[0, 0], [5.9, 0], [5.9, 1], [0, 0], [5.9, 1], [0, 1.]]).reshape(2, 3, 2)); a.quad(*(q[::-1] - [0, .09, 0]), 'a_planks', BEAM); a.quad(q[0] - [0, .1, 0], q[1] - [0, .1, 0], q[1], q[0], 'a_plain', np.array(ROOF) * .7)
        for x, c, e in ((-2.35, RED, CREAM), (2.3, BLUE, GOLD), (1.35, CREAM, RED)):  # shields on the wall
            with a.at(x, 1.72, .06): s = np.array([[-.30, .34], [.30, .34], [.30, 0], [0, -.46], [-.30, 0]]); f = [[*p, .05] for p in s]; m = [0, .05, .12]; a.add(np.array([[f[(i + 1) % 5], f[i], m] for i in range(5)]), 'a_plain', a.jit(c, .02)); a.add(np.array([[[-.05, .34, .056], [-.05, -.38, .06], [.05, -.38, .06]], [[-.05, .34, .056], [.05, -.38, .06], [.05, .34, .056]]]) + [0, 0, .062], 'a_plain', e)
        a.box(-5.75, 0, 0, 5.75, .10, 1.75, 'a_cobble', (.66, .61, .55), bevel=.04, skip='zb')
        still(a, 'bench', 3.6, .1, .42); still(a, 'stool', -4.4, .1, .75)
    a.lathe([(.55, 4.6), (.5, 9.2), (.62, 9.25), (.62, 9.6)], 4, 'a_stone', STONE, 3.0, 0, -.9, smooth=False, phase=45)
with a.at(-9.0, 0, 0, yaw=90):                             # walls on both sides of it, local x = -z
    for x0, x1 in ((-9.4, -6.1), (5.3, 9.1)): a.box(x0, -.1, -.5, x1, 2.6, 0, 'a_stone', STONE, skip='b'); a.box(x0 - .05, 2.55, -.6, x1 + .05, 2.8, .10, 'a_plain', PALE, bevel=.05, skip='b'); a.blockwall(x0 + .1, x1 - .1, .2, 2.4, 0, col=STONE, n=4, face=False)
a.prop('prop/weaponrack_full', -7.98, .1, 2.7, 90); a.prop('prop/weaponrack', -7.98, .1, -2.4, 90)

# east (left): a low wall with an arch to the village
with a.at(9.2, 0, 0, yaw=270):
    c = np.array(STONE) * .98
    for x0, x1 in ((-9.5, -1.6), (3.0, 9.5)): a.box(x0, -.1, -.4, x1, 1.55, 0, 'a_stone', c, skip='bz' if 0 else 'b'); a.box(x0 - .03, 1.52, -.5, x1 + .03, 1.74, .10, 'a_plain', PALE, bevel=.05, skip='b'); a.blockwall(x0 + .1, x1 - .1, .2, 1.5, 0, col=c, n=5, face=False)
    a.archwall(-1.75, 3.15, 0, 4.1, 2.6, 1.75, -.75, .12, 'a_stone', c, n=9, back=True); a.voussoirs(.7, 1.75, 2.6, .06, .20, col=PALE, n=9, th=.36); [a.quad([x, 0, -.75 if g < 0 else .12], [x, 0, .12 if g < 0 else -.75], [x, 4.1, .12 if g < 0 else -.75], [x, 4.1, -.75 if g < 0 else .12], 'a_stone', c) for g, x in ((-1, -1.75), (1, 3.15))]
    a.gable(-1.85, 3.25, -.95, .32, 4.1, .85, .22, col=ROOF, end=None); a.quad([-.6, .006, .8], [2.0, .006, .8], [2.0, .006, -3], [-.6, .006, -3], 'a_cobble', (.66, .60, .52)); a.box(.45, 3.3, .1, .95, 3.75, .2, 'a_plain', RED, bevel=.05, skip='z')
a.line('gate 10.6 0 .70 270')
with a.at(8.0, 0, -4.3): tree(a, 0, 0, 0, 7.6, 3.5, col=(.50, .64, .23), blobs=9, tr=.42); a.lathe([(1.05, 0), (1.12, .12), (1.05, .42), (.8, .44)], 10, 'a_stone', PALE, 0, 0, 0, smooth=False); a.disc(0, .40, 0, .9, 10, 'a_grass', GREEN)
# south: the great wall of the castle in its own shade
with a.at(z=-9.0):
    c = np.array(STONE) * [.98, .97, .98]; a.archwall(-13, 13, 0, 7.6, 2.4, 1.9, -1.2, 0, 'a_stone', c, n=9, incol=np.array(c) * .8, cx=-2.2); a.voussoirs(-2.2, 1.9, 2.4, -.05, .14, col=PALE, n=9, th=.36); a.quad([-3.5, 0, -.9], [-1, 0, -.9], [-1, 3.2, -.9], [-3.5, 3.2, -.9], 'a_planks', (.40, .27, .18)); a.blockwall(-10, 10, 3.4, 7.3, 0, col=c, n=14, face=False)
    for y in (.8, 1.9): a.box(-3.45, y, -.92, -.95, y + .12, -.84, 'a_plain', IRON, skip='zxX')
    a.box(-13, 0, -.2, -3.6, .55, .22, 'a_stone', c * .85, bevel=.06, skip='zbxX'); a.box(-.8, 0, -.2, 13, .55, .22, 'a_stone', c * .85, bevel=.06, skip='zbxX'); a.box(-13, 7.6, -1.6, 13, 7.9, .35, 'a_plain', PALE, bevel=.06, skip='bxX'); a.merlons(-13, 13, 7.9, -.2, .30, 13, 1.0, col=c)
    for x, h in ((-6.4, RED), (2.2, BLUE)): drape(a, x, .10, 6.6, 3.0, 1.5, h, notch=.4)
    for x in (-7.8, -4.8, .7, 4.0, 6.6): a.box(x - .28, 3.9, -.1, x + .28, 5.3, .05, 'a_plain', PALE, bevel=.03, skip='z'); a.quad([x - .15, 4.05, .055], [x + .15, 4.05, .055], [x + .15, 5.15, .055], [x - .15, 5.15, .055], 'a_plain', (.12, .10, .11))
    for i in range(8): a.box(4.6 + i * .42, 0, 0, 8.4, .24 * (i + 1), 1.3, 'a_plain', a.jit(PALE, .04), bevel=.03, skip='zbX')   # stairs that lead up along the wall
    a.box(7.9, 0, 0, 10.4, 1.93, 1.32, 'a_stone', c, skip='zbX')
a.line('gate -2.2 0 -9.6 0')
# behind the walls: grass, houses, a church, trees
hill = Lump(9, 14, .02, .08)
def land(x, z): r = np.hypot(x, z); return -.02 + step(14, 60, r) * (3.2 + 4.5 * hill(np.stack([x, 0 * x, z], 1))) - 1.2 * step(16, 30, r) * step(6, 0, np.abs(z - .7 - x * .08)) * 0
ground(a, 9.4, 88, land, col=lambda p: mix(np.array(GREEN) * 1.02, np.array([.66, .66, .30]), step(-.4, 1, n1(p * .25))) * (1 + .1 * n2(p * .3))[:, None], n=56, rings=9, shape=boxshape(9.35, 9.35, 9.4), tile=2.6)
a.patch(lambda u, v: np.stack([9.8 + 26 * u, land(9.8 + 26 * u, 0 * u) * step(.3, 1, u) + .03, .7 + (v - .5) * -(3.4 - u) + u * u * 3], 1), 8, 1, 'a_cobble', (.72, .63, .50))
P = [(17.0, 7.4, 236, 6.5, (.90, .82, .66), ROOF), (17.5, -6.6, 292, 6, (.86, .74, .60), (.55, .30, .24)), (25.5, 10.5, 230, 7, (.88, .82, .72), (.62, .36, .24)), (27, -8.5, 285, 6.5, (.90, .80, .58), ROOF)]
for x, z, yaw, w, wc, rc in P:
    with a.at(x, float(land(np.array([x]), np.array([z]))[0]), z, yaw=yaw): house(a, w, 5, 2.5, 2.2, 2.8, base=STONE, wall=wc, wood=a.jit(BEAM, .1), roof=rc, sides='ZX' if z > 0 else 'Zx', fl=FIX, shut=(.34, .44, .50)); a.box(w * .22, 5, -1.6, w * .22 + .8, 8.6, -.9, 'a_stone', STONE, skip='b', fl=FIX)
with a.at(38, 2.0, 7, yaw=262):                       # church
    with a.at(yaw=90): a.gable(0, 9, -3, 3, 5, 3.8, .3, col=(.47, .42, .50), endcol=PALE, fl=FIX)
    a.box(-1.7, -3, -.6, 1.7, 10.5, 2.8, 'a_plaster', PALE, skip='b', fl=FIX); a.box(-1.95, 9.6, -.85, 1.95, 10.0, 3.05, 'a_plain', PALE, fl=FIX); a.lathe([(2.6, 10.5), (1.0, 14), (0, 21)], 4, 'a_roof', (.47, .42, .50), 0, 0, 1.1, smooth=False, phase=45, fl=FIX); a.beam([0, 20.5, 1.1], [0, 22.6, 1.1], .14, 'a_plain', GOLD, fl=FIX); a.beam([-.5, 21.9, 1.1], [.5, 21.9, 1.1], .14, 'a_plain', GOLD, fl=FIX); a.box(-.5, 7.3, 2.8, .5, 8.9, 2.85, 'a_plain', (.16, .14, .18), skip='z', fl=FIX)
for x, z, h, r in ((14.6, -1.8, 5.6, 2.2), (13.2, 13.8, 6.5, 2.8), (3, 17, 7.5, 3.3), (-2.5, 22, 8.5, 3.6), (8.5, 21, 8, 3.5), (22, 1.8 + 3, 5, 1.9), (30, 18, 9, 4), (-24, 14, 9, 4), (16, 30, 9, 4)): tree(a, x, float(land(np.array([x]), np.array([z]))[0]), z, h, r, col=a.jit((.40, .53, .21), .12), blobs=4, fl=FIX)
for x, z in ((8.4, 4.6), (8.5, -1.9), (8.6, 7.7), (-8.4, 8.4), (-6.6, 8.7), (6.7, 8.8)): bush(a, x, 0, z, .5, n=2)
for _ in range(150):
    x, z = a.r.uniform(-9, 9), a.r.uniform(-8.6, 9)
    if green(np.array([x]), np.array([z]))[0] > .5 and not (-6 < -x < 3 and z > 7.4) and x > -8: tuft(a, x, 0, z, a.r.uniform(.14, .30), 4)
# things that stand about
for x, z, yaw in ((5.9, 5.3, 215), (6.6, 2.9, 250)):
    for k in ('post', 'body', 'arms', 'head'): a.prop('prop/dummy_' + k, x, 0, z, yaw, 1, 'break')
a.prop('prop/brazier', -7.6, 0, .2, 0, 1, 'solid'); a.torch(-7.6, 1.0, .2, .8, watt=0)      # written into yard.txt by hand, the light is not baked
a.prop('prop/barrel', -7.0, 0, 5.3, 20, 1, 'break'); a.prop('prop/barrel', -6.9, 0, 6.15, 80, 1, 'break'); a.prop('prop/crate', -6.2, 0, 6.5, 12, 1, 'break'); a.prop('prop/haybale', 4.4, 0, 6.75, 185, 1, 'loose'); a.prop('prop/haybale', -4.6, 0, 7.0, 170, 1, 'loose'); a.prop('prop/flagpole', -5.4, 0, 8.4, 200); a.prop('prop/cart', 6.6, 0, -7.1, 100, 1, 'solid'); a.prop('prop/stool', -6.9, 0, -5.2, 0, 1, 'loose'); a.prop('prop/bench', -6.2, 0, -7.6, 4, 1, 'solid')
a.line('block 8.0 -4.3 1.15 5')
for x0, z0, x1, z1, h in ((-9.3, 9.3, 9.3, 9.3, 5), (-9.3, -9, 9.3, -9, 8), (-9.3, -9, -9.3, 9.3, 5), (9.2, -9, 9.2, -.6 - 2.4, 1.7), (9.2, 1.6, 9.2, 9.3, 1.7)): a.line('wall %g %g %g %g %g' % (x0, z0, x1, z1, h))
a.line('bound box -7.4 -6.4 7.0 6.6')
a.line('fog 30 150 .74 .84 .95'); a.line('grade clear .2'); a.line('air dust .25')
with a.far():
    HZ = (.86, .91, .95); a.dome([(-14, (.62, .68, .60)), (0, HZ), (5, (.78, .88, .97)), (14, (.60, .78, .97)), (32, (.36, .60, .92)), (90, (.18, .40, .80))], SUN, (1, .97, .86), wide=26)
    a.ridge(92, 19, 31, (.66, .72, .80), (.46, .55, .72), HZ, .50, n=44, sundir=SUN, snow=((.98, .98, .98), (.74, .80, .92)), snowline=.62); a.ridge(80, 9, 33, (.55, .66, .44), (.32, .46, .44), HZ, .36, n=44, sundir=SUN)
    for az, el, s in ((12, 20, 8), (48, 27, 6), (85, 17, 7), (130, 25, 8), (185, 20, 7), (230, 27, 7), (300, 19, 7), (338, 29, 6)): a.cloud(az, el, s, (1, .99, .96), (.68, .76, .90), haze=HZ, hz=.10)
a.line('spawn player 0 -3.6 0'); a.line('spawn player -1.5 -4.0 0'); a.line('spawn enemy 0 3.6 180'); a.line('spawn enemy 2.6 4.2 200'); a.line('spawn enemy -2.6 4.2 160'); a.line('spawn enemy 5.0 .6 260'); a.line('spawn enemy -5.2 .6 100')
a.line('view menu 4.6 1.5 -4.8 -2.6 1.9 4.6 50'); a.line('view village -5.6 2.2 -4.4 6.0 1.9 3.2 50'); a.line('view butts -2.8 1.45 1.2 3.4 1.5 8.6 48'); a.line('sound yard')
if __name__ == '__main__': a.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 21500); a.save()
