"""The royal foundry at night: a beast of a furnace pours iron into channels along the hall, chains and wheels in the blue dark. /tmp/bl/v/bin/python tools/assets/arena_forge.py [budget]"""
from arena_lib import *
a = Arena('forge', 41, half=9.0)
STONE = (.44, .52, .60); PALE = (.52, .59, .66); DARK = (.30, .35, .43); FLAG = (.45, .51, .57); BRICK = (.55, .36, .30); IR = (.36, .34, .38); HOT = (1, .43, .10); WOODD = (.42, .30, .22)
MOON = norm([.42, .88, -.26]); a.sun(MOON, (.46, .66, 1), 5.5, .8); a.sky((.10, .16, .36), (.14, .20, .40), (.04, .05, .09), .8); a.expo = 1.25; a.sat = 1.06; a.sunk = .8; a.peoplek = 1.2; a.low = -9; a.emit = {'a_glow': 3}
a.line('title The Foundry')
WX, ZS, ZN = 8.6, -7.8, 9.2; CX, CW = 5.45, .9; ZT = 6.3                              # channels at x = +-CX, the cross channel at z = ZT
H = [(CX - CW / 2, ZS - .2, CX + CW / 2, ZT + CW / 2), (-CX - CW / 2, ZS - .2, -CX + CW / 2, ZT + CW / 2), (-CX + CW / 2, ZT - CW / 2, CX - CW / 2, ZT + CW / 2), (-1.9, ZT + CW / 2, 1.9, 8.5)]
n1, n2, n3 = Lump(3, 24, .15, .9), Lump(4, 24, .8, 4), Lump(5, 20, 2, 9)
def chan(X, Z): return np.min([np.maximum(np.maximum(h[0] - X, X - h[2]), np.maximum(h[1] - Z, Z - h[3])) for h in H], 0)
def floor(X, Z):
    p = np.stack([X, 0 * X, Z], -1); g = .98 + .06 * n1(p) + .05 * n2(p) + .03 * n3(p); c = np.array(FLAG) * g[..., None]; d = chan(X, Z); c = mix(c, np.array([.24, .20, .20]), .75 * step(.55, .05, d + .16 * n2(p))); c = mix(c, np.array([.30, .28, .31]), .6 * step(.3, 1.2, n1(p * 1.4 + 7)))
    r = np.hypot(X, Z + .6); t = np.arctan2(X, Z + .6); q = np.exp(-((r - 2.75) / .07) ** 2) + np.exp(-((r - 2.45) / .04) ** 2) + np.exp(-((r - 1.0) / .05) ** 2); q = q + (np.exp(-((((t / (2 * np.pi / 8)) % 1) - .5) * r * .78 / .045) ** 2) * step(1.0, 1.05, r) * step(2.45, 2.4, r)); c = mix(c, np.array([.26, .25, .29]), .8 * np.clip(q, 0, 1))                           # a wheel cut into the stone
    for x, z, s in ((1.8, 2.6, .4), (-2.8, -3.2, .5), (3.2, -1.2, .3)): q = np.hypot(X - x, (Z - z) * 1.3) / s + .9 * n3(p * .55 + x) + .3 * n2(p * 2); c = mix(c, np.array([.28, .08, .07]), .7 * step(1, .5, q))
    return c
