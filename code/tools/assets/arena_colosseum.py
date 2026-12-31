"""The Grand Arena: round, 17 m of sand, stands full of people, arcade with awnings, sun from the side. /tmp/bl/v/bin/python tools/assets/arena_colosseum.py [budget]"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arena_kit import *
a = Arena('colosseum', 11, half=9.6); N = 24; S = 360 / N; R = 8.9
SAND = (.93, .74, .50); STONE = (.80, .65, .49); PALE = (.90, .77, .60); DARK = (.52, .40, .34); RED = (.70, .13, .12); BLUE = (.16, .24, .46); GOLD = (.92, .68, .24); CREAM = (.93, .84, .66); WOOD = (.48, .32, .21); IRON = (.30, .27, .28)
SUN = norm([.74, .66, -.32]); a.sun(SUN, (1, .86, .62), 4.3, 1.2); a.sky((.44, .58, .92), (.80, .76, .82), (.55, .48, .46), 1.0)
hw = lambda r: r * math.tan(math.radians(S / 2))
a.line('title The Grand Arena'); a.expo = 1.15
def wallframe(deg): return a.at(yaw=deg + 180)                     # local: -z outwards, a wall at z = -R looks at us
GATES = (0, 180); near = lambda d, e, w: abs((d - e + 180) % 360 - 180) < w

# the sand with its marks
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); r = np.hypot(X, Z); g = 1.04 + .07 * n1(p) + .035 * n2(p) + .025 * n3(p); c = np.array(SAND) * g[..., None]
    c = mix(c, np.array([.66, .47, .33]), .75 * step(7.2, 9.0, r + .35 * n2(p))); c = mix(c, np.array([.95, .80, .58]), .35 * step(.2, 1.1, n1(p * 1.7 + 5)))
    ring = np.exp(-((r - 3.6 - .05 * n2(p)) / .10) ** 2) + np.exp(-((r - 3.95 - .05 * n2(p)) / .05) ** 2); c = mix(c, np.array([.60, .40, .28]), .55 * np.clip(ring * (.7 + .5 * n2(p * 1.3)), 0, 1))
    for k in range(8):                                                 # rays between the rings and the middle, half worn away
        t = math.radians(k * 45 + 22.5); u = X * math.sin(t) + Z * math.cos(t); v = np.abs(X * math.cos(t) - Z * math.sin(t)); w = np.clip((3.3 - u) / 3.3, 0, 1) * .30; m = step(.05, -.02, v - w) * step(.9, 1.2, u) * step(3.3, 3.2, u); c = mix(c, np.array([.66, .45, .30]), .30 * m * np.clip(.6 + .7 * n2(p * .9 + k), 0, 1))
    rr = np.random.default_rng(8)
    for _ in range(9):                                                 # old blood
        t, d = rr.random() * 6.28, 1 + 6 * rr.random() ** .6; x, z = d * math.sin(t), d * math.cos(t); s = rr.uniform(.2, .6); th = rr.random() * 6.28; U, V = (X - x) * math.cos(th) + (Z - z) * math.sin(th), (Z - z) * math.cos(th) - (X - x) * math.sin(th); q = np.hypot(U * .62, V * 1.5) / s + .9 * n3(p * .55 + x) + .35 * n2(p * 2 + z); m = step(1.0, .45, q); c = mix(c, np.array([.45, .17, .12]), .55 * m)
    return c
a.floorpaint = floor; a.disc(0, 0, 0, 9.05, 48, 'a_sand', fl=FLOOR)

def drape(x, z, top, bot, w, col, mark=GOLD, notch=.22, wave=.05, m='a_cloth'):
    """cloth that hangs at a wall, with a border and a sign"""
    f = lambda k: (lambda u, v: np.stack([x + (u - .5) * w * k, bot + (top - bot) * v - notch * (1 - np.abs(u * 2 - 1)) * (v == 0), z + wave * (np.sin(u * 9 + top) * .5 + .5) * (1.1 - v) + .03], 1))
    c = np.array(col); a.patch(f(1), 4, 4, m, lambda p: mix(c * .92, c, step(bot, top, p[:, 1])), smooth=True)
    for g in (-1, 1): a.box(x + g * w * .42 - .02 * w, bot + .10, z + .05, x + g * w * .42 + .02 * w, top, z + .06 + wave, 'a_plain', mark, skip='zbtxX')
    y = (top * .55 + bot * .45); s = w * .24; k = z + wave + .055; a.add([[[x, y - s * 1.5, k], [x + s, y, k], [x, y + s * 1.5, k]], [[x, y - s * 1.5, k], [x, y + s * 1.5, k], [x - s, y, k]]], 'a_plain', mark)

# the wall round the sand
for i in range(N):
    d = i * S; w = hw(R)
    if any(near(d, g, S * 1.2) for g in GATES): continue
    with wallframe(d):
        z = -R; c = a.jit(STONE, .04)
        a.quad([-w, .3, z], [w, .3, z], [w, 1.95, z], [-w, 1.95, z], 'a_stone', lambda p: mix(np.array(c) * [.74, .66, .62], c, step(.2, 1.3, p[:, 1])), uvo=(i * .37, 0))
        a.box(-w, 0, z - .1, w, .34, z + .14, 'a_stone', np.array(c) * [.72, .66, .62], bevel=.04, skip='zbxX'); a.box(-w - .02, 1.92, z - .5, w + .02, 2.16, z + .16, 'a_plain', a.jit(PALE, .04), bevel=.05, skip='zxX')
        with a.at(yaw=S / 2):
            z = -R / math.cos(math.radians(S / 2)); a.box(-.17, .0, z - .05, .17, 1.94, z + .20, 'a_plain', a.jit(STONE, .06), bevel=.045, skip='zbt'); a.box(-.24, 0, z - .05, .24, .42, z + .27, 'a_plain', np.array(PALE) * .82, bevel=.05, skip='zb')
        z = -R; k = i % 6
        if min(abs(d - 90), abs(d - 270)) < S * 1.2: pass
        elif k in (1, 5): drape(0, z + .02, 1.9, .62, 1.0, RED if k == 1 else BLUE)
        elif k == 3:                                                 # barred hole of the beasts
            a.box(-.62, .5, z - .02, .62, 1.55, z + .05, 'a_plain', PALE, bevel=.03, skip='z'); a.quad([-.48, .62, z + .056], [.48, .62, z + .056], [.48, 1.43, z + .056], [-.48, 1.43, z + .056], 'a_plain', (.10, .07, .07))
            for x in (-.32, -.11, .11, .32): a.box(x - .025, .6, z + .05, x + .025, 1.45, z + .10, 'a_plain', IRON, skip='zbt')
        # low parapet with an iron rail in front of the first row
        a.box(-w, 2.16, z - .42, w, 2.42, z - .20, 'a_plain', a.jit(PALE, .05), bevel=.03, skip='bxX')
# spikes along the wall in the east and in the west
for c in (90, 270):
    for i in (-1, 0, 1):
        with wallframe(c + i * S):
            w = hw(R) - .1; z = -R + .12
            for y, l, dy, n in ((.46, .74, .42, 5), (1.12, .66, .12, 4)):
                a.box(-w, y - .13, z, w, y + .13, z + .2, 'a_planks', WOOD, bevel=.03, skip='z')
                for k in range(n): x = -w + (k + .5) * 2 * w / n; b = np.array([x, y, z + .16]); t = b + [0, l * dy, l]; a.lathe([(.12, 0), (.10, .05)], 6, 'a_plain', IRON, x, y, z + .16) if False else None; a.tube([b, b + (t - b) * .5, t], [.066, .050, .003], 5, 'a_plain', lambda p, b=b, t=t, l=l: mix(np.array([.62, .60, .62]), np.array([.55, .10, .08]), step(.40, .85, np.linalg.norm(p - b, axis=1) / l)), smooth=False)
            for g in (-1, 1): a.box(g * w * .72 - .09, .25, z - .02, g * w * .72 + .09, 1.36, z + .24, 'a_plain', IRON, bevel=.02, skip='zb')
    p = pol(c, R - .36); a.line('hazard spikes %.2f %.2f %.2f %.2f %.0f' % (p[0], p[2], 6.2, .8, c))

# seats
T0Y, DR, DY, K = 2.2, .84, .47, 7
for i in range(N):
    d = i * S; gate = any(near(d, g, S * 1.2) for g in GATES); box = near(d, 270, S * 1.2); stairs = i % 4 == 2
    with wallframe(d):
        for k in range(K):
            if (gate and k < 3) or (box and k < 4): continue
            r0 = R + .42 + k * DR; r1 = r0 + DR; y = T0Y + k * DY - .1; w0, w1 = hw(r0), hw(r1); c = a.jit((.66, .53, .43), .05)
            a.quad([-w0, y, -r0], [w0, y, -r0], [w1, y, -r1], [-w1, y, -r1], 'a_plain', c, fl=FIX if k > 3 else 0); a.quad([-w1, y, -r1], [w1, y, -r1], [w1, y + DY, -r1], [-w1, y + DY, -r1], 'a_stone' if k < 3 else 'a_plain', np.array(c) * .9, fl=FIX if k > 3 else 0)
            if stairs:
                for q in range(2): a.box(-.42, y + q * DY / 2, -r1, .42, y + (q + 1) * DY / 2, -r0 - .1 - q * .36, 'a_plain', a.jit(PALE, .05), skip='zb')
        if gate or box: k = 3 if gate else 4; r0 = R + .42 + k * DR; w = hw(r0); a.quad([-w, 2, -r0], [w, 2, -r0], [w, T0Y + k * DY - .1, -r0], [-w, T0Y + k * DY - .1, -r0], 'a_stone', STONE)
        # low wall behind the seats
        r0 = R + .42 + K * DR; y = T0Y + K * DY - .1; w = hw(r0); a.quad([-w, y, -r0], [w, y, -r0], [w, y + .55, -r0], [-w, y + .55, -r0], 'a_stone', STONE); a.box(-w, y + .55, -r0 - .3, w, y + .72, -r0 + .10, 'a_plain', PALE, bevel=.04, skip='zbxX')
        # people: rows drawn by the program in front, pictures behind
        for k in range(K):
            if (gate and k < 3) or (box and k < 4): continue
            r0 = R + .42 + (k + .55) * DR; y = T0Y + k * DY - .1; w = hw(r0) - .1
            if k < 3:
                if k == 2 and i % 2 and not box: pass
                if stairs: spans = ((-w, -.5), (.5, w))
                else: spans = ((-w, w),)
                for x0, x1 in spans: a.crowd([x0, y, -r0], [x1, y, -r0], max(1, round((x1 - x0) / .95)))
            else:
                h = .95; u0 = a.r.integers(8) / 8; v0 = .5 * ((i + k) % 2); wu = 2 * w / (h * 4); sg = 1 if a.r.random() < .5 else -1; e = u0 + sg * wu
                a.add([[[-w, y, -r0], [w, y, -r0], [w, y + h, -r0 - .12]], [[-w, y, -r0], [w, y + h, -r0 - .12], [-w, y + h, -r0 - .12]]], 'a_crowd', a.jit((.92, .9, .88), .06), uv=[[[u0, v0], [e, v0], [e, v0 + .5]], [[u0, v0], [e, v0 + .5], [u0, v0 + .5]]], N=np.broadcast_to(norm([0, .6, 1]), (2, 3, 3)), fl=NOCAST | FIX)
# the arcade above the seats, open to the sky
RO = R + .42 + K * DR + .75; Y0 = T0Y + K * DY - .1; H = 5.0
for i in range(N):
    d = i * S
    with wallframe(d):
        w = hw(RO); c = a.jit((.84, .68, .52), .04)
        a.quad([-hw(RO - 1), Y0 + .5, -RO + 1], [hw(RO - 1), Y0 + .5, -RO + 1], [w, Y0 + .5, -RO], [-w, Y0 + .5, -RO], 'a_plain', STONE, fl=FIX)
        a.archwall(-w, w, Y0 + .5, Y0 + H, 2.5, Y0 + 2.55, -RO - .9, -RO, 'a_stone', c, n=7, back=True, fl=0); a.voussoirs(0, Y0 + 2.55, 2.5, -RO - .05, -RO + .10, col=PALE, n=7, th=.30)
        a.box(-w, Y0 + H - .05, -RO - 1.0, w, Y0 + H + .28, -RO + .22, 'a_plain', a.jit(PALE, .03), bevel=.06, skip='xXb')
        with a.at(yaw=S / 2): a.lathe([(.30, Y0 + .5), (.30, Y0 + .75), (.21, Y0 + .85), (.19, Y0 + 3.9), (.33, Y0 + 4.15), (.33, Y0 + H)], 8, 'a_plain', a.jit(PALE, .04), 0, 0, -RO / math.cos(math.radians(S / 2)) + .12, a0=-100, a1=100)
        if i % 2: a.box(-w + .12, Y0 + H + .28, -RO - .8, -w + .95, Y0 + H + 1.0, -RO + .1, 'a_stone', STONE, bevel=.05, skip='b'); a.box(w - .95, Y0 + H + .28, -RO - .8, w - .12, Y0 + H + 1.0, -RO + .1, 'a_stone', STONE, bevel=.05, skip='b')
        else: a.box(-.6, Y0 + H + .28, -RO - .8, .6, Y0 + H + 1.0, -RO + .1, 'a_stone', STONE, bevel=.05, skip='b')
        if i % 3 == 0 and not near(d, 0, 4): drape(-w if i % 2 else -w, -RO + .34, Y0 + 4.0, Y0 + 1.2, .95, RED if i % 6 == 0 else BLUE, wave=.08)
        # awnings from the cornice over the upper seats
        if i % 8 in (0, 1, 2, 5, 6) or near(d, 270, S * 1.6):
            n = 6; za, zb = -RO + .1, -RO + 4.0; ya, yb = Y0 + H - .1, Y0 + H - 1.35; wa, wb = hw(-za), hw(-zb)
            for q in range(n):
                t0, t1 = q / n * 2 - 1, (q + 1) / n * 2 - 1; cc = CREAM if q % 2 else (RED if i % 8 < 4 else (.80, .42, .16)); sag = .22
                p = [[[wa * t0, ya, za], [wb * t0, yb, zb], [wb * t1, yb, zb]], [[wa * t0, ya, za], [wb * t1, yb, zb], [wa * t1, ya, za]]]
                a.patch(lambda u, v, t0=t0, t1=t1: np.stack([(wb + (wa - wb) * v) * (t0 + (t1 - t0) * u), yb + (ya - yb) * v - sag * 4 * v * (1 - v), zb + (za - zb) * v], 1), 1, 3, 'a_cloth', cc, fl=FIX); a.add([[[wb * t0, yb, zb], [wb * (t0 + t1) / 2, yb - .32, zb], [wb * t1, yb, zb]]], 'a_cloth', np.array(cc) * .95, fl=FIX)
            for g in (-1, 1): a.beam([g * wa * .98, ya, za], [g * wb * .98, yb + .02, zb], .07, 'a_plain', WOOD, caps=False)
            for g in (-1, 1): a.beam([g * wb * .98, yb, zb], [g * hw(RO - 2.6) * .98, Y0 + .4 - DY * 2, -RO + 2.9], .08, 'a_plain', WOOD, caps=False)
# gates
for g, cloth in zip(GATES, (RED, BLUE)):
    with wallframe(g):
        z1 = -R + .75; z0 = -R - 2.6; W = 2.45; H0 = 4.7; c = (.80, .65, .50)
        a.archwall(-W, W, 0, H0, 2.7, 1.95, z0, z1, 'a_stone', c, n=10, incol=(.52, .40, .33)); a.voussoirs(0, 1.95, 2.7, z1 - .1, z1 + .14, col=PALE, n=11, th=.42)
        for s in (-1, 1):
            a.quad(*([[W, 0, z1], [W, 0, z0], [W, H0, z0], [W, H0, z1]] if s > 0 else [[-W, 0, z0], [-W, 0, z1], [-W, H0, z1], [-W, H0, z0]]), 'a_stone', c)
            a.box(s * 1.95 - .30, 0, z1 - .05, s * 1.95 + .30, H0 - .5, z1 + .28, 'a_stone', PALE, bevel=.07, skip='zb'); a.box(s * 1.95 - .40, 0, z1 - .05, s * 1.95 + .40, .55, z1 + .40, 'a_plain', np.array(PALE) * .86, bevel=.07, skip='zb'); a.box(s * 1.95 - .38, H0 - .55, z1 - .05, s * 1.95 + .38, H0 - .25, z1 + .36, 'a_plain', PALE, bevel=.06, skip='z')
            x = s * 1.95; p = a.O[-1] + a.M[-1] @ [x, 2.15, z1 + .52]; o = a.M[-1] @ [0, 0, 1]; a.torch(*p, 1.0, watt=16, out=o); a.box(x - .05, 1.80, z1 + .26, x + .05, 1.90, z1 + .56, 'a_plain', IRON); a.cyl(x, 1.88, z1 + .52, .07, .12, .22, 7, 'a_plain', IRON)
            drape(s * 3.05, -R + .26, 4.3, 2.65, .9, cloth) if False else None
        a.box(-W - .15, H0 - .1, z0, W + .15, H0 + .25, z1 + .22, 'a_plain', PALE, bevel=.07, skip='b'); a.merlons(-W, W, H0 + .25, z1 - .45, z1 + .12, 5, .55, col=c)
        a.quad([-1.35, 0, z0 + .02], [1.35, 0, z0 + .02], [1.35, 3.4, z0 + .02], [-1.35, 3.4, z0 + .02], 'a_plain', (.10, .07, .07)); a.quad([-1.4, .005, z1 + .2], [1.4, .005, z1 + .2], [1.4, .005, z0], [-1.4, .005, z0], 'a_cobble', (.58, .45, .36)); drape(0, z1 + .20, 4.35, 3.35, 1.0, cloth, notch=.3)
        with a.at(z=0): a.prop('prop/portcullis', *(a.O[-1] + a.M[-1] @ [0, 0, z1 - .55]), g + 180, 1, 'solid')
        p = a.O[-1] + a.M[-1] @ [0, 0, -R - 1.2]; a.line('gate %.2f 0 %.2f %.0f' % (p[0], p[2], (g + 180) % 360)); a.lamp(*(a.O[-1] + a.M[-1] @ [0, 1.6, -R - 1.6]), (1, .5, .2), 14)
        for s in (-1, 1): a.quad([min(s * 2.2, s * 4.2), -.02, -R + .5], [max(s * 2.2, s * 4.2), -.02, -R + .5], [max(s * 2.2, s * 4.2), -.02, -R - .3], [min(s * 2.2, s * 4.2), -.02, -R - .3], 'a_sand', (.62, .45, .33))    # the round sand ends before the straight wings
        # wings that close the seats beside the gatehouse
        for s in (-1, 1): a.box(min(s * W, s * 3.95), 0, z0 + .4, max(s * W, s * 3.95), 3.35, -R + .22, 'a_stone', a.jit(STONE, .04), bevel=.05, skip='bz'); a.box(min(s * W, s * 4.0), 3.35, z0 + .3, max(s * W, s * 4.0), 3.58, -R + .32, 'a_plain', PALE, bevel=.05, skip='bz')
        for s in (-1, 1): drape(s * 3.08, -R + .24, 3.2, 1.35, .82, cloth)
# the box of the lord in the west, in the full sun
with wallframe(270):
    z = -R; w = 3.4; a.box(-w, 2.0, z - 3.6, w, 3.0, z + .25, 'a_stone', PALE, bevel=.06, skip='bz'); a.box(-w - .1, 3.0, z - .15, w + .1, 3.18, z + .36, 'a_plain', PALE, bevel=.05); a.box(-w - .02, 3.72, z + .02, w + .02, 3.86, z + .24, 'a_plain', PALE, bevel=.04)
    for i in range(15): x = -w + .2 + i * (2 * w - .4) / 14; a.lathe([(.07, 3.18), (.09, 3.35), (.05, 3.5), (.07, 3.72)], 5, 'a_plain', CREAM, x, 0, z + .13)
    for x in (-w + .2, -1.25, 1.25, w - .2): a.lathe([(.17, 3.18), (.17, 3.35), (.12, 3.42), (.11, 5.3), (.19, 5.5)], 8, 'a_plain', (.86, .72, .5) if abs(x) > 2 else GOLD, x, 0, z - .1); a.lathe([(.12, 3.0), (.11, 5.9)], 6, 'a_plain', GOLD, x, 0, z - 3.2)
    n = 14
    for q in range(n):
        x0, x1 = -w - .2 + (2 * w + .4) * q / n, -w - .2 + (2 * w + .4) * (q + 1) / n; cc = RED if q % 2 else CREAM; ya = 5.5; a.quad([x0, ya, z + .3], [x1, ya, z + .3], [x1, 6.3, z - 3.4], [x0, 6.3, z - 3.4], 'a_cloth', cc); a.patch(lambda u, v, x0=x0, x1=x1: np.stack([x0 + (x1 - x0) * u, ya - .42 * v * (1 - .4 * np.abs(u * 2 - 1)), 0 * u + z + .31], 1), 2, 1, 'a_cloth', np.array(cc) * .96, flip=True)
    for x, h, c in ((0, 2.3, RED), (-1.7, 1.7, BLUE), (1.7, 1.7, BLUE)): a.box(x - .45, 3.0, z - 2.5, x + .45, 3.0 + h, z - 2.3, 'a_planks', WOOD, bevel=.05); a.box(x - .4, 3.0, z - 2.3, x + .4, 3.55, z - 1.6, 'a_plain', c, bevel=.06); a.lathe([(0, 0), (.1, .06), (0, .22)], 6, 'a_plain', GOLD, x, 3.0 + h, z - 2.4)
    drape(0, z + .27, 2.95, .75, 1.5, RED, wave=.06, notch=.35); drape(-2.2, z + .27, 2.95, 1.5, .9, BLUE); drape(2.2, z + .27, 2.95, 1.5, .9, BLUE); a.crowd([-1.7, 3.0, z - 1.3], [1.7, 3.0, z - 1.3], 3)
# towers behind
for d, r, h in ((45, 19.5, 15), (135, 19.5, 13.5), (225, 19.5, 15.5), (315, 19.5, 14)):
    with wallframe(d):
        a.lathe([(2.3, 4), (2.1, h - 1.6), (2.5, h - 1.0), (2.5, h)], 10, 'a_stone', (.80, .64, .50), 0, 0, -r, smooth=False); a.lathe([(2.8, h), (0, h + 4.2)], 10, 'a_roof', (.66, .27, .20), 0, 0, -r, smooth=False); a.beam([0, h + 4, -r], [0, h + 6.6, -r], .1, 'a_plain', WOOD); a.add([[[0, h + 6.5, -r], [0, h + 5.4, -r], [1.9, h + 5.8, -r]]], 'a_cloth', RED)
        for x in (-.8, .8): a.box(x - .22, h - 4, -r + 1.7, x + .22, h - 2.8, -r + 2.2, 'a_plain', (.12, .09, .10), skip='z')
# far away
with a.far():
    HZ = (.98, .82, .66); a.dome([(-14, (.86, .66, .52)), (0, HZ), (5, (.96, .80, .68)), (14, (.74, .74, .80)), (32, (.42, .60, .84)), (90, (.20, .38, .70))], SUN, (1, .90, .68), wide=30)
    a.ridge(92, 17, 21, (.80, .62, .56), (.50, .46, .62), HZ, .55, n=44, sundir=SUN); a.ridge(80, 9, 23, (.62, .56, .42), (.36, .38, .48), HZ, .38, n=44, sundir=SUN)
    for az, el, s in ((20, 24, 7), (62, 17, 5), (110, 27, 8), (150, 19, 6), (200, 25, 8), (248, 17, 6), (285, 28, 7), (330, 18, 6)): a.cloud(az, el, s, (1, .95, .86), (.70, .66, .78), haze=HZ, hz=.12)
# light that falls through the arcade
for d in (70, 85, 100, 115, 130):
    p = pol(d, RO - .3, Y0 + 2.2); a.shaft(p, -SUN, 9.5, .7, 1.1, np.array([.17, .125, .07]) * a.r.uniform(.6, 1.1), cross=False)
for x in (-1.95, 1.95): [a.line('block %.2f %.2f .5 4' % (x, z)) for z in (-8.0, 8.0)]
for i in range(N): p, q = pol((i - .5) * S, R), pol((i + .5) * S, R); a.line('wall %.2f %.2f %.2f %.2f 2.2' % (p[0], p[2], q[0], q[2])) if i not in (0, 12) else None
a.line('air dust .4'); a.line('fog 14 90 .93 .77 .62'); a.line('grade warm .35'); a.line('bound circle 0 0 8.45')
a.line('spawn player 0 -4.2 0'); a.line('spawn player -1.6 -4.6 0'); a.line('spawn enemy 0 4.2 180'); a.line('spawn enemy 2.6 4.6 200'); a.line('spawn enemy -2.6 4.6 160'); a.line('spawn enemy 5.4 1.2 260'); a.line('spawn enemy -5.4 1.2 100')
a.line('view menu -4.6 1.35 -5.2 3.2 2.9 5.5 52'); a.line('view intro 6.4 4.6 -6.0 -2.5 2.2 2.0 50'); a.line('view lord 5.5 1.3 2.0 -9 4.0 -1.0 46'); a.line('sound crowd_big')
if __name__ == '__main__':
    a.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 21000); a.save()
