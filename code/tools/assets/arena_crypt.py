"""The crypt at night: a nave of pointed arches, open graves in the aisles, candles, moonlight through the broken vault. /tmp/bl/v/bin/python tools/assets/arena_crypt.py [budget]"""
from arena_lib import *
a = Arena('crypt', 31, half=8.6)
STONE = (.62, .61, .66); PALE = (.70, .68, .70); DARK = (.44, .43, .50); FLAG = (.60, .59, .63); EARTH = (.52, .41, .33); WAXY = (1, .58, .24)
MOON = norm([.62, .74, .22]); a.sun(MOON, (.52, .72, 1), 9.0, .8); a.sky((.10, .16, .36), (.16, .24, .46), (.05, .06, .10), .9); a.expo = 1.25; a.sat = 1.10; a.sunk = .55; a.peoplek = 1.3; a.low = -9
a.line('title The Crypt')
BX, WX, ZS, ZN = 4.5, 7.7, -7.6, 8.4; Z = [-7.6, -3.0, 1.6, 6.2]                        # pillars at +-BX, walls at +-WX
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
GR = [(5.55, -1.75, 6.65, .45), (-6.65, .95, -5.55, 3.15), (-6.7, -6.0, -5.6, -3.8)]              # open graves
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); g = .98 + .06 * n1(p) + .05 * n2(p) + .03 * n3(p); c = np.array(FLAG) * g[..., None]; c = mix(c, np.array([.36, .34, .36]), .6 * step(3.6, 5.2, np.abs(X) + .4 * n2(p))); c = mix(c, np.array([.40, .46, .36]), .5 * step(.35, 1.1, n1(p * 1.4 + 3)))
    d = np.min([np.maximum(np.maximum(h[0] - X, X - h[2]), np.maximum(h[1] - Z, Z - h[3])) for h in GR], 0); c = mix(c, np.array(EARTH), .92 * step(.65, .1, d + .30 * n2(p) + .12 * n3(p)))
    for i, (x, z, w, l, yaw) in enumerate(((0, -4.6, .95, 1.9, 4), (1.5, 3.9, .9, 1.8, -5), (-1.9, 1.2, .9, 1.8, 3))):    # grave slabs in the floor
        t = math.radians(yaw); u, v = (X - x) * math.cos(t) - (Z - z) * math.sin(t), (X - x) * math.sin(t) + (Z - z) * math.cos(t); e = np.maximum(np.abs(u) - w / 2, np.abs(v) - l / 2); c = mix(c, np.array([.74, .72, .72]) * (1 + .06 * n2(p))[..., None], .8 * step(.01, -.01, e)); c = mix(c, np.array([.20, .19, .23]), .8 * step(.03, .012, np.abs(e)))
        cr = np.maximum(np.minimum(np.abs(u), np.abs(v + .3)) - .035, np.maximum(np.abs(u) - .24, np.abs(v + .1) - .55)); c = mix(c, np.array([.32, .31, .36]), .7 * step(.015, -.01, cr))
    for x, z, s in ((2.6, -1.4, .5), (-1.0, 4.6, .35), (-3.0, -2.6, .4)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.30, .10, .10]), .7 * step(1, .5, q))
    return c
a.floorpaint = floor; floorrect(a, -WX - .1, ZS - .1, WX + .1, ZN + .1, GR, 'a_stone', tile=3.2)
for x0, z0, x1, z1 in GR: pit(a, x0, z0, x1, z1, 1.3, col=EARTH, rim=None)