a.floorpaint = floor; floorrect(a, -WX - .1, ZS - .1, WX + .1, ZN, H, 'a_stone', tile=3.4)
# channels: stone sides that glow, iron in them
LY = -.16
for h in H: pit(a, *h, .4, 'a_plain', (.42, .17, .09), (.9, .4, .1))
for g in (-1, 1): flow(a, [[g * .2, LY, ZT], [g * (CX - .3), LY, ZT], [g * CX, LY, ZT - .3], [g * CX, LY, -2], [g * CX, LY, ZS - .3]], [CW + .02, CW + .02, CW * 1.35, CW + .02, CW + .02])
flow(a, [[0, LY, 8.5], [0, LY, ZT - CW / 2]], 3.8)
for g in (-1, 1):
    for z in np.arange(ZS + .7, ZT, 1.55): a.lamp(g * CX, .36, z, HOT, 17, .28)
    a.lamp(g * 2.6, .36, ZT, HOT, 17, .28)
    # curbs of the channels and iron bridges
    for x in (g * (CX - CW / 2 - .10), g * (CX + CW / 2 + .10)):
        for i, z in enumerate(np.arange(ZS + .35, ZT - .5 if abs(x) < CX else ZT + .4, .7)):
            if not -3.1 < z < -1.5 and not (1.5 < z < 3.1 and False): a.box(x - .11, -.05, z - .33, x + .11, .055 + a.r.uniform(-.01, .015), z + .33, 'a_plain', a.jit((.46, .43, .46), .08), bevel=.025, skip='b')
    for i in range(6): x0 = g * CX; a.box(x0 - .72, .015, -3.05 + i * .28, x0 + .72, .075, -3.05 + i * .28 + .20, 'a_plain', a.jit(IR, .06), bevel=.015, skip='b')
    for s in (-1, 1): a.box(g * CX + s * .62 - .05, .0, -3.1, g * CX + s * .62 + .05, .09, -1.4, 'a_plain', np.array(IR) * 1.15, skip='b')
    for z0, z1 in ((ZS, -3.12), (-1.38, ZT + CW / 2)): a.line('hazard fire %.2f %.2f %.2f %.2f 0' % (g * CX, (z0 + z1) / 2, CW, z1 - z0))
a.line('hazard fire 0 %.2f %.2f %.2f 0' % (ZT, 2 * CX - CW, CW))

# the furnace: an arch of fire with two horns
with a.at(0, 0, 10.6, yaw=180):
    a.lathe([(4.1, -.2), (4.0, .8), (3.75, 1.0), (3.45, 4.4), (2.9, 6.2), (2.0, 7.6), (1.7, 11.5)], 10, 'a_bricks', BRICK, 0, 0, -1.2, smooth=False, phase=18)
    for y, r in ((1.0, 3.85), (4.35, 3.55), (6.15, 3.0), (7.6, 2.1)): a.lathe([(r, y - .02), (r + .12, y + .03), (r + .12, y + .32), (r - .05, y + .38)], 10, 'a_plain', IR, 0, 0, -1.2, smooth=False, phase=18)
    F = 2.5                                              # the front stands before the tower
    a.archwall(-2.35, 2.35, 0, 4.9, 2.5, 1.9, .4, F, 'a_bricks', BRICK, n=10, y00=.95, incol=(.95, .42, .15)); [a.quad(*([[g * 2.35, 0, .4], [g * 2.35, 0, F], [g * 2.35, 4.9, F], [g * 2.35, 4.9, .4]][::-g]), 'a_bricks', BRICK) for g in (-1, 1)]; a.voussoirs(0, 1.9, 2.5, F - .1, F + .22, col=PALE, n=11, th=.38)
    a.box(-2.55, 4.85, .2, 2.55, 5.25, F + .28, 'a_plain', IR, bevel=.08, skip='b'); a.convex([[[-2.3, 5.25, F + .1], [2.3, 5.25, F + .1], [1.3, 6.4, 1.4], [-1.3, 6.4, 1.4]], [[-2.3, 5.25, F + .1], [-1.3, 6.4, 1.4], [-2.3, 5.25, .2]], [[2.3, 5.25, F + .1], [1.3, 6.4, 1.4], [2.3, 5.25, .2]], [[-1.3, 6.4, 1.4], [1.3, 6.4, 1.4], [2.3, 5.25, .2], [-2.3, 5.25, .2]]], 'a_plain', IR)
    a.quad([-1.3, .8, .5], [1.3, .8, .5], [1.3, 3.3, .5], [-1.3, 3.3, .5], 'a_lava', (1, .95, .8), fl=RAW | FIX)
    for g in (-1, 1):
        # horn
        a.tube([[g * 1.95, 5.0, 1.8], [g * 2.75, 5.5, 2.2], [g * 3.15, 6.2, 2.5], [g * 3.0, 6.95, 2.9]], [.36, .30, .19, .02], 7, 'a_plain', lambda p: mix(np.array((.66, .60, .54)), (.86, .80, .70), step(5.2, 6.8, p[:, 1])))
        a.box(g * 2.02 - .34, 0, F - .1, g * 2.02 + .34, 3.1, F + .3, 'a_stone', PALE, bevel=.06, skip='zb'); a.box(g * 2.02 - .42, 0, F - .1, g * 2.02 + .42, .5, F + .42, 'a_plain', DARK, bevel=.06, skip='zb')
    a.box(-1.35, .55, F - .3, 1.35, .98, F + .30, 'a_plain', PALE, bevel=.05, skip='zb'); a.box(-.5, .92, F - .4, .5, 1.02, F + .55, 'a_plain', (.55, .30, .2), skip='b')
    flow(a, [[0, 1.06, .6], [0, 1.06, F + .50], [0, .90, F + .68], [0, -.10, F + .76]], [1.0, .95, .85, .95], 'a_fall', (1, 1, .9))
    a.puff([0, 2.2, F + .5], [2.6, 0, 0], [0, 2.2, 0], np.array([.34, .13, .03]))
