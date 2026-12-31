"""The King's hall: red carpet, columns, tall coloured windows that throw their light across the floor, chandeliers, the throne. /tmp/bl/v/bin/python tools/assets/arena_throne.py [budget]"""
from arena_lib import *
a = Arena('throne', 71, half=8.9)
STONE = (.72, .64, .56); PALE = (.84, .77, .67); DARK = (.44, .38, .38); FLOORC = (.74, .67, .58); CARPET = (.66, .10, .11); WOODD = (.40, .26, .18); GOLD = (.95, .70, .26)
SUN = norm([.84, .60, .16]); a.sun(SUN, (1, .84, .60), 7.5, .9); a.sky((.42, .56, .95), (.70, .74, .90), (.40, .38, .40), .8); a.expo = 1.25; a.sat = 1.06; a.sunk = .7; a.peoplek = 1.1; a.low = -9
a.line('title The King\'s Hall')
CX, WX, ZS, ZN = 4.75, 7.9, -7.8, 8.6; Z = [-6.0, -1.9, 2.2, 6.3]                        # columns, walls
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
GLASS = [(.92, .16, .12), (.12, .34, .92), (1.0, .72, .14), (.14, .66, .30), (.62, .18, .74), (.98, .92, .80)]
WY0, WY1, WW = 2.3, 5.0, 1.9                            # windows: sill, beginning of the arch, width
wtop = WY1 + WW / 2 * 1.35
def pane(u, y):
    """colour of the glass at u -1..1, height y; lead is dark"""
    U, V = u * WW / 2, y; e = np.abs(U); r = np.hypot(U, V - 4.62); th = np.arctan2(U, V - 4.62); B = WW / 2 - .16
    a_, b_ = U / .42 + V / .62, U / .42 - V / .62; ia, ib = np.floor(a_), np.floor(b_); k = np.array([5, 2, 5, 1, 5, 0])[((ia * 2 + ib * 3).astype(int)) % 6]; d = np.minimum(np.minimum(a_ - ia, 1 + ia - a_), np.minimum(b_ - ib, 1 + ib - b_)); lead = d < .055     # diamonds
    pet = np.abs(((th / (np.pi / 4)) % 1) - .5) * 2; ros = r < .74; k = np.where(ros, np.where(r < .20, 2, np.where(r < .20 + .36 * (1 - pet ** 2), 0, 1)), k); lead = np.where(ros, (np.abs(r - .20) < .022) | (np.abs(r - .20 - .36 * (1 - pet ** 2)) < .026) & (r > .2) | (r > .70), lead)
    m = np.hypot(U, V - 3.05); q = np.abs(U) / .34 + np.abs(V - 3.05) / .50; k = np.where(q < 1, np.where(q < .5, 2, 4), k); lead = np.where(q < 1.1, (np.abs(q - 1) < .10) | (np.abs(q - .5) < .08), lead)
    bd = (e > B) | (V < WY0 + .16); s = np.floor(np.where(e > B, V, U + 9) / .32); k = np.where(bd, np.where(s % 2 == 0, 1, 3), k); lead = np.where(bd, np.abs((np.where(e > B, V, U + 9) / .32) % 1 - .5) > .45, lead | (np.abs(e - B) < .022) | (np.abs(V - WY0 - .16) < .022)); return np.where(lead[..., None], .05, np.array(GLASS)[k])
