"""Drawing kit for the interface pictures (ui_*.py): shapes as short strings, distance fields, forged metal and parchment from height maps,
saving with dithering for the console's 16 bit formats. Everything is drawn larger (SS times) and made small at the end.

Outlines are strings of points "x,y x,y ~x,y": plain points are corners, ~ makes the line run through smoothly. Units are those of the canvas."""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image, ImageDraw
SHOTS = '/tmp/shots/props'; SRC = SHOTS + '/src'; os.makedirs(SRC, exist_ok=True)
sin, cos, pi = math.sin, math.cos, math.pi

# ------------------------------------------------------------------ outlines
def pts(s, steps=9):
    """string (or list of (x, y, smooth)) -> list of points of the closed line"""
    if not isinstance(s, str): return [(p[0], p[1]) for p in s]
    q = [(float(a.lstrip('~').split(',')[0]), float(a.split(',')[1]), a[0] == '~') for a in s.split()]; n = len(q); out = []
    def tan(i, d):
        a, b, c = q[i - 1], q[i], q[(i + 1) % n]
        if b[2]: return ((c[0] - a[0]) * .5, (c[1] - a[1]) * .5)
        o = q[(i + d) % n]; return ((o[0] - b[0]) * d, (o[1] - b[1]) * d)
    for i in range(n):
        a, b = q[i], q[(i + 1) % n]; out.append((a[0], a[1]))
        if not (a[2] or b[2]): continue
        ta, tb = tan(i, 1), tan((i + 1) % n, -1); L = math.hypot(b[0] - a[0], b[1] - a[1])
        def lim(t):
            l = math.hypot(*t) or 1; k = min(1, L * 1.15 / l); return (t[0] * k, t[1] * k)
        ta, tb = lim(ta), lim(tb)
        for j in range(1, steps):
            t = j / steps; h = (2 * t**3 - 3 * t * t + 1, t**3 - 2 * t * t + t, -2 * t**3 + 3 * t * t, t**3 - t * t)
            out.append(tuple(a[k] * h[0] + ta[k] * h[1] + b[k] * h[2] + tb[k] * h[3] for k in (0, 1)))
    return out

def path(s):
    """the same for an open line"""
    q = s.split(); e = q[-1].lstrip('~'); f = q[0].lstrip('~'); d = lambda a, b, k: '%g,%g' % tuple(float(u) + (float(u) - float(v)) * k for u, v in zip(a.split(','), b.split(',')))
    P = pts(' '.join(q + [d(e, q[-2].lstrip('~'), .5), d(f, q[1].lstrip('~'), .5)])); e = tuple(float(a) for a in e.split(',')); k = max(i for i, p in enumerate(P) if math.hypot(p[0] - e[0], p[1] - e[1]) < 1e-6); return P[:k + 1]

