"""Roads of the story: rooms joined by narrow necks, walked from the first to the last. A theme (way_<name>.py) says what the borders are made of.
  W = Way('w_turnip', rooms=[(x0, z0, x1, z1) ..], necks=[...], mouths=[...], half, centre)
rooms: where people fight; necks: between room i and i + 1, a door stands in the middle; mouths: short dead ends, enemies come out of them.
The game reads from the description file: `room x0 z0 x1 z1` in order, `door x z yaw width` for each neck, bounds of all of them, `gate` in each mouth."""
from arena_lib import *

class Way:
    def __init__(s, name, title, rooms, necks, mouths, seed=1, pad=3.0):
        R = rooms + necks + mouths; x0, z0, x1, z1 = min(r[0] for r in R), min(r[1] for r in R), max(r[2] for r in R), max(r[3] for r in R)
        s.rooms, s.necks, s.mouths, s.all = rooms, necks, mouths, R; s.box = (x0, z0, x1, z1); s.half = max(x1 - x0, z1 - z0) / 2 + pad
        s.a = a = Arena(name, seed, half=s.half); a.centre = ((x0 + x1) / 2, (z0 + z1) / 2); a.line('title ' + title); a.low = -9
        for r in rooms: a.line('room %.2f %.2f %.2f %.2f' % r)
        for r in R: a.line('bound box %.2f %.2f %.2f %.2f' % r)
        s.doors = []
        for i, (x0, z0, x1, z1) in enumerate(necks):
            q, r = rooms[i], rooms[i + 1]; d = np.array([(r[0] + r[2]) / 2 - (q[0] + q[2]) / 2, (r[1] + r[3]) / 2 - (q[1] + q[3]) / 2]); long_ = z1 - z0 if (x0 < q[2] - .01 and x1 > q[0] + .01 and not (x0 >= q[2] - 1.2 or x1 <= q[0] + 1.2)) else None
            alongz = long_ is not None; yaw = (0 if d[1] > 0 else 180) if alongz else (90 if d[0] > 0 else 270); w = (x1 - x0) if alongz else (z1 - z0)
            s.doors.append(((x0 + x1) / 2, (z0 + z1) / 2, yaw, w)); a.line('door %.2f %.2f %.0f %.2f' % s.doors[-1])
        s.gates = []
        for m in mouths:
            c = np.array([(m[0] + m[2]) / 2, (m[1] + m[3]) / 2]); q = min(rooms, key=lambda r: np.hypot(*(np.clip(c, [r[0], r[1]], [r[2], r[3]]) - c))); t = np.clip(c, [q[0], q[1]], [q[2], q[3]]); d = t - c
            yaw = (90 if d[0] > 0 else 270) if abs(d[0]) > abs(d[1]) else (0 if d[1] > 0 else 180); o = pol(yaw, 1); far = c - o[[0, 2]] * ((m[2] - m[0]) if yaw % 180 else (m[3] - m[1])) / 2; s.gates.append((c[0], c[1], yaw, m, far)); a.line('gate %.2f 0 %.2f %.0f' % (*(c - o[[0, 2]] * .3), yaw))
        s.edges = s.border(); s.used = []
    def inside(s, x, z, r=0): return any(q[0] - r < x < q[2] + r and q[1] - r < z < q[3] + r for q in s.all)
    def dist(s, X, Z):
        """metres to the walkable ground, 0 on it"""
        return np.min([np.hypot(np.maximum(0, np.maximum(q[0] - X, X - q[2])), np.maximum(0, np.maximum(q[1] - Z, Z - q[3]))) for q in s.all], 0)
    def edge(s, X, Z):
        """metres from the border, inside of it"""
        return np.max([np.minimum(np.minimum(X - q[0], q[2] - X), np.minimum(Z - q[1], q[3] - Z)) for q in s.all], 0)
    def border(s):
        """the outline as straight pieces: (middle x, z, yaw looking inwards, length)"""
        xs = sorted({round(v, 3) for q in s.all for v in (q[0], q[2])}); zs = sorted({round(v, 3) for q in s.all for v in (q[1], q[3])}); E = []
        ins = lambda x, z: s.inside(x, z)
        for i, x in enumerate(xs):
            run = None
            for g, yaw in ((1, 90), (-1, 270)):
                run = None
                for k in range(len(zs)):
                    on = k < len(zs) - 1 and ins(x + g * .01, (zs[k] + zs[k + 1]) / 2) and not ins(x - g * .01, (zs[k] + zs[k + 1]) / 2)
                    if on and run is None: run = zs[k]
                    if not on and run is not None: E.append((x, (run + zs[k]) / 2, yaw, zs[k] - run)); run = None
        for z in zs:
            for g, yaw in ((1, 0), (-1, 180)):
                run = None
                for k in range(len(xs)):
                    on = k < len(xs) - 1 and ins((xs[k] + xs[k + 1]) / 2, z + g * .01) and not ins((xs[k] + xs[k + 1]) / 2, z - g * .01)
                    if on and run is None: run = xs[k]
                    if not on and run is not None: E.append(((run + xs[k]) / 2, z, yaw, xs[k] - run)); run = None
        return E
    def mouth(s, x, z):
        """is this piece the far end of a mouth?"""
        return any(abs(x - g[4][0]) < .05 and abs(z - g[4][1]) < .05 for g in s.gates)
    def room(s, x, z, w, want):
        """how deep something of width w can stand behind the border at the origin of the current place without reaching walkable ground again. x, z, yaw given by at()"""
        M, O = s.a.M[-1], s.a.O[-1]
        for d in np.arange(want, .2, -.25):
            ok = True
            for u in np.linspace(-w / 2 + .05, w / 2 - .05, 5):
                for v in np.arange(.1, d + .01, .25):
                    p = O + M @ np.array([x + u, 0, z - v]); ok &= not s.inside(p[0], p[2], -.02) and not any(q[0] < p[0] < q[2] and q[1] < p[2] < q[3] for q in s.used)
                if not ok: break
            if ok: return float(d)
        return 0.
    def take(s, x, w, d, z=0):
        """this ground behind the border is built on now"""
        M, O = s.a.M[-1], s.a.O[-1]; p, q = O + M @ np.array([x - w / 2, 0, z]), O + M @ np.array([x + w / 2, 0, z - d]); s.used.append((min(p[0], q[0]), min(p[2], q[2]), max(p[0], q[0]), max(p[2], q[2])))
    def floor(s, m, margin=2.2, cell=2.0, tile=None):
        x0, z0, x1, z1 = s.box; nx, nz = int(math.ceil((x1 - x0 + 2 * margin) / cell)), int(math.ceil((z1 - z0 + 2 * margin) / cell))
        for i in range(nx):
            for j in range(nz):
                x, z = x0 - margin + i * cell, z0 - margin + j * cell
                if s.dist(np.array(x + cell / 2), np.array(z + cell / 2)) < margin + cell * .5: s.a.quad([x, 0, z + cell], [x + cell, 0, z + cell], [x + cell, 0, z], [x, 0, z], m, fl=FLOOR, **({'tile': tile} if tile else {}))
    def walk(s, fn):
        """fn(length, mouth) for every piece of the border; the origin is its middle, +z looks inwards, x runs along it"""
        for x, z, yaw, l in s.edges:
            with s.a.at(x, 0, z, yaw=yaw): fn(l, s.mouth(x, z))
    def bake(s, budget=30000, size=1024, spp=24):
        a = s.a; a.part = lambda c: np.argmin([np.hypot(np.maximum(0, np.maximum(q[0] - c[:, 0], c[:, 0] - q[2])), np.maximum(0, np.maximum(q[1] - c[:, 2], c[:, 2] - q[3]))) for q in s.rooms], 0); a.weight = lambda c: 1 / (1 + s.dist(c[:, 0], c[:, 2]) / 2.5); budget = max(budget, int(1.12 * sum(len(r[0]) for r in a.rows))); a.bake(budget=budget, near=s.half * 1.5, rounds=3, spp=64, floorsize=size, floorspp=spp, first=3.2, minedge=.4); a.save()