def rib(pts, w=.16, col=PALE, fl=0): [a.beam(pts[i], pts[i + 1], w, 'a_plain', col, h=w * 1.2, caps=False, up=(0, 1, .01), fl=fl) for i in range(len(pts) - 1)]
YA, AP = 4.85, 7.3                                      # the vault begins, its top
def vault(u): """profile of the nave, u -1..1"""; t = np.abs(u); return YA + (AP - YA) * np.sqrt(np.maximum(0, 1 - t ** 1.75)) * (1 - .10 * (1 - np.abs(2 * t - 1)))
hole = lambda p: np.hypot((p[:, 0] - 2.55) / 1.75, (p[:, 2] + .35) / 2.05) + .20 * n2(p * .8) + .12 * n3(p)
def shell(fn, nu, nv, m, col, keep, tile=2.4, flip=False):
    """a patch with ragged holes, twice as fine near them"""
    u, v = np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1)); p = fn(u.ravel(), v.ravel()).reshape(nv + 1, nu + 1, 3); T = []; U = []
    for j in range(nv):
        for i in range(nu):
            q = [p[j, i], p[j, i + 1], p[j + 1, i + 1], p[j + 1, i]]; w = [[i, j], [i + 1, j], [i + 1, j + 1], [i, j + 1]]
            for t in ((0, 1, 2), (0, 2, 3)) if (i + j) % 2 else ((0, 1, 3), (1, 2, 3)):
                tr = np.array([q[k] for k in t])
                if keep(tr.mean(0)[None])[0]: T.append(tr); U.append([[w[k][0] / nu, w[k][1] / nv] for k in t])
    T = np.array(T); U = np.array(U)
    if flip: T, U = T[:, ::-1], U[:, ::-1]
    return T, U
L = 9.4                                                 # length of the profile
T, U = shell(lambda u, v: np.stack([(u * 2 - 1) * BX, vault(u * 2 - 1), ZS + (ZN - ZS) * v], 1), 12, 20, 'a_bricks', STONE, lambda p: hole(p) > 1)
a.add(T, 'a_bricks', lambda p: np.array(STONE) * (.86 + .10 * n2(p * .6))[:, None], uv=U * [L / 1.8, 16 / 1.8]); a.add(T[:, ::-1] + [0, .30, 0], 'a_plain', DARK, fl=FIX)
E_ = {}
for t in T:                                             # broken edge of the hole: thickness of the vault
    for i in range(3):
        k0, k1 = tuple(np.round(t[i], 3)), tuple(np.round(t[(i + 1) % 3], 3)); E_[(k0, k1)] = 1
for (p, q) in E_:
    if (q, p) not in E_ and abs(p[0]) < BX - .01 and ZS + .1 < p[2] < ZN - .1 and hole(np.array([p]))[0] < 1.8: p, q = np.array(p), np.array(q); a.quad(q, p, p + [0, .3, 0], q + [0, .3, 0], 'a_stone', PALE)
for z in Z + [ZN - .1]:                                    # ribs over the nave
    u = np.linspace(-1, 1, 13); pts = np.stack([u * (BX - .04), vault(u) - .10, 0 * u + z], 1); pts = pts if z not in (1.6, -3.0) else pts
    for i in range(12):
        m = (pts[i] + pts[i + 1])[None] / 2
        if hole(m)[0] > 1.0: a.beam(pts[i], pts[i + 1], .30, 'a_plain', PALE, h=.26, caps=False, up=(0, 0, 1))
for k in range(3):                                      # diagonal ribs
    for g in (-1, 1):
        u = np.linspace(-1, 1, 11); pts = np.stack([u * (BX - .04), vault(u) - .05, (Z[k] + Z[k + 1]) / 2 + g * u * 2.3], 1)
        for i in range(10):
            if hole((pts[i] + pts[i + 1])[None] / 2)[0] > 1.02: a.beam(pts[i], pts[i + 1], .13, 'a_plain', PALE, h=.15, caps=False)