a.area([0, 2.2, 8.0], [0, -.30, -1], 2.2, 1.9, HOT, 420, 150); a.lamp(0, .9, 7.3, HOT, 70, .4); [a.lamp(g * 1.2, 3.95, 7.7, (1, .55, .2), 16, .2) for g in (-1, 1)]
a.torch(.9, 1.3, 7.95, .9, watt=0); a.torch(-.9, 1.3, 7.95, .9, watt=0)

HT, HW = 7.6, 8.45
# east (left): arches to the great cave, with cog wheels
with a.at(WX, 0, 0, yaw=270):
    xs = [ZS, -2.2, 3.4, ZN]
    for k in range(3):
        x0, x1 = xs[k], xs[k + 1]; cx = (x0 + x1) / 2; a.archwall(x0, x1, 0, HW, 3.7, 2.7, -1.0, 0, 'a_stone', STONE, n=10, y00=.95, incol=DARK); a.voussoirs(cx, 2.7, 3.7, -.06, .16, col=PALE, n=11, th=.36); a.box(cx - 1.95, .82, -1.0, cx + 1.95, 1.0, .14, 'a_plain', PALE, bevel=.04, skip='b')
        for i in range(5): x = cx - 1.5 + i * .75; a.box(x - .035, 1.0, -.5, x + .035, 1.85, -.43, 'a_plain', IR, skip='b', fl=FIX)
        a.box(cx - 1.85, 1.82, -.52, cx + 1.85, 1.90, -.41, 'a_plain', IR, skip='xX', fl=FIX)
    with a.at(.6, 2.9, -2.1): gear(a, 2.3, .34, 14, col=(.46, .42, .42), spokes=6)
    with a.at(-2.75, 4.35, -2.0): gear(a, 1.25, .30, 9, col=(.55, .42, .32), spokes=4)
    with a.at(5.9, 3.2, -2.6): gear(a, 1.9, .34, 12, col=(.40, .37, .40), spokes=5)
    for x in xs[1:3] + [ZS + .3, ZN - .3]: a.box(x - .42, 0, -.05, x + .42, HT, .42, 'a_stone', a.jit(PALE, .04), bevel=.07, skip='zb')
    a.box(-12, -.05, -7, 12, .02, -1.0, 'a_stone', DARK, skip='bxX')