def flat_window(a, x, y, w, h, frame, glass, shut=None, glow=None):
    """a window of few triangles on a wall that looks along +z at z = 0"""
    a.box(x - w / 2 - .07, y - .08, 0, x + w / 2 + .07, y + h + .07, .05, 'a_plain', frame, skip='z')
    a.quad([x - w / 2, y, .055], [x + w / 2, y, .055], [x + w / 2, y + h, .055], [x - w / 2, y + h, .055], 'a_glow' if glow else 'a_plain', glow or glass, **(dict(fl=RAW | NOCAST) if glow else {})); a.quad([x - .025, y, .06], [x + .025, y, .06], [x + .025, y + h, .06], [x - .025, y + h, .06], 'a_plain', frame, fl=NOCAST)
    if shut is not None:
        for g in (-1, 1): a.box(x + g * (w / 2 + .10) - (w * .5 if g < 0 else 0), y - .04, 0, x + g * (w / 2 + .10) + (w * .5 if g > 0 else 0), y + h + .03, .06, 'a_planks', shut, skip='z')
def home(a, w, d, h1, h2, rh, base, wall, wood, roof, shut=None, glow=None, sign=False, upper=True, roofm='a_roof'):
    """the front of a house, for streets: looks along +z, about 250 triangles; the sides are plain"""
    D = d / 2; o = .26 if upper else 0; a.box(-w / 2, -.1, -D, w / 2, h1, D, 'a_stone', base, skip='bz')
    H = h1 + (h2 if upper else 0); W = w / 2 + o
    if upper: a.box(-W, h1, -D, W, H, D + o, 'a_plaster', wall, skip='tz')
    with a.at(z=D + o):
        y0 = h1 if upper else h1 - .2; a.box(-W - .02, y0 - .04, 0, W + .02, y0 + .16, .07, 'a_plain', wood, skip='z')
        if upper:
            a.box(-W, H - .18, 0, W, H, .06, 'a_plain', wood, skip='z'); n = max(2, round(2 * W / 1.5))
            for i in range(n + 1): x = -W + .09 + (2 * W - .18) * i / n; a.box(x - .08, h1 + .16, 0, x + .08, H - .18, .055, 'a_plain', a.jit(wood, .08), skip='zbt')
            for g in (-1, 1): a.beam([g * (W - .15), h1 + .2, .02], [g * (W - .15 - 2 * W / n), H - .3, .02], .12, 'a_plain', wood, caps=False, h=.05, up=(0, 0, 1))
            for i in range(0 if n < 3 else 1, n if n < 3 else n - 1): flat_window(a, -W + .09 + (2 * W - .18) * (i + .5) / n, h1 + h2 * .38, .55, .75, wood, (.16, .17, .24), shut, glow if a.r.random() < .6 else None)
    with a.at(z=D):
        k = a.r.choice([-1, 1]) * w * .2; a.box(k - .58, 0, 0, k + .58, 2.1, .08, 'a_plain', wood, skip='zb'); a.box(k - .45, 0, .02, k + .45, 1.96, .11, 'a_planks', shut if shut is not None else (.44, .28, .18), skip='zb'); a.box(k - .7, 0, 0, k + .7, .14, .45, 'a_stone', base, skip='zb')
        if w > 3.8: flat_window(a, -k * 1.3, .95, .75, .85, wood, (.14, .15, .20), None, glow)
        if sign: a.beam([k + 1, h1 - .2, 0], [k + 1, h1 - .2, 1.0], .07, 'a_plain', wood); a.box(k + .97, h1 - .95, .25, k + 1.03, h1 - .3, .95, 'a_planks', (.62, .46, .24), bevel=.01)
    A, B = W + .22, D + o + .3
    for g in (1, -1): a.patch(lambda u, v, g=g: np.stack([(u * 2 - 1) * A * g, H - .12 + (rh + .12) * v, g * B * (1 - v)], 1), 3, 2, roofm, roof)
    a.quad([-A, H - .24, B], [A, H - .24, B], [A, H - .10, B], [-A, H - .10, B], 'a_plain', np.array(wood) * .9)
    for g in (-1, 1): P = [[g * W, H, D + o], [g * W, H, -D - o], [g * W, H + rh * .95, 0]]; a.add([P if g > 0 else P[::-1]], 'a_plaster' if upper else 'a_stone', wall if upper else base)
    a.box(w * .22, H + .3, -D * .4, w * .22 + .62, H + rh + .5, -D * .4 + .62, 'a_stone', base, skip='b')