def arc(cx, cy, r, a0=0, a1=360, n=None, ry=None):
    """points on a circle, degrees, 0 = right, 90 = down"""
    n = n or max(4, int(abs(a1 - a0) / 8)); return [(cx + r * cos(math.radians(a0 + (a1 - a0) * i / n)), cy + (ry or r) * sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]

class Ink:
    """a mask, w x h units, ss dots to a unit. fill and cut shapes; .m() gives 0..1"""
    def __init__(s, w, h, ss=8):
        s.w, s.h, s.ss = w, h, ss; s.im = Image.new('L', (int(w * ss), int(h * ss)), 0); s.d = ImageDraw.Draw(s.im); s.M = (1, 0, 0, 0, 1, 0); s.val = 255
    def at(s, x=0, y=0, k=1, rot=0, flip=False):
        """the following shapes are moved, scaled, turned (degrees, about their 0,0)"""
        c, n = cos(math.radians(rot)) * k, sin(math.radians(rot)) * k; f = -1 if flip else 1; s.M = (c * f, -n, x, n * f, c, y); return s
    def tr(s, P): a, b, c, d, e, f = s.M; return [((a * x + b * y + c) * s.ss, (d * x + e * y + f) * s.ss) for x, y in P]
    def fill(s, P, v=1):
        P = s.tr(pts(P)); s.d.polygon(P, fill=int(v * 255)); return s
    def cut(s, P): return s.fill(P, 0)
    def sym(s, P, v=1, c=32):
        """the shape and its mirror image about x = c"""
        P = pts(P); s.fill(P, v); return s.fill([(2 * c - x, y) for x, y in P], v)
    def dot(s, x, y, r, v=1, ry=None): return s.fill(arc(x, y, r, 0, 360, 40, ry), v)
    def ring(s, x, y, r, w, v=1): s.dot(x, y, r + w / 2, v); return s.dot(x, y, r - w / 2, 0)
    def line(s, P, w, v=1, close=False, w1=None, cap=True):
        """a stroke; P as an outline (open unless close); w1: width at the end"""
        if isinstance(P, str): Q = pts(P) if close else path(P)
        else: Q = list(P)
        if close: Q = Q + [Q[0]]
        n = len(Q); w1 = w if w1 is None else w1; W = [(w + (w1 - w) * i / max(1, n - 1)) / 2 for i in range(n)]
        for i in range(n - 1):
            (x0, y0), (x1, y1) = Q[i], Q[i + 1]; L = math.hypot(x1 - x0, y1 - y0)
            if L < 1e-9: continue
            nx, ny = -(y1 - y0) / L, (x1 - x0) / L; a, b = W[i], W[i + 1]
            s.fill([(x0 + nx * a, y0 + ny * a), (x1 + nx * b, y1 + ny * b), (x1 - nx * b, y1 - ny * b), (x0 - nx * a, y0 - ny * a)], v)
            if i or cap: s.dot(x0, y0, a, v)
        if cap: s.dot(*Q[-1], W[-1], v)
        return s
    def m(s): return np.asarray(s.im, 'f4') / 255

# ------------------------------------------------------------------ pictures as numbers
def down(a, k):
    """k times smaller; with 4 channels the colours are weighted by the alpha"""
    h, w = a.shape[0] // k * k, a.shape[1] // k * k; a = a[:h, :w]
    if a.ndim == 3 and a.shape[2] == 4:
        p = a[..., :3] * a[..., 3:]; p = down(p, k); al = down(a[..., 3], k); return np.dstack([p / np.maximum(al, 1e-6)[..., None], al])
    return a.reshape(h // k, k, w // k, k, *a.shape[2:]).mean((1, 3), dtype='f4')

def blur(a, r):
    """soft, r in dots, edges repeated"""
    if a.ndim == 3: return np.dstack([blur(a[..., i], r) for i in range(a.shape[2])])
    k = max(1, int(round(r * .75)))
    for _ in range(3):
        for ax in (0, 1):
            p = np.pad(a, [(k + 1, k) if i == ax else (0, 0) for i in (0, 1)], 'edge'); c = np.cumsum(p, ax, dtype='f8'); n = a.shape[ax]
            a = ((np.take(c, range(2 * k + 1, 2 * k + 1 + n), ax) - np.take(c, range(0, n), ax)) / (2 * k + 1)).astype('f4')
    return a

def dist(m, R):
    """how far (dots) each place is from the nearest place where m > .5, at most R"""
    on = m > .5; h, w = m.shape; big = R + 1; g = np.where(on, 0, big).astype('f4')
    for y in range(1, h): g[y] = np.minimum(g[y], g[y - 1] + 1)
    for y in range(h - 2, -1, -1): g[y] = np.minimum(g[y], g[y + 1] + 1)
    g = np.minimum(g, big) ** 2; d = g.copy()
    for k in range(1, int(R) + 1):
        d[:, k:] = np.minimum(d[:, k:], g[:, :-k] + k * k); d[:, :-k] = np.minimum(d[:, :-k], g[:, k:] + k * k)
    return np.minimum(np.sqrt(d), R)
def inside(m, R): return dist(1 - m, R)

def noise(w, h, fx, fy, seed, repeat=False):
    r = np.random.RandomState(seed); fx, fy = max(1, int(fx)), max(1, int(fy)); g = r.rand(fy + 2, fx + 2).astype('f4') * 2 - 1
    if repeat: g[fy] = g[0]; g[:, fx] = g[:, 0]
    x = np.arange(w) * fx / w; y = np.arange(h) * fy / h; xi = x.astype(int); yi = y.astype(int); u = (x - xi).astype('f4'); v = (y - yi).astype('f4'); u = u * u * (3 - 2 * u); v = (v * v * (3 - 2 * v))[:, None]
    a, b, c, d = g[np.ix_(yi, xi)], g[np.ix_(yi, xi + 1)], g[np.ix_(yi + 1, xi)], g[np.ix_(yi + 1, xi + 1)]; return (a * (1 - u) + b * u) * (1 - v) + (c * (1 - u) + d * u) * v
def fbm(w, h, fx, fy, seed, n=4, repeat=False): return sum(noise(w, h, fx * 2**k, fy * 2**k, seed + k * 17, repeat) * .5**k for k in range(n)) / 1.5
def cells(w, h, n, seed):
    """distance to the nearest and second nearest of n points (in dots), number of the nearest"""
    r = np.random.RandomState(seed); y, x = np.mgrid[0:h, 0:w].astype('f4'); a = np.full((h, w), 1e9, 'f4'); b = a.copy(); k = np.zeros((h, w), int)
    for i, (px, py) in enumerate(r.rand(n, 2) * (w, h)):
        d = np.hypot(x - px, y - py); near = d < a; b = np.where(near, a, np.minimum(b, d)); a = np.where(near, d, a); k[near] = i
    return a, b, k
def step(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def lerp(a, b, t):
    a, b = np.asarray(a, 'f4'), np.asarray(b, 'f4'); t = np.asarray(t, 'f4')
    return a + (b - a) * (t[..., None] if t.ndim == 2 else t)

LIGHT = np.array((-.46, -.70, .55)); LIGHT = LIGHT / np.linalg.norm(LIGHT)
IRON = (.265, .275, .31); STEEL = (.60, .62, .67); GOLD = (.86, .60, .20); BLOOD = (.60, .055, .05); PAPER = (.86, .76, .56); INKC = (.10, .075, .07); COPPER = (.66, .36, .22)

_dn = {}
def _dents(seed):
    """hammer marks, a piece of 128 units that repeats, 2 dots to a unit, height 0..3"""
    if seed % 4 not in _dn:
        n = 256; r = np.random.RandomState(seed % 4); y, x = np.mgrid[0:n, 0:n].astype('f4'); a = np.full((n, n), 1e9, 'f4'); b = a.copy()
        for px, py in r.rand(630, 2) * n:
            dx = np.abs(x - px); dy = np.abs(y - py); d = np.hypot(np.minimum(dx, n - dx), np.minimum(dy, n - dy)); near = d < a; b = np.where(near, a, np.minimum(b, d)); a = np.where(near, d, a)
        _dn[seed % 4] = blur(np.minimum((b - a) * 2, 3.0), 2).astype('f4')
    return _dn[seed % 4]

def forge(h, base, ss, seed=1, hammer=.5, wear=.85, dirt=.7, gloss=.5, scratch=.3, rust=0):
    """colour picture of a metal height map (h in units, ss dots per unit): warm light from the upper left, cool sky, worn bright edges, dirt in corners"""
    H, W = h.shape; k = ss
    if hammer:
        t = _dents(seed); f = np.tile(t, (H // k // 128 + 2, W // k // 128 + 2)); f = np.asarray(Image.fromarray(f).resize((f.shape[1] * k // 2, f.shape[0] * k // 2), Image.BILINEAR))[:H, :W]; h = h + f * .10 * hammer + fbm(W, H, W / k / 3, H / k / 3, seed + 3, 2) * .10 * hammer
    gy, gx = np.gradient(h * k); n = np.dstack([-gx, -gy, np.ones_like(h)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
    dif = np.clip(n @ LIGHT, 0, 1); sky = np.clip(-n[..., 1] * .5 + .5, 0, 1); hv = LIGHT + np.array((0, 0, 1)); hv = hv / np.linalg.norm(hv); sp = np.clip(n @ hv, 0, 1) ** 22
    c = h - blur(h, 1.3 * k); c2 = h - blur(h, .55 * k); edge = step(.10, .45, c2 / .5); cav = step(.05, .9, -c)
    base = np.asarray(base, 'f4'); base = base if base.ndim == 3 else np.ones((H, W, 1), 'f4') * base
    nz = fbm(W, H, W / k / 9, H / k / 9, seed + 7, 4); base = base * (1 + nz * .22)[..., None]
    if rust: base = lerp(base, np.array((.36, .17, .09)) * (1 + nz[..., None] * .4), step(.05, .5, nz) * rust)
    if scratch:
        st = noise(W, H, W / k / 14, H / k * 1.4, seed + 9); st = np.exp(-(st / .035) ** 2) * step(-.1, .5, noise(W, H, W / k / 8, H / k / 6, seed + 11)); base = base * (1 + st * scratch * .6)[..., None]
    col = base * (dif[..., None] * np.array((1.42, 1.28, 1.06)) + sky[..., None] * np.array((.30, .36, .48)) + .13) + sp[..., None] * np.array((1, .92, .78)) * gloss * (.35 + base.mean(2, keepdims=True))
    lit = np.minimum(base * 1.9 + .16, 1) * (.55 + .6 * dif[..., None]); col = lerp(col, lit, np.clip(edge * wear * (1 + nz * .8), 0, 1))
    return np.clip(col * (1 - cav * dirt)[..., None], 0, 1)

def bevel(m, w, ss, kind='round', R=None):
    """height (units) that rises over w units from the edge of the mask. kind: round, flat (chisel), step"""
    d = inside(m, (R or w) * ss + 1) / ss; t = np.clip(d / w, 0, 1); return (np.sqrt(np.clip(1 - (1 - t) ** 2, 0, 1)) if kind == 'round' else t) * w * (.8 if kind == 'round' else .6) * (m > .5)

def paper(w, h, seed=5, base=PAPER, k=1.0, scale=1.0):
    """parchment: fibres, stains, uneven tone. scale: size of the pattern (1: 256 dots are about a hand)"""
    s = 256 * scale; f = fbm(w, h, w / s * 5, h / s * 4, seed, 4); g = fbm(w, h, w / s * 22, h / s * 40, seed + 40, 3); c = np.ones((h, w, 1), 'f4') * np.asarray(base, 'f4')
    c = c * (1 + f * .13 * k + g * .055 * k)[..., None]; st = fbm(w, h, w / s * 2.2, h / s * 2.2, seed + 80, 3); e = np.exp(-((st - .16) / .035) ** 2) * .5 + step(.10, .5, st)
    c = lerp(c, c * np.array((.82, .69, .50)), np.clip(e, 0, 1) * .50 * k); fl = noise(w, h, w / s * 90, h / s * 90, seed + 90); return np.clip(lerp(c, c * np.array((.70, .55, .38)), step(.80, .95, fl) * .6 * k), 0, 1)

def over(dst, src, a):
    """src (colour or picture) over the 4 channel picture dst with alpha a"""
    a = np.clip(np.asarray(a, 'f4'), 0, 1); s = np.asarray(src, 'f4'); al = a + dst[..., 3] * (1 - a); c = (s * a[..., None] + dst[..., :3] * (dst[..., 3] * (1 - a))[..., None]) / np.maximum(al, 1e-6)[..., None]
    return np.dstack([c, al]).astype('f4')
def empty(w, h, c=(0, 0, 0)): a = np.zeros((h, w, 4), 'f4'); a[..., :3] = c; return a
def shadow(m, dx, dy, r): return blur(np.roll(np.roll(m, int(dy), 0), int(dx), 1), r)

# ------------------------------------------------------------------ saving
def dither(a, bits):
    """error diffusion to so many bits, in place of plain rounding: soft shades stay soft. a: h x w x c, 0..1"""
    n = 2 ** bits - 1; a = np.array(a, 'f8') * n; h, w = a.shape[:2]; out = np.zeros_like(a); e = np.zeros((w + 2, a.shape[2])); 
    for y in range(h):
        nx = np.zeros_like(e); r = np.zeros(a.shape[2]); row = a[y]
        for x in range(w):
            v = row[x] + r + e[x + 1]; q = np.minimum(np.maximum(np.rint(v), 0), n); out[y, x] = q; d = np.clip(v - q, -.7, .7); r = d * .4375; nx[x] += d * .1875; nx[x + 1] += d * .3125; nx[x + 2] += d * .0625
        e = nx
    return out / n
def bayer(a, bits):
    """ordered dithering, fast; for noise-free masks"""
    b = np.array([[0]]); 
    for _ in range(3): b = np.block([[4 * b, 4 * b + 2], [4 * b + 3, 4 * b + 1]])
    n = 2 ** bits - 1; h, w = a.shape[:2]; t = np.tile((b + .5) / 64 - .5, (h // 8 + 1, w // 8 + 1))[:h, :w]; t = t[..., None] if a.ndim == 3 else t; q = a * n; return np.clip(np.rint(q + np.where(np.abs(q - np.rint(q)) < .02, 0, t * .9)), 0, n) / n

def bleed(a, n=4):
    """gives clear dots the colour of their neighbours, so that filtering makes no dark or white rims"""
    c = a[..., :3] * (a[..., 3:] > .02); w = (a[..., 3] > .02).astype('f4')
    for _ in range(n):
        s = sum(np.roll(np.roll(c * w[..., None], y, 0), x, 1) for x in (-1, 0, 1) for y in (-1, 0, 1)); k = sum(np.roll(np.roll(w, y, 0), x, 1) for x in (-1, 0, 1) for y in (-1, 0, 1)); new = (w == 0) & (k > 0)
        c = np.where(new[..., None], s / np.maximum(k, 1)[..., None], c); w = np.where(new, 1, w)
    return np.dstack([c, a[..., 3]])

ATLAS = {}
def cell(tex, name, x, y, w, h, *window): ATLAS.setdefault(tex, []).append((name, x, y, w, h, *window))
def cells(tex):
    """writes ui/<tex>.txt: name x y w h of each picture in the texture, in dots, and the window of a frame if it has one"""
    import ll
    with open(ll._path('ui/' + tex, '.txt'), 'w') as f: f.write('# ui/%s.tex: name x y w h in dots\n' % tex if len(ATLAS[tex][0]) < 6 else '# ui/%s.tex: name x y w h in dots, then the window x0 y0 x1 y1 inside it (0 0 0 0: none)\n' % tex); [f.write(' '.join(str(v) for v in r) + '\n') for r in ATLAS[tex]]
def cmpr(a, rounds=3):
    """h x w x 4 (0..1) -> bytes of GX CMPR; alpha under .5 becomes a hole. The converter behind ll.texture forgets the alpha of this format
    (clear dots come out black), so this one is our own; the same method as in arena_kit.py: principal axis, then least squares."""
    h, w = a.shape[:2]; B = a.reshape(h // 8, 2, 4, w // 8, 2, 4, 4).transpose(0, 3, 1, 4, 2, 5, 6).reshape(-1, 16, 4); X = B[..., :3].astype('f8'); on = B[..., 3] >= .5; hole = ~on.all(1); n = np.maximum(on.sum(1), 1)[:, None]; W = on[..., None]
    M = (X * W).sum(1) / n; D = (X - M[:, None]) * W; C = np.einsum('bki,bkj->bij', D, D) + np.eye(3) * 1e-9; ax = np.linalg.eigh(C)[1][:, :, 2]; t = np.einsum('bki,bi->bk', D, ax); lo = np.where(on, t, 9).min(1), np.where(on, t, -9).max(1); E0 = M + ax * lo[1][:, None]; E1 = M + ax * lo[0][:, None]
    q = lambda c: (np.rint(np.clip(c[:, 0], 0, 1) * 31).astype(int) << 11) | (np.rint(np.clip(c[:, 1], 0, 1) * 63).astype(int) << 5) | np.rint(np.clip(c[:, 2], 0, 1) * 31).astype(int); u = lambda c: np.stack([(c >> 11) / 31, (c >> 5 & 63) / 63, (c & 31) / 31], 1); best = None
    for _ in range(rounds):
        c0, c1 = q(E0), q(E1); sw = np.where(hole, c0 > c1, c0 < c1); c0, c1 = np.where(sw, c1, c0), np.where(sw, c0, c1); four = c0 > c1; f = four[:, None]; x, y = u(c0), u(c1)
        P = np.stack([x, y, np.where(f, (x * 5 + y * 3) / 8, (x + y) / 2), np.where(f, (x * 3 + y * 5) / 8, 9)], 1); d = ((X[:, :, None] - P[:, None]) ** 2).sum(3); i = d.argmin(2); i = np.where(on, i, 3); er = (np.take_along_axis(d, i[..., None], 2)[..., 0] * on).sum(1)
        if best is None: best = [er, c0, c1, i]
        else: g = er < best[0]; best = [np.where(g, er, best[0]), np.where(g, c0, best[1]), np.where(g, c1, best[2]), np.where(g[:, None], i, best[3])]
        k = np.where(f, np.array([1, 0, .625, .375])[i], np.array([1, 0, .5, 0])[i]) * on; j = (1 - np.where(f, np.array([1, 0, .625, .375])[i], np.array([1, 0, .5, 0])[i])) * on; aa, bb, ab = (k * k).sum(1), (j * j).sum(1), (k * j).sum(1); det = aa * bb - ab * ab; ok = det > 1e-6; det = np.where(ok, det, 1)[:, None]; U, V = (X * k[..., None]).sum(1), (X * j[..., None]).sum(1)
        E0 = np.where(ok[:, None], (U * bb[:, None] - V * ab[:, None]) / det, x); E1 = np.where(ok[:, None], (V * aa[:, None] - U * ab[:, None]) / det, y)
    _, c0, c1, i = best; o = np.zeros((len(B), 8), 'u1'); o[:, 0], o[:, 1], o[:, 2], o[:, 3] = c0 >> 8, c0 & 255, c1 >> 8, c1 & 255; o[:, 4:] = (i.reshape(-1, 4, 4) * np.array([64, 16, 4, 1])).sum(2); return o.tobytes()

DONE = []
def save(name, a, fmt='RGB5A3', mips=False, wrap=False):
    """writes ui/<name>.tex and the picture for the contact sheets"""
    import ll
    a = np.clip(np.asarray(a, 'f4'), 0, 1); Image.fromarray((a * 255 + .5).astype('u1')).save('%s/ui_%s.png' % (SRC, name)); DONE.append(name)
    if fmt == 'RGB5A3' and a.ndim == 3 and a.shape[2] == 4:
        a = bleed(a); al = a[..., 3]; solid = al >= .93; c5 = bayer(a[..., :3], 5); c4 = bayer(a[..., :3], 4); a = np.dstack([np.where(solid[..., None], c5, c4), np.where(solid, 1, np.minimum(bayer(al, 3), 6 / 7.))])
    elif fmt == 'RGB5A3': a = bayer(a, 5)
    if fmt == 'CMPR':
        import struct
        a = a if a.shape[2] == 4 else np.dstack([a, np.ones(a.shape[:2], 'f4')]); h, w = a.shape[:2]; assert not mips and w % 8 == 0 and h % 8 == 0; b = cmpr(bleed(a, 6))
        with open(ll._path('ui/' + name, '.tex'), 'wb') as f: f.write(struct.pack('>4sHHBBBB', b'LLTX', w, h, 14, 1, 1 if wrap else 0, 0).ljust(32, b'\0')); f.write(b)
        print('%-34s %d x %d CMPR with holes, 1 level, %d KB' % ('ui/' + name, w, h, len(b) // 1024)); return
    ll.texture('ui/' + name, a, fmt, mips, wrap)

def view(a, bg=(.36, .39, .46), k=1):
    """the picture on a plain or checked ground, k times larger"""
    a = np.asarray(a, 'f4'); a = np.dstack([a] * 3) if a.ndim == 2 else a; h, w = a.shape[:2]
    if a.shape[2] == 4: y, x = np.mgrid[0:h, 0:w]; g = np.asarray(bg) * (1 + .12 * ((x // 16 + y // 16) % 2)[..., None]); a = a[..., :3] * a[..., 3:] + g * (1 - a[..., 3:])
    return np.kron(a, np.ones((k, k, 1), 'f4')) if k > 1 else a
def png(name, a): Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype('u1')).save(name if name.startswith('/') else SHOTS + '/' + name)
