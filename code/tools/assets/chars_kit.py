"""Sculpting kit for the people of Last Limb 2 (used by the other chars_*.py scripts).
Everything is written in the axes of the game: x to the figure's left, y up, z to the front, metres, reference pose.
A shape is a distance field (negative inside); shapes are melted together, turned into a fine skin, thinned to the budget,
unwrapped into one picture per set, and that picture is painted from the field itself: colour, folds, seams, shade in the
corners, light on the edges. Normals come from the field too, so few triangles look round."""
import sys, os, math, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, bpy, bmesh
import ll
CACHE = '/tmp/chars_cache'; os.makedirs(CACHE, exist_ok=True)
F4 = np.float32
def V(*a): return np.array(a, F4)

# ---------------------------------------------------------------- shapes
class F:
    """a distance field; a | b joins hard, a & b keeps what is in both, a - b cuts"""
    def __init__(s, f): s.f = f
    def __call__(s, p): return s.f(p)
    def __or__(a, b): return F(lambda p: np.minimum(a(p), b(p)))
    def __and__(a, b): return F(lambda p: np.maximum(a(p), b(p)))
    def __sub__(a, b): return F(lambda p: np.maximum(a(p), -b(p)))
    def grow(s, r): return F(lambda p: s(p) - r)
    def move(s, *d): d = V(*d); return F(lambda p: s(p - d))
    def turn(s, at, rx=0, ry=0, rz=0):
        """turned round a point, degrees; x first, then y, then z"""
        M = rotm(rx, ry, rz); at = V(*at); return F(lambda p: s((p - at) @ M + at))
    def size(s, k, at=(0, 0, 0)):
        """k: one factor or three"""
        at = V(*at); k = V(*(k if np.ndim(k) else (k, k, k))); return F(lambda p: s((p - at) / k + at) * k.min())
    def mirror(s): return F(lambda p: s(p * V(-1, 1, 1)))
    def both(s): return F(lambda p: s(np.abs(p) * V(1, 0, 0) + p * V(0, 1, 1)))
def rotm(rx=0, ry=0, rz=0):
    a, b, c = np.radians([rx, ry, rz]); ca, sa, cb, sb, cc, sc = np.cos(a), np.sin(a), np.cos(b), np.sin(b), np.cos(c), np.sin(c)
    X = np.array([[1, 0, 0], [0, ca, -sa], [0, sa, ca]]); Y = np.array([[cb, 0, sb], [0, 1, 0], [-sb, 0, cb]]); Z = np.array([[cc, -sc, 0], [sc, cc, 0], [0, 0, 1]])
    return (Z @ Y @ X).astype(F4)
def smin(a, b, k):
    if k <= 0: return np.minimum(a, b)
    h = np.maximum(k - np.abs(a - b), 0) / k; return np.minimum(a, b) - h * h * k * .25
def U(k, *fs):
    def f(p):
        d = fs[0](p)
        for g in fs[1:]: d = smin(d, g(p), k)
        return d
    return F(f)
def pair(f, k=.02): return U(k, f, f.mirror())
def I(k, *fs): return F(lambda p: -U(k, *[F(lambda q, g=g: -g(q)) for g in fs])(p))
def D(k, a, *cut):
    """a without the others, with a soft edge k"""
    def f(p):
        d = a(p)
        for g in cut: d = -smin(-d, g(p), k)
        return d
    return F(f)
def ell(c, r, rx=0, ry=0, rz=0):
    c = V(*c); r = V(*(r if np.ndim(r) else (r, r, r))); M = rotm(rx, ry, rz)
    def f(p):
        q = (p - c) @ M; k0 = np.linalg.norm(q / r, axis=1); k1 = np.linalg.norm(q / (r * r), axis=1); return np.where(k0 < 1e-3, -r.min(), k0 * (k0 - 1) / np.maximum(k1, 1e-6))
    return F(f)
def cap(a, b, ra, rb=None):
    """a stick with round ends"""
    a = V(*a); b = V(*b); rb = ra if rb is None else rb; ab = b - a; L = float(ab @ ab) + 1e-9
    def f(p): t = np.clip((p - a) @ ab / L, 0, 1); return np.linalg.norm(p - a - t[:, None] * ab, axis=1) - (ra + (rb - ra) * t)
    return F(f)
def chain(pts, rs, k=.01): return U(k, *[cap(pts[i], pts[i + 1], rs[i], rs[i + 1]) for i in range(len(pts) - 1)])
def box(c, h, r=.004, rx=0, ry=0, rz=0):
    c = V(*c); h = V(*h) - r; M = rotm(rx, ry, rz)
    def f(p): q = np.abs((p - c) @ M) - h; return np.linalg.norm(np.maximum(q, 0), axis=1) + np.minimum(q.max(1), 0) - r
    return F(f)
def cyl(a, b, r, rb=None, k=.004):
    """a stick with flat ends"""
    a = V(*a); b = V(*b); rb = r if rb is None else rb; ab = b - a; L = float(np.linalg.norm(ab)); ab = ab / L
    def f(p): t = (p - a) @ ab; e = np.linalg.norm(p - a - t[:, None] * ab, axis=1) - (r + (rb - r) * np.clip(t / L, 0, 1)); return -smin(-e, -np.maximum(-t, t - L), k)
    return F(f)