# west (right): brick wall with two hearths, racks between them
with a.at(-WX, 0, 0, yaw=90):
    a.quad([-ZN, 0, 0], [-ZS, 0, 0], [-ZS, HW, 0], [-ZN, HW, 0], 'a_stone', STONE); a.blockwall(-ZN, -ZS, .4, 5.5, 0, col=STONE, n=14, face=False)
    for x in (-3.2, 3.9):                                  # hearth: table, hood, fire
        a.box(x - 1.15, 0, 0, x + 1.15, .85, 1.0, 'a_bricks', BRICK, bevel=.03, skip='zb'); a.box(x - 1.25, .82, 0, x + 1.25, .96, 1.1, 'a_plain', PALE, bevel=.03, skip='z'); a.convex([[[x - 1.25, 2.1, 1.1], [x + 1.25, 2.1, 1.1], [x + .5, 3.6, .5], [x - .5, 3.6, .5]], [[x - 1.25, 2.1, 0], [x - 1.25, 2.1, 1.1], [x - .5, 3.6, .5], [x - .5, 3.6, 0]], [[x + 1.25, 2.1, 0], [x + 1.25, 2.1, 1.1], [x + .5, 3.6, .5], [x + .5, 3.6, 0]]], 'a_bricks', np.array(BRICK) * .9); a.box(x - .5, 3.55, 0, x + .5, HT, .5, 'a_bricks', np.array(BRICK) * .9, skip='zbt'); a.box(x - 1.3, 2.0, 0, x + 1.3, 2.16, 1.16, 'a_plain', IR, bevel=.03, skip='z')
        for g in (-1, 1): a.box(x + g * 1.08 - .09, .96, .9, x + g * 1.08 + .09, 2.0, 1.08, 'a_plain', IR, skip='bt')
        a.lathe([(.8, 0), (.5, .16), (0, .26)], 9, 'a_lava', (1, .8, .6), x, .96, .5, smooth=False, fl=RAW | FIX); a.quad([x - 1.1, .96, .02], [x + 1.1, .96, .02], [x + 1.1, 2.0, .02], [x - 1.1, 2.0, .02], 'a_bricks', (.75, .42, .28)); a.puff([x, 1.5, .8], [1.3, 0, 0], [0, 1.0, 0], np.array([.24, .10, .03])); q = a.O[-1] + a.M[-1] @ [x, 1.4, .8]; a.lamp(*q, HOT, 60, .25); a.line('torch %.2f %.2f %.2f .9' % tuple(q - [0, .3, 0]))
    # bellows
    with a.at(6.0, .55, .95, yaw=-90): a.convex([[[-.45, 0, .5], [.45, 0, .5], [.1, 0, -.6], [-.1, 0, -.6]], [[-.45, .7, .5], [.45, .7, .5], [.1, .12, -.6], [-.1, .12, -.6]], [[-.45, 0, .5], [.45, 0, .5], [.45, .7, .5], [-.45, .7, .5]], [[-.45, 0, .5], [-.1, 0, -.6], [-.1, .12, -.6], [-.45, .7, .5]], [[.45, 0, .5], [.1, 0, -.6], [.1, .12, -.6], [.45, .7, .5]]], 'a_plain', (.44, .27, .19)); a.box(-.5, .68, -.62, .5, .76, .56, 'a_planks', WOODD)
    for x0, x1 in ((-1.7, 2.2),): a.box(x0, 1.9, 0, x1, 2.05, .12, 'a_planks', WOODD, bevel=.02, skip='z'); [a.beam([x, 1.88, .10], [x + a.r.uniform(-.03, .03), 1.88 - l, .10], .035, 'a_plain', WOODD) or a.box(x - .09, 1.88 - l - .1, .06, x + .09, 1.88 - l + .03, .16, 'a_plain', (.60, .58, .62), bevel=.02) for x, l in zip(np.linspace(x0 + .25, x1 - .25, 8), (.5, .7, .45, .6, .75, .5, .65, .55))]; still(a, 'bench', .3, 0, .4)