for s, yaw in ((1, 270), (-1, 90)):                      # arcades and aisles; local x runs along the nave
    with a.at(s * BX, 0, 0, yaw=yaw):
        sx = lambda z: z * (1 if yaw == 270 else -1)          # game z to local x
        for k in range(3):
            x0, x1 = sorted((sx(Z[k]), sx(Z[k + 1]))); a.archwall(x0, x1, 2.6, YA + .05, 3.6, 2.6, -.32, .32, 'a_stone', STONE, n=10, point=.12, back=True); a.voussoirs((x0 + x1) / 2, 2.6, 3.6, .28, .40, col=PALE, n=10, th=.26, point=.12)
        x0, x1 = sorted((sx(6.2), sx(ZN))); a.box(x0, 2.6, -.32, x1, YA + .05, .32, 'a_stone', STONE, skip='xX'); a.box(min(sx(ZS), sx(ZN)), YA - .02, -.1, max(sx(ZS), sx(ZN)), YA + .16, .44, 'a_plain', PALE, bevel=.04, skip='zxX')
        for z in Z:
            c = a.jit(PALE, .05); a.lathe([(.66, 0), (.66, .16), (.56, .28), (.50, .34)], 8, 'a_plain', c, sx(z), 0, 0, smooth=False, phase=22.5); a.lathe([(.44, .34), (.42, 2.18)], 10, 'a_stone', STONE, sx(z), 0, 0); a.lathe([(.42, 2.18), (.47, 2.2), (.47, 2.28), (.62, 2.52), (.62, 2.64)], 8, 'a_plain', c, sx(z), 0, 0, smooth=False, phase=22.5)
            a.lathe([(.12, 2.6), (.11, YA)], 6, 'a_plain', c, sx(z), 0, .36)
        # aisle vault: from the arcade over to the wall
        W = WX - BX; f = lambda u, v: np.stack([sx(ZS) + (sx(ZN) - sx(ZS)) * v, 3.95 + .72 * np.sin(np.pi * np.clip(u, 0, 1)) ** .8 + .82 * (1 - u), -.3 - (W - .3) * u], 1); a.patch(f, 5, 14, 'a_bricks', lambda p: np.array(STONE) * .82 * (1 + .1 * n2(p + 4))[:, None], flip=yaw == 90, uv=lambda u, v: np.stack([u * 2.2, v * 9], 1))
        for z in Z[1:3]: u = np.linspace(0, 1, 6); p = np.stack([0 * u + sx(z), 3.95 + .72 * np.sin(np.pi * u) ** .8 + .82 * (1 - u) - .08, -.3 - (W - .3) * u], 1); rib(p, .24)
        # outer wall: lancets in the east, burial niches on both sides
        with a.at(z=-W):
            for k in range(3):
                x0, x1 = sorted((sx(Z[k]), sx(Z[k + 1]))); cx = (x0 + x1) / 2
                if s > 0 and True: a.archwall(x0, x1, 2.0, 4.3, 1.0, 3.1, -.6, 0, 'a_stone', STONE, n=6, point=.6, y00=2.25, incol=PALE); a.voussoirs(cx, 3.1, 1.0, -.02, .10, col=PALE, n=6, th=.18, point=.6); [a.box(cx + q * .17 - .02, 2.25, -.4, cx + q * .17 + .02, 3.75, -.36, 'a_plain', IRON, skip='bt', fl=FIX) for q in (-1, 1)]; a.box(cx - .5, 2.95, -.4, cx + .5, 2.99, -.36, 'a_plain', IRON, skip='xX', fl=FIX); a.box(cx - .62, 2.12, -.5, cx + .62, 2.26, .14, 'a_plain', PALE, bevel=.03, skip='z')
                else: a.quad([x0, 2.0, 0], [x1, 2.0, 0], [x1, 4.3, 0], [x0, 4.3, 0], 'a_stone', STONE); a.blockwall(x0 + .3, x1 - .3, 2.1, 3.6, 0, col=STONE, n=4, face=False)
                xs = (cx - 1.12, cx + 1.12); last = x0                # two niches side by side
                for i, c in enumerate(xs):
                    e = x1 if i else cx; a.archwall(last, e, 0, 2.0, 1.75, .95, -.75, 0, 'a_stone', np.array(STONE) * .95, n=7, y00=.55, cx=c, incol=DARK); a.quad([c - .9, .5, -.75], [c + .9, .5, -.75], [c + .9, 2.0, -.75], [c - .9, 2.0, -.75], 'a_bricks', np.array(DARK) * .8); a.voussoirs(c, .95, 1.75, -.02, .06, col=PALE, n=7, th=.15); a.box(c - .98, .43, -.7, c + .98, .56, .12, 'a_plain', PALE, bevel=.03, skip='z'); last = e; w = a.r.random(); far = (s < 0 and k == 2)
                    if (k + i) % 3 == 0:                     # a coffin
                        a.box(c - .78, .56, -.62, c + .78, .92, -.16, 'a_planks', (.42, .29, .21), bevel=.05, skip='b'); a.box(c - .84, .92, -.68, c + .84, 1.0, -.10, 'a_planks', (.46, .32, .23), bevel=.03, skip='b')
                    elif (k + i) % 3 == 1:                   # skulls in a row
                        for q in range(5): skull(a, c - .56 + q * .28, .56, -.32 + a.r.uniform(-.06, .06), .115, a.r.uniform(-25, 25))
                        for q in range(3): skull(a, c - .42 + q * .30 + a.r.uniform(-.03, .03), .74, -.36, .11, a.r.uniform(-30, 30))
                    else: candles(a, c, .56, -.28, n=6, r=.42, h=.26, watt=11, halo=.55, torch=.30 if (k + i) % 2 else None)
            x0, x1 = sorted((sx(6.2), sx(ZN))); a.quad([x0, 0, 0], [x1, 0, 0], [x1, 4.3, 0], [x0, 4.3, 0], 'a_stone', STONE)
            for z in Z: a.box(sx(z) - .30, 0, -.05, sx(z) + .30, 3.75, .26, 'a_stone', a.jit(PALE, .04), bevel=.06, skip='zb')