def ring(c, R, r, axis=(0, 1, 0), flat=1.0, sx=1.0):
    c = V(*c); a = V(*axis); a /= np.linalg.norm(a)
    def f(p): q = p - c; q = q * V(1 / sx, 1, 1) if sx != 1 else q; t = q @ a; e = np.linalg.norm(q - t[:, None] * a, axis=1) - R; return np.sqrt(e * e + (t / flat) ** 2) - r
    return F(f)
def plane(p0, n):
    """keeps the side the normal points away from"""
    p0 = V(*p0); n = V(*n); n /= np.linalg.norm(n); return F(lambda p: (p - p0) @ n)
def above(y): return plane((0, y, 0), (0, -1, 0))
def below(y): return plane((0, y, 0), (0, 1, 0))
def pchip(x, y, q):
    x = np.asarray(x, float); y = np.asarray(y, float); h = np.diff(x); d = np.diff(y) / h; m = np.zeros(len(x)); m[0], m[-1] = d[0], d[-1]
    for i in range(1, len(x) - 1):
        if d[i - 1] * d[i] > 0: w1 = 2 * h[i] + h[i - 1]; w2 = h[i] + 2 * h[i - 1]; m[i] = (w1 + w2) / (w1 / d[i - 1] + w2 / d[i])
    i = np.clip(np.searchsorted(x, q) - 1, 0, len(x) - 2); t = np.clip((q - x[i]) / h[i], 0, 1)
    return (2 * t ** 3 - 3 * t ** 2 + 1) * y[i] + (t ** 3 - 2 * t ** 2 + t) * h[i] * m[i] + (3 * t ** 2 - 2 * t ** 3) * y[i + 1] + (t ** 3 - t ** 2) * h[i] * m[i + 1]
def loft(keys, pw=2.0, k=.008, wob=None):
    """a body along y from cross sections (y, middle x, middle z, half width, to the front, to the back); pw 2 round .. 4 square;
    wob(angle, y) -> factor on the radius. Flat ends."""
    K = np.array(sorted(keys), float); y = np.linspace(K[0, 0], K[-1, 0], 160); T = [pchip(K[:, 0], K[:, i], y).astype(F4) for i in range(1, 6)]; y0, y1 = K[0, 0], K[-1, 0]
    def f(p):
        Y = p[:, 1]; cx, cz, rx, rf, rb = [np.interp(Y, y, t).astype(F4) for t in T]; x = p[:, 0] - cx; z = p[:, 2] - cz; rz = np.where(z > 0, rf, rb)
        if wob is not None: g = wob(np.arctan2(x, z), Y); rx = rx * g; rz = rz * g
        n = (np.abs(x / rx) ** pw + np.abs(z / rz) ** pw) ** (1 / pw); r = np.sqrt(x * x + z * z); m = np.minimum(rx, rz)
        d = np.where(n < .02, -m, r - r / np.maximum(n, .02)); e = np.maximum(y0 - Y, Y - y1); return -smin(-d, -e, k).astype(F4)
    return F(f)
def real(f, e=.002):
    """true metres: a loft measures sideways only, too much where it gets flat; needed for walls of even thickness"""
    def g(p): d = f(p); s = sum((f(p + V(*a) * e) - d) ** 2 for a in ((1, 0, 0), (0, 1, 0), (0, 0, 1))); return d / np.clip(np.sqrt(s) / e, .8, 8)
    return F(g)
def shellof(f, t):
    """the outer t metres of a shape: a hollow plate"""
    return F(lambda p: np.maximum(f(p), -f(p) - t))

def grad(f, p, e=.0012):
    g = np.stack([f(p + V(*d) * e) - f(p - V(*d) * e) for d in ((1, 0, 0), (0, 1, 0), (0, 0, 1))], 1); return g / np.maximum(np.linalg.norm(g, axis=1, keepdims=True), 1e-9)
def project(f, p, n=3, far=.02, e=.0012):
    q = p.copy()
    for _ in range(n):
        g = np.stack([f(q + V(*d) * e) - f(q - V(*d) * e) for d in ((1, 0, 0), (0, 1, 0), (0, 0, 1))], 1) / (2 * e)
        q -= np.clip(f(q) / np.maximum((g * g).sum(1), .2), -.01, .01)[:, None] * g
    m = np.linalg.norm(q - p, axis=1); k = np.minimum(1, far / np.maximum(m, 1e-9))[:, None]; return p + (q - p) * k

# ---------------------------------------------------------------- noise and masks for painting
def _h(i): i = i.astype(np.int64); n = (i[:, 0] * 374761393 + i[:, 1] * 668265263 + i[:, 2] * 2147483647) & 0xffffffff; n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff; return ((n ^ (n >> 16)) & 0xffff) / 65535.
def noise(p, f=20.):
    p = np.asarray(p) * f + 100.; i = np.floor(p); t = p - i; t = t * t * (3 - 2 * t); r = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1): r = r + _h(i + np.array([a, b, c])) * (t[:, 0] if a else 1 - t[:, 0]) * (t[:, 1] if b else 1 - t[:, 1]) * (t[:, 2] if c else 1 - t[:, 2])
    return r