# south: brick wall with a gate and arches where the iron runs out
with a.at(z=ZS):
    a.archwall(-WX, WX, 0, HW, 2.6, 2.0, -.9, 0, 'a_stone', STONE, n=9, incol=DARK); a.voussoirs(0, 2.0, 2.6, -.05, .16, col=PALE, n=9, th=.34); a.quad([-1.3, 0, -.85], [1.3, 0, -.85], [1.3, 3.4, -.85], [-1.3, 3.4, -.85], 'a_plain', (.06, .06, .10))
    for g in (-1, 1): a.archwall(g * CX - .9, g * CX + .9, -.4, 1.35, .95, .35, -.1, .22, 'a_plain', PALE, n=7, incol=(.8, .35, .15)); a.quad([g * CX - .5, -.4, .01], [g * CX + .5, -.4, .01], [g * CX + .5, 1.0, .01], [g * CX - .5, 1.0, .01], 'a_plain', (.25, .08, .04), fl=FIX); a.torch(g * 1.9, 1.85, ZS + .24, .8, watt=16, out=(0, 0, 1)); a.cyl(g * 1.9, 1.62, .24, .05, .10, .20, 7, 'a_plain', IR); drape(a, g * 3.4, .04, 4.3, 1.9, 1.15, (.56, .12, .10), mark=(.8, .55, .22), notch=.3)
    for x in (-WX + .35, WX - .35): a.box(x - .4, 0, -.05, x + .4, HT, .4, 'a_stone', PALE, bevel=.07, skip='zb')
a.prop('prop/portcullis', 0, 0, ZS - .35, 0, 1, 'solid'); a.line('gate 0 0 -9 0')
# north wall beside the furnace with doors
with a.at(z=ZN, yaw=180):
    for g in (-1, 1): a.archwall(min(g * 2.3, g * WX), max(g * 2.3, g * WX), 0, HW, 1.9, 1.7, -1.2, 0, 'a_stone', STONE, cx=g * 6.7, n=8, incol=DARK); a.voussoirs(g * 6.7, 1.7, 1.9, -.05, .14, col=PALE, n=8, th=.28); a.quad([g * 6.7 - 1, 0, -1.1], [g * 6.7 + 1, 0, -1.1], [g * 6.7 + 1, 2.8, -1.1], [g * 6.7 - 1, 2.8, -1.1], 'a_plain', (.05, .05, .09)); a.quad([g * 6.7 - .95, .004, 0], [g * 6.7 + .95, .004, 0], [g * 6.7 + .95, .004, -1.1], [g * 6.7 - .95, .004, -1.1], 'a_stone', DARK)
a.line('gate -6.7 0 9.9 180'); a.line('gate 6.7 0 9.9 180')
# roof: dark planks with a big grating, trusses, everything that hangs
holeR = (1.2, -3.6, 5.2, .8); Xs = [-WX, holeR[0], holeR[2], WX + 1]; Zs = [ZS - .5, holeR[1], holeR[3], ZN + 4]
for i in range(3):
    for j in range(3):
        if (i, j) != (1, 1): a.quad([Xs[i], HT + .8, Zs[j]], [Xs[i + 1], HT + .8, Zs[j]], [Xs[i + 1], HT + .8, Zs[j + 1]], [Xs[i], HT + .8, Zs[j + 1]], 'a_planks', (.30, .24, .24), fl=FIX)
for x in np.linspace(holeR[0], holeR[2], 5): a.box(x - .06, HT + .55, holeR[1], x + .06, HT + .7, holeR[3], 'a_plain', IR, skip='zZ', fl=FIX)
for z in (-2.9, -1.5, -.1): a.box(holeR[0], HT + .5, z - .06, holeR[2], HT + .62, z + .06, 'a_plain', IR, skip='xX', fl=FIX)
for z in (-5.2, -.2 + 1.6, 5.4):
    a.beam([-WX, 6.3, z], [WX, 6.3, z], .34, 'a_planks', WOODD, h=.42, caps=False); [a.beam([g * WX, 4.7, z], [g * (WX - 1.7), 6.15, z], .24, 'a_planks', WOODD, caps=False) for g in (-1, 1)]; [a.beam([x, 6.5, z], [x, HT + .8, z], .24, 'a_planks', WOODD, caps=False) for x in (-4.5, 0, 4.5)]
    for x in (-5.8, -1.9, 2.4, 6.6): a.box(x - .1, 6.05, z - .21, x + .1, 6.55, z + .21, 'a_plain', IR, skip='')