# north end: steps, the king's tomb, a tall window
with a.at(z=ZN, yaw=180):
    a.archwall(-BX - .2, BX + .2, 0, 7.6, 3.0, 3.6, -.9, 0, 'a_stone', STONE, n=12, point=.45, y00=2.0, incol=PALE); a.voussoirs(0, 3.6, 3.0, -.05, .16, col=PALE, n=12, th=.30, point=.45); a.box(-1.75, 1.84, -.8, 1.75, 2.02, .2, 'a_plain', PALE, bevel=.04, skip='z')
    for x in (-.75, 0, .75): a.box(x - .06, 2.0, -.5, x + .06, 5.2 if x == 0 else 4.4, -.36, 'a_plain', PALE, skip='b', fl=FIX)
    for c in (-1.12, -.375, .375, 1.12): t = np.linspace(math.pi, 0, 7); rib(np.stack([c + .36 * np.cos(t), 4.2 + .52 * np.sin(t), 0 * t - .43], 1), .09, fl=FIX)
    t = np.linspace(0, 2 * math.pi, 13); rib(np.stack([.42 * np.cos(t), 5.1 + .42 * np.sin(t), 0 * t - .43], 1), .09, fl=FIX)
    for g in (-1, 1): a.archwall(min(g * BX, g * WX), max(g * BX, g * WX), 0, 4.8, 1.7, 1.9, -1.4, 0, 'a_stone', STONE, n=8, point=.3, incol=DARK); a.voussoirs(g * (BX + WX) / 2, 1.9, 1.7, -.02, .14, col=PALE, n=8, th=.24, point=.3); a.quad([g * 6.1 - 1, 0, -1.4], [g * 6.1 + 1, 0, -1.4], [g * 6.1 + 1, 3.6, -1.4], [g * 6.1 - 1, 3.6, -1.4], 'a_plain', (.05, .05, .08)); a.quad([g * 6.1 - .85, .004, 0], [g * 6.1 + .85, .004, 0], [g * 6.1 + .85, .004, -1.4], [g * 6.1 - .85, .004, -1.4], 'a_stone', DARK); a.box(g * 6.1 - 1.7, 3.5, -1.5, g * 6.1 + 1.7, 3.7, -.05, 'a_plain', DARK, skip='bZ')
    for i in range(3): a.box(-3.6 + i * .32, i * .18, -.1, 3.6 - i * .32, (i + 1) * .18, 2.4 - i * .36, 'a_plain', a.jit(PALE, .04), bevel=.03, skip='bz')
    y = .54; a.box(-1.25, y, .30, 1.25, y + .14, 1.35, 'a_plain', PALE, bevel=.04, skip='b'); a.box(-1.12, y + .14, .40, 1.12, y + .74, 1.25, 'a_stone', (.74, .72, .74), bevel=.04, skip='b', tile=1.6); a.box(-1.25, y + .74, .28, 1.25, y + .90, 1.37, 'a_plain', PALE, bevel=.05, skip='b')
    for x in (-.75, 0, .75): a.add([[[x - .2, y + .28, 1.262], [x + .2, y + .28, 1.262], [x + .2, y + .58, 1.262]], [[x - .2, y + .28, 1.262], [x + .2, y + .58, 1.262], [x, y + .68, 1.262]], [[x - .2, y + .28, 1.262], [x, y + .68, 1.262], [x - .2, y + .58, 1.262]]], 'a_plain', (.34, .32, .38))
    yk = y + .90; kn = (.80, .79, .82)                        # the stone king on the lid
    a.lathe([(0, 0), (.17, .04), (.20, .30), (.24, .75), (.20, .95), (0, 1.0)], 7, 'a_plain', kn, 0, 0, 0) if False else None
    a.rock(-.35, yk + .10, .82, .62, .17, .24, 'a_plain', kn, rough=.06, smooth=True, yaw=0); a.rock(.38, yk + .08, .82, .62, .12, .17, 'a_plain', kn, rough=.05, smooth=True, yaw=0); a.rock(-1.02, yk + .12, .82, .14, .14, .13, 'a_plain', kn, rough=.04, smooth=True, yaw=0); a.beam([-.62, yk + .29, .82], [.72, yk + .22, .82], .06, 'a_plain', (.86, .84, .86)); a.beam([-.36, yk + .29, .66], [-.36, yk + .29, .98], .06, 'a_plain', (.86, .84, .86)); a.box(-1.2, yk, .62, -.86, yk + .08, 1.02, 'a_plain', (.72, .70, .72), bevel=.03, skip='b')
    for x, n, t in ((-1.7, 7, .42), (1.7, 7, .42), (-2.5, 5, None), (2.5, 5, None)): candles(a, x, .54, 1.25, n=n, r=.32, h=.34, watt=22, halo=.8, torch=t)
    still(a, 'statue_knight', -3.35, 0, .62, 8, 1.12); still(a, 'statue_knight', 3.35, 0, .62, -8, 1.12)