def fbm(p, f=12., n=3): return sum(noise(p, f * 2 ** k) * .5 ** k for k in range(n)) / sum(.5 ** k for k in range(n))
def step(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def band(x, a, b, s=.003): return step(a - s, a + s, x) * (1 - step(b - s, b + s, x))
def line(d, w): return np.exp(-(d / w) ** 2)
def mix(a, b, t): t = np.asarray(t); t = t[:, None] if t.ndim == 1 else t; return np.asarray(a) * (1 - t) + np.asarray(b) * t
def grey(v): return np.array([v, v, v], F4)
def seg(p, a, b):
    a = V(*a); b = V(*b); ab = b - a; t = np.clip((p - a) @ ab / (ab @ ab), 0, 1); return np.linalg.norm(p - a - t[:, None] * ab, axis=1)

# ---------------------------------------------------------------- skin of a field, thinned
def _nets(f, lo, hi, h):
    """the fine net; far from the surface only a coarse grid is looked at"""
    c4 = np.ceil((hi - lo) / (4 * h)).astype(int); n = c4 * 4 + 1; ax = [lo[i] + 4 * h * np.arange(c4[i] + 1) for i in range(3)]
    G = np.stack(np.meshgrid(*ax, indexing='ij'), -1).reshape(-1, 3).astype(F4); co = f(G).reshape(c4 + 1); near = np.full(c4, 9., F4)
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1): near = np.minimum(near, np.abs(co[a:c4[0] + a, b:c4[1] + b, c:c4[2] + c]))
    on = near < 4 * h * 1.35; bi = np.stack(np.nonzero(on), 1); o5 = np.stack(np.meshgrid(*[np.arange(5)] * 3, indexing='ij'), -1).reshape(-1, 3); d = np.repeat(np.repeat(np.repeat(co, 4, 0), 4, 1), 4, 2)[:n[0], :n[1], :n[2]].copy()
    ix = (bi[:, None] * 4 + o5).reshape(-1, 3); key = np.unique(ix[:, 0] * n[1] * n[2] + ix[:, 1] * n[2] + ix[:, 2]); I3 = np.stack(np.unravel_index(key, n), 1); pts = (I3 * h + lo).astype(F4); d.reshape(-1)[key] = np.concatenate([f(pts[i:i + 200000]) for i in range(0, len(pts), 200000)])
    d = np.where(d == 0, 1e-7, d); s = d < 0; c = n - 1; num = np.zeros((*c, 3), F4); cnt = np.zeros(c, F4)
    def corner(a): return tuple(slice(o, o + m) for o, m in zip(a, c))
    for a in range(3):
        for u in (0, 1):
            for v in (0, 1):
                o = [0, 0, 0]; o[(a + 1) % 3] = u; o[(a + 2) % 3] = v; e = o.copy(); e[a] = 1; r = corner(o); w = list(r); w[a] = slice(0, c[a]); A = d[corner(o)]; B = d[tuple(slice(o[i] + (i == a), o[i] + (i == a) + c[i]) for i in range(3))]; m = (A < 0) != (B < 0); t = np.where(m, A / np.where(m, A - B, 1), 0)
                for k in range(3): num[..., k] += m * (t if k == a else o[k])
                cnt += m
    m = cnt > 0; ids = np.full(c, -1); ids[m] = np.arange(m.sum()); vert = (np.stack(np.nonzero(m), 1) + num[m] / cnt[m][:, None]) * h + lo; q = []; free = []
    for a in range(3):
        b, e = (a + 1) % 3, (a + 2) % 3; S = np.moveaxis(s, (a, b, e), (0, 1, 2)); J = np.moveaxis(ids, (a, b, e), (0, 1, 2)); x = S[:-1, 1:-1, 1:-1] != S[1:, 1:-1, 1:-1]; i, j, k = np.nonzero(x); j += 1; k += 1; fl = S[i, j, k]
        Q = np.stack([J[i, j - 1, k - 1], J[i, j, k - 1], J[i, j, k], J[i, j - 1, k]], 1); Q[~fl] = Q[~fl][:, ::-1]; q.append(Q); g = [0, 0, 0]; g[a] = i + fl; g[b] = j; g[e] = k; free.append(g[0] * n[1] * n[2] + g[1] * n[2] + g[2])      # the grid point outside, for _unpinch
    return vert.astype(F4), np.concatenate(q), np.concatenate(free)
def _unpinch(v, q, free):
    """where a wall is thinner than a cell both its sides share a corner or an edge: gives each side its own"""
    many = np.nonzero(np.bincount(q.reshape(-1), minlength=len(v)) >= 6)[0]; new = []; n = len(v)
    if not len(many): return v, q
    fi, ci = np.nonzero(np.isin(q, many)); by = {}; q = q.copy(); todo = []
    for a, b in zip(fi, ci): by.setdefault(q[a, b], []).append((a, b))
    for x, l in by.items():
        nb = [(q[a, (b + 1) % 4], q[a, (b + 3) % 4]) for a, b in l]; c = {}; g = []
        for w in nb:
            for y in w: c[y] = c.get(y, 0) + 1
        for (a, b), w in zip(l, nb):                 # groups of faces that hang together by edges at x; of four at one edge those round the same open corner
            k = {(y, free[a]) if c[y] > 2 else y for y in w}; hit = [h for h in g if h[0] & k]
            for h in hit: k |= h[0]
            g = [h for h in g if h not in hit] + [(k, sum((h[1] for h in hit), []) + [(a, b)])]
        if len(g) > 1: todo += [(x, h) for h in g]
    seen = set(); pos = v.copy()
    for x, (nb, l) in todo:
        m = pos[[y[0] if isinstance(y, tuple) else y for y in nb]].mean(0) * .5 + pos[x] * .5
        if x not in seen: seen.add(x); v[x] = m; continue
        for a, b in l: q[a, b] = n + len(new)
        new.append(m)
    return (np.concatenate([v, np.array(new, F4)]) if new else v), q