def saddle(a, x0, x1, z0, z1, y, h, m='a_roof', col=(.62, .33, .26), end=(.36, .25, .18)):
    """a small roof, ridge along x, with a thickness"""
    zm = (z0 + z1) / 2
    for g, z in ((1, z1), (-1, z0)): a.patch(lambda u, v, g=g, z=z: np.stack([(x0 if g > 0 else x1) + (x1 - x0) * g * u, y + h * v, z + (zm - z) * v], 1), max(1, round((x1 - x0) / 1.5)), 1, m, col); a.quad(*[[x, yy, z] for x, yy in ((x0, y - .09), (x1, y - .09), (x1, y), (x0, y))][::g], 'a_plain', end)
    a.quad([x0, y - .09, z0], [x1, y - .09, z0], [x1, y - .09, z1], [x0, y - .09, z1], 'a_plain', np.array(end) * .8)
    for x, g in ((x0, -1), (x1, 1)): a.add([[[x, y - .09, z1], [x, y - .09, z0], [x, y + h, zm]][::g]], 'a_plain', end)

def panel(a, x0, x1, y0, y1, m, col, z=0, step_=1.5):
    """a plain wall with corners of its own away from skirting and pillars, so that light finds it"""
    xs = np.unique(np.round(np.concatenate([[x0, x1], np.linspace(x0 + min(.4, (x1 - x0) / 3), x1 - min(.4, (x1 - x0) / 3), max(2, round((x1 - x0) / step_)))]), 4)); ys = [y0, y0 + .55, (y0 + y1) / 2, y1 - .5, y1]
    for i in range(len(xs) - 1):
        for j in range(4): a.quad([xs[i], ys[j], z], [xs[i + 1], ys[j], z], [xs[i + 1], ys[j + 1], z], [xs[i], ys[j + 1], z], m, col)