# south end: a wall with a barred gate, stairs go up behind it
with a.at(z=ZS):
    a.archwall(-WX, WX, 0, 7.6, 2.5, 1.8, -.8, 0, 'a_stone', STONE, n=9, point=.2, incol=DARK); a.voussoirs(0, 1.8, 2.5, -.04, .16, col=PALE, n=9, th=.32, point=.2)
    for i in range(7): a.box(-1.3, i * .2, -1.0 - (i + 1) * .32, 1.3, (i + 1) * .2, -1.0 - i * .32, 'a_plain', a.jit(DARK, .05), skip='zbxX')
    for g in (-1, 1): a.quad(*([[g * 1.27, 0, -.6], [g * 1.27, 0, -4], [g * 1.27, 4, -4], [g * 1.27, 4, -.6]][::-g]), 'a_stone', DARK)
    a.quad([-1.3, 0, -3.4], [1.3, 0, -3.4], [1.3, 4, -3.4], [-1.3, 4, -3.4], 'a_plain', (.08, .09, .14)); a.lamp(0, 2.4, ZS - 2.2, WAXY, 14); a.torch(-1.85, 1.75, ZS + .22, .8, watt=14, out=(0, 0, 1)); a.torch(1.85, 1.75, ZS + .22, .8, watt=14, out=(0, 0, 1))
    for x in (-1.85, 1.85): a.cyl(x, 1.52, .22, .05, .10, .20, 7, 'a_plain', IRON); a.box(x - .04, 1.42, 0, x + .04, 1.52, .26, 'a_plain', IRON)
    for x in (-3.4, 3.4): drape(a, x, .04, 3.7, 1.5, 1.1, (.30, .12, .16), mark=(.55, .48, .36), notch=.3)