gy, gx = np.meshgrid((np.arange(512) + .5) / 512, (np.arange(256) + .5) / 256, indexing='ij'); g_ = pane(gx * 2 - 1, wtop + (WY0 - wtop) * gy); g_ = np.clip(mix(g_, np.array([1, .92, .74]), np.where(g_.max(-1) > .1, .14, 0)) * (1 + .05 * Lump(3, 9, 2, 8)(np.stack([gx, gy * 2, 0 * gx], -1)))[..., None], 0, 1).reshape(256, 2, 128, 2, 3).mean((1, 3)); texture('tex/a_glass', g_, wrap=False)
WZ = [(Z[i] + Z[i + 1]) / 2 for i in range(3)]          # middles of the windows, east wall
def glasslight(P):
    """what the sun brings through the windows to the points P: a colour, or nan"""
    X = P[..., 0]; t = (WX + .25 - X) / SUN[0]; y = P[..., 1] + t * SUN[1]; z = P[..., 2] + t * SUN[2]; o = np.full(X.shape + (3,), np.nan)
    for w in WZ:
        u = (z - w) / (WW / 2); top = np.where(np.abs(u) < 1.15, WY1 + WW / 2 * 1.35 * np.sqrt(np.maximum(0, 1 - np.minimum(np.abs(u), 1) ** 2)) + .2, 0); m = (np.abs(u) < 1.15) & (y > WY0 - .2) & (y < top) & (t > 0); o = np.where(m[..., None], lin(np.maximum(pane(np.clip(u, -.99, .99), y), .22)) * 1.9, o)
    return o
a.tint = glasslight
def floor(X, Z_):
    p = np.stack([X, 0 * X, Z_], -1); g = 1.0 + .03 * n1(p) + .02 * n2(p) + .012 * n3(p); q = .5 * 1.2; i, j = np.floor(X / 1.2), np.floor(Z_ / 1.2); ck = ((i + j) % 2) == 0; c = np.where(ck[..., None], np.array([.80, .73, .64]), np.array([.50, .43, .42])) * g[..., None]; fx, fz = X / 1.2 - i, Z_ / 1.2 - j; e = np.minimum(np.minimum(fx, 1 - fx), np.minimum(fz, 1 - fz)) * 1.2; c = mix(c, np.array([.34, .29, .29]), .6 * step(.035, .012, e))
    c = mix(c, np.array([.60, .52, .48]), .8 * step(5.35, 5.45, np.abs(X)))
    b = np.abs(X); w = 1.45; on = step(w + .02, w - .02, b) * step(ZS + .2, ZS + .24, Z_); k = np.array(CARPET) * (1 + .06 * n2(p * 2) + .04 * n3(p * 2))[..., None]; k = mix(k, np.array(GOLD) * .92, .9 * step(.05, .03, np.abs(b - 1.22))); k = mix(k, np.array([.42, .05, .08]), .8 * step(1.27, 1.29, b)); v = (Z_ / 1.5) % 1 - .5; dm = np.abs(b * 1.0) / .34 + np.abs(v * 1.5) / .5; k = mix(k, np.array(GOLD) * .88, .8 * (np.abs(dm - 1) < .11)); k = mix(k, np.array([.86, .60, .22]), .8 * (dm < .30)); dm2 = np.abs(b - 1.22 + .28) / .10 + np.abs(((Z_ / .75) % 1 - .5) * .75) / .14; k = mix(k, np.array(GOLD) * .85, .7 * (dm2 < 1)); c = mix(c, k, on)
    for x, z, s in ((2.9, -2.6, .45), (-1.9, 1.4, .3)): q = np.hypot(X - x, (Z_ - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.36, .06, .07]), .75 * step(1, .5, q))
    return c
a.floorpaint = floor; floorrect(a, -WX - .1, ZS - .1, WX + .1, ZN + .1, (), 'a_marble', tile=2.4)

# columns, arcade, wooden roof
YA, YR = 4.9, 6.6
def column(x, z, cloth=None):
    a.lathe([(.62, 0), (.62, .18), (.54, .24), (.56, .34), (.46, .46)], 8, 'a_plain', a.jit(PALE, .03), x, 0, z, smooth=False, phase=22.5)
    for k in range(4): p = pol(45 + 90 * k, .19); a.lathe([(.235, .44), (.225, 4.1)], 7, 'a_plain', lambda q: np.array(STONE) * (1.02 + .06 * n2(q * [2, .6, 2]))[:, None], x + p[0], 0, z + p[2], a0=45 + 90 * k - 100, a1=45 + 90 * k + 100)
    a.lathe([(.44, 4.05), (.47, 4.12), (.44, 4.2)], 10, 'a_plain', GOLD, x, 0, z); a.lathe([(.42, 4.18), (.50, 4.5), (.68, 4.72), (.68, 4.9)], 8, 'a_plain', PALE, x, 0, z, smooth=False, phase=22.5); a.lathe([(.44, 1.35), (.455, 1.40), (.44, 1.45)], 10, 'a_plain', GOLD, x, 0, z)