def bounds(f, lo=(-.75, -.06, -.6), hi=(.75, 2.35, .6), h=.022):
    lo = V(*lo); hi = V(*hi); ax = [np.arange(lo[i], hi[i], h) for i in range(3)]; G = np.stack(np.meshgrid(*ax, indexing='ij'), -1).reshape(-1, 3).astype(F4); d = f(G); p = G[d < h * 1.1]; return p.min(0) - h * 1.2, p.max(0) + h * 1.2
_lib = None
def thin(P, T, target, w=None, keep=.002):
    global _lib
    import ctypes, subprocess
    if _lib is None:
        src = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'chars_thin.cpp'); so = '%s/thin%d.so' % (CACHE, int(os.path.getmtime(src)))
        if not os.path.exists(so): subprocess.run(['g++', '-O2', '-std=c++17', '-shared', '-fPIC', src, '-o', so + '~'], check=True); os.replace(so + '~', so)
        _lib = ctypes.CDLL(so)
    v = np.ascontiguousarray(P, 'f8').copy(); t = np.ascontiguousarray(T, 'i4').copy(); w = np.ones(len(v)) if w is None else np.ascontiguousarray(w, 'f8'); n = np.zeros(2, 'i4'); o = np.zeros_like(t); c = ctypes
    dp = lambda a, y: a.ctypes.data_as(c.POINTER(y)); _lib.thin(len(v), dp(v, c.c_double), dp(w, c.c_double), len(t), dp(t, c.c_int), int(target), c.c_double(keep), dp(n, c.c_int), dp(o, c.c_int)); return v[:n[0]].astype(F4), o[:n[1]].astype(int)
def skin(f, tris, h=.006, sym=False, dense=None, lo=None, hi=None):
    """vertices and triangles; sym: only the half x >= 0; dense(P): how much a place matters, 1 = normal"""
    if lo is None: lo, hi = bounds(f)
    if sym: f0 = f; f = F(lambda p: f0(np.abs(p) * V(1, 0, 0) + p * V(0, 1, 1))); lo = V(-2.5 * h, lo[1], lo[2])
    v, q = _unpinch(*_nets(f, lo, hi, h))
    if sym:                                          # the grid has a column of cells round the middle: its corners lie on it; the faces to the left of it go
        v[np.abs(v[:, 0]) < h * .1, 0] = 0; x = v[q][..., 0]; q = q[(x.min(1) >= 0) & (x.max(1) > 0)]; use, q = np.unique(q, return_inverse=True); v = v[use]; q = q.reshape(-1, 4); mid = v[:, 0] == 0
    v = project(f, v, 2, h * 1.5)
    if sym: v[mid, 0] = 0; v[~mid, 0] = np.maximum(v[~mid, 0], h * .02)
    a = np.linalg.norm(v[q[:, 0]] - v[q[:, 2]], axis=1) <= np.linalg.norm(v[q[:, 1]] - v[q[:, 3]], axis=1)
    T = np.concatenate([np.where(a[:, None], q[:, [0, 1, 2]], q[:, [0, 1, 3]]), np.where(a[:, None], q[:, [0, 2, 3]], q[:, [1, 2, 3]])])
    return thin(v, T, tris / (2 if sym else 1), None if dense is None else np.maximum(dense(v), .001) * np.ones(len(v)))
_BA = np.array([(i, j, 5 - i - j) for i in range(6) for j in range(6 - i)], F4) / 5
def clear(P, T, below, gap=.003, where=None, n=14, sym=False, far=.02):
    """pushes the corners out until no triangle dips into what is worn below (flat triangles cut through round bodies); where(X): only there"""
    P0 = P; P = P.copy()
    for _ in range(n):
        fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); fn /= np.maximum(np.linalg.norm(fn, axis=1, keepdims=True), 1e-12); out = (fn * grad(below, P[T].mean(1).astype(F4))).sum(1) > .35      # not the inner side
        X = np.einsum('sk,tkc->tsc', _BA, P[T]); q = X.reshape(-1, 3); need = gap - below(q); need[need < 0] = 0; need = need * np.repeat(out, len(_BA)) * (need < .03)
        if where is not None: need = need * where(q)
        if need.max() < .0002: break
        need = need.reshape(len(T), -1); g = np.zeros((len(q), 3), F4); m = need.reshape(-1) > 0; g[m] = grad(below, q[m]); w = need[..., None] * _BA[None] / (_BA * _BA).sum(1)[None, :, None]      # samples x corners
        mv = w[..., None] * g.reshape(len(T), -1, 1, 3); k = np.argmax(w, axis=1); best = np.zeros((len(P), 3), F4); size = np.zeros(len(P), F4)
        for c in range(3):
            s_ = w[np.arange(len(T)), k[:, c], c]; v = mv[np.arange(len(T)), k[:, c], c]; o = np.argsort(s_); b = s_[o] > size[T[o, c]]; size[T[o[b], c]] = s_[o[b]]; best[T[o[b], c]] = v[o[b]]
        mid = np.abs(P[:, 0]) < 1e-6; P += best * .8; mv = P - P0; L = np.linalg.norm(mv, axis=1, keepdims=True); P = P0 + mv * np.minimum(1, far / np.maximum(L, 1e-9))
        if sym: P[mid, 0] = 0; P[:, 0] = np.maximum(P[:, 0], 0)
    return P