# heaps of earth and stones by the graves, rubble under the hole
heap = lambda x, z, r, h, c=EARTH: a.lathe([(r, -.02), (r * .72, h * .55), (r * .35, h * .92), (0, h)], 9, 'a_dirt', lambda p, c=c: np.array(c) * (1 + .12 * n2(p * 2))[:, None], x, 0, z)
heap(4.95 + .05, -.6 + .9, .52, .34); heap(-4.95, 2.6, .55, .34); heap(-7.05, -3.2, .5, .40)
for _ in range(22): t = a.r.normal(size=2); x, z = 3.6 + t[0] * .75, 1.9 + t[1] * .55; k = a.r.uniform(.05, .17); a.rock(x, k * .3, z, k * 1.3, k, k, 'a_plain' if k < .1 else 'a_stone', a.jit(STONE, .12), sub=0, rough=.2, fl=NOCAST if k < .08 else 0)
for x, z, sx_, sy, sz, y in ((3.9, 2.35, .46, .26, .34, .1), (3.1, 1.75, .30, .19, .24, .08), (4.35, 1.55, .34, .30, .26, .08)): a.rock(x, y, z, sx_, sy, sz, 'a_stone', PALE, sub=1, rough=.22)
for x0, z0, x1, z1 in GR: a.line('hazard pit %.2f %.2f %.2f %.2f 0' % ((x0 + x1) / 2, (z0 + z1) / 2, x1 - x0, z1 - z0))
a.prop('prop/gravestone1', 6.1, 0, -2.15, 0, 1, 'solid'); a.prop('prop/gravestone2', -6.1, 0, .55, 0, 1, 'solid'); a.prop('prop/gravestone3', -6.15, 0, -6.45, 6, 1, 'solid'); a.prop('prop/coffin', 6.35, 0, 3.7, 82, 1, 'solid'); a.prop('prop/coffin', -6.5, 0, 5.0, 100, 1, 'solid')
candles(a, 5.3, 0, -2.3, n=5, r=.22, h=.2, watt=9, halo=.45, torch=.28); candles(a, -5.0, 0, .3, n=5, r=.2, h=.2, watt=9, halo=.45, torch=.28); candles(a, 3.55, 0, 5.6, n=6, r=.26, h=.24, watt=10, halo=.5); candles(a, -3.6, 0, -3.7, n=5, r=.22, h=.2, watt=9, halo=.45)
cobweb(a, [-WX + .28, 3.6, -3.0 + .35], [.0, 0, .9], [0, -.9, 0]); cobweb(a, [BX, 4.1, 1.6 + .5], [0, 0, .7], [0, -.8, 0])
# cold light that has bounced about, so that the dark is blue and not black
for x, y, z, w in ((0, 3.4, 4.2, 26), (0, 3.4, -4.6, 26), (6.1, 2.8, 4, 9), (-6.1, 2.8, -1, 16), (6.1, 2.8, -5, 9), (-6.1, 2.8, 4.6, 12)): a.lamp(x, y, z, (.30, .54, 1), w, .9)
for x, z, w in ((2.35, .5, .55), (3.1, -.3, .5), (2.0, -1.0, .5), (3.0, .9, .3), (2.7, -1.5, .35)): a.shaft([x, vault(np.array([x / BX]))[0] - .1, z], -MOON, 7.6, w * .8, w * 1.5, np.array([.11, .17, .29]) * a.r.uniform(.7, 1.15), cross=False)
for k in range(3): z = (Z[k] + Z[k + 1]) / 2; a.shaft([WX - .1, 3.2, z], -MOON, 4.4, .42, .75, np.array([.14, .21, .34]))
a.area([0, 3.9, ZN + .6], [0, -.35, -1], 2.6, 3.0, (.42, .62, 1), 170, 140)
for x in (-1.12, 0, 1.12): a.shaft([x, 4.2, ZN - .3], [0, -.42, -1], 6.2, .34, .8, np.array([.07, .11, .19]))
for x, z, s in ((0, -2, 3), (-5.9, 2, 2.2), (6, -1, 2.2), (2, 4.5, 2.6), (-3, 5, 2.4), (-2, -5.5, 2.6)): a.puff([x, .10, z], [s, 0, 0], [0, 0, -s], np.array([.05, .075, .125]), 'a_mist')
with a.far():
    HZ = (.22, .34, .58); FM = norm([.16, .30, 1]); a.dome([(-14, (.08, .12, .24)), (0, HZ), (8, (.20, .30, .56)), (24, (.12, .19, .44)), (90, (.05, .08, .24))], FM, (.58, .74, .98), wide=20, disc=(.96, .98, 1), dsize=4.2)
    a.stars(70); a.ridge(88, 13, 71, (.22, .30, .50), (.12, .17, .34), HZ, .35, n=40, sundir=FM)
    for az, el, s in ((-22, 26, 6), (28, 12, 5)): a.cloud(az, el, s, (.46, .58, .84), (.16, .22, .44), sundir=FM)
    for az, h in ((-7, 15), (9, 12), (19, 17), (-20, 16)): q = pol(az, 60, -4); tree(a, q[0], q[1], q[2], h, h * .5, trunk=(.06, .08, .17), dead=True, fl=RAW | SKY)
