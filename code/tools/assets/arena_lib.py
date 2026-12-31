"""Pieces of scenery that several arenas use, built with arena_kit. The first argument is the arena; places are local to a.at(...)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arena_kit import *
WOOD = (.46, .32, .21); OLD = (.42, .36, .31); IRON = (.30, .28, .30); GOLD = (.92, .68, .24); RED = (.70, .13, .12); BLUE = (.16, .24, .46); CREAM = (.93, .84, .66)

def drape(a, x, z, top, bot, w, col, mark=GOLD, notch=.22, wave=.05, sign=True):
    """cloth that hangs at a wall (which looks along +z), with a border and a sign"""
    c = np.array(col); f = lambda u, v: np.stack([x + (u - .5) * w, bot + (top - bot) * v - notch * (1 - np.abs(u * 2 - 1)) * (v == 0), z + wave * (np.sin(u * 9 + top) * .5 + .5) * (1.1 - v) + .03], 1)
    a.patch(f, 4, 4, 'a_cloth', lambda p: mix(c * .92, c, step(bot, top, p[:, 1])), smooth=True); a.beam([x - w * .56, top, z + .06], [x + w * .56, top, z + .06], .06, 'a_plain', WOOD)
    if mark is None: return
    for g in (-1, 1): a.box(x + g * w * .42 - .02 * w, bot + .10, z + .05, x + g * w * .42 + .02 * w, top, z + .06 + wave, 'a_plain', mark, skip='zbtxX')
    if sign: y = top * .55 + bot * .45; s = w * .24; k = z + wave + .055; a.add([[[x, y - s * 1.5, k], [x + s, y, k], [x, y + s * 1.5, k]], [[x, y - s * 1.5, k], [x, y + s * 1.5, k], [x - s, y, k]]], 'a_plain', mark)

def tree(a, x, y, z, h, r, col=(.36, .50, .20), trunk=(.38, .28, .21), blobs=7, sub=1, dead=False, tr=None, limbs=None, fl=0):
    """a broad tree; h height, r of the crown"""
    rr = a.r; tr = tr or h * .05; ln = rr.uniform(-.06, .06, 2) * h; top = np.array([x + ln[0], y + h * .55, z + ln[1]])
    a.tube([[x, y - .2, z], [x + ln[0] * .2, y + h * .12, z + ln[1] * .2], [x + ln[0] * .6, y + h * .35, z + ln[1] * .6], top], [tr * 1.7, tr, tr * .8, tr * .55], 7, 'a_bark', trunk, fl=fl)
    n = limbs if limbs is not None else 7 if dead else 5 if blobs > 5 else 0
    for i in range(n):
        d = pol(i * 360 / n + rr.uniform(-20, 20), r * rr.uniform(.45, .75)); b = np.array([x + ln[0] * .5, y + h * rr.uniform(.30, .45), z + ln[1] * .5]); e = b + d + [0, h * rr.uniform(.18, .32), 0]; m = (b + e) / 2 + [0, -h * .02, 0]
        a.tube([b, m, e], [tr * .5, tr * .36, .02], 4, 'a_bark', trunk, fl=fl)
        if dead:
            for g in (-1, 1): q = np.cross(norm(e - b), [0, g, 0]); a.tube([m, m + (e - m) * .6 + q * r * .22 + [0, h * .05, 0]], [tr * .24, .012], 3, 'a_bark', trunk, fl=fl)
    if dead: return
    L = [(np.array([x + ln[0], y + h * .74, z + ln[1]]), r * .72)]
    for i in range(blobs - 1): L.append((np.array([x + ln[0], y + h * rr.uniform(.52, .80), z + ln[1]]) + pol(i * 360 / (blobs - 1) + rr.uniform(-18, 18), r * rr.uniform(.42, .62) * (1.25 if blobs < 5 else 1)), r * rr.uniform(.40, .56) * (1.3 if blobs < 5 else 1)))
    crown(a, L, np.array([x, y + h * .6, z]), col, .72, 1.14, 1.5, sub, fl)

def crown(a, L, ctr, col, lo, hi, tile, sub=1, fl=0, floor=None):
    """leaves: smooth lumps (middle, radius); what lies inside another one is left out"""
    p0 = ico(sub); sq = np.array([1, .8, 1]); V = [p0 * (1 + .24 * Lump(int(a.r.integers(1 << 30)), 8, .8, 2.2)(p0))[..., None] * R * sq + o for o, R in L]
    for i, (o, R) in enumerate(L):
        v = V[i]; m = v.mean(1); keep = np.ones(len(v), bool)
        for j, (q, Q) in enumerate(L):
            if j != i: keep &= np.linalg.norm((m - q) / sq, axis=1) > Q * .60
        if floor is not None: keep &= v[..., 1].max(1) > floor
        n = norm(norm(v - ctr) + p0 * .8); k = a.jit(col, .08); a.add(v[keep], 'a_grass', lambda p, k=k, o=o, R=R: np.clip(k * (lo + (hi - lo) * np.clip((p[:, 1] - o[1]) / R * .5 + .5, 0, 1))[:, None], 0, 1), N=n[keep], tile=tile, fl=fl)

def bush(a, x, y, z, r, col=(.34, .46, .20), n=3, fl=0):
    L = [(np.array([x, y + r * .35, z]) + pol(i * 360 / n + a.r.uniform(-30, 30), r * .5 * (n > 1)), r * a.r.uniform(.6, .8)) for i in range(n)]; crown(a, L, np.array([x, y - r * .3, z]), col, .7, 1.12, 1.2, fl=fl, floor=y - .02)

def tuft(a, x, y, z, h=.22, n=5, col=(.44, .56, .24), w=.03, spread=.5, fl=0):
    """a few blades of grass, lit like the ground"""
    T = []; C = []
    for i in range(n):
        t = a.r.uniform(0, 6.28); d = np.array([math.sin(t), 0, math.cos(t)]); s = np.array([d[2], 0, -d[0]]); b = np.array([x, y - .01, z]) + d * a.r.uniform(0, h * .35); hh = h * a.r.uniform(.6, 1.15); T.append([b - s * w, b + s * w, b + d * hh * spread * a.r.uniform(.3, 1) + [0, hh, 0]]); c = a.jit(col, .12); C.append([c * .72, c * .72, c * 1.12])
    a.add(np.array(T), 'a_leaf', np.clip(np.array(C), 0, 1), N=np.broadcast_to([0, 1., 0], (n, 3, 3)), fl=NOCAST | fl)

def tower(a, x, z, r, h, y=0, m='a_stone', col=(.72, .68, .62), n=12, roof=None, rh=None, trim=(.80, .76, .70), slits=(0,), flag=None, merl=True, fl=0):
    """round tower with a wider crown; roof: colour of a cone"""
    a.lathe([(r * 1.14, y - .5), (r * 1.04, y + h * .16), (r, y + h * .3), (r * .97, y + h - 1.3)], n, m, col, x, 0, z, smooth=True, fl=fl); a.lathe([(r * .97, y + h - 1.3), (r * 1.18, y + h - .8)], n, 'a_plain', trim, x, 0, z, smooth=False, fl=fl); a.lathe([(r * 1.18, y + h - .8), (r * 1.18, y + h)], n, m, col, x, 0, z, smooth=True, fl=fl)
    if roof is not None:
        rh = rh or r * 2.4; a.lathe([(r * 1.42, y + h - .08), (r * 1.1, y + h + rh * .26), (0, y + h + rh)], n, 'a_roof', roof, x, 0, z, smooth=False, fl=fl); a.lathe([(r * 1.1, y + h), (r * 1.42, y + h - .08)], n, 'a_plain', (.36, .27, .2), x, 0, z, smooth=False, fl=fl); a.tube([[x, y + h + rh - .2, z], [x, y + h + rh + 1.1, z]], [.05, .03], 5, 'a_plain', GOLD, fl=fl)
        if flag is not None: q = y + h + rh + 1.05; a.patch(lambda u, v: np.stack([x + u * 1.7, q - .55 * v * (1 - u * .55) - .2 * u * .55, z + .16 * np.sin(u * 5)], 1), 4, 1, 'a_cloth', flag, flip=True, fl=fl)
    else:
        a.disc(x, y + h - .35, z, r * 1.1, n, 'a_plain', np.array(trim) * .8, fl=fl)
        if merl:
            for i in range(0, n, 2):
                with a.at(x, y, z, yaw=(i + .5) * 360 / n): w = r * 1.18 * math.tan(math.pi / n) * 1.05; a.box(-w, h, r * .86, w, h + .7, r * 1.16, m, a.jit(col, .05), bevel=.04, skip='b', fl=fl)
    for d in slits:
        for k in (.42, .68):
            with a.at(x, y, z, yaw=d): a.box(-.16, h * k - .5, r * .8, .16, h * k + .5, r * 1.02 + .03, 'a_plain', trim, skip='z', fl=fl); a.quad([-.07, h * k - .4, r * 1.02 + .035], [.07, h * k - .4, r * 1.02 + .035], [.07, h * k + .4, r * 1.02 + .035], [-.07, h * k + .4, r * 1.02 + .035], 'a_plain', (.10, .08, .09), fl=fl)

def window(a, x, y, z, w, h, frame=(.40, .29, .20), glass=(.17, .17, .22), shut=None, glow=None, fl=0):
    """in a wall that looks along +z"""
    a.box(x - w / 2 - .08, y - .08, z - .02, x + w / 2 + .08, y + h + .08, z + .07, 'a_plain', frame, bevel=.02, skip='z', fl=fl); a.quad([x - w / 2, y, z + .075], [x + w / 2, y, z + .075], [x + w / 2, y + h, z + .075], [x - w / 2, y + h, z + .075], 'a_glow' if glow else 'a_plain', glow or glass, fl=fl | (RAW if glow else 0))
    a.box(x - .025, y, z + .07, x + .025, y + h, z + .10, 'a_plain', frame, skip='zbt', fl=fl); a.box(x - w / 2, y + h * .5 - .025, z + .07, x + w / 2, y + h * .5 + .025, z + .10, 'a_plain', frame, skip='zxX', fl=fl)
    if shut is not None:
        for g in (-1, 1): x0 = x + g * (w / 2 + .08); a.box(min(x0, x0 + g * w * .48), y - .05, z + .02, max(x0, x0 + g * w * .48), y + h + .05, z + .09, 'a_planks', shut, bevel=.015, skip='z', fl=fl)

def house(a, w, d, h1, h2, rh, base=(.62, .58, .54), wall=(.88, .80, .66), wood=(.36, .25, .18), roof=(.62, .30, .22), over=.28, door=True, shut=(.28, .40, .38), glow=None, ridge='x', sides='zZxX', roofm='a_roof', rth=.10, fl=0):
    """half timbered: a stone ground floor, a wider upper floor with beams; middle at the origin, front looks along +z. ridge: x or z"""
    a.box(-w / 2, -.3, -d / 2, w / 2, h1, d / 2, 'a_stone', base, skip='bt', fl=fl); W, D = w / 2 + over, d / 2 + over; a.box(-W, h1, -D, W, h1 + h2, D, 'a_plaster', wall, skip='t', fl=fl)
    def face(L):
        """beams on a wall of half width L at z = 0"""
        kw = dict(skip='z', fl=fl); a.box(-L - .03, h1 - .05, -.05, L + .03, h1 + .17, .07, 'a_plain', wood, **kw); a.box(-L, h1 + h2 - .2, -.05, L, h1 + h2, .06, 'a_plain', wood, **kw); a.box(-L, h1 + h2 * .48, -.05, L, h1 + h2 * .48 + .12, .045, 'a_plain', wood, **kw); n = max(2, round(L * 2 / 1.1))
        for i in range(n + 1): x = -L + .08 + (2 * L - .16) * i / n; a.box(x - .08, h1 + .15, -.05, x + .08, h1 + h2 - .18, .055, 'a_plain', a.jit(wood, .06), skip='zbt', fl=fl)
        for g in (-1, 1): a.beam([g * (L - .15), h1 + .2, .02], [g * (L - .15 - 2 * L / n), h1 + h2 * .5, .02], .12, 'a_plain', wood, caps=False, h=.06, up=(0, 0, 1), fl=fl)
        for i in range(1, n - 1, 2): x = -L + .08 + (2 * L - .16) * (i + .5) / n; window(a, x, h1 + h2 * .52, .03, .5, .62, frame=wood, shut=shut if n < 5 else None, glow=glow, fl=fl)
    for s, yaw, L, o in (('Z', 0, W, D), ('z', 180, W, D), ('X', 90, D, W), ('x', 270, D, W)):
        if s in sides:
            with a.at(yaw=yaw):
                with a.at(z=o): face(L)
    if door: a.box(-.55, 0, d / 2, .55, 2.05, d / 2 + .08, 'a_plain', wood, bevel=.02, skip='zb', fl=fl); a.box(-.44, 0, d / 2 + .05, .44, 1.94, d / 2 + .11, 'a_planks', (.44, .28, .18), skip='zb', fl=fl); [window(a, x, 1.0, d / 2, .6, .7, frame=wood, glow=glow, fl=fl) for x in ((-w * .33, w * .33) if w > 3.6 else ())]
    with a.at(yaw=0 if ridge == 'x' else 90):
        A, B = (W, D) if ridge == 'x' else (D, W); a.gable(-A, A, -B, B, h1 + h2, rh, .32 if roofm == 'a_roof' else .5, m=roofm, col=roof, endcol=wall, th=rth, fl=fl)
        for g in (-1, 1):                              # beams in the gables
            x = g * (A + .03); a.beam([x, h1 + h2, 0], [x, h1 + h2 + rh - .25, 0], .14, 'a_plain', wood, caps=False, h=.05, up=(1, 0, 0), fl=fl)
            for q in (-1, 1): a.beam([x, h1 + h2 + .1, q * B * .75], [x, h1 + h2 + rh * .55, 0], .12, 'a_plain', wood, caps=False, h=.05, up=(1, 0, 0), fl=fl)

def fence(a, p, q, h=1.0, rails=2, every=1.5, col=OLD, r=.055, fl=0):
    """rough posts and rails from p to q (x, y, z)"""
    p, q = np.asarray(p, 'f8'), np.asarray(q, 'f8'); n = max(1, round(np.linalg.norm(q - p) / every)); pts = [p + (q - p) * i / n for i in range(n + 1)]
    for v in pts: t = a.r.uniform(-.05, .05, 2); a.tube([v - [0, .2, 0], v + [t[0], h * a.r.uniform(.98, 1.15), t[1]]], [r * 1.25, r], 5, 'a_bark', a.jit(col, .1), caps=True, fl=fl)
    for i in range(n):
        for k in range(rails): y = h * (.92 - k * .42); o = a.r.uniform(-.04, .04, 2); d = norm(pts[i + 1] - pts[i]) * .12; a.tube([pts[i] - d + [0, y + o[0], 0], pts[i + 1] + d + [0, y + o[1], 0]], [r * .8, r * .7], 5, 'a_bark', a.jit(col, .1), caps=True, fl=fl)

PM = {}
def still(a, name, x=0, y=0, z=0, yaw=0, scale=1, tint=(.70, .16, .14), fl=0, skip=()):
    """a prop as part of the baked scenery"""
    if not PM:
        for l in open(os.path.join(os.path.dirname(os.path.dirname(findmesh('prop/anvil'))), 'materials.txt')):
            w = l.split()
            if w and w[0][0] != '#': PM[w[0]] = (w[1], w[2] if len(w) > 2 else '-', w[3:])
    with a.at(x, y, z, yaw=yaw, scale=scale):
        for m, P, N, C, T, _ in readmesh(findmesh('prop/' + name))[0]:
            b = m.split('.')[0]; tex, mc, flags = PM.get(b, ('-', '-', []))
            if b in skip: continue
            C = C[..., :3] * (np.array(tint) if '.' in m else 1); mean = texmean(tex) if tex != '-' else np.ones(3)
            if 'emissive' in flags: a.add(P, 'a_glow', C, N=N, fl=RAW | FIX | fl); continue
            if tex == '-' or mc != '-': a.add(P, 'a_plain', np.clip(C * mean, 0, 1), N=N, fl=FIX | fl); continue
            if b not in MATS: mat(b, tex, 1, ' '.join(flags))
            a.add(P, b, np.clip(C * mean, 0, 1), N=N, uv=T, fl=FIX | fl)

def arrow(a, p, d, l=.75, col=(.80, .74, .62), fl=0):
    """stuck in something at p, pointing along d"""
    p = np.asarray(p, 'f8'); d = norm(d); b = p - d * l; a.beam(p, b, .022, 'a_plain', (.55, .40, .26), caps=False, fl=fl | NOCAST); x = norm(np.cross(d, [0, 1, .1])); y = np.cross(d, x)
    for v in (x, y): a.add([[b + v * .055, b - v * .055, b + d * .20 - v * .03], [b + v * .055, b + d * .20 - v * .03, b + d * .20 + v * .03]], 'a_leaf', col, N=np.broadcast_to([0, 1., 0], (2, 3, 3)), fl=fl | NOCAST)

def ground(a, r0, r1, height, m='a_grass', col=(.45, .55, .25), n=48, rings=8, pow_=1.6, a0=0, a1=360, smooth=True, fl=0, shape=None, **k):
    """land around the arena from r0 to r1; height(x, z) and col may be functions of the points; shape(angle in degrees) -> factor of r0"""
    def f(u, v):
        t = np.radians(a0 + (1 - u) * (a1 - a0)); i = r0 * (shape(np.degrees(t) % 360) if shape else 1); r = i + (r1 - i) * v ** pow_; x, z = np.sin(t) * r, np.cos(t) * r; return np.stack([x, height(x, z), z], 1)
    a.patch(f, n, rings, m, col, smooth=smooth, fl=fl, flip=False, **k)
def boxshape(hx, hz, r0):
    """shape for ground(): a rectangle inside"""
    return lambda d: 1 / np.maximum(np.maximum(np.abs(np.sin(np.radians(d))) / hx, np.abs(np.cos(np.radians(d))) / hz), 1e-6) / r0

def floorrect(a, x0, z0, x1, z1, holes=(), m='a_stone', y=0, **k):
    """floor for the light picture with rectangular holes (x0, z0, x1, z1)"""
    X = sorted({x0, x1, *[h[0] for h in holes], *[h[2] for h in holes]}); Z = sorted({z0, z1, *[h[1] for h in holes], *[h[3] for h in holes]})
    for i in range(len(X) - 1):
        for j in range(len(Z) - 1):
            cx, cz = (X[i] + X[i + 1]) / 2, (Z[j] + Z[j + 1]) / 2
            if not any(h[0] < cx < h[2] and h[1] < cz < h[3] for h in holes): a.quad([X[i], y, Z[j + 1]], [X[i + 1], y, Z[j + 1]], [X[i + 1], y, Z[j]], [X[i], y, Z[j]], m, fl=FLOOR, **k)

def pit(a, x0, z0, x1, z1, depth, m='a_dirt', col=(.42, .33, .27), bottom=(.10, .08, .09), rim=None):
    """sides and bottom of a hole in the floor; the sides get darker below"""
    f = lambda p: mix(np.array(bottom), col, step(-depth, 0, p[:, 1]) ** .8); d = -depth
    a.quad([x0, d, z0], [x1, d, z0], [x1, 0, z0], [x0, 0, z0], m, f, fl=FIX); a.quad([x1, d, z1], [x0, d, z1], [x0, 0, z1], [x1, 0, z1], m, f, fl=FIX); a.quad([x0, d, z1], [x0, d, z0], [x0, 0, z0], [x0, 0, z1], m, f, fl=FIX); a.quad([x1, d, z0], [x1, d, z1], [x1, 0, z1], [x1, 0, z0], m, f, fl=FIX)
    a.quad([x0, d, z1], [x1, d, z1], [x1, d, z0], [x0, d, z0], m, bottom, fl=FIX)
    if rim is not None:
        w = .16; [a.box(*b, 'a_plain', a.jit(rim, .06), bevel=.03, skip='b') for b in ((x0 - w, -.1, z0 - w, x1 + w, .07, z0), (x0 - w, -.1, z1, x1 + w, .07, z1 + w), (x0 - w, -.1, z0, x0, .07, z1), (x1, -.1, z0, x1 + w, .07, z1))]

def skull(a, x, y, z, s=.11, yaw=0, col=(.80, .74, .62), pitch=0):
    with a.at(x, y, z, yaw=yaw, pitch=pitch):
        p = ico(1); q = p * [.88, 1, 1.08] * s; q[..., 1] = np.where(p[..., 1] < -.1, q[..., 1] * .72, q[..., 1]); k = p.mean(1)[:, 1] > -.75; a.add(q[k] + [0, s * .8, 0], 'a_plain', a.jit(col, .06), N=norm(p)[k], fl=FIX); a.box(-s * .52, 0, s * .25, s * .52, s * .5, s * .98, 'a_plain', np.array(col) * .9, bevel=s * .15, skip='bz', fl=FIX)

def candles(a, x, y, z, n=5, r=.22, h=.22, watt=9, light=True, halo=.5, wax=(.93, .86, .68), torch=None, col=(1, .58, .24)):
    """a group of candles with one lamp in the bake; torch: size of a living flame on the tallest"""
    top = 0
    for i in range(n):
        d = pol(i * 360 / max(1, n - 1) + a.r.uniform(-20, 20), 0 if i == 0 else r * a.r.uniform(.6, 1)); k = h * (1.35 if i == 0 else a.r.uniform(.35, 1.0)); w = .032 * a.r.uniform(.85, 1.3); p = np.array([x, y, z]) + d; a.lathe([(w * 1.5, 0), (w, .02), (w * .95, k), (0, k - .004)], 5, 'a_plain', lambda q, k=k, y0=p[1]: np.clip(mix(np.array(wax) * .8, np.array(wax) * 1.1, step(0, k, q[:, 1] - y0)), 0, 1), *p, fl=NOCAST | FIX)
        if i or not torch: b = p + [0, k + .005, 0]; a.lathe([(.004, 0), (.017, .03), (.010, .065), (0, .105)], 4, 'a_glow', lambda q, y0=b[1]: mix(np.array([1, .62, .18]), np.array([1, .93, .62]), step(.02, .08, q[:, 1] - y0)), *b, smooth=False, fl=RAW | FIX | NOCAST)
        top = max(top, k)
    q = a.O[-1] + a.M[-1] @ np.array([x, y + top, z])
    if torch: a.line('torch %.2f %.2f %.2f %.2f' % (*(a.O[-1] + a.M[-1] @ np.array([x, y + h * 1.35, z])), torch))
    if light: a.lamp(q[0], q[1] + .22, q[2], col, watt, .10)
    if halo: c = np.array([x, y + top + .05, z + r + .02]); a.puff(c, [halo, 0, 0], [0, halo, 0], np.array([.30, .15, .05]))

def cobweb(a, p, u, v, col=(.30, .32, .40)):
    """thin threads in a corner p between the directions u and v"""
    p, u, v = map(lambda t: np.asarray(t, 'f8'), (p, u, v)); n = np.cross(u, v)
    for t in (0, .25, .5, .75, 1): e = p + u * math.cos(t * 1.57) + v * math.sin(t * 1.57); a.beam(p, e, .008, 'a_plain', col, caps=False, fl=NOCAST | FIX)
    for k in (.35, .6, .85): q = [p + (u * math.cos(t) + v * math.sin(t)) * k * (.93 if i % 2 else 1) for i, t in enumerate(np.linspace(0, 1.57, 5))]; [a.beam(q[i], q[i + 1], .007, 'a_plain', col, caps=False, fl=NOCAST | FIX) for i in range(4)]

def chain(a, p, q, sag=0, w=.13, col=(.50, .48, .52), n=None, fl=0):
    """a chain as two crossed strips with a picture of links"""
    p, q = np.asarray(p, 'f8'), np.asarray(q, 'f8'); n = n or (8 if sag else max(1, int(np.linalg.norm(q - p) / 3))); t = np.linspace(0, 1, n + 1); pts = p + (q - p) * t[:, None] - np.array([0, 1, 0]) * (sag * 4 * t * (1 - t))[:, None]; ln = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))]) / (w * 2)
    d = norm(q - p); x = norm(np.cross(d, [.13, 0, 1] if abs(d[2]) < .9 else [0, 1, 0])); y = np.cross(d, x)
    for k, v in enumerate((x, y)):
        T, U = [], []
        for i in range(n): a0, b0 = pts[i], pts[i + 1]; o = k * .5; T += [[a0 - v * w / 2, a0 + v * w / 2, b0 + v * w / 2], [a0 - v * w / 2, b0 + v * w / 2, b0 - v * w / 2]]; U += [[[0, ln[i] + o], [1, ln[i] + o], [1, ln[i + 1] + o]], [[0, ln[i] + o], [1, ln[i + 1] + o], [0, ln[i + 1] + o]]]
        a.add(np.array(T), 'a_chain', col, uv=np.array(U), N=np.broadcast_to(norm(np.cross(d, v) + [0, .5, 0]), (len(T), 3, 3)), fl=NOCAST | fl)

def flow(a, path, w, m='a_lava', col=(1, .92, .85), fl=RAW | FIX | NOCAST):
    """a ribbon of something that flows along the points; the picture moves with it"""
    path = np.asarray(path, 'f8'); d = norm(np.gradient(path, axis=0)); ln = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]) / MATS[m][1]; T, U = [], []; W = np.broadcast_to(w, (len(path),)); side = np.cross([0, 1., 0], d); side = norm(np.where(np.linalg.norm(side, axis=1, keepdims=True) > .2, side, np.cross([0, 0, 1.], d)))
    for i in range(len(path) - 1):
        a0, a1, b0, b1 = path[i] - side[i] * W[i] / 2, path[i] + side[i] * W[i] / 2, path[i + 1] - side[i + 1] * W[i + 1] / 2, path[i + 1] + side[i + 1] * W[i + 1] / 2; u = W[i] / MATS[m][1] / 2; v0, v1 = -ln[i], -ln[i + 1]
        T += [[a0, a1, b1], [a0, b1, b0]]; U += [[[-u, v0], [u, v0], [u, v1]], [[-u, v0], [u, v1], [-u, v1]]]
    T = np.array(T); U = np.array(U); f = np.cross(T[0, 1] - T[0, 0], T[0, 2] - T[0, 0]); 
    if f[1] < -1e-6: T, U = T[:, ::-1], U[:, ::-1]
    a.add(T, m, col, uv=U, fl=fl)

def gear(a, r, th, teeth=12, m='a_plain', col=(.42, .38, .38), spokes=5, fl=0):
    """a cog wheel in the plane z = 0, front towards +z"""
    n = teeth * 2; t = np.arange(n) * 2 * math.pi / n; R = r * .86; q = lambda rr, k, z: [math.sin(t[k % n]) * rr, math.cos(t[k % n]) * rr, z]
    for k in range(n):
        o = r if k % 2 else R; i = r * .64; F = [[q(o, k, th / 2), q(o, k + 1, th / 2), q(i, k + 1, th / 2), q(i, k, th / 2)], [q(o, k, -th / 2), q(o, k + 1, -th / 2), q(o, k + 1, th / 2), q(o, k, th / 2)], [q(i, k, -th / 2), q(i, k + 1, -th / 2), q(i, k + 1, th / 2), q(i, k, th / 2)]]
        for f, nn in zip(F, ([0, 0, 1], q(1, k, 0), [-v for v in q(1, k, 0)])): f = np.array(f); c = np.cross(f[1] - f[0], f[2] - f[0]) @ np.array(nn); a.quad(*(f if c > 0 else f[::-1]), m, col, fl=fl)
        if k % 2: e = np.array([q(r, k, -th / 2), q(r, k, th / 2), q(R, k, th / 2), q(R, k, -th / 2)]); a.quad(*e[::-1], m, col, fl=fl); e = np.array([q(r, k + 1, -th / 2), q(R, k + 1, -th / 2), q(R, k + 1, th / 2), q(r, k + 1, th / 2)]); a.quad(*e[::-1], m, col, fl=fl)
    for k in range(spokes): s = k * 2 * math.pi / spokes; a.beam([0, 0, 0], [math.sin(s) * r * .7, math.cos(s) * r * .7, 0], r * .14, m, col, h=th * .7, up=(0, 0, 1), caps=False, fl=fl)
    with a.at(pitch=90): a.lathe([(r * .22, -th * .5), (r * .22, th * .7), (r * .08, th * .8), (0, th * .8)], 8, m, np.array(col) * 1.1, smooth=False, fl=fl)

def bunting(a, p, q, sag=.6, n=9, cols=(RED, CREAM, (.85, .50, .16), CREAM), size=.32, fl=0):
    """a rope with small flags from p to q"""
    p, q = np.asarray(p, 'f8'), np.asarray(q, 'f8'); t = np.linspace(0, 1, n + 1); pts = p + (q - p) * t[:, None] - np.array([0, 1, 0]) * (sag * 4 * t * (1 - t))[:, None]
    for i in range(n):
        a.beam(pts[i], pts[i + 1], .022, 'a_plain', (.45, .36, .27), caps=False, fl=fl | NOCAST); m, d = (pts[i] + pts[i + 1]) / 2, (pts[i + 1] - pts[i]) * .36; tip = m + [a.r.uniform(-.04, .04), -size * 1.35, a.r.uniform(-.04, .04)]; a.add([[m - d, tip, m + d]], 'a_cloth', a.jit(cols[i % len(cols)], .06), fl=fl | NOCAST)

def lantern(a, x, y, z, s=.16, watt=5, col=(1, .72, .34), lamp=True):
    """a small light that hangs at y"""
    a.beam([x, y + s * 2.2, z], [x, y + s * 1.2, z], .02, 'a_plain', IRON, caps=False, fl=NOCAST); a.lathe([(s * .95, s * 1.0), (0, s * 1.6)], 4, 'a_plain', IRON, x, y, z, smooth=False, phase=45, fl=FIX); a.lathe([(s * .55, 0), (s * .70, s * 1.0)], 4, 'a_glow', col, x, y, z, smooth=False, phase=45, fl=RAW | FIX | NOCAST); a.lathe([(s * .4, -s * .2), (s * .75, 0)], 4, 'a_plain', IRON, x, y, z, smooth=False, phase=45, fl=FIX); a.puff([x, y + s * .5, z], [s * 3, 0, 0], [0, s * 3, 0], np.array([.20, .11, .04]))
    if lamp: a.lamp(*(a.O[-1] + a.M[-1] @ [x, y - .1, z]), (1, .6, .26), watt, .15)

def windmill(a, h=9, r=2.3, spin=20, wall=(.88, .80, .66), cap=(.50, .33, .24), wood=(.42, .30, .21), sail=(.92, .86, .72), fl=0):
    """front towards +z"""
    a.lathe([(r * 1.1, -.6), (r, 1.4), (r * .72, h)], 8, 'a_plaster', wall, 0, 0, 0, smooth=False, fl=fl); a.lathe([(r * 1.16, -.6), (r * 1.06, 1.35)], 8, 'a_stone', (.62, .57, .52), 0, 0, 0, smooth=False, fl=fl); a.lathe([(r * .98, h - .1), (r * .8, h + 1.0), (0, h + 2.0)], 8, 'a_roof', cap, 0, 0, 0, smooth=False, fl=fl)
    for y in (2.6, 5.4): window(a, 0, y, r * (1 - .28 * y / h) * .92 + .02, .55, .8, frame=wood, fl=fl)
    a.box(-.55, 0, r * .9, .55, 2.0, r * 1.05 + .12, 'a_planks', wood, bevel=.03, skip='zb', fl=fl); a.tube([[0, h + .3, 0], [0, h + .3, r + .5]], .16, 6, 'a_plain', wood, caps=True, fl=fl)
    for k in range(4):
        with a.at(0, h + .3, r + .35, roll=spin + 90 * k):
            L = h * .74; a.beam([0, 0, 0], [0, L, 0], .14, 'a_plain', wood, fl=fl); a.quad([.06, L * .2, .04], [L * .24, L * .2, .04], [L * .24, L * .97, .04], [.06, L * .97, .04], 'a_cloth', sail, fl=fl)
            for i in range(6): y = L * (.2 + .154 * i); a.beam([0, y, .06], [L * .25, y, .06], .06, 'a_plain', wood, caps=False, fl=fl)
            a.beam([L * .245, L * .2, .06], [L * .245, L * .97, .06], .06, 'a_plain', wood, caps=False, fl=fl)

SNOW = (.93, .95, .99); ICE = (.66, .82, .93)
def snowcap(a, x0, z0, x1, z1, y, h=.14, over=.06, n=None, fl=0):
    """soft snow on something flat: a round cushion that hangs over a little"""
    n = n or max(2, int((x1 - x0) / .6)); x0 -= over; x1 += over; z0 -= over; z1 += over; k = Lump(int(a.r.integers(1 << 30)), 6, .5, 1.6); w = min(h * .9, (z1 - z0) * .45); q = np.array([0, 0, .5, 1, 1]); g = np.array([-.30, .45, 1.15, .45, -.30]); ex = min(h * .9 / (x1 - x0), .3); us = np.concatenate([[0, 0], np.linspace(ex, 1 - ex, n + 1), [1, 1]]); ug = np.concatenate([[-.30, .30], np.ones(n + 1), [.30, -.30]])
    def f(u, v):
        i = np.round(u * (len(us) - 1)).astype(int); j = np.round(v * 4).astype(int); end = (i < 2) | (i > n + 2); x = x0 + (x1 - x0) * us[i]; z = z1 + (z0 - z1) * q[j]; rim = np.minimum(g[j], np.where(end, ug[i], 9)); b = np.where((rim > 0), 1 + .40 * k(np.stack([x, 0 * x + y, z], 1)), 1); return np.stack([x, y + h * rim * b, z], 1)
    a.patch(f, n + 4, 4, 'a_snow', SNOW, smooth=True, fl=fl)

def drift(a, x, z, rx, rz, h, yaw=0, y=0, n=12, m='a_snow', col=SNOW, fl=0):
    """a soft heap"""
    k = Lump(int(a.r.integers(1 << 30)), 6, .4, 1.4)
    def f(u, v): t = u * 2 * np.pi; r = 1 - v; w = 1 + .22 * k(np.stack([np.sin(t), 0 * t, np.cos(t)], 1)); return np.stack([np.sin(t) * r * rx * w, y - .02 + h * (1 - r ** 2) ** 1.4 + 0 * r, np.cos(t) * r * rz * w], 1)
    with a.at(x, 0, z, yaw=yaw): a.patch(f, n, 4, m, col, smooth=True, fl=fl)

def icicles(a, x0, x1, y, z, n=8, l=.35, fl=0):
    for i in range(n): x = a.r.uniform(x0, x1); k = l * a.r.uniform(.35, 1.2); w = .012 + k * .06; a.lathe([(.002, -k), (w, 0)], 4, 'a_plain', a.jit(ICE, .05), x, y, z + a.r.uniform(-.03, .03), fl=FIX | NOCAST | fl)

def ruin(a, x0, x1, hs, z0, z1, y0=0, m='a_stone', col=(.6, .6, .64), snow=True, back=True, fl=0, out=6, cap=.16):
    """a broken wall that looks along +z; hs: heights of its parts from x0 to x1"""
    n = len(hs); w = (x1 - x0) / n
    for i, h in enumerate(hs):
        xa, xb = x0 + w * i, x0 + w * (i + 1); lo = [hs[i - 1] if i else 0, hs[i + 1] if i + 1 < n else 0]; a.quad([xa, y0, z1], [xb, y0, z1], [xb, h, z1], [xa, h, z1], m, col, fl=fl)
        if back: a.quad([xb, y0, z0], [xa, y0, z0], [xa, h, z0], [xb, h, z0], m, col, fl=fl)
        if lo[0] < h: b = max(y0, lo[0]); a.quad([xa, b, z0], [xa, b, z1], [xa, h, z1], [xa, h, z0], m, col, fl=fl)
        if lo[1] < h: b = max(y0, lo[1]); a.quad([xb, b, z1], [xb, b, z0], [xb, h, z0], [xb, h, z1], m, col, fl=fl)
        a.quad([xa, h, z1], [xb, h, z1], [xb, h, z0], [xa, h, z0], 'a_plain', np.array(col) * 1.05, fl=fl)
        if snow and h > y0 + .1: snowcap(a, xa, z0, xb, z1, h, cap, .04, 2, fl=fl)
    if out:
        for _ in range(out):
            i = int(a.r.integers(n)); h = hs[i] - y0
            if h > .8: ww = min(w * .8, a.r.uniform(.4, .75)); x = a.r.uniform(x0 + w * i, x0 + w * (i + 1) - ww); y = y0 + a.r.uniform(.15, h - .5); a.box(x, y, z1 - .05, x + ww, y + .28, z1 + a.r.uniform(.03, .07), m, a.jit(col, .08), bevel=.03, skip='z', tile=3, fl=fl)

def cliff(a, p, q, y0, y1, seed=1, nu=30, nv=6, depth=2.5, lean=.25, m='a_rock', col=(.50, .46, .48), dark=.55, tile=6, top=None, fl=FIX):
    """a rock face from p to q (x, z); the left hand side when one walks from p to q is the air. top: colour of the edge above (grass, snow)"""
    p, q = np.asarray(p, 'f8'), np.asarray(q, 'f8'); d = (q - p) / np.linalg.norm(q - p); o = np.array([d[1], -d[0]]); L = Lump(seed, 12, .05, .22); L2 = Lump(seed + 1, 12, .25, .9)
    def f(u, v):
        b = p + (q - p) * u[:, None]; y = y0 + (y1 - y0) * v; k = np.stack([b[:, 0], y * .8, b[:, 1]], 1); w = depth * (L(k) * 1.2 + .45 * L2(k)) + lean * (y1 - y) ; w = np.where(v > .999, depth * L(k) * 1.0, w); return np.stack([b[:, 0] + o[0] * w, y + (v > .999) * .3 * L2(k), b[:, 1] + o[1] * w], 1)
    c = np.array(col); a.patch(f, nu, nv, m, lambda v: np.clip(mix(c * dark, c, step(y0, y1, v[:, 1])) * (1 + .12 * L2(v))[:, None], 0, 1) if top is None else np.where((v[:, 1] > y1 - .6)[:, None], np.array(top), np.clip(mix(c * dark, c, step(y0, y1, v[:, 1])) * (1 + .12 * L2(v))[:, None], 0, 1)), flip=False, tile=tile, fl=fl)

def flame(a, x, y, z, s=1.0):
    a.lathe([(.02 * s, 0), (.10 * s, .10 * s), (.06 * s, .28 * s), (0, .48 * s)], 5, 'a_glow', lambda p: mix(np.array([1, .50, .12]), np.array([1, .90, .50]), step(y + .32 * s, y + .06 * s, p[:, 1])), x, y, z, smooth=False, fl=RAW | FIX | NOCAST)

def pennant(a, x, y, z, l=1.6, w=.5, col=RED, yaw=90, wave=.14, tip=True, fl=0):
    """a long flag that blows from the pole at x, z towards yaw"""
    d = pol(yaw, 1); s = pol(yaw + 90, 1); a.patch(lambda u, v: np.array([x, y, z]) + d * (u * l)[:, None] + s * (wave * u * np.sin(u * 7 + y))[:, None] + np.array([0, 1, 0]) * (-(v * w) * (1 - (.75 if tip else 0) * u) - .25 * w * u - .10 * l * u * u)[:, None], 6, 1, 'a_cloth', col, smooth=True, fl=fl)

def trunk(a, x, z, r, h, y=0, col=(.36, .29, .24), n=8, roots=5, lean=None, fl=0, top=.55):
    """a big old tree without its crown"""
    q = a.r.uniform(-.05, .05, 2) * h if lean is None else np.asarray(lean); L = Lump(int(a.r.integers(1 << 30)), 6, .3, 1.2); ys = np.array([-.3, .25, .9, 2.4, h * .6, h]) if h > 5 else np.array([-.3, .25, .9, h * .6, h]); rs = np.interp(ys, [-.3, .25, .9, 2.4, h], [r * 1.75, r * 1.42, r * 1.12, r, r * top]); t = np.clip(ys / h, 0, 1)
    p = np.stack([x + q[0] * t ** 1.4, y + ys, z + q[1] * t ** 1.4], 1); a.tube(p, rs, n, 'a_bark', a.jit(col, .10), fl=fl)
    for i in range(roots): d = pol(i * 360 / roots + a.r.uniform(-22, 22), 1); l = r * a.r.uniform(1.9, 2.9); a.tube([np.array([x, y + r * 1.15, z]) + d * r * .75, np.array([x, y + r * .42, z]) + d * r * 1.45, np.array([x, y - .06, z]) + d * l], [r * .42, r * .30, r * .07], 5, 'a_bark', a.jit(col, .10), fl=fl)
    return p

def branch(a, p, q, r, col=(.34, .27, .23), up=.3, n=5, fl=0): p, q = np.asarray(p, 'f8'), np.asarray(q, 'f8'); m = (p + q) / 2 + [0, up, 0]; a.tube([p, m, q], [r, r * .7, r * .25], n, 'a_bark', col, fl=fl)

def fern(a, x, y, z, s=.6, n=6, col=(.30, .42, .20), fl=0):
    T, C = [], []; o = np.array([x, y, z])
    for i in range(n):
        d = pol(i * 360 / n + a.r.uniform(-18, 18), 1); w = np.array([d[2], 0, -d[0]]) * s * .13; l = s * a.r.uniform(.75, 1.15); p1 = o + d * l * .45 + [0, l * .52, 0]; p2 = o + d * l + [0, l * a.r.uniform(.12, .35), 0]; c = a.jit(col, .12); T += [[o - w * .3, o + w * .3, p1 + w], [o - w * .3, p1 + w, p1 - w], [p1 - w, p1 + w, p2]]; C += [[c * .6, c * .6, c], [c * .6, c, c], [c, c, c * 1.2]]
    a.add(np.array(T), 'a_leaf', np.clip(np.array(C), 0, 1), N=np.broadcast_to(norm([0, 1, .0]), (len(T), 3, 3)), fl=NOCAST | fl)

def aframe(a, w=2.4, l=3.2, h=1.9, col=(.72, .62, .46), stripe=None, glow=None, flap=.35, fl=0):
    """a tent of two slopes, the open end looks along +z; glow: colour of the light inside"""
    n = 6
    for g in (-1, 1):
        f = lambda u, v, g=g: np.stack([g * (w / 2 * v + .05 * np.sin(v * np.pi) * -1), h * (1 - v) - .10 * np.sin(np.pi * v) - .07 * np.sin(np.pi * u) * (1 - v), l / 2 - l * u], 1); c = (lambda p: np.where((np.floor((p[:, 2] + l / 2) / (l / n) + .5).astype(int) % 2 == 0)[:, None], np.array(col), np.array(stripe))) if stripe is not None else (lambda p: np.array(col) * (.82 + .18 * step(0, h, p[:, 1]))[:, None])
        a.patch(f, n, 3, 'a_cloth', c, smooth=True, flip=g > 0, fl=fl)
        a.add([[[g * w / 2, 0, l / 2], [g * w * flap / 2, 0, l / 2 + .12], [0, h, l / 2]]] if g > 0 else [[[0, h, l / 2], [g * w * flap / 2, 0, l / 2 + .12], [g * w / 2, 0, l / 2]]], 'a_cloth', np.array(col) * .9, fl=fl); a.beam([g * w * .56, -.05, l / 2 + .02], [-g * .10, h * 1.13, l / 2 + .02], .06, 'a_plain', WOOD, fl=fl); a.beam([g * w * .56, -.05, -l / 2 - .02], [-g * .10, h * 1.13, -l / 2 - .02], .06, 'a_plain', WOOD, fl=fl)
        for z in (l / 2, 0, -l / 2): a.beam([g * w * .47, .16, z], [g * (w / 2 + .55), 0, z * 1.05], .018, 'a_plain', (.62, .54, .42), caps=False, fl=fl | NOCAST); a.beam([g * (w / 2 + .55), -.05, z * 1.05], [g * (w / 2 + .62), .14, z * 1.05], .04, 'a_plain', WOOD, fl=fl | NOCAST)
    a.add([[[-w / 2, 0, -l / 2], [0, h, -l / 2], [w / 2, 0, -l / 2]]], 'a_cloth', np.array(col) * .85, fl=fl); a.beam([0, h + .02, -l / 2 - .2], [0, h + .02, l / 2 + .25], .06, 'a_plain', WOOD, fl=fl)
    if glow is not None: a.lamp(*(a.O[-1] + a.M[-1] @ [0, h * .42, -l * .1]), glow, 16, .15); a.box(-w * .36, 0, -l * .42, w * .10, .14, l * .22, 'a_plain', (.48, .26, .20), bevel=.05, skip='b', fl=fl | FIX)