for s, yaw in ((1, 270), (-1, 90)):
    for z in Z: column(s * CX, z)
    with a.at(s * CX, 0, 0, yaw=yaw):
        sx = lambda z: z * (1 if yaw == 270 else -1); ends = [ZS] + Z + [ZN]
        for k in range(3):
            x0, x1 = sorted((sx(Z[k]), sx(Z[k + 1]))); a.archwall(x0, x1, YA, 7.0, 3.1, YA, -.34, .34, 'a_plaster', STONE, n=10, back=True, incol=PALE); a.voussoirs((x0 + x1) / 2, YA, 3.1, .30, .42, col=PALE, n=11, th=.24); a.box((x0 + x1) / 2 - .16, YA + 1.5, .3, (x0 + x1) / 2 + .16, YA + 1.95, .50, 'a_plain', GOLD, bevel=.04, skip='z')
        for z0, z1 in ((ZS, Z[0]), (Z[3], ZN)): x0, x1 = sorted((sx(z0), sx(z1))); a.box(x0, YA, -.34, x1, 7.0, .34, 'a_plaster', STONE, skip='xX')
        a.box(min(sx(ZS), sx(ZN)), 6.98, -.3, max(sx(ZS), sx(ZN)), 7.2, .5, 'a_plain', PALE, bevel=.05, skip='zxX')
        for z in Z: a.lathe([(.05, 4.9 - .3), (.16, 5.15), (.11, 5.25), (.11, 7.0)], 6, 'a_plain', PALE, sx(z), 0, .38)
        a.quad(*[[x_, y_, z_] for x_, y_, z_ in ((sx(ZN), 7.0, -.3), (sx(ZS), 7.0, -.3), (sx(ZS), 6.7, -(WX - CX)), (sx(ZN), 6.7, -(WX - CX)))][::(1 if yaw == 270 else -1)], 'a_planks', (.46, .32, .24))
        for z in Z: a.beam([sx(z), 6.86, -.3], [sx(z), 6.56, -(WX - CX)], .22, 'a_planks', WOODD, caps=False)
for g in (-1, 1): q = [[g * CX, 7.2, ZS], [g * CX, 7.2, ZN], [0, 10.2, ZN], [0, 10.2, ZS]]; a.quad(*(q if g > 0 else q[::-1]), 'a_planks', (.50, .34, .24), uv=np.array([[0, 0], [0, 10], [3.4, 10], [0, 0], [3.4, 10], [3.4, 0]]).reshape(2, 3, 2) if g > 0 else np.array([[3.4, 0], [3.4, 10], [0, 10], [3.4, 0], [0, 10], [0, 0]]).reshape(2, 3, 2))
for z in Z + [ZS + .15]:                                # trusses with painted shields
    a.beam([-CX, 7.35, z], [CX, 7.35, z], .30, 'a_planks', WOODD, h=.36, caps=False); [a.beam([g * CX, 7.3, z], [0, 10.05, z], .26, 'a_planks', WOODD, caps=False) for g in (-1, 1)]; a.beam([0, 7.4, z], [0, 10.0, z], .24, 'a_planks', WOODD, caps=False); [a.beam([g * CX, 5.8, z], [g * (CX - 1.25), 7.22, z], .20, 'a_planks', WOODD, caps=False) for g in (-1, 1)]; [a.box(g * 1.9 - .12, 7.12, z - .19, g * 1.9 + .12, 7.58, z + .19, 'a_plain', GOLD, skip='') for g in (-1, 1)]