a.line('fog 7 46 .13 .19 .36'); a.line('grade night .5'); a.line('air dust .5'); a.line('block 3.9 2.3 .55 .5'); a.line('block 5.0 .3 .45 .4'); a.line('block -4.95 2.6 .45 .4'); a.line('bound box -7.1 -7.1 7.1 5.7')
for x in (-BX, BX):
    for z in Z: a.line('block %.2f %.2f .58 3' % (x, z))
for w in ((-WX, ZS, WX, ZS, 4), (-WX, ZN, WX, ZN, 4), (-WX, ZS, -WX, ZN, 4), (WX, ZS, WX, ZN, 4)): a.line('wall %g %g %g %g %g' % w)
a.line('gate 0 0 -9.2 0'); a.line('gate 6.1 0 9.4 180'); a.line('gate -6.1 0 9.4 180'); a.prop('prop/portcullis', 0, 0, ZS - .45, 0, 1, 'solid')
a.line('spawn player 0 -4.4 0'); a.line('spawn player -1.6 -4.8 0'); a.line('spawn enemy 0 3.4 180'); a.line('spawn enemy 2.6 3.6 200'); a.line('spawn enemy -2.6 3.6 160'); a.line('spawn enemy 5.3 4.6 215'); a.line('spawn enemy -5.3 4.0 145')
a.line('view menu -2.6 1.5 -5.4 1.4 2.0 4.2 52'); a.line('view tomb 2.3 1.1 2.6 -.8 1.7 8.0 50'); a.line('view aisle -6.2 1.7 -2.2 3.6 1.7 3.4 54'); a.line('sound crypt')
if __name__ == '__main__': a.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 22500, near=9); a.save()