def normals(f, P, T, sharp=40, sym=False, outer=None):
    """per corner, from the field a little inside each triangle; joined at a vertex unless the edge there is sharp"""
    c = P[T].mean(1); X = P[T].reshape(-1, 3); C = np.repeat(c, 3, 0); d = C - X; L = np.linalg.norm(d, axis=1, keepdims=True); s = X + d * np.minimum(.22, .008 / np.maximum(L, 1e-6)); s = project(f, s, 2, .012); N = grad(f, s, .0016)
    fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); fn /= np.maximum(np.linalg.norm(fn, axis=1, keepdims=True), 1e-12); fr = np.repeat(fn, 3, 0)
    if outer: o = (fr * grad(outer, C)).sum(1) > .5; N[o] = grad(outer, project(outer, X[o] + d[o] * np.minimum(.22, .008 / np.maximum(L[o], 1e-6)), 2, .012), .0016)
    bad = (N * fr).sum(1) < .15; N[bad] = fr[bad]
    lim = math.cos(math.radians(sharp)); by = {}
    for i, v in enumerate(T.reshape(-1)): by.setdefault(v, []).append(i)
    out = N.copy()
    for v, ii in by.items():
        g = []
        for i in ii:
            for a in g:
                if (a[0] / np.linalg.norm(a[0])) @ N[i] > lim: a[0] = a[0] + N[i]; a[1].append(i); break
            else: g.append([N[i].copy(), [i]])
        for s_, l in g:
            if sym and abs(P[v, 0]) < 1e-6 and abs(s_[0]) < .6 * np.linalg.norm(s_): s_ = s_ * V(0, 1, 1)
            out[l] = s_ / np.linalg.norm(s_)
    return out.reshape(-1, 3, 3)

# ---------------------------------------------------------------- unwrapping
def unwrap(P, T, how, sym):
    """list of (faces, uv per corner in metres). how: ('cyl', a, b, seam) round the line a b; ('sph', centre, seam); ('flat', 'x' | 'y' | 'z')"""
    X = P[T]
    if how[0] == 'top':                                                            # for repeating pictures: what looks up or down laid flat
        n = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]); n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9); r = []; up, lo = n[:, 1] > .62, n[:, 1] < -.62
        for m, h, k in ((up, ('flat', 'y'), 1.), (lo, ('flat', 'y'), .35), (~up & ~lo, how[1:], 1.)):       # what looks down is hardly seen: small (no matter for repeating ones)
            i = np.nonzero(m)[0]; r += [(i[f], uv * k) for f, uv in unwrap(P, T[i], h, sym)] if len(i) else []
        return r
    if how[0] == 'flat':
        a = 'xyz'.index(how[1]); u, v = [(2, 1), (0, 2), (0, 1)][a]; n = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0])[:, a]; r = []
        for s in (n >= 0, n < 0):
            i = np.nonzero(s)[0]
            if len(i): r.append((i, np.stack([X[i][..., u], X[i][..., v]], -1)))
        return r
    if how[0] == 'face':                                                           # the front flat and fine, the rest rolled and coarse
        n = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]); n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9); fr = (n[:, 2] > how[1]) & (X.mean(1)[:, 2] > how[2]) & (X.mean(1)[:, 1] > how[3]); i = np.nonzero(fr)[0]; j = np.nonzero(~fr)[0]
        r = unwrap(P, T[j], ('cyl', (0, 0, .0), (0, 1, .0)), sym); return [(i, np.stack([X[i][..., 0], X[i][..., 1]], -1))] + [(j[f], uv * how[4]) for f, uv in r]
    if how[0] == 'cyl':
        a = V(*how[1]); b = V(*how[2]); d = b - a; d /= np.linalg.norm(d); seam = how[3] if len(how) > 3 else 180.
    else: a = V(*how[1]); d = V(0, 1, 0); seam = how[2] if len(how) > 2 else 180.
    e1 = np.cross(V(1, 0, 0) if abs(d[0]) < .9 else V(0, 1, 0), d); e1 /= np.linalg.norm(e1); e1 = e1 if e1[2] >= 0 else -e1; e2 = np.cross(d, e1); q = X - a; h = q @ d; r = q - h[..., None] * d
    th = np.arctan2(q @ e2, q @ e1); c = X.mean(1) - a; tc = np.arctan2(c @ e2, c @ e1); th = tc[:, None] + (th - tc[:, None] + np.pi) % (2 * np.pi) - np.pi; R = np.linalg.norm(r, axis=2); flat = R < .004; th = np.where(flat, tc[:, None], th)
    if not sym: s = math.radians(seam); k = (tc - s) % (2 * np.pi) - np.pi; th = th - tc[:, None] + k[:, None]
    rad = np.percentile(R, 65)
    if how[0] == 'sph': rr = np.linalg.norm(q, axis=2); vv = -np.arccos(np.clip(h / np.maximum(rr, 1e-6), -1, 1)) * np.percentile(rr, 60)
    else: vv = h
    return [(np.arange(len(T)), np.stack([th * rad, vv], -1))]

def twosides(P, T, how, sym, outer):
    """a hollow thing: outside and inside get their own places, the inside a small one"""
    n = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12); o = (n * grad(outer, P[T].mean(1).astype(F4))).sum(1) > -.2; r = []
    for m, k in ((o, 1.), (~o, .3)):
        i = np.nonzero(m)[0]
        if len(i): r += [(i[f], uv * k) for f, uv in unwrap(P, T[i], how, sym)]
    return r