# aisle walls: coloured windows in the east (left), hangings and suits of armour in the west
def glasspane(x, z):
    n = 12; us = np.linspace(-1, 1, n + 1); h = lambda u: WY1 + WW / 2 * 1.35 * math.sqrt(max(0, 1 - u * u)); v = lambda y: (y - WY0) / (wtop - WY0); T, U = [], []
    for i in range(n): u0, u1 = us[i], us[i + 1]; q = [(u0, WY0), (u1, WY0), (u1, h(u1)), (u0, h(u0))]; p = [[x + u * WW / 2, y, z] for u, y in q]; t = [[u * .5 + .5, v(y)] for u, y in q]; T += [[p[0], p[1], p[2]], [p[0], p[2], p[3]]]; U += [[t[0], t[1], t[2]], [t[0], t[2], t[3]]]
    a.add(np.array(T), 'a_glass', (1, 1, 1), uv=np.array(U), fl=RAW | FIX | NOCAST)
for s, yaw in ((1, 270), (-1, 90)):
    with a.at(s * WX, 0, 0, yaw=yaw):
        sx = lambda z: z * (1 if yaw == 270 else -1)
        for k in range(3):
            x0, x1 = sorted((sx(Z[k]), sx(Z[k + 1]))); cx = (x0 + x1) / 2
            if s > 0:
                a.archwall(x0, x1, 1.6, 6.75, WW, WY1, -.5, 0, 'a_plaster', STONE, n=10, point=.35, y00=WY0, incol=PALE); a.voussoirs(cx, WY1, WW, -.04, .12, col=PALE, n=10, th=.22, point=.35); glasspane(cx, -.30); a.box(cx - 1.15, WY0 - .16, -.4, cx + 1.15, WY0 + .02, .16, 'a_plain', PALE, bevel=.04, skip='z')
                for i in range(3): a.shaft([cx + (i - 1) * .55, 4.6, -.1], np.linalg.inv(a.M[-1]) @ -SUN, 8.2, .36, .60, np.array([(.20, .06, .05), (.20, .16, .07), (.05, .08, .20)][i]) * .75, cross=False)
            else:
                a.quad([x0, 1.6, 0], [x1, 1.6, 0], [x1, 6.75, 0], [x0, 6.75, 0], 'a_plaster', STONE); w = 2.5; col = [BLUE, RED, BLUE][k]; drape(a, cx, .02, 5.7, 1.9, 1.7, col, notch=.45, wave=.10); [drape(a, cx + g * 1.32, .02, 5.4, 2.7, .62, [RED, BLUE, RED][k], sign=False, notch=.25) for g in (-1, 1)]
            # panelling below
            a.quad([x0, 0, .05], [x1, 0, .05], [x1, 1.5, .05], [x0, 1.5, .05], 'a_planks', (.50, .33, .22)); a.box(x0, 1.46, 0, x1, 1.62, .16, 'a_plain', WOODD, bevel=.03, skip='zxX'); a.box(x0, 0, 0, x1, .22, .14, 'a_plain', WOODD, bevel=.03, skip='zxXb')
        for z0, z1 in ((ZS, Z[0]), (Z[3], ZN)): x0, x1 = sorted((sx(z0), sx(z1))); a.quad([x0, 0, 0], [x1, 0, 0], [x1, 6.75, 0], [x0, 6.75, 0], 'a_plaster', STONE)
        for z in Z:
            a.box(sx(z) - .28, 0, -.05, sx(z) + .28, 6.7, .26, 'a_plain', PALE, bevel=.05, skip='zb'); p = [sx(z), 2.55, .48]; a.box(p[0] - .05, 2.2, .2, p[0] + .05, 2.3, .52, 'a_plain', IRON); a.cyl(p[0], 2.28, .48, .06, .12, .22, 7, 'a_plain', IRON); q = a.O[-1] + a.M[-1] @ np.array(p); a.torch(*q, .9, watt=13, out=a.M[-1] @ [0, 0, 1])