def ceiling(a, x0, z0, x1, z1, y, m, col, step_=1.8):
    nx, nz = max(2, round((x1 - x0) / step_)), max(2, round((z1 - z0) / step_)); X, Z = np.linspace(x0, x1, nx + 1), np.linspace(z0, z1, nz + 1)
    for i in range(nx):
        for j in range(nz): a.quad([X[i], y, Z[j]], [X[i + 1], y, Z[j]], [X[i + 1], y, Z[j + 1]], [X[i], y, Z[j + 1]], m, col)
def indoors(W, H, wall, base, trim, m='a_stone', every=3.2, torches=True, fill=None, beams=(.34, .24, .18), ceil=('a_planks', (.40, .29, .22)), thin=.0, watt=60, tcol=(1, .56, .24)):
    """walls, pillars, torches and a ceiling for rooms under a roof. fill(w, k): what hangs or stands between two pillars; origin in its middle on the wall"""
    a = W.a; k = [0]
    def border(l, mouth):
        x0, x1 = -l / 2, l / 2; panel(a, x0, x1, 0, H, m, wall)
        if mouth: a.quad([x0 + .25, 0, .03], [x1 - .25, 0, .03], [x1 - .25, 2.5, .03], [x0 + .25, 2.5, .03], 'a_plain', (.05, .04, .06)); a.box(x0, 2.5, 0, x1, 2.8, .16, 'a_plain', trim, bevel=.03, skip='z'); return
        a.box(x0, 0, 0, x1, .42, .12, m, base, bevel=.03, skip='zbxX'); a.box(x0, H - .4, 0, x1, H - .12, .16, 'a_plain', trim, bevel=.03, skip='zxX'); n = max(1, round(l / every)); w = l / n
        for i in range(n + 1 if l > 2 else 0):
            x = x0 + w * i; a.box(x - .24, 0, -.1, x + .24, H, .24, m, np.array(wall) * 1.06, bevel=.04, skip='zbt'); a.box(x - .32, 0, -.1, x + .32, .5, .32, 'a_plain', trim, bevel=.04, skip='zb')
        for i in range(n if l > 2.4 else 0):
            k[0] += 1
            with a.at(x0 + w * (i + .5)):
                if fill: fill(w - .7, k[0])
            if torches and k[0] % 3 == 0:
                x = x0 + w * i + (0 if i else w); q = a.O[-1] + a.M[-1] @ np.array([x, 2.45, .46]); a.box(x - .05, 2.1, .2, x + .05, 2.2, .5, 'a_plain', (.24, .22, .24)); a.cyl(x, 2.18, .46, .06, .12, .22, 7, 'a_plain', (.24, .22, .24)); a.torch(*q, .95, watt=watt, col=tcol, out=a.M[-1] @ np.array([0, 0, 1.]))
    W.walk(border)
    for q in W.all:
        x0, z0, x1, z1 = q; small = min(x1 - x0, z1 - z0) < 3.8; h = H if not small else H - .02; ceiling(a, x0, z0, x1, z1, h, ceil[0], ceil[1])
        if not small:
            for i in range(int((z1 - z0) / 2.6)): z = z0 + 1.3 + i * 2.6; a.box(x0, H - .34, z - .14, x1, H, z + .14, 'a_planks' if ceil[0] == 'a_planks' else m, beams, skip='txX')
    for x, z, yaw, w in W.doors:
        with a.at(x, 0, z, yaw=yaw): doorway(a, w, H, m, wall, trim)
def doorway(a, w, H, m, wall, trim, top=3.05):
    """a wall with an opening across a neck; the grating in it belongs to the program"""
    a.box(-w / 2, top, -.3, w / 2, H, .3, m, wall, skip='txX'); [a.box(g * w / 2 - .16, 0, -.4, g * w / 2 + .16, top, .4, 'a_plain', trim, bevel=.05, skip='b') for g in (-1, 1)]; a.box(-w / 2 - .1, top - .02, -.42, w / 2 + .1, top + .3, .42, 'a_plain', trim, bevel=.05)
SKINS = [(.90, .70, .56), (.80, .58, .44), (.94, .78, .64), (.62, .42, .32)]
def loose_arm(a, x, y, z, yaw, col, pitch=0):
    with a.at(x, y, z, yaw=yaw, pitch=pitch): a.tube([[0, 0, 0], [0, .03, .30], [0, 0, .56]], [.055, .05, .035], 5, 'a_plain', col); a.box(-.045, -.03, .54, .045, .03, .72, 'a_plain', col, bevel=.015); a.box(-.03, -.03, -.02, .03, .03, .002, 'a_plain', (.5, .08, .07))