# ---------------------------------------------------------------- parts and sets
class Bag: pass
class Shell: pass
class Part:
    def __init__(s, set_, name, mirror): s.set = set_; s.name = name; s.mirror = mirror; s.shells = []
    def shell(s, f, mat, tris, uv=None, paint=None, relief=None, sym=False, h=.006, res=1., occ=None, dense=None, sharp=40, ao=1., edge=1., tile=0, light=1., lo=None, hi=None, over=None, gap=.003, where=None, outer=None):
        """f: the field; mat: material name of the game (two for the two halves of a mirrored one); paint(P, N, t) -> colours (t: ao, edge, h, y ..); relief(P) -> metres of painted height;
        over: field of what is worn below, kept covered with a gap (where: only there); outer: for hollow things the same without the hollow; tile: metres of one repeat of the material's own picture (then the paint goes into the vertex colours instead of the set's picture)"""
        t0 = time.time(); a = Shell(); a.f = f; a.mat = mat; a.paint = paint; a.relief = relief; a.sym = sym; a.res = res; a.occ = occ; a.ao = ao; a.edge = edge; a.tile = tile; a.light = light
        a.P, a.T = skin(f, tris, h, sym, dense, lo, hi); a.P = clear(a.P, a.T, over, gap, where, sym=sym) if over else a.P; a.outer = outer; a.N = normals(f, a.P, a.T, sharp, sym, outer); m = (a.P.min(0) + a.P.max(0)) / 2
        uv = uv or ('cyl', (m[0] if not sym else 0, 0, m[2]), (m[0] if not sym else 0, 1, m[2])); a.charts = unwrap(a.P, a.T, uv, sym) if not outer else twosides(a.P, a.T, uv, sym, outer); a.time = time.time() - t0; s.shells.append(a); return a
    def solid(s, P, T, uv, mat, N=None, col=None, sym=False):
        """a ready mesh with its own picture (uv 0..1, v down from the top)"""
        a = Shell(); a.f = None; a.mat = mat; a.P = np.asarray(P, F4); a.T = np.asarray(T); a.sym = sym; a.tile = 1; a.charts = []; a.time = 0; a.uv = np.asarray(uv, F4) * V(1, -1) + V(0, 1); X = a.P[a.T]; n = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]); n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
        a.N = np.repeat(n[:, None], 3, 1) if N is None else np.asarray(N, F4); a.col = np.ones((len(a.T), 3, 3), F4) if col is None else np.asarray(col, F4); a.fixed = True; s.shells.append(a); return a