for (x, z, y) in ((-3.4, 1.4, 3.6), (-2.7, 1.4, 4.4), (3.6, 1.4, 3.9), (-6.2, -5.2, 3.2), (6.6, 5.4, 3.7), (-1.6, 5.4, 4.6), (2.2, 5.4, 4.3), (.9, -5.2, 4.7)):
    chain(a, [x, 6.1, z], [x, y, z]); a.tube([[x, y, z], [x + .02, y - .12, z], [x + .14, y - .22, z], [x + .24, y - .12, z], [x + .22, y - .02, z]], [.025, .03, .032, .026, .008], 5, 'a_plain', (.5, .48, .5), fl=FIX)
for p, q, s in (([-4.4, 6.1, 1.4], [-1.9, 6.1, 5.4], 1.0), ([2.4, 6.1, 1.4], [6.5, 6.1, 5.4], 1.2), ([-5.8, 6.1, -5.2], [-1.9, 6.1, -5.2], .9), ([4.6, 6.1, -5.2], [2.4, 6.1, 1.4], 1.1)): chain(a, p, q, s)
still(a, 'cage', -4.6, 2.6, 4.9, 20, 1.15); chain(a, [-4.58, 6.1, 4.9], [-4.58, 4.95, 4.9])
# the ladle on its chains over the cross channel
with a.at(3.2, 3.1, 5.0, roll=-14): a.lathe([(.45, 0), (.62, .15), (.78, .95), (.86, 1.0), (.86, 1.12), (.70, 1.10), (.66, .9)], 12, 'a_plain', IR); a.disc(0, .92, 0, .68, 12, 'a_lava', (1, .9, .8), fl=RAW | FIX); a.lathe([(.74, .5), (.80, .52), (.81, .64), (.76, .66)], 12, 'a_plain', np.array(IR) * 1.3); a.puff([0, 1.3, 0], [.9, 0, 0], [0, .7, 0], np.array([.22, .09, .03])); a.lamp(*(a.O[-1] + [0, 1.5, 0]), HOT, 20)
for g in (-1, 1): chain(a, [3.2 + g * .8, 4.2 - g * -.19, 5.0], [3.2 + g * .1, 6.1, 5.4])
# work places
for x, z, yaw in ((-6.95, 1.6, 100),): a.prop('prop/anvil', x, .42, z, yaw, 1.05, 'solid'); a.cyl(x, 0, z, .30, .28, .42, 9, 'a_bark', (.46, .34, .24)); a.disc(x, .421, z, .28, 9, 'a_plain', (.56, .43, .31))
a.prop('prop/weaponrack_full', 7.9, 0, .9, 270, 1, 'solid'); a.prop('prop/barrel', 7.7, 0, -5.6, 0, 1, 'break'); a.prop('prop/barrel_boom', -7.7, 0, 5.9, 0, 1, 'break'); a.prop('prop/crate', 7.75, 0, 4.4, 10, 1.1, 'break'); a.prop('prop/crate', -7.8, 0, -6.6, 25, 1.1, 'break')
for i in range(3): a.box(7.1, i * .16, 6.6 + (i % 2) * .05, 8.2, i * .16 + .15, 7.6 - (i % 2) * .05, 'a_plain', a.jit((.60, .57, .60), .08), bevel=.03, skip='b')
heap = lambda x, z, r, h: a.lathe([(r, -.02), (r * .7, h * .6), (r * .3, h * .95), (0, h)], 9, 'a_rock', (.22, .21, .25), x, 0, z, smooth=False)
heap(7.7, -3.2 - .9, .75, .5); heap(-7.4, 7.6, .8, .55)
# cold light that has bounced about
for x, y, z, w in ((0, 5.2, -4.5, 55), (-3, 5.2, 2.5, 40), (3.5, 5.2, 2.5, 40), (7.2, 3.6, -5, 16)): a.lamp(x, y, z, (.12, .50, .98), w, 1.1)
a.area([WX + 6, 4.5, 1], [-1, -.15, 0], 14, 6, (.14, .50, 1), 560, 150)
for x, z in ((1.9, -2.2), (3.1, -.9), (4.2, -2.6), (3.0, -2.9), (4.4, -.4)): a.shaft([x, HT + .6, z], -MOON, 8.6, .32, .62, np.array([.065, .10, .18]) * a.r.uniform(.8, 1.2), cross=False)
for g in (-1, 1):
    for z in (-6, -4.2, .2, 2.2, 4.2): a.puff([g * CX, .06, z], [1.25, 0, 0], [0, 0, -1.4], np.array([.26, .09, .02]), 'a_mist')