# north: steps, throne, a round window behind it, hangings
with a.at(z=ZN, yaw=180):
    H1 = 10.4; a.archwall(-CX - .4, CX + .4, 0, H1, 3.4, 5.9, -.5, 0, 'a_plaster', STONE, n=14, y00=3.9, incol=PALE)
    c0 = 5.9; R = 1.7
    T, C = [], []                                       # the great window: a sun of glass
    for ring, (r0, r1, n) in enumerate(((0, .42, 12), (.42, .92, 12), (.92, 1.34, 24), (1.34, 1.72, 24))):
        for i in range(n):
            t0, t1 = i * 2 * math.pi / n, (i + 1) * 2 * math.pi / n; g = .012; q = lambda r, t: [math.sin(t) * r, c0 + math.cos(t) * r, -.32]; col = [(1, .80, .30), GLASS[0] if i % 2 else GLASS[2], GLASS[1] if (i // 2) % 2 else (.40, .66, .98), GLASS[0] if i % 4 < 2 else GLASS[4]][ring]; f = [q(r0 + .03 * (ring > 0), t0 + g), q(r1, t0 + g), q(r1, t1 - g), q(r0 + .03 * (ring > 0), t1 - g)]
            if q(r1, (t0 + t1) / 2)[1] > 3.9: T += [[f[0], f[2], f[1]], [f[0], f[3], f[2]]]; C += [col, col]
    T = np.array(T); a.add(T, 'a_glow', np.repeat(np.clip(mix(np.array(C), (1, .92, .74), .16), 0, 1)[:, None], 3, 1), fl=RAW | FIX | NOCAST); a.quad([-2.4, 3.4, -.40], [2.4, 3.4, -.40], [2.4, 8.4, -.40], [-2.4, 8.4, -.40], 'a_plain', (.16, .12, .11), fl=NOCAST)
    a.voussoirs(0, 5.9, 3.4, -.04, .18, col=PALE, n=15, th=.34); a.box(-2.1, 3.7, -.4, 2.1, 3.92, .22, 'a_plain', PALE, bevel=.05, skip='z')
    for g in (-1, 1): a.archwall(min(g * (CX + .4), g * WX), max(g * (CX + .4), g * WX), 0, 6.8, 1.5, 1.9, -.7, 0, 'a_plaster', STONE, n=8, incol=DARK); a.voussoirs(g * 6.53, 1.9, 1.5, -.04, .12, col=PALE, n=8, th=.22); a.quad([g * 6.53 - .8, 0, -.65], [g * 6.53 + .8, 0, -.65], [g * 6.53 + .8, 2.8, -.65], [g * 6.53 - .8, 2.8, -.65], 'a_planks', (.36, .23, .16)); a.line('gate %.2f 0 %.2f 180' % (-g * 6.53, ZN + .4)); drape(a, g * 2.85, .04, 6.6, 2.3, 1.25, RED, notch=.4, wave=.08); drape(a, g * 4.15, .04, 6.2, 2.7, .7, BLUE, notch=.3, sign=False)
    for i in range(3): a.box(-3.5 + i * .40, i * .20, -.1, 3.5 - i * .40, (i + 1) * .20, 3.0 - i * .45, 'a_plain', a.jit(PALE, .03), bevel=.03, skip='bz'); a.box(-1.4, (i + 1) * .20 - .01, -.1, 1.4, (i + 1) * .20 + .025, 3.03 - i * .45, 'a_plain', CARPET, skip='bz'); a.quad([-1.4, i * .2, 3.035 - i * .45], [1.4, i * .2, 3.035 - i * .45], [1.4, (i + 1) * .2 + .02, 3.035 - i * .45], [-1.4, (i + 1) * .2 + .02, 3.035 - i * .45], 'a_plain', np.array(CARPET) * .85)
    still(a, 'throne', 0, .62, .95, 0, 1.12, tint=(.70, .10, .10))
    # canopy
    for g in (-1, 1): a.lathe([(.10, .6), (.07, .75), (.06, 3.4)], 7, 'a_plain', GOLD, g * 1.35, 0, 1.75); a.lathe([(0, 0), (.11, .08), (.05, .2), (0, .3)], 7, 'a_plain', GOLD, g * 1.35, 3.4, 1.75)
    a.box(-1.5, 3.3, 0, 1.5, 3.42, 1.85, 'a_plain', GOLD, bevel=.03, skip='z'); n = 9
    for i in range(n): x0, x1 = -1.5 + 3.0 * i / n, -1.5 + 3.0 * (i + 1) / n; a.patch(lambda u, v, x0=x0, x1=x1: np.stack([x0 + (x1 - x0) * u, 3.32 - .42 * v * (1 - .45 * np.abs(u * 2 - 1)), 0 * u + 1.86 + .02 * v], 1), 2, 1, 'a_cloth', RED if i % 2 else (.80, .16, .14), flip=True)
    for g in (-1, 1): a.patch(lambda u, v, g=g: np.stack([g * (1.42 - .30 * np.sin(v * np.pi) * u - .10 * np.sin(u * 14)), .65 + 2.65 * v, 1.7 * u + .05], 1), 6, 5, 'a_cloth', RED, smooth=True)
    for x in (-2.35, 2.35): candles(a, x, .6, 1.4, n=7, r=.26, h=.42, watt=16, halo=.7, torch=.42)
    for x in (-3.45, 3.45): still(a, 'statue_knight', x, 0, 1.15, 0, 1.25)
# south: the great door
with a.at(z=ZS):
    a.archwall(-CX - .4, CX + .4, 0, 10.4, 3.0, 2.7, -.6, 0, 'a_plaster', STONE, n=12, incol=PALE); a.voussoirs(0, 2.7, 3.0, -.04, .20, col=PALE, n=13, th=.40); a.quad([-1.6, 0, -.45], [1.6, 0, -.45], [1.6, 4.4, -.45], [-1.6, 4.4, -.45], 'a_planks', (.50, .32, .20)); a.box(-.04, 0, -.46, .04, 4.2, -.38, 'a_plain', (.16, .10, .09), skip='zbt')
    for y in (.7, 2.0, 3.2): a.box(-1.5, y, -.45, 1.5, y + .14, -.38, 'a_plain', IRON, skip='zxX')
    for g in (-1, 1): a.tube([[g * .35 + .13 * math.sin(t), 1.45 + .13 * math.cos(t), -.35] for t in np.linspace(0, 6.283, 9)], .025, 4, 'a_plain', GOLD, fl=FIX); a.quad([min(g * (CX + .4), g * WX), 0, 0], [max(g * (CX + .4), g * WX), 0, 0], [max(g * (CX + .4), g * WX), 6.8, 0], [min(g * (CX + .4), g * WX), 6.8, 0], 'a_plaster', STONE); drape(a, g * 3.1, .04, 6.4, 2.4, 1.3, BLUE, notch=.4, wave=.08)
    a.box(-4.5, 5.3, 0, 4.5, 5.55, 1.3, 'a_planks', WOODD, bevel=.04, skip='z'); a.box(-4.5, 6.3, 1.12, 4.5, 6.45, 1.3, 'a_plain', WOODD, bevel=.03); [a.lathe([(.05, 5.55), (.07, 5.8), (.04, 6.0), (.05, 6.3)], 5, 'a_plain', (.62, .42, .28), x, 0, 1.21) for x in np.linspace(-4.3, 4.3, 16)]; [a.beam([x, 4.6, 0], [x, 5.3, .95], .16, 'a_plain', WOODD, caps=False) for x in (-4, -2, 2, 4)]
    a.crowd([-3.9, 5.55, .7], [3.9, 5.55, .7], 6, True)
a.line('gate 0 0 -8.1 0')
a.quad([-1.6, .003, ZS + .02], [1.6, .003, ZS + .02], [1.6, .003, ZS - .7], [-1.6, .003, ZS - .7], 'a_plain', DARK); [a.quad([g * 6.53 - .85, .003, ZN + .8], [g * 6.53 + .85, .003, ZN + .8], [g * 6.53 + .85, .003, ZN - .02], [g * 6.53 - .85, .003, ZN - .02], 'a_plain', DARK) for g in (-1, 1)]
# chandeliers
for z in (-3.9, 2.3): still(a, 'chandelier', 0, 5.1, z, 20, 1.5); chain(a, [0, 7.2, z], [0, 5.1, z], w=.10); a.lamp(0, 4.2, z, (1, .66, .32), 85, .5); [a.puff([math.sin(t) * .85, 3.9, z + math.cos(t) * .85], [.45, 0, 0], [0, .45, 0], np.array([.20, .11, .04])) for t in np.arange(6) * math.pi / 3]
# a table of the feast pushed to the wall, stands with candles
a.prop('prop/table', -6.6, 0, .2, 90, 1.1, 'solid'); a.prop('prop/bench', -7.45, 0, .2, 90, 1, 'solid'); a.prop('prop/stool', -5.75, 0, .9, 0, 1, 'loose'); a.prop('prop/melon', -6.6, .86, .5, 0, .8, 'loose'); a.prop('prop/weaponrack_full', 7.35, 0, -3.9, 270, 1, 'solid'); a.prop('prop/barrel', -6.9, 0, -6.6, 0, 1, 'break'); a.prop('prop/barrel', -7.2, 0, -5.8, 0, 1, 'break'); a.prop('prop/statue_knight', 6.9, 0, 4.25, 270, 1.05, 'solid'); a.prop('prop/statue_knight', 6.9, 0, .15, 270, 1.05, 'solid'); a.prop('prop/statue_knight', -6.9, 0, 4.25, 90, 1.05, 'solid')
for x, y, z, c, w in ((0, 6.4, -5.4, (1, .82, .66), 120), (0, 6.4, -.6, (1, .82, .66), 120), (0, 6.2, 4.6, (1, .80, .60), 130), (0, 3.2, 4.4, (1, .74, .46), 36), (-6.3, 4.2, -4, (.70, .74, 1), 26), (-6.3, 4.2, 4, (.70, .74, 1), 26), (6.3, 4.2, 0, (.80, .80, 1), 30)): a.lamp(x, y, z, c, w, 1.0)
for x in (-CX, CX):
    for z in Z: a.line('block %.2f %.2f .55 4' % (x, z))
for w in ((-WX, ZS, WX, ZS, 6), (-WX, ZN, WX, ZN, 6), (-WX, ZS, -WX, ZN, 6), (WX, ZS, WX, ZN, 6)): a.line('wall %g %g %g %g %g' % w)
a.line('block -6.6 .2 .75 .9'); a.line('bound box -7.2 -7.2 7.2 5.3'); a.line('fog 10 70 .52 .42 .42'); a.line('grade rich .3'); a.line('air dust .5')
with a.far(): a.dome([(-14, (.6, .6, .7)), (90, (.4, .55, .9))], SUN)
a.line('spawn player 0 -4.6 0'); a.line('spawn player -1.6 -5.0 0'); a.line('spawn enemy 0 3.0 180'); a.line('spawn enemy 2.6 3.2 200'); a.line('spawn enemy -2.6 3.2 160'); a.line('spawn enemy 6.0 .6 260'); a.line('spawn enemy -5.6 -1.8 100')
a.line('view menu -3.0 1.5 -6.2 1.2 2.7 4.6 56'); a.line('view throne 2.2 1.2 .8 -.6 2.3 7.6 54'); a.line('view windows -3.6 1.9 -3.9 5.6 2.6 1.4 58'); a.line('sound hall')
if __name__ == '__main__': a.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 23500, near=9.5); a.save()