class Set:
    def __init__(s, name, size=(256, 256), sun=(.35, .85, .4)): s.name = name; s.size = size; s.parts = []; s.sun = V(*sun) / np.linalg.norm(sun)
    def part(s, name, mirror=None): p = Part(s, name, mirror); s.parts.append(p); return p
    def finish(s, tex=True, sharpen=.35):
        t0 = time.time(); W, H = s.size; ch = []
        for p in s.parts:
            for a in p.shells:
                if a.f is None: continue
                a.uv = np.zeros((len(a.T), 3, 2), F4)
                for f, uv in a.charts:
                    if not len(f): continue
                    if a.tile: a.uv[f] = uv / a.tile * [1, 1]; continue
                    lo = uv.reshape(-1, 2).min(0); hi = uv.reshape(-1, 2).max(0); ch.append([a, f, uv - lo, (hi - lo) * a.res])
        img = None
        if ch:
            ch.sort(key=lambda c: -c[3][1]); pad = 3
            def pack(k):
                x = y = pad; row = 0; r = []
                for c in ch:
                    w, h = np.ceil(c[3] * k) + pad
                    if x + w > W: x = pad; y += row; row = 0
                    if x + w > W or y + h > H: return None
                    r.append((x, y)); x += w; row = max(row, h)
                return r
            a_, b_ = 1., 20000.
            for _ in range(40):
                m = (a_ + b_) / 2
                if pack(m): a_ = m
                else: b_ = m
            pos = pack(a_); s.scale = a_
            for c, (x, y) in zip(ch, pos): c[0].uv[c[1]] = c[2] * c[0].res * a_ + [x + .5, y + .5]
            img = np.zeros((H, W, 3), F4); have = np.zeros((H, W), bool)
        for p in s.parts:
            allf = [x.f for x in p.shells if x.f]
            for a in p.shells:
                if a.f is None: continue
                others = [g for g in allf if g is not a.f] + ([a.occ] if a.occ else []); occ = F(lambda q, o=others, me=a.f: np.minimum.reduce([me(q)] + [g(q) for g in o]))
                if a.tile: a.col = s.colour(a, a.P[a.T].reshape(-1, 3), a.N.reshape(-1, 3), occ).reshape(-1, 3, 3); continue
                a.col = np.ones((len(a.T), 3, 3), F4); px = []; pos = []; nn = []
                for k in range(len(a.T)):
                    t = a.uv[k]; lo = np.floor(t.min(0) - 1.2).astype(int); hi = np.ceil(t.max(0) + 1.2).astype(int); xs, ys = np.meshgrid(np.arange(lo[0], hi[0] + 1), np.arange(lo[1], hi[1] + 1)); q = np.stack([xs.ravel() + .5, ys.ravel() + .5], 1).astype(F4)
                    e1 = t[1] - t[0]; e2 = t[2] - t[0]; de = e1[0] * e2[1] - e1[1] * e2[0]
                    if abs(de) < 1e-6: continue
                    d = q - t[0]; b1 = (d[:, 0] * e2[1] - d[:, 1] * e2[0]) / de; b2 = (e1[0] * d[:, 1] - e1[1] * d[:, 0]) / de; b = np.stack([1 - b1 - b2, b1, b2], 1)
                    hgt = np.array([abs(de) / max(np.linalg.norm(t[(i + 2) % 3] - t[(i + 1) % 3]), 1e-6) for i in range(3)]); out = np.max(-b * hgt, axis=1); ok = (out < 1.1) & (q[:, 0] > 0) & (q[:, 0] < W) & (q[:, 1] > 0) & (q[:, 1] < H)
                    if not ok.any(): continue
                    bb = b[ok]; px.append(np.concatenate([q[ok] - .5, np.maximum(out[ok], 0)[:, None]], 1)); bc = np.clip(bb, -.5, 1.5); bc /= bc.sum(1, keepdims=True); pos.append(bc @ a.P[a.T[k]]); nn.append(bc @ a.N[k])
                px = np.concatenate(px); pos = np.concatenate(pos); nn = np.concatenate(nn); o = np.argsort(px[:, 2], kind='stable'); key = (px[:, 1] * W + px[:, 0]).astype(int)[o]; _, fi = np.unique(key, return_index=True); o = o[fi]; px = px[o]; pos = pos[o].astype(F4); nn = nn[o]
                nn /= np.maximum(np.linalg.norm(nn, axis=1, keepdims=True), 1e-9); c = s.colour(a, pos, nn, occ); x = px[:, 0].astype(int); y = px[:, 1].astype(int); img[y, x] = c; have[y, x] = True
        if img is not None:
            for _ in range(12):
                acc = np.zeros_like(img); cnt = np.zeros((H, W), F4)
                for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (1, -1), (-1, 1), (-1, -1)): acc += np.roll(img * have[..., None], (dy, dx), (0, 1)); cnt += np.roll(have, (dy, dx), (0, 1))
                new = ~have & (cnt > 0); img[new] = acc[new] / cnt[new][:, None]; have |= new
            img[~have] = img[have].mean(0)
            if sharpen: bl = sum(np.roll(img, d, (0, 1)) for d in ((0, 1), (0, -1), (1, 0), (-1, 0))) / 4; img = img + (img - bl) * sharpen
            img = np.clip(img, 0, 1); s.img = img; from PIL import Image
            os.makedirs(CACHE + '/tex', exist_ok=True); Image.fromarray((img * 255 + .5).astype('u1')).save(CACHE + '/tex/%s.png' % s.name); ll.texture('tex/' + s.name, img, 'CMPR')
        for p in s.parts:
            for name, flip in ((p.name, False), (p.mirror, True)):
                if name: s.write(p, name, flip)
        print('%s: %.1f s of skin, %.1f s of paint' % (s.name, sum(a.time for p in s.parts for a in p.shells), time.time() - t0))
    def colour(s, a, pos, nn, occ):
        P = project(a.f, pos, 3, .014); N = grad(a.f, P); bad = (N * nn).sum(1) < .05; N[bad] = nn[bad]; t = Bag(); t.inner = np.zeros(len(P), F4)
        if a.outer: w = (nn * grad(a.outer, pos)).sum(1); o = w > .4; P[o] = project(a.outer, pos[o], 3, .014); N[o] = grad(a.outer, P[o]); t.inner = step(-.1, -.4, w)
        t.y = P[:, 1]; t.x = P[:, 0]; t.z = P[:, 2]
        ao = np.ones(len(P), F4)
        for d, w in ((.006, .16), (.014, .18), (.03, .2), (.06, .2), (.11, .16)): ao -= w * np.clip(1 - occ(P + N * d) / d, 0, 1)
        t.ao = np.clip(ao, 0, 1); T1 = np.cross(N, V(.3, .9, .2)); T1 /= np.maximum(np.linalg.norm(T1, axis=1, keepdims=True), 1e-6); T2 = np.cross(N, T1); e = .008
        cv = sum(a.f(P + d * e) for d in (T1, -T1, T2, -T2)) / 4 / e; t.edge = np.clip(cv * 3 - .12, 0, 1); t.cave = np.clip(-cv * 3 - .06, 0, 1); lit = np.zeros(len(P), F4); t.h = lit; t.N = N
        if a.relief is not None:
            r = a.relief; e = .0018; t.h = r(P); g = np.stack([r(P + d * e) - r(P - d * e) for d in (T1, T2)], 1) / (2 * e); B = N - T1 * g[:, :1] - T2 * g[:, 1:]; B /= np.linalg.norm(B, axis=1, keepdims=True); Lz = np.where(N[:, 2:] < 0, V(1, 1, -1), V(1, 1, 1)) * s.sun
            lit = ((B - N) * Lz).sum(1)
        c = np.asarray(a.paint(P, N, t) if a.paint else np.ones((len(P), 3), F4), F4); c = np.broadcast_to(c, (len(P), 3)).astype(F4)
        k = (1 - a.ao * .72 * (1 - t.ao)) * (1 + a.light * np.clip(lit, -.6, .6)) * (1 + a.edge * (.30 * t.edge - .35 * t.cave)) * (.94 + .08 * N[:, 1]); return np.clip(c * k[:, None], 0, 1)
    def write(s, p, name, flip):
        obs = []; W, H = s.size
        for a in p.shells:
            for mir in ((False, True) if a.sym else (False,)):
                P = a.P.copy(); T = a.T.copy(); N = a.N.copy(); uv = a.uv.copy(); col = a.col.copy(); m = mir != flip
                if m: P[:, 0] *= -1; N[..., 0] *= -1; T = T[:, ::-1]; N = N[:, ::-1]; uv = uv[:, ::-1]; col = col[:, ::-1]
                if not a.tile: uv = uv / [W, H]; uv[..., 1] = 1 - uv[..., 1]          # the first row of the picture is v = 0 in the game; ll.mesh turns v round
                obs.append(tomesh(P, T, N, uv, col, a.mat if isinstance(a.mat, str) else a.mat[int(mir)]))
        r = ll.mesh(name, obs); COUNT[name] = r[1]
        for o in obs: m = o.data; bpy.data.objects.remove(o); bpy.data.meshes.remove(m)