for x in (-3.4, -1.2, 1.2, 3.4): a.puff([x, .06, ZT], [1.4, 0, 0], [0, 0, -1.25], np.array([.26, .09, .02]), 'a_mist')
for w in ((-WX, ZS, WX, ZS, 7), (-WX, ZN, WX, ZN, 7), (-WX, ZS, -WX, ZN, 7), (WX, ZS, WX, ZN, 7)): a.line('wall %g %g %g %g %g' % w)
a.line('fog 9 60 .10 .13 .27'); a.line('grade hot .4'); a.line('air embers .7'); a.line('light 0 1.2 7.4 1 .45 .14 8'); [a.line('light %.2f .4 %.2f 1 .40 .12 4' % (g * CX, z)) for g in (-1, 1) for z in (-5, 0, 4.5)]; a.line('bound box -7.7 -7.2 7.7 5.8')
a.line('block -6.95 1.6 .42 1'); a.line('block -7.9 -3.9 1.35 3'); a.line('block -7.9 3.2 1.35 3') ; a.line('block 7.7 -4.1 .8 .5')
with a.far():                                           # the great cave
    HZ = (.13, .17, .34); FM = norm([.3, .8, -.2]); a.dome([(-14, (.55, .22, .10)), (-6, (.30, .15, .18)), (0, (.12, .15, .32)), (20, (.09, .13, .30)), (90, (.05, .07, .17))], FM, None)
    a.ridge(86, 34, 71, (.24, .28, .48), (.13, .16, .32), HZ, .30, n=40, sundir=FM); a.ridge(70, 12, 75, (.34, .24, .30), (.12, .12, .24), (.42, .20, .16), .25, n=40, sundir=FM)
    for az, h, w in ((62, 30, 6), (84, 22, 7), (104, 34, 6), (124, 24, 6)):       # other furnaces far away
        q = pol(az, 60, -6)
        with a.at(*q, yaw=az + 180):
            a.lathe([(w, 0), (w * .8, h * .4), (w * .42, h * .62), (w * .38, h)], 8, 'a_sky', (.10, .11, .21), fl=RAW | SKY, smooth=False)
            for k in range(3): y = h * (.16 + .15 * k); z = w * .93; a.add([[[-.8, y, z], [.8, y, z], [.8, y + 2.0, z]], [[-.8, y, z], [.8, y + 2.0, z], [-.8, y + 2.0, z]]], 'a_sky', (1, .52, .16), fl=RAW | SKY)
a.line('spawn player 0 -4.6 0'); a.line('spawn player -1.6 -5.0 0'); a.line('spawn enemy 0 3.2 180'); a.line('spawn enemy 2.6 3.4 200'); a.line('spawn enemy -2.6 3.4 160'); a.line('spawn enemy 4.0 -.4 260'); a.line('spawn enemy -4.0 -.4 100')
a.line('view menu -3.6 1.5 -5.6 1.5 2.4 5.5 54'); a.line('view beast 2.4 1.2 1.6 -.3 2.6 8.4 56'); a.line('view hearth 3.2 1.9 -3.4 -6.0 1.7 2.4 52'); a.line('sound forge')
if __name__ == '__main__': a.bake(budget=int(sys.argv[1]) if len(sys.argv) > 1 else 22500, near=9.5); a.save()