COUNT = {}
def tomesh(P, T, N, uv, col, mat):
    me = bpy.data.meshes.new('m'); me.from_pydata(np.stack([P[:, 0], -P[:, 2], P[:, 1]], 1).tolist(), [], T.tolist()); me.polygons.foreach_set('use_smooth', np.ones(len(T), bool))
    l = me.uv_layers.new(name='uv'); l.uv.foreach_set('vector', np.asarray(uv, F4).reshape(-1)); a = me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER'); a.data.foreach_set('color_srgb', np.concatenate([col.reshape(-1, 3), np.ones((len(T) * 3, 1))], 1).astype(F4).reshape(-1))
    n = N.reshape(-1, 3); me.normals_split_custom_set(np.stack([n[:, 0], -n[:, 2], n[:, 1]], 1).tolist()); me.materials.append(bpy.data.materials.get(mat) or bpy.data.materials.new(mat)); o = bpy.data.objects.new('m', me); bpy.context.scene.collection.objects.link(o); return o
def readsolid(name):
    import struct
    b = open(os.path.join(ll.OUT, name + '.mesh'), 'rb').read(); _, nv, np_, ni, fl = struct.unpack('>4sHHII', b[:16]); o = 40 + 32 * np_; dt = np.dtype([('p', '>f4', 3), ('r', 'V%d' % (16 if fl & 1 else 12))]); v = np.frombuffer(b, dt, nv, o)['p'].astype('f8'); return v, np.frombuffer(b, '>u2', ni, o + nv * dt.itemsize).astype(int).reshape(-1, 3)
def meshfield(name, keep=None):
    """a field from a finished file, distance to its real triangles; keep(centres): which of them"""
    from mathutils.bvhtree import BVHTree
    v, t = readsolid(name); t = t[keep(v[t].mean(1))] if keep else t; tr = BVHTree.FromPolygons(v.tolist(), t.tolist())
    def f(p):
        o = np.zeros(len(p), F4)
        for i, q in enumerate(np.asarray(p, 'f8').tolist()): c, n, _, d = tr.find_nearest(q); o[i] = d if (q[0] - c[0]) * n[0] + (q[1] - c[1]) * n[1] + (q[2] - c[2]) * n[2] >= 0 else -d
        return o
    return F(f)
def peeks(body, armor, skip=.02):
    """where the mesh below comes through the armour: points of the body that lie just outside it, though it covers their neighbourhood"""
    from mathutils.bvhtree import BVHTree
    from mathutils import Vector
    v, t = readsolid(body); w, u = readsolid(armor); tr = BVHTree.FromPolygons(w.tolist(), u.tolist()); n = np.cross(v[t[:, 1]] - v[t[:, 0]], v[t[:, 2]] - v[t[:, 0]]); n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12); X = np.einsum('sk,tkc->tsc', _BA, v[t]); out = []; lo, hi = w.min(0) + skip, w.max(0) - skip
    for k in np.nonzero(np.abs(n[:, 1]) < .7)[0]:                                  # not the flat ends of tubes
        for q in X[k]:
            if (q[1] < lo[1]) or (q[1] > hi[1]): continue
            a = tr.ray_cast(Vector(q), Vector(n[k]), .05)[0]; b = tr.ray_cast(Vector(q), Vector(-n[k]), .025)
            if a is None and not (q[1] > 1.41 and abs(q[0]) < .15 or body.endswith('pelvis') and q[0] > .115 and .915 < q[1] < 1.005 and q[2] > .02 or body.endswith('chest') and abs(q[0]) > .185 and q[1] > 1.28) and b[0] is not None and b[1].dot(Vector(n[k])) > .5: out.append((*q.round(3), round(b[3] * 1000, 1)))
    return out
def check(name):
    """a finished file: open edges (0 = a closed solid), triangles, size"""
    import struct
    b = open(os.path.join(ll.OUT, name + '.mesh'), 'rb').read(); _, nv, np_, ni, fl = struct.unpack('>4sHHII', b[:16]); o = 40 + 32 * np_; dt = np.dtype([('p', '>f4', 3), ('r', 'V%d' % (16 if fl & 1 else 12))]); v = np.frombuffer(b, dt, nv, o)['p'].astype(F4); ix = np.frombuffer(b, '>u2', ni, o + nv * dt.itemsize).astype(int)
    _, w = np.unique(np.round(v, 5), axis=0, return_inverse=True); t = w.reshape(-1)[ix].reshape(-1, 3); t = t[(t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])]; e = np.concatenate([t[:, [0, 1]], t[:, [1, 2]], t[:, [2, 0]]]); k = e[:, 0] * 100000 + e[:, 1]; r = e[:, 1] * 100000 + e[:, 0]
    u, c = np.unique(np.concatenate([k, -r - 1]), return_counts=True); d = dict(zip(u.tolist(), c.tolist())); op = sum(1 for x in set(k.tolist()) if d.get(x, 0) != d.get(-x - 1, 0)); return op, ni // 3, v.min(0), v.max(0), np.isnan(v).any()
