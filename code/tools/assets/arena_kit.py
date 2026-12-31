"""What all arenas share: a builder for low poly architecture in game axes (x, y up, z), baking of light with Cycles, export and description file.
  a = Arena('name'); a.box(...) ...; a.sun(...); a.bake(); a.save(); then arena_view.py shows the exported files.
Colours are sRGB 0..1 and mean what the eye sees of the painted thing in white light, texture included. Angles in degrees, yaw 0 looks along +z, 90 along +x.
Light: every corner is sampled a little inside its triangle, corners in one plane share the mean, edges where the light is not straight are split
(longest edge first, without open joints) until the budget is used up. The floor gets a light picture in its second uv, seen from above."""
import bpy, math, os, sys, struct, contextlib, time
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ll
GHOST, RAW, FIX, NOCAST, FLOOR, SKY = 1, 2, 4, 8, 16, 32
TMP = '/tmp/arw'; os.makedirs(TMP, exist_ok=True)
T0 = time.time()
def log(*s): print('[%5.1f]' % (time.time() - T0), *s, flush=True)
# name: texture, metres per tile, flags for materials.txt
MATS = {}
def mat(name, tex='-', tile=2.0, flags=''): MATS[name] = (tex, tile, flags)
for n, t in dict(sand=2.4, cobble=2.2, stone=2.4, bricks=1.8, planks=1.6, logs=1.2, snow=4, grass=1.8, dirt=2.6, rock=3.2, marble=2.4, roof=2.0, bark=1.4, hay=1.2, plaster=3, cloth=1.2).items(): mat('a_' + n, 'tex/a_' + n, t, 'twosided' if n == 'cloth' else '')
mat('a_plain'); mat('a_leaf', flags='twosided'); mat('a_glow', flags='emissive'); mat('a_lava', 'tex/a_lava', 2.2, 'emissive scroll=0,-0.05'); mat('a_fall', 'tex/a_lava', 2.2, 'emissive scroll=0,-0.45'); mat('a_chain', 'tex/a_chain', 1, 'cutout twosided'); mat('a_water', 'tex/a_water', 5, 'twosided scroll=0,-0.35')
mat('a_glass', 'tex/a_glass', 1, 'emissive'); mat('a_shaft', 'tex/a_shaft', 1, 'emissive add twosided'); mat('a_puff', 'tex/a_puff', 1, 'emissive add twosided'); mat('a_mist', 'tex/a_puff', 1, 'emissive add twosided'); mat('a_sky', flags='emissive'); mat('a_crowd', 'tex/a_crowd', 1, 'cutout twosided')

def lin(c): c = np.asarray(c, 'f8'); return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def srgb(c): c = np.maximum(np.asarray(c, 'f8'), 0); return np.where(c <= .0031308, c * 12.92, 1.055 * np.maximum(c, 1e-9) ** (1 / 2.4) - .055)
def tone(x):
    """straight up to .5, then a soft shoulder"""
    x = np.maximum(x, 0); return np.where(x < .5, x, 1 - .5 * np.exp(-(np.maximum(x, .5) - .5) / .5))
def mix(a, b, t): t = np.asarray(t)[..., None] if np.ndim(t) else t; return np.asarray(a) * (1 - t) + np.asarray(b) * t
def step(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def fit(c):
    """into 0..1; what is too bright keeps most of its hue"""
    c = np.maximum(c, 0); m = np.maximum(c.max(-1, keepdims=True), 1); return np.clip(c, 0, 1) * .3 + c / m * .7
def norm(v): v = np.asarray(v, 'f8'); return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
def ry(d): r = math.radians(d); c, s = math.cos(r), math.sin(r); return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
def rx(d): r = math.radians(d); c, s = math.cos(r), math.sin(r); return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
def rz(d): r = math.radians(d); c, s = math.cos(r), math.sin(r); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])
def pol(deg, r, y=0): a = math.radians(deg); return np.array([math.sin(a) * r, y, math.cos(a) * r])
_ico = {}
def ico(sub):
    if sub in _ico: return _ico[sub]
    t = (1 + 5 ** .5) / 2; v = norm([[-1, t, 0], [1, t, 0], [-1, -t, 0], [1, -t, 0], [0, -1, t], [0, 1, t], [0, -1, -t], [0, 1, -t], [t, 0, -1], [t, 0, 1], [-t, 0, -1], [-t, 0, 1]])
    f = np.array([[0, 11, 5], [0, 5, 1], [0, 1, 7], [0, 7, 10], [0, 10, 11], [1, 5, 9], [5, 11, 4], [11, 10, 2], [10, 7, 6], [7, 1, 8], [3, 9, 4], [3, 4, 2], [3, 2, 6], [3, 6, 8], [3, 8, 9], [4, 9, 5], [2, 4, 11], [6, 2, 10], [8, 6, 7], [9, 8, 1]]); p = v[f]
    for _ in range(sub):
        a, b, c = p[:, 0], p[:, 1], p[:, 2]; ab, bc, ca = norm(a + b), norm(b + c), norm(c + a); p = np.concatenate([np.stack(x, 1) for x in ((a, ab, ca), (ab, b, bc), (ca, bc, c), (ab, bc, ca))])
    _ico[sub] = p; return p
class Lump:
    """smooth noise in space, for rocks and hills: a few sine waves in random directions"""
    def __init__(s, seed, waves=12, f0=.8, f1=3.0):
        r = np.random.default_rng(seed); s.k = norm(r.normal(size=(waves, 3))) * (f0 * (f1 / f0) ** r.random((waves, 1))); s.p = r.random(waves) * 6.283; s.a = 1 / np.linalg.norm(s.k, axis=1); s.a /= s.a.sum()
    def __call__(s, p): return (np.sin(np.asarray(p) @ s.k.T * 2 + s.p) * s.a).sum(-1) * 1.8

def texmean(name):
    p = findtex(name); w, h, px = readtex(p); return px[..., :3].reshape(-1, 3).mean(0)
def findtex(name):
    for d in (ll.OUT, '/home/user/wt/props/assets/out'):
        p = os.path.join(d, name + '.tex')
        if os.path.exists(p): return p
def readtex(path):
    d = open(path, 'rb').read(); _, w, h, f, lv, wr, _ = struct.unpack('>4sHHBBBB', d[:12]); b = np.frombuffer(d, 'u1', offset=32)
    if f == 14:
        n = w * h // 16; t = b[:n * 8].reshape(-1, 8); c0 = t[:, 0].astype(int) << 8 | t[:, 1]; c1 = t[:, 2].astype(int) << 8 | t[:, 3]
        q = lambda c: np.stack([(c >> 11) / 31, (c >> 5 & 63) / 63, (c & 31) / 31, np.ones(len(c))], 1)
        a, e = q(c0), q(c1); m = (c0 > c1)[:, None]; pal = np.stack([a, e, np.where(m, (a * 5 + e * 3) / 8, (a + e) / 2), np.where(m, (a * 3 + e * 5) / 8, (a + e) / 2 * [1, 1, 1, 0])], 1)
        i = np.stack([t[:, 4 + r] >> s & 3 for r in range(4) for s in (6, 4, 2, 0)], 1); px = pal[np.arange(n)[:, None], i].reshape(h // 8, w // 8, 2, 2, 4, 4, 4); return w, h, px.transpose(0, 2, 4, 1, 3, 5, 6).reshape(h, w, 4).astype('f4')
    if f == 1:
        px = (b[:w * h] / 255.).reshape(h // 4, w // 8, 4, 8).transpose(0, 2, 1, 3).reshape(h, w, 1); return w, h, np.repeat(px, 4, 2).astype('f4')
    if f == 5:
        v = b[:w * h * 2].reshape(-1, 2).astype(int); v = v[:, 0] << 8 | v[:, 1]; o = v & 0x8000
        px = np.where((o > 0)[:, None], np.stack([(v >> 10 & 31) / 31, (v >> 5 & 31) / 31, (v & 31) / 31, np.ones(len(v))], 1), np.stack([(v >> 8 & 15) / 15, (v >> 4 & 15) / 15, (v & 15) / 15, (v >> 12 & 7) / 7], 1))
        return w, h, px.reshape(h // 4, w // 4, 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(h, w, 4).astype('f4')
    raise ValueError(f)

def cmpr(a):
    """h x w x 4 (0..1) to GX CMPR; alpha under .5 becomes a hole (the converter of libogc cannot do that). Principal axis, then least squares."""
    h, w = a.shape[:2]; b = a.reshape(h // 8, 2, 4, w // 8, 2, 4, 4).transpose(0, 3, 1, 4, 2, 5, 6).reshape(-1, 16, 4).astype('f8'); C = b[..., :3]; m = b[..., 3] >= .5; k = m.astype('f8'); n = np.maximum(k.sum(1), 1)[:, None]; hole = ~m.all(1)
    mean = (C * k[..., None]).sum(1) / n; D = (C - mean[:, None]) * k[..., None]; cov = np.einsum('nij,nik->njk', D, D); v = np.ones((len(b), 3))
    for _ in range(12): v = np.einsum('nij,nj->ni', cov, v) + 1e-9; v /= np.linalg.norm(v, axis=1, keepdims=True)
    t = np.einsum('nij,nj->ni', C - mean[:, None], v); lo = np.where(m, t, 9).min(1); hi = np.where(m, t, -9).max(1); bad = ~m.any(1); lo[bad] = hi[bad] = 0; e = (hi - lo) / 20; A = mean + v * (hi - e)[:, None]; E = mean + v * (lo + e)[:, None]; best = None
    q = lambda c: (np.clip(np.round(c[:, 0] * 31), 0, 31).astype(int) << 11) | (np.clip(np.round(c[:, 1] * 63), 0, 63).astype(int) << 5) | np.clip(np.round(c[:, 2] * 31), 0, 31).astype(int); u = lambda c: np.stack([(c >> 11) / 31, (c >> 5 & 63) / 63, (c & 31) / 31], 1)
    for it in range(3):
        c0, c1 = q(A), q(E); sw = np.where(hole, c0 > c1, c0 < c1); c0, c1 = np.where(sw, c1, c0), np.where(sw, c0, c1); four = c0 > c1; f = four[:, None]; x, y = u(c0), u(c1)
        pal = np.stack([x, y, np.where(f, (x * 5 + y * 3) / 8, (x + y) / 2), np.where(f, (x * 3 + y * 5) / 8, 9)], 1); d = ((C[:, :, None] - pal[:, None]) ** 2).sum(3); i = d.argmin(2); er = (d.min(2) * k).sum(1); i = np.where(m, i, 3)
        if best is None: best = [er, c0, c1, i]
        else: s = er < best[0]; best = [np.where(s, er, best[0]), np.where(s, c0, best[1]), np.where(s, c1, best[2]), np.where(s[:, None], i, best[3])]
        wt = np.where(f, np.array([1, 0, .625, .375])[i], np.array([1, 0, .5, 0])[i]) * k; w2 = (1 - wt) * k; aa, bb, ab = (wt * wt).sum(1), (w2 * w2).sum(1), (wt * w2).sum(1); det = aa * bb - ab * ab; ok = det > 1e-6; det = np.where(ok, det, 1); ra, rb = (C * wt[..., None]).sum(1), (C * w2[..., None]).sum(1)
        A = np.where(ok[:, None], np.clip((ra * bb[:, None] - rb * ab[:, None]) / det[:, None], 0, 1), x); E = np.where(ok[:, None], np.clip((rb * aa[:, None] - ra * ab[:, None]) / det[:, None], 0, 1), y)
    _, c0, c1, i = best; o = np.zeros((len(b), 8), 'u1'); o[:, 0], o[:, 1], o[:, 2], o[:, 3] = c0 >> 8, c0 & 255, c1 >> 8, c1 & 255
    for r in range(4): o[:, 4 + r] = i[:, r * 4] << 6 | i[:, r * 4 + 1] << 4 | i[:, r * 4 + 2] << 2 | i[:, r * 4 + 3]
    return o.tobytes()
def texture(name, a, wrap=True, mips=True):
    """like ll.texture for CMPR, with holes"""
    a = np.asarray(a, 'f8'); a = a / 255 if a.max() > 1.01 else a; a = np.concatenate([a, np.ones(a.shape[:2] + (1,))], 2) if a.shape[2] == 3 else a; h, w = a.shape[:2]; lv = 0; data = b''
    while True:
        data += cmpr(a); lv += 1
        if not mips or min(a.shape[:2]) < 16: break
        s = a.reshape(a.shape[0] // 2, 2, a.shape[1] // 2, 2, 4); al = s[..., 3:].mean((1, 3)); c = (s[..., :3] * s[..., 3:]).sum((1, 3)) / np.maximum(s[..., 3:].sum((1, 3)), 1e-6); a = np.concatenate([np.where(al > .001, c, s[..., :3].mean((1, 3))), np.clip(al * 1.15, 0, 1)], 2)
    with open(ll._path(name, '.tex'), 'wb') as f: f.write(struct.pack('>4sHHBBBB', b'LLTX', w, h, 14, lv, 1 if wrap else 0, 0).ljust(32, b'\0')); f.write(data)
    print('%-34s %d x %d CMPR, %d levels, %d KB' % (name, w, h, lv, len(data) // 1024))

def iter_frames():
    f = sys._getframe(2)
    while f: yield f; f = f.f_back
class Arena:
    def __init__(s, name, seed=1, half=12.0):
        """half: the light picture of the floor covers -half..half in x and z round `centre`"""
        s.name = name; s.r = np.random.default_rng(seed); s.rows = []; s.M = [np.eye(3)]; s.O = [np.zeros(3)]; s.mats = []; s.text = []; s.lamps = []; s.suns = []; s.world = None; s.half = half; s.centre = (0, 0); s.floorpaint = None; s.weight = None; s.expo = 1.0; s.sky_rows = []; s.emit = {'a_lava': 6, 'a_glow': 4}; s.areas = []; s.sat = 1.08; s.count = {}; s.low = -.003; s.sunk = 1; s.peoplek = 1; s.tint = None; s.sunover = None; s.peoplesat = .65
    # ---- placing
    @contextlib.contextmanager
    def at(s, x=0, y=0, z=0, yaw=0, scale=1, pitch=0, roll=0):
        m = s.M[-1]; s.O.append(s.O[-1] + m @ np.array([x, y, z], 'f8')); s.M.append(m @ ry(yaw) @ rx(pitch) @ rz(roll) @ np.diag(np.ones(3) * scale)); yield s; s.M.pop(); s.O.pop()
    def jit(s, c, k=.06): return np.clip(np.asarray(c, 'f8') * (1 + s.r.uniform(-k, k)) * (1 + s.r.uniform(-k, k, 3) * .25), 0, 1)
    def add(s, P, m='a_plain', col=(.8, .8, .8), N=None, uv=None, fl=0, tile=None, uvo=None):
        """P: triangles n x 3 x 3; N the same for smooth ones; col a colour, a function of the corner positions, or an array"""
        P = np.asarray(P, 'f8').reshape(-1, 3, 3); fn = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); ar = np.linalg.norm(fn, axis=1); ok = ar > 1e-9
        if not ok.all():
            P = P[ok]; fn = fn[ok]; N = np.asarray(N).reshape(-1, 3, 3)[ok] if N is not None else None; uv = np.asarray(uv).reshape(-1, 3, 2)[ok] if uv is not None else None; col = np.asarray(col).reshape(-1, 3, 3)[ok] if isinstance(col, np.ndarray) and col.size > 3 else col
        if not len(P): return
        if fl & GHOST == 0: f = next((f for f in iter_frames() if os.path.basename(f.f_code.co_filename).startswith('arena_') and f.f_code.co_name == '<module>'), None); k = f.f_lineno if f else 0; s.count[k] = s.count.get(k, 0) + len(P)
        fn = norm(fn); N = np.repeat(fn[:, None], 3, 1) if N is None else np.asarray(N, 'f8').reshape(-1, 3, 3)
        if fl & SKY: N = np.zeros_like(P); N[..., 1] = 1                # not lit: one normal, so that corners can be shared
        if m not in s.mats: s.mats.append(m)
        if uv is None:
            t = tile or MATS[m][1]; a = np.abs(fn); ax = np.where(a[:, 1] >= np.maximum(a[:, 0], a[:, 2]) * .95, 1, np.where(a[:, 0] > a[:, 2], 0, 2)); ax = ax[:, None]
            uv = np.stack([np.where(ax == 0, P[..., 2] * -np.sign(fn[:, None, 0]), P[..., 0] * np.where((ax == 2) & (fn[:, None, 2] < 0), -1, 1)), np.where(ax == 1, -P[..., 2], P[..., 1])], -1) / t
            if uvo is not None: uv = uv + np.asarray(uvo)
        uv = np.asarray(uv, 'f8').reshape(-1, 3, 2)
        C = col(P.reshape(-1, 3)) if callable(col) else col; C = np.asarray(C, 'f8'); C = np.broadcast_to(C, (len(P), 3, 3)) if C.ndim == 1 else C.reshape(-1, 3, 3)
        M = s.M[-1]; O = s.O[-1]; det = np.linalg.det(M); NM = np.linalg.inv(M).T; P = P @ M.T + O; N = norm(N @ NM.T)
        if det < 0: P, N, C, uv = P[:, ::-1], N[:, ::-1], C[:, ::-1], uv[:, ::-1]
        s.rows.append((P, N, np.array(C), uv, np.full(len(P), s.mats.index(m)), np.full(len(P), fl)))
    # ---- shapes. Fronts are counter clockwise seen from outside.
    def quad(s, a, b, c, d, m='a_plain', col=(.8,) * 3, **k): s.add(np.array([[a, b, c], [a, c, d]], 'f8'), m, col, **k)
    def convex(s, faces, m, col, centre=None, **k):
        """faces: lists of points, any direction; turned outwards"""
        allp = np.concatenate([np.asarray(f, 'f8') for f in faces]); c = allp.mean(0) if centre is None else np.asarray(centre); T = []
        for f in faces:
            f = np.asarray(f, 'f8'); n = np.cross(f[1] - f[0], f[2] - f[0]); n = n if len(f) < 4 or np.linalg.norm(n) > 1e-9 else np.cross(f[2] - f[0], f[3] - f[0])
            if n @ (f.mean(0) - c) < 0: f = f[::-1]
            T += [[f[0], f[i], f[i + 1]] for i in range(1, len(f) - 1)]
        s.add(np.array(T), m, col, **k)
    def box(s, x0, y0, z0, x1, y1, z1, m='a_plain', col=(.8,) * 3, bevel=0, skip='', **k):
        """skip: sides that nobody sees: b bottom, t top, x X z Z (small: the lower one)"""
        lo = np.array([x0, y0, z0], 'f8'); hi = np.array([x1, y1, z1], 'f8'); names = ['x', 'X', 'b', 't', 'z', 'Z']; off = {n in skip and n for n in names}; gone = lambda a, sg: names[a * 2 + (sg > 0)] in skip; F = []
        w = min(bevel, (hi - lo).min() * .45)
        def pt(a, sg, o):
            """corner o (signs) as seen by the face on axis a"""
            p = np.where(np.array(o) > 0, hi, lo).astype('f8')
            for b in range(3):
                if b != a and w > 0 and not gone(b, o[b]): p[b] -= o[b] * w
            return p
        for a in range(3):
            b, c = (a + 1) % 3, (a + 2) % 3
            for sg in (-1, 1):
                if gone(a, sg): continue
                f = []
                for sb, sc in ((-1, -1), (1, -1), (1, 1), (-1, 1)): o = [0, 0, 0]; o[a] = sg; o[b] = sb; o[c] = sc; f.append(pt(a, sg, o))
                F.append(f)
        if w > 0:
            for a in range(3):                       # edges along a
                b, c = (a + 1) % 3, (a + 2) % 3
                for sb in (-1, 1):
                    for sc in (-1, 1):
                        if gone(b, sb) or gone(c, sc): continue
                        o0 = [0, 0, 0]; o0[b] = sb; o0[c] = sc; o1 = list(o0); o0[a] = -1; o1[a] = 1; F.append([pt(b, sb, o0), pt(b, sb, o1), pt(c, sc, o1), pt(c, sc, o0)])
            for o in [(i, j, l) for i in (-1, 1) for j in (-1, 1) for l in (-1, 1)]:
                if not any(gone(a, o[a]) for a in range(3)): F.append([pt(a, o[a], o) for a in range(3)])
        s.convex(F, m, col, centre=(lo + hi) / 2, **k)
    def patch(s, fn, nu, nv, m, col=(.8,) * 3, smooth=False, uv=None, flip=False, **k):
        """fn(u, v) -> n x 3 points for arrays 0..1; front where du x dv points"""
        u, v = np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1)); p = np.asarray(fn(u.ravel(), v.ravel()), 'f8').reshape(nv + 1, nu + 1, 3)
        q = np.arange((nu + 1) * (nv + 1)).reshape(nv + 1, nu + 1); a, b, c, d = q[:-1, :-1].ravel(), q[:-1, 1:].ravel(), q[1:, 1:].ravel(), q[1:, :-1].ravel(); alt = (np.arange(len(a)) + np.arange(len(a)) // nu) % 2 == 1
        t = np.concatenate([np.where(alt[:, None], np.stack([a, b, d], 1), np.stack([a, b, c], 1)), np.where(alt[:, None], np.stack([b, c, d], 1), np.stack([a, c, d], 1))])
        if flip: t = t[:, ::-1]
        fp = p.reshape(-1, 3); N = None
        if smooth:
            fnm = np.cross(fp[t[:, 1]] - fp[t[:, 0]], fp[t[:, 2]] - fp[t[:, 0]]); vn = np.zeros_like(fp)
            for i in range(3): np.add.at(vn, t[:, i], fnm)
            key = np.unique(np.round(fp, 4), axis=0, return_inverse=True)[1].reshape(-1); sm = np.zeros((key.max() + 1, 3)); np.add.at(sm, key, vn); N = norm(sm[key])[t]
        U = None
        if uv is not None: U = np.asarray(uv(u.ravel(), v.ravel()) if callable(uv) else np.stack([u.ravel() * uv[0], v.ravel() * uv[1]], 1))[t]
        if callable(col): k2 = col
        elif np.ndim(col) == 2: k2 = np.asarray(col)[t]
        else: k2 = col
        s.add(fp[t], m, k2, N=N, uv=U, **k)
    def lathe(s, prof, n, m, col=(.8,) * 3, x=0, y=0, z=0, smooth=True, a0=0, a1=360, uvr=None, crease=False, phase=0, **k):
        """prof: (radius, height) upwards = outside is seen. crease: every ring has its own flat band"""
        pr = np.array(prof, 'f8'); t = MATS[m][1] if k.get('tile') is None else k['tile']; ln = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(pr, axis=0).T))]); rm = pr[:, 0].max(); rep = uvr or max(1, round(rm * math.radians(a1 - a0) / t))
        segs = [(i, i + 1) for i in range(len(pr) - 1)] if crease else [(0, len(pr) - 1)]
        for i0, i1 in segs:
            sub = pr[i0:i1 + 1]; l = ln[i0:i1 + 1]; h = len(sub) - 1
            def fn(u, v):
                j = np.clip(np.round(v * h).astype(int), 0, h); a = np.radians(a0 + phase + u * (a1 - a0)); return np.stack([x + np.sin(a) * sub[j, 0], y + sub[j, 1], z + np.cos(a) * sub[j, 0]], 1)
            s.patch(fn, n, h, m, col, smooth, uv=lambda u, v: np.stack([u * rep, l[np.clip(np.round(v * h).astype(int), 0, h)] / t], 1), **{q: w for q, w in k.items() if q != 'tile'})
    def cyl(s, x, y, z, r0, r1, h, n, m, col=(.8,) * 3, top=True, smooth=True, **k):
        s.lathe([(r0, 0), (r1, h)], n, m, col, x, y, z, smooth, **k)
        if top and r1 > 0: s.disc(x, y + h, z, r1, n, m, col, phase=k.get('phase', 0), fl=k.get('fl', 0))
    def disc(s, x, y, z, r, n, m, col=(.8,) * 3, phase=0, **k):
        p = [pol(phase + i * 360 / n, r) + [x, y, z] for i in range(n)]; s.add(np.array([[[x, y, z], p[i], p[(i + 1) % n]] for i in range(n)]), m, col, **k)
    def tube(s, path, rad, n, m, col=(.8,) * 3, smooth=True, caps=False, uv=None, **k):
        path = np.asarray(path, 'f8'); c = len(path); rad = np.broadcast_to(np.asarray(rad, 'f8'), (c,)); d = np.gradient(path, axis=0); d = norm(d); ref = np.array([0, 0, 1.]) if abs(d[0, 2]) < .9 else np.array([1., 0, 0]); X = []; Y = []
        for i in range(c): ref = norm(ref - d[i] * (ref @ d[i])); X.append(ref); Y.append(np.cross(d[i], ref))
        X = np.array(X); Y = np.array(Y); t = MATS[m][1]; ln = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]); rep = max(1, round(rad.max() * 6.283 / t))
        def fn(u, v): j = np.clip(np.round(v * (c - 1)).astype(int), 0, c - 1); a = u * 2 * np.pi; return path[j] + (X[j] * np.cos(a)[:, None] + Y[j] * np.sin(a)[:, None]) * rad[j][:, None]
        s.patch(fn, n, c - 1, m, col, smooth, uv=lambda u, v: np.stack([u * rep, ln[np.clip(np.round(v * (c - 1)).astype(int), 0, c - 1)] / t], 1), **k)
        if caps:
            for i, g in ((0, -1), (c - 1, 1)): q = [path[i] + (X[i] * math.cos(a) + Y[i] * math.sin(a)) * rad[i] for a in np.arange(n) * 6.28318 / n]; q = q if g > 0 else q[::-1]; s.add(np.array([[path[i], q[j], q[(j + 1) % n]] for j in range(n)]), m, col, **{a: b for a, b in k.items() if a == 'fl'})
    def rock(s, x, y, z, sx, sy, sz, m='a_rock', col=(.6, .58, .56), sub=1, rough=.28, smooth=False, yaw=None, cut=True, **k):
        seed = int(s.r.integers(1 << 30)); p = ico(sub); q = norm(p); d = 1 + rough * Lump(seed, 10, .5, 1.6)(q); v = q * d[..., None]; v = np.sign(v) * np.abs(v) ** .85
        w = v * [sx, sy, sz]; N = None
        if smooth:
            f = np.cross(w[:, 1] - w[:, 0], w[:, 2] - w[:, 0]); key = np.unique(np.round(q.reshape(-1, 3), 4), axis=0, return_inverse=True)[1].reshape(-1); sm = np.zeros((key.max() + 1, 3)); np.add.at(sm, key, np.repeat(f, 3, 0)); N = norm(sm[key]).reshape(-1, 3, 3)
        with s.at(x, y, z, yaw=s.r.uniform(0, 360) if yaw is None else yaw):
            if cut: keep = (w[..., 1] + y > -.02 - (0 if y >= 0 else 0)).any(1) if s.O[-1][1] - y < .001 else np.ones(len(w), bool); w = w[keep]; N = N[keep] if N is not None else None
            s.add(w, m, col, N=N, **k)
    def blockwall(s, x0, x1, y0, y1, z, m='a_stone', col=(.7, .65, .6), out=.05, n=6, size=(.45, .8, .28), k=.07, face=True, avoid=(), **kw):
        """a flat wall that looks along +z with some stones standing out"""
        if face: s.quad([x0, y0, z], [x1, y0, z], [x1, y1, z], [x0, y1, z], m, col, **kw)
        for _ in range(n):
            w = s.r.uniform(size[0], size[1]); h = size[2] * s.r.uniform(.8, 1.2); x = s.r.uniform(x0, max(x0, x1 - w)); y = y0 + round(s.r.uniform(0, max(0, y1 - y0 - h)) / .3) * .3
            if y + h < y1 and not any(x < q[1] and x + w > q[0] and y < q[3] and y + h > q[2] for q in avoid): s.box(x, y, z - .05, x + w, y + h, z + out * s.r.uniform(.6, 1.3), m, s.jit(col, k), bevel=.03, skip='z', tile=3)
    def archwall(s, x0, x1, y0, y1, w, spring, z0, z1, m='a_stone', col=(.7, .65, .6), cx=None, n=8, y00=None, back=False, reveal=None, point=0, incol=None, **k):
        """a wall from z0 to z1 (front looks along +z) with an arched opening of width w; spring: height where the arch begins; point: > 0 makes it gothic"""
        cx = (x0 + x1) / 2 if cx is None else cx; r = w / 2; a = np.linspace(np.pi, 0, n + 1); yb = y0 if y00 is None else y00
        ax = cx + np.cos(a) * r; ay = spring + np.sin(a) * r * (1 + point) - point * r * .25 * np.sin(2 * a) ** 2 * 0
        if point: t = np.abs(np.cos(a)); ay = spring + r * (1 + point) * np.sqrt(np.maximum(0, 1 - t ** 2)) * (1 - .12 * (1 - np.abs(2 * t - 1)))
        F = []
        def face(z, flip):
            T = []
            def q(a, b, c, d): T.append([a, b, c]); T.append([a, c, d])
            if cx - r > x0: q([x0, y0, z], [cx - r, y0, z], [cx - r, spring, z], [x0, spring, z]); q([x0, spring, z], [cx - r, spring, z], [cx - r, y1, z], [x0, y1, z])
            if cx + r < x1: q([cx + r, y0, z], [x1, y0, z], [x1, spring, z], [cx + r, spring, z]); q([cx + r, spring, z], [x1, spring, z], [x1, y1, z], [cx + r, y1, z])
            for i in range(n): q([ax[i], ay[i], z], [ax[i + 1], ay[i + 1], z], [ax[i + 1], y1, z], [ax[i], y1, z])
            if yb > y0: q([cx - r, y0, z], [cx + r, y0, z], [cx + r, yb, z], [cx - r, yb, z])
            T = np.array(T, 'f8'); return T[:, ::-1] if flip else T
        s.add(face(z1, False), m, col, **k)
        if back: s.add(face(z0, True), m, col, **k)
        c2 = incol if incol is not None else col; T = []
        px = np.concatenate([[cx - r], ax, [cx + r]]); py = np.concatenate([[yb], ay, [yb]])
        for i in range(len(px) - 1): p, q = [px[i], py[i]], [px[i + 1], py[i + 1]]; T += [[[*p, z0], [*q, z0], [*q, z1]], [[*p, z0], [*q, z1], [*p, z1]]]
        if yb > y0: T += [[[cx - r, yb, z1], [cx + r, yb, z1], [cx + r, yb, z0]], [[cx - r, yb, z1], [cx + r, yb, z0], [cx - r, yb, z0]]]
        s.add(np.array(T)[:, ::1], m, c2, **k); return ax, ay
    def voussoirs(s, cx, spring, w, z0, z1, m='a_plain', col=(.75, .7, .62), n=9, th=.28, point=0, bevel=.02, k=.06, part=None, **kw):
        """the ring of wedge stones round an arch"""
        r = w / 2; a = np.linspace(np.pi, 0, n + 1)
        def P(t, rr): c = abs(math.cos(t)); y = math.sqrt(max(0, 1 - c * c)) * (1 + point) * (1 - (.12 * (1 - abs(2 * c - 1)) if point else 0)); return [cx + math.cos(t) * rr, spring + y * rr]
        for i in range(*(part or (0, n))):
            g = .012; q = [P(a[i] - g, r), P(a[i + 1] + g, r), P(a[i + 1] + g, r + th), P(a[i] - g, r + th)]; f = [[*p, z1] for p in q]; b = [[*p, z0] for p in q]
            s.convex([f, [f[0], f[1], b[1], b[0]], [f[2], f[3], b[3], b[2]], [f[1], f[2], b[2], b[1]], [f[3], f[0], b[0], b[3]]], m, s.jit(col, k), **kw)
    def merlons(s, x0, x1, y, z0, z1, n, h=.6, m='a_stone', col=(.7, .65, .6), gap=.42, **k):
        w = (x1 - x0) / n
        for i in range(n): s.box(x0 + w * (i + gap / 2), y, z0, x0 + w * (i + 1 - gap / 2), y + h, z1, m, s.jit(col, .05), bevel=.04, skip='b', **k)
    def pine(s, x, y, z, h, r, col=(.2, .33, .22), n=8, layers=4, snow=None, trunk=(.32, .23, .18), m='a_plain', bare=.18, **k):
        s.tube([[x, y - .2, z], [x, y + h * .6, z]], [r * .16, r * .08], 5, 'a_bark', trunk, **k); lean = s.r.uniform(-.03, .03, 2) * h
        for i in range(layers):
            t = i / layers; y0 = y + h * (bare + (1 - bare) * t * .92); y1 = y + h * min(1, bare + (1 - bare) * (t * .92 + 1.55 / layers)); rr = r * (1 - t * .78) * s.r.uniform(.92, 1.08); ph = s.r.uniform(0, 360); c = s.jit(np.asarray(col) * (.86 + .24 * t), .07)
            ox, oz = x + lean[0] * t, z + lean[1] * t; ring = [np.array([ox, y0, oz]) + pol(ph + j * 180 / n, rr * (1 if j % 2 == 0 else .72), -.10 * h / layers * (1 if j % 2 == 0 else -.6)) for j in range(2 * n)]; tip = np.array([ox, y1, oz])
            T = np.array([[ring[j], ring[(j + 1) % (2 * n)], tip] for j in range(2 * n)]); U = np.array([[ring[(j + 1) % (2 * n)], ring[j], [ox, y0 + .12 * h / layers, oz]] for j in range(2 * n)])
            out = T.reshape(-1, 3) - [ox, 0, oz]; out[:, 1] = 0; nm = norm(norm(np.where(np.linalg.norm(out, axis=1, keepdims=True) > .01, out, [0, 1e-3, 0])) + [0, .55, 0]).reshape(-1, 3, 3); nm[:, 2] = norm(nm[:, 0] + nm[:, 1])
            cc = np.empty_like(T); cc[:, :2] = c * .8; cc[:, 2] = c * 1.12
            if snow is not None: cc[:, 2] = snow; cc[:, :2] = mix(c, snow, .55 - .3 * (np.arange(2 * n) % 2 == 0)[:, None].repeat(2, 1))
            s.add(T, m, np.clip(cc, 0, 1), N=nm, **k); s.add(U, m, c * .45, **k)
    def gable(s, x0, x1, z0, z1, y, h, over=.3, m='a_roof', col=(.62, .33, .26), end='a_plaster', endcol=(.8, .74, .64), th=.10, **k):
        """roof with the ridge along x"""
        zc = (z0 + z1) / 2; hw = (z1 - z0) / 2; f = (hw + over) / hw; yb = y - h * (f - 1); sl = math.hypot(hw * f, h * f)
        for g in (-1, 1):
            a, b, c, d = [x0 - over, yb, zc + g * hw * f], [x1 + over, yb, zc + g * hw * f], [x1 + over, y + h, zc], [x0 - over, y + h, zc]; t = MATS[m][1]; U = np.array([[0, 0], [x1 - x0 + 2 * over, 0], [x1 - x0 + 2 * over, sl], [0, sl]]) / t; dn = np.array([0, -th, 0])
            q = [a, b, c, d]; U2 = U
            if g < 0: q = [b, a, d, c]
            q = np.array(q, 'f8'); s.add(q[[0, 1, 2, 0, 2, 3]].reshape(2, 3, 3), m, col, uv=U2[[0, 1, 2, 0, 2, 3]].reshape(2, 3, 2), **k); s.add((q[[2, 1, 0, 3, 2, 0]] + dn).reshape(2, 3, 3), 'a_planks', (.4, .3, .22), **k); s.quad(q[0] + dn, q[1] + dn, q[1], q[0], 'a_plain', np.asarray(col) * .7, **k)
            for i, j in ((1, 2), (3, 0)): s.quad(q[i] + dn, q[j] + dn, q[j], q[i], 'a_plain', np.asarray(col) * .75, **k)
        if end: s.add([[[x1, y, z1], [x1, y, z0], [x1, y + h - .04, zc]]], end, endcol, **k); s.add([[[x0, y, z0], [x0, y, z1], [x0, y + h - .04, zc]]], end, endcol, **k)
    def chain(s, p, q, sag=0, link=.16, r=.022, col=(.3, .28, .28), m='a_plain', **k):
        p, q = np.asarray(p, 'f8'), np.asarray(q, 'f8'); n = max(2, int(np.linalg.norm(q - p) / link)); pts = [p + (q - p) * t - [0, sag * 4 * t * (1 - t), 0] for t in np.linspace(0, 1, n + 1)]
        for i in range(n):
            a, b = pts[i], pts[i + 1]; d = norm(b - a); ref = np.array([0, 1., 0]) if abs(d[1]) < .9 else np.array([1., 0, 0]); u = norm(np.cross(d, ref)); w = np.cross(d, u); e, f = (u, w) if i % 2 else (w, u); hw = link * .30; a = a - d * r; b = b + d * r
            for g in (-1, 1): s.beam(a + e * hw * g, b + e * hw * g, r * 2, m, col, up=f, **k)
            for c in (a, b): s.beam(c - e * hw, c + e * hw, r * 2, m, col, up=f, **k)
    def beam(s, a, b, w, m='a_plain', col=(.5, .4, .3), h=None, up=(0, 1, 0), caps=True, bevel=0, **k):
        """a squared timber from a to b"""
        a, b = np.asarray(a, 'f8'), np.asarray(b, 'f8'); d = norm(b - a); up = np.asarray(up, 'f8'); up = up if abs(d @ up) < .95 else np.array([1., 0, .1]); x = norm(np.cross(d, up)); y = np.cross(x, d); h = h or w; L = np.linalg.norm(b - a); t = MATS[m][1]
        c = [x * sx * w / 2 + y * sy * h / 2 for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; T = []; U = []
        for i in range(4):
            p, q = c[i], c[(i + 1) % 4]; wd = np.linalg.norm(q - p); quad = [a + p, a + q, b + q, b + p]; n = np.cross(quad[1] - quad[0], quad[2] - quad[0]); uv = [[0, 0], [wd / t, 0], [wd / t, L / t], [0, L / t]]
            if n @ (p + q) < 0: quad = quad[::-1]; uv = uv[::-1]
            T += [[quad[0], quad[1], quad[2]], [quad[0], quad[2], quad[3]]]; U += [[uv[0], uv[1], uv[2]], [uv[0], uv[2], uv[3]]]
        s.add(np.array(T), m, col, uv=np.array(U) + s.r.random(2), **k)
        if caps:
            for e, g in ((a, -1), (b, 1)):
                q = [e + p for p in c]; q = q if np.cross(q[1] - q[0], q[2] - q[0]) @ (d * g) > 0 else q[::-1]; s.quad(*q, m, np.asarray(col) * 1.12, **k)
    # ---- light
    def sun(s, d, col, power, angle=2.0): s.suns.append((norm(d), np.array(col, 'f8'), power, angle))
    def sky(s, top, horizon, ground, power=1.0): s.world = (np.array(top, 'f8'), np.array(horizon, 'f8'), np.array(ground, 'f8'), power)
    def lamp(s, x, y, z, col, watt, r=.12): s.lamps.append((np.array([x, y, z], 'f8'), np.array(col, 'f8'), watt, r))
    def area(s, p, look, w, h, col, watt, spread=180): s.areas.append((np.array(p, 'f8'), norm(look), w, h, np.array(col, 'f8'), watt, spread))
    def torch(s, x, y, z, size=1.0, col=(1, .52, .2), watt=55, out=None):
        """a flame drawn by the program, with its light in the bake. out: direction away from the wall for the lamp"""
        s.line('torch %.2f %.2f %.2f %.2f' % (x, y, z, size)); o = np.zeros(3) if out is None else np.asarray(out, 'f8') * .15; s.lamp(x + o[0], y + .12 * size + o[1], z + o[2], col, watt * size, .1 * size)
    # ---- description
    def line(s, t): s.text.append(t)
    def prop(s, name, x, y, z, yaw=0, scale=1, how='solid', ghost=None):
        s.line(('prop %s %.2f %.2f %.2f %.0f %.2f %s' % (name, x + 0., y + 0., z + 0., yaw % 360, scale, how or '')).replace('-0.00', '0.00').strip())
        if how in ('loose', 'break'): return              # it can go away, its shadow is the program's
        p = findmesh(name)
        with s.at(x, y, z, yaw=yaw, scale=scale):
            if p:
                for m, P, *_ in readmesh(p)[0]: s.add(P, 'a_plain', (.45, .38, .32), fl=GHOST)
            elif ghost: ghost()
    def crowd(s, p, q, n, stand=False):
        """a row of onlookers from p to q (local places of their feet); then how bright they are, 1 = like the people in the sun; 1 at the end: they stand, else they sit"""
        M, O = s.M[-1], s.O[-1]; s.text.append(('crowd', O + M @ np.asarray(p, 'f8'), O + M @ np.asarray(q, 'f8'), int(n), ' 1' if stand else ''))
    def data(s, rows=None):
        rows = s.rows if rows is None else rows; return [np.concatenate([r[i] for r in rows]) for i in range(6)]

    # ---- bake
    def scene(s, d):
        ll.reset(); sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.max_bounces = 4; sc.cycles.diffuse_bounces = 3; sc.cycles.sample_clamp_indirect = 4; sc.cycles.use_light_tree = True; sc.render.threads_mode = 'FIXED'; sc.render.threads = 3
        P, N, C, T, M, F = d
        for tag, sel in (('still', (F & (GHOST | NOCAST | FLOOR)) == 0), ('ghost', (F & GHOST) > 0), ('floor', (F & FLOOR) > 0)):
            if not sel.any(): continue
            o = blender(tag, P[sel], C[sel], M[sel], [('still:' if tag != 'floor' else 'floor:') + m for m in s.mats]); o.visible_camera = tag == 'floor'
            for i, m in enumerate(s.mats):
                bm = o.data.materials[i]; nt = bm.node_tree; nt.nodes.clear(); n = nt.nodes.new; out = n('ShaderNodeOutputMaterial'); e = s.emit.get(m)
                if tag == 'floor':
                    uvn = o.data.uv_layers.new(name='L'); q = P[sel].reshape(-1, 3); uvn.uv.foreach_set('vector', np.stack([(q[:, 0] - s.centre[0]) / s.half * .5 + .5, .5 - (q[:, 2] - s.centre[1]) / s.half * .5], 1).astype('f4').ravel())
                    im = n('ShaderNodeTexImage'); im.image = picture('floor', s.floorimg, 'Non-Color'); w = n('ShaderNodeBsdfDiffuse'); w.inputs[0].default_value = (1, 1, 1, 1); b = n('ShaderNodeBsdfDiffuse'); nt.links.new(im.outputs[0], b.inputs[0]); lp = n('ShaderNodeLightPath'); mx = n('ShaderNodeMixShader'); nt.links.new(lp.outputs['Is Camera Ray'], mx.inputs[0]); nt.links.new(b.outputs[0], mx.inputs[1]); nt.links.new(w.outputs[0], mx.inputs[2]); nt.links.new(mx.outputs[0], out.inputs[0])
                    o.data.materials.clear(); o.data.materials.append(bm); break
                a = n('ShaderNodeVertexColor'); a.layer_name = 'Col'; b = n('ShaderNodeEmission' if e else 'ShaderNodeBsdfDiffuse'); nt.links.new(a.outputs[0], b.inputs[0]); nt.links.new(b.outputs[0], out.inputs[0])
                if e: b.inputs[1].default_value = e
        w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; nt = w.node_tree; nt.nodes.clear(); n = nt.nodes.new; o = n('ShaderNodeOutputWorld'); bg = n('ShaderNodeBackground'); nt.links.new(bg.outputs[0], o.inputs[0])
        if s.world:
            top, hor, gr, pw = s.world; g = n('ShaderNodeTexCoord'); sp = n('ShaderNodeSeparateXYZ'); mr = n('ShaderNodeMapRange'); mr.inputs[1].default_value = -1; mr.inputs[2].default_value = 1; cr = n('ShaderNodeValToRGB'); nt.links.new(g.outputs['Generated'], sp.inputs[0]); nt.links.new(sp.outputs[2], mr.inputs[0]); nt.links.new(mr.outputs[0], cr.inputs[0]); nt.links.new(cr.outputs[0], bg.inputs[0]); bg.inputs[1].default_value = pw
            el = cr.color_ramp.elements; el[0].position = .46; el[0].color = (*lin(gr), 1); el[1].position = .5; el[1].color = (*lin(hor), 1); e = el.new(.85); e.color = (*lin(top), 1)
        else: bg.inputs[1].default_value = 0
        from mathutils import Vector
        B = lambda v: Vector((v[0], -v[2], v[1]))
        for i, (dr, col, pw, an) in enumerate(s.suns): l = bpy.data.lights.new('sun', 'SUN'); l.energy = pw; l.color = lin(col); l.angle = math.radians(an); o = bpy.data.objects.new('sun', l); o.rotation_euler = B(dr).to_track_quat('Z', 'Y').to_euler(); sc.collection.objects.link(o)
        for p, col, wt, r in s.lamps: l = bpy.data.lights.new('lamp', 'POINT'); l.energy = wt; l.color = lin(col); l.shadow_soft_size = r; o = bpy.data.objects.new('lamp', l); o.location = B(p); sc.collection.objects.link(o)
        for p, look, wd, h, col, wt, sp in s.areas: l = bpy.data.lights.new('area', 'AREA'); l.shape = 'RECTANGLE'; l.size = wd; l.size_y = h; l.energy = wt; l.color = lin(col); l.spread = math.radians(sp); o = bpy.data.objects.new('area', l); o.location = B(p); o.rotation_euler = B(-look).to_track_quat('Z', 'Y').to_euler(); sc.collection.objects.link(o)
    def sample(s, P, N, spp):
        """light that arrives at the corners of the triangles P with normals N"""
        sc = bpy.context.scene; o = blender('probe', P, None, np.zeros(len(P), int), ['probe'], N)
        for a in ('visible_camera', 'visible_diffuse', 'visible_glossy', 'visible_transmission', 'visible_volume_scatter', 'visible_shadow'): setattr(o, a, False)
        t = o.data.color_attributes.new('L', 'FLOAT_COLOR', 'CORNER'); o.data.color_attributes.active_color = t; sc.cycles.samples = spp; sc.render.bake.target = 'VERTEX_COLORS'; sc.render.bake.use_clear = True
        bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.object.bake(type='DIFFUSE', pass_filter={'DIRECT', 'INDIRECT'})
        t = o.data.color_attributes['L']; a = np.zeros(len(P) * 12, 'f4'); t.data.foreach_get('color', a); me = o.data; bpy.data.objects.remove(o); bpy.data.meshes.remove(me); return a.reshape(-1, 3, 4)[..., :3].astype('f8')
    def buried(s, P, N):
        """which points lie inside a closed thing that stands on or in front of their face: light there means nothing"""
        q = P.reshape(-1, 3); n = N.reshape(-1, 3); r = np.zeros(len(q), bool); V = s.tree[1]; f = s.tree[0].ray_cast
        for i in range(len(q)):
            h = f(q[i], n[i], .8)
            if h[2] is not None and V[h[2]] @ n[i] > .05: r[i] = True
        return r.reshape(P.shape[:2]) | (P[..., 1] < s.low)
    def stain(s, P, L):
        """coloured glass: tint(points) says by what the sun is multiplied there (nan: no glass on the way)"""
        if s.tint is None: return L
        t = s.tint(P); k = step(.35, 1.1, L.max(-1))[..., None]; return np.where(np.isnan(t), L, L * (1 - k) + L * np.nan_to_num(t) * k)
    def fill(s, P, L, bad):
        """buried corners take the light of the nearest honest ones"""
        L = L.copy(); bad = bad.copy(); k = np.unique(np.round(P.reshape(-1, 3) * 250).astype(int), axis=0, return_inverse=True)[1].reshape(-1, 3); m = k.max() + 1
        for _ in range(5):
            if not bad.any(): break
            g = ~bad; c = g.sum(1); t = (L * g[..., None]).sum(1) / np.maximum(c, 1)[:, None]; sm = np.zeros((m, 3)); ct = np.zeros(m); w = np.repeat(c > 0, 3) & bad.ravel(); np.add.at(sm, k.ravel()[w], np.repeat(t, 3, 0)[w]); np.add.at(ct, k.ravel()[w], 1)
            ok = bad & (ct[k] > 0); L[ok] = (sm[k] / np.maximum(ct[k], 1)[..., None])[ok]; bad &= ~ok
        return L
    def show(s, C, L):
        """painted colour times light, as the screen shows it"""
        x = lin(C) * L * s.expo
        if s.sat != 1: g = x @ np.array([.3, .6, .1]); x = np.maximum(0, g[..., None] + (x - g[..., None]) * s.sat)
        t = tone(x); m = x.max(-1, keepdims=True); h = x * (tone(m) / np.maximum(m, 1e-6)); return srgb(t * .35 + h * .65)       # keeps the hue of strong light
    def bake(s, budget=16000, rounds=4, spp=96, near=9.0, first=2.6, floorsize=512, floorspp=40, minedge=.28):
        """budget: triangles of the still mesh without the floor"""
        d = s.data(); P, N, C, T, M, F = d
        if (F & FLOOR).any():
            n = floorsize; g = (np.arange(n) + .5) / n * 2 - 1; X, Z = np.meshgrid(g * s.half + s.centre[0], g * s.half + s.centre[1]); s.floorimg = lin(np.clip(s.floorpaint(X, Z), 0, 1))
        s.scene(d); log('scene', len(P), 'triangles; most by line:', ' '.join('%d:%d' % x for x in sorted(s.count.items(), key=lambda x: -x[1])[:14]))
        live = (F & (GHOST | RAW | FLOOR | SKY)) == 0; A = [x[live] for x in d]; dead = [x[(~live) & ((F & (GHOST | FLOOR)) == 0)] for x in d]
        def inset(P, Q, N, F=None):
            """a little inside the triangle; coarse things that are not refined look further inside"""
            c = P.mean(1, keepdims=True); v = c - Q; l = np.linalg.norm(v, axis=2, keepdims=True); k = np.minimum(.12, .07 / np.maximum(l, 1e-6)); k = k if F is None else np.where((F & FIX)[:, None, None] > 0, .42, k); return Q + v * k + N * .004
        def edges(P):
            n = len(P); key = np.unique(np.round(P.reshape(-1, 3) * 500).astype(int), axis=0, return_inverse=True)[1].reshape(n, 3); k2 = np.roll(key, -1, 1); u, inv = np.unique(np.minimum(key, k2).astype('i8') << 32 | np.maximum(key, k2), return_inverse=True); return len(u), inv.reshape(n, 3)
        def spread(P, mark, inv, ln):
            li = ln.argmax(1); rows = np.arange(len(P))
            while True:                              # the longest edge of a triangle is cut first
                need = mark[inv].any(1); le = inv[rows, li]; new = need & ~mark[le]
                if not new.any(): return li
                mark[le[new]] = True
        from mathutils.bvhtree import BVHTree
        cast = (F & (GHOST | NOCAST | FLOOR)) == 0; Q = P[cast]; s.tree = BVHTree.FromPolygons(Q.reshape(-1, 3).tolist(), np.arange(len(Q) * 3).reshape(-1, 3).tolist()), norm(np.cross(Q[:, 1] - Q[:, 0], Q[:, 2] - Q[:, 0]))
        def look(P, Q, N, F, spp): q = inset(P, Q, N, F); return s.stain(q, s.sample(q, N, spp)), s.buried(q, N)
        budget -= len(dead[0])
        for it in range(3):                          # large faces near the fight get corners before the light is looked at
            P, N, C, T, M, F = A; ln = np.linalg.norm(P - np.roll(P, -1, 1), axis=2); c = P.mean(1); far = np.maximum(0, np.hypot(c[:, 0] - s.centre[0], c[:, 2] - s.centre[1]) - near); m = (ln > first * (1 + far / 6)[:, None]) & ((F & FIX) == 0)[:, None]
            if not m.any() or len(P) > budget * .85: break
            k, inv = edges(P); mark = np.zeros(k, bool); mark[inv[m]] = True; li = spread(P, mark, inv, ln); z = np.zeros_like(P)
            A, _ = split(A, z, z, (P + np.roll(P, -1, 1)) / 2, norm(N + np.roll(N, -1, 1)), (C + np.roll(C, -1, 1)) / 2, mark[inv], li)
        log('corners', len(A[0]), 'triangles, budget', budget); L = s.fill(A[0], *look(A[0], A[0], A[1], A[5], 32)); log('first light')
        for it in range(rounds):
            P, N, C, T, M, F = A; n = len(P)
            if n > budget * .97: break
            Pm = (P + np.roll(P, -1, 1)) / 2; Nm = norm(N + np.roll(N, -1, 1)); Cm = (C + np.roll(C, -1, 1)) / 2; Lm, bd = look(P, Pm, Nm, None, 32); Lm[bd] = ((L + np.roll(L, -1, 1)) / 2)[bd]
            L = s.smooth(P, N, M, L); a = s.show(C, L); err = np.abs(s.show(Cm, Lm) - (a + np.roll(a, -1, 1)) / 2).max(2); ln = np.linalg.norm(P - np.roll(P, -1, 1), axis=2)
            c = P.mean(1); far = np.maximum(0, np.hypot(c[:, 0] - s.centre[0], c[:, 2] - s.centre[1]) - near); w = 1 / (1 + far / 5)
            if s.weight is not None: w = w * s.weight(c)
            e = np.maximum(0, err - .02) * np.minimum(ln, 3) * w[:, None]; e[ln < minedge] = 0; e[(F & FIX) > 0] = 0
            k, inv = edges(P); g = np.zeros(k); np.maximum.at(g, inv.ravel(), e.ravel()); room = (budget - n) * (.35 if it < rounds - 1 else 1) / 2.6
            order = np.argsort(-g)[:max(0, int(room))]; mark = np.zeros(k, bool); mark[order[g[order] > .004]] = True; li = spread(P, mark, inv, ln)
            A, L = split(A, L, Lm, Pm, Nm, Cm, mark[inv], li); log('round', it, 'triangles', len(A[0]), 'marked', int(mark.sum()))
        P, N, C, T, M, F = A; L = s.fill(P, *look(P, P, N, F, spp)); log('light', spp); L = s.smooth(P, N, M, L); s.A = A; s.L = L; s.out = np.clip(s.show(C, L), 0, 1); s.dead = dead
        s.people()
        P, N, C, T, M, F = d; fl = (F & FLOOR) > 0; s.floor = None
        if fl.any(): s.floor = [x[fl] for x in d]; s.floorlight(floorsize, floorspp); log('floor')
    def smooth(s, P, N, M, L):
        key = np.concatenate([np.round(P.reshape(-1, 3) * 250), np.round(N.reshape(-1, 3) * 8), np.repeat(M, 3)[:, None]], 1).astype(int); k = np.unique(key, axis=0, return_inverse=True)[1].reshape(-1); a = np.zeros((k.max() + 1, 3)); np.add.at(a, k, L.reshape(-1, 3)); return (a / np.bincount(k)[:, None])[k].reshape(-1, 3, 3)
    def floorlight(s, n, spp):
        sc = bpy.context.scene; cd = bpy.data.cameras.new('top'); cd.type = 'ORTHO'; cd.ortho_scale = s.half * 2; cd.clip_end = 300; c = bpy.data.objects.new('top', cd); c.location = (s.centre[0], -s.centre[1], 100); sc.collection.objects.link(c); sc.camera = c
        sc.render.resolution_x = sc.render.resolution_y = n; sc.cycles.samples = spp; sc.cycles.use_denoising = True; sc.render.film_transparent = True; sc.cycles.use_adaptive_sampling = True; sc.render.image_settings.file_format = 'OPEN_EXR'; sc.render.image_settings.color_depth = '32'; p = '%s/%s_floor.exr' % (TMP, s.name); sc.render.filepath = p; bpy.ops.render.render(write_still=True)
        im = bpy.data.images.load(p); a = np.zeros(n * n * 4, 'f4'); im.pixels.foreach_get(a); a = a.reshape(n, n, 4)[::-1]; al = a[..., 3:]; s.floorL = np.where(al > .01, a[..., :3] / np.maximum(al, .01), 0) ; s.flooralpha = al[..., 0]
        # nothing under a wall: fill from the neighbours so that the border does not bleed black
        x = s.floorL.copy(); m = (al[..., 0] > .5).astype('f4')
        for _ in range(24):
            b = sum(np.roll(x * m[..., None], d, ax) for d in (1, -1) for ax in (0, 1)); k = sum(np.roll(m, d, ax) for d in (1, -1) for ax in (0, 1)); f = (m == 0) & (k > 0); x[f] = b[f] / k[f][:, None]; m[f] = 1
        g = (np.arange(n) + .5) / n * 2 - 1; X, Z = np.meshgrid(g * s.half + s.centre[0], g * s.half + s.centre[1]); s.floorL = s.stain(np.stack([X, 0 * X, Z], -1), x)
    def people(s):
        """light lines for the people, from samples in the middle of the arena"""
        c = np.array([[x * s.half * .35 + s.centre[0], y, z * s.half * .35 + s.centre[1]] for x in (-1, 0, 1) for z in (-1, 0, 1) for y in (.6, 1.3)]); 
        def k(n): n = norm(n); x = norm(np.cross(n, [.3, .2, .9])); t = np.array([0 * x, x, np.cross(n, x)]) * .02; P = c[:, None] + t; L = s.sample(P, np.broadcast_to(norm(n), P.shape).copy(), 64).reshape(-1, 3); return L
        def scr(L): c = s.show(np.full(3, .6), L) / .6; g = c @ np.array([.3, .6, .1]); return g + (c - g) * s.peoplesat          # skin stays skin in coloured light
        sd = s.suns[0][0] if s.suns else np.array([0, 1., 0]); hid = [o for o in bpy.context.scene.objects if o.name.startswith('sun')]
        for o in hid: o.hide_render = True
        up, dn, side = k([0, 1, 0]).mean(0), k([0, -1, 0]).mean(0), [k(v).mean(0) for v in ([1, 0, 0], [-1, 0, 0], [0, 0, 1], [0, 0, -1])]
        for o in hid: o.hide_render = False
        a, b = scr(up) * s.peoplek, scr(dn) * s.peoplek; s.above, s.below = a, b
        if hid: f = np.array(np.sort(k(sd), 0)[-6:]).mean(0); m = np.clip(sd[1] * .5 + .5, 0, 1); s.sunrgb = np.maximum(0, scr(f) - (a * m + b * (1 - m)))
        else: s.sunrgb = np.maximum(0, scr(np.max(side, 0)) - (a + b) / 2)
        s.sunrgb = s.sunrgb * s.sunk; s.sundir = sd
        if s.sunover: sd, s.sunrgb = norm(s.sunover[0]), np.array(s.sunover[1], 'f8'); s.sundir = sd
        rows = [x for x in s.text if not isinstance(x, str)]
        if rows:
            mid = np.array([(r[1] + r[2]) / 2 + [0, .75, 0] for r in rows]); nn = norm(np.array([-r[1] - r[2] for r in rows]) * [1, 0, 1] + [0, 0, 0]); nn = norm(nn + [0, .7, 0]); L = 0
            for sh in (-.33, 0, .33): P = mid + np.array([(r[2] - r[1]) * sh for r in rows]); x = norm(np.cross(nn, [.3, .2, .9])); y = np.cross(nn, x); L = L + s.sample(np.stack([P, P + x * .1, P + y * .1], 1), np.repeat(nn[:, None], 3, 1), 48).mean(1) / 3
            full = np.array([s.above * (n[1] * .5 + .5) + s.below * (.5 - n[1] * .5) + s.sunrgb * max(0, n @ sd) for n in nn]); k = (s.show(np.full(3, .6), L) / .6 @ [.3, .6, .1]) / (full @ [.3, .6, .1]); it = iter(np.clip(k, .3, 1.3)); s.text = [x if isinstance(x, str) else 'crowd %.2f %.2f %.2f %.2f %.2f %.2f %d %.2f%s' % (*x[1], *x[2], x[3], next(it), x[4]) for x in s.text]
    # ---- files
    def save(s, floortex=None, extra=None):
        P, N, C, T, M, F = [np.concatenate([a, b]) for a, b in zip(s.A, s.dead)]; col = np.concatenate([s.out, s.dead[2]]); raw = (F & RAW) > 0; mean = np.array([texmean(MATS[m][0]) if MATS[m][0] != '-' and 'add' not in MATS[m][2] and 'emissive' not in MATS[m][2] and 'cutout' not in MATS[m][2] else np.ones(3) for m in s.mats])
        col = fit(np.where(raw[:, None, None], col, col / mean[M][:, None])); st = (F & SKY) == 0; keep = s.mats
        # materials that are blended come last
        part = getattr(s, 'part', None); part = part(P.mean(1)) if part else np.zeros(len(P), int); meshes = []; tris = 0      # long roads come in pieces, only those in the picture are drawn
        for k in range(part.max() + 1):
            q = st & (part == k); n = 'arena/' + s.name + ('_%d' % k if k else ''); o = blender('out%d' % k, P[q], None, M[q], s.mats, N[q], T[q], col[q]); tris += ll.mesh(n, [o])[1]; meshes.append(n)
        if s.floor is not None:
            P, N, C, T, M, F = s.floor; fm = s.mats[M[0]]; mn = texmean(MATS[fm][0]); L = s.floorL; n = L.shape[0]; img = fit(s.show(s.floorimgs(), L) / mn)
            texture('arena/%s_light' % s.name, img, wrap=False); from PIL import Image; Image.fromarray((img * 255).astype('u1')).save('%s/%s_light.png' % (TMP, s.name))
            t2 = np.stack([(P[..., 0] - s.centre[0]) / s.half * .5 + .5, .5 - (P[..., 2] - s.centre[1]) / s.half * .5], -1); o = blender('fl', P, None, M, s.mats, N, T, np.ones_like(P), t2); tris += ll.mesh('arena/%s_floor' % s.name, [o], uv='UV', uv2='UV2')[1]; meshes.append('arena/%s_floor' % s.name)
        if s.sky_rows:
            P, N, C, T, M, F = s.data(s.sky_rows); o = blender('sk', P, None, M, s.mats, N, T, C); tris += ll.mesh('sky/' + s.name, [o])[1]
        f3 = lambda v: ' '.join('%.3f' % x for x in v); t = ['# written by tools/assets/arena_%s.py. Metres, degrees; yaw 0 looks along +z, 90 along +x. mesh with a second uv is multiplied by lightmap.' % s.name] + [x for x in s.text if x.startswith('title')]
        t += ['mesh ' + m for m in meshes] + (['lightmap arena/%s_light' % s.name] if s.floor is not None else []) + (['sky sky/' + s.name] if s.sky_rows else [])
        t += ['sun ' + f3(s.sundir) + ' ' + f3(s.sunrgb), 'above ' + f3(s.above), 'below ' + f3(s.below)] + [x for x in s.text if not x.startswith('title')]
        with open(ll._path('arena/' + s.name, '.txt'), 'w') as f: f.write('\n'.join(t) + '\n')
        size = sum(os.path.getsize(os.path.join(ll.OUT, p)) for p in [m + '.mesh' for m in meshes] + ['arena/%s_floor.mesh' % s.name, 'arena/%s_light.tex' % s.name, 'sky/%s.mesh' % s.name] if os.path.exists(os.path.join(ll.OUT, p))); log('%s: %d triangles, %d KB' % (s.name, tris, size // 1024)); materials()
    def floorimgs(s): return srgb(s.floorimg)
    # ---- far away
    @contextlib.contextmanager
    def far(s):
        """what is built inside goes to the sky mesh and keeps its colours"""
        keep = s.rows; s.rows = []; yield; s.sky_rows += s.rows; s.rows = keep
    def dome(s, stops, sundir=None, glow=None, wide=40, r=100, n=40, disc=None, dsize=3.0, low=-14):
        """stops: (height in degrees, colour) from below to the top; glow: colour near the sun"""
        e = np.array([q[0] for q in stops], 'f8'); c = np.array([q[1] for q in stops], 'f8'); sd = norm(sundir) if sundir is not None else None
        el = np.array([low, -4, 0, 3, 6, 10, 15, 21, 28, 38, 50, 66, 90.])
        def P(u, v): h = np.radians(el[np.round(v * (len(el) - 1)).astype(int)]); a = -u * 2 * np.pi; return np.stack([np.sin(a) * np.cos(h), np.sin(h), np.cos(a) * np.cos(h)], 1) * r
        def col(p):
            d = norm(p); h = np.degrees(np.arcsin(np.clip(d[:, 1], -1, 1))); k = np.stack([np.interp(h, e, c[:, i]) for i in range(3)], 1)
            if glow is not None: g = np.degrees(np.arccos(np.clip(d @ sd, -1, 1))); k = mix(k, glow, .85 * np.exp(-(g / wide) ** 2))
            return np.clip(k, 0, 1)
        s.patch(P, n, len(el) - 1, 'a_sky', col, fl=RAW | SKY)
        if disc is not None:
            c0 = sd * r * .97; x = norm(np.cross([0, 1, 0], sd)); y = np.cross(sd, x); R = r * math.tan(math.radians(dsize)); bg = col(np.array([sd]))[0]
            for q, (k, cc) in enumerate(((1.0, disc),)): p = [c0 + (x * math.cos(a) + y * math.sin(a)) * R * k for a in np.arange(20) * math.pi / 10]; s.add(np.array([[c0, p[(i + 1) % 20], p[i]] for i in range(20)]), 'a_sky', cc, fl=RAW | SKY)
    def ridge(s, r, h, seed, lit, shade, haze, hz=.5, n=60, base=-3, depth=14, a0=0, a1=360, sundir=None, snow=None, snowline=.6, f=(2, 9), rows=2, lift=None, pow_=1.0):
        """a chain of low poly mountains at distance r; haze mixes the colour of the air in, more at the foot"""
        L = Lump(seed, 14, *f); L2 = Lump(seed + 1, 14, f[1], f[1] * 3); sd = norm(sundir if sundir is not None else (s.suns[0][0] if s.suns else (0, 1, 0))); rr = np.random.default_rng(seed)
        a = np.radians(np.linspace(a0, a1, n + 1)); a[1:-1] += rr.uniform(-.3, .3, n - 1) * (a[1] - a[0]); q = np.stack([np.sin(a), 0 * a, np.cos(a)], 1); H = h * np.clip(.62 + .5 * L(q) + .28 * L2(q), .08, 2) ** pow_
        if lift is not None: H = H * lift(np.degrees(a) % 360)
        if a1 - a0 == 360: H[-1] = H[0]; a[-1] = a[0] + 2 * np.pi
        G = []
        for j in range(rows + 1):
            t = j / rows; jr = rr.uniform(-.5, .5, n + 1) * depth / rows * (0 < j < rows); jy = rr.uniform(-.12, .12, n + 1) * H * (0 < j < rows); jr[-1] = jr[0]; jy[-1] = jy[0]; R = r - depth * (1 - t) + jr; G.append(np.stack([np.sin(a) * R, base + (H - base) * t ** 1.25 + jy, np.cos(a) * R], 1))
        G = np.array(G); T = []
        for j in range(rows):
            for i in range(n):
                p, q2, u, v = G[j, i + 1], G[j, i], G[j + 1, i], G[j + 1, i + 1]; T += [[p, q2, u], [p, u, v]] if (i + j) % 2 else [[p, q2, v], [q2, u, v]]
        T = np.array(T); nn = norm(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])); l = np.clip(nn @ sd * .9 + .35, 0, 1); C = mix(np.broadcast_to(shade, (len(T), 3)), lit, l)
        if snow is not None: t = T[..., 1].mean(1) / h; w = step(snowline - .06, snowline + .06, t + .1 * L2(norm(T.mean(1)))) ; C = mix(C, mix(np.broadcast_to(snow[1], (len(T), 3)), snow[0], l), w)
        C = np.repeat(C[:, None], 3, 1); g = np.clip(hz + (1 - hz) * .75 * (1 - np.clip(T[..., 1] / max(h * .8, 1e-3), 0, 1)) ** 1.5, 0, 1); s.add(T, 'a_sky', mix(C, haze, g), fl=RAW | SKY)
    def cloud(s, az, el, size, light, dark, r=84, puffs=5, flat=.42, sundir=None, sub=1, haze=None, hz=0):
        sd = norm(sundir if sundir is not None else s.suns[0][0]); c = pol(az, r * math.cos(math.radians(el)), r * math.sin(math.radians(el))); m = ry(az); p0 = ico(sub); sq = np.array([1.25, .8, 1]); L = []
        for i in range(puffs): t = (i / max(1, puffs - 1) - .5) * 2; R = size * (.62 - .34 * abs(t)) * s.r.uniform(.8, 1.2); L.append((np.array([t * size * 1.25, s.r.uniform(-.05, .12) * size + R * .25, s.r.uniform(-.25, .25) * size]), R))
        for i, (o, R) in enumerate(L):
            v = p0 * R * sq; v[..., 1] = np.maximum(v[..., 1], -R * flat * .45); n = norm(p0 * [1, 1.25, 1]); mid = (v + o).mean(1); w = (v + o) @ m.T; nn = n @ m.T; keep = (nn.mean(1) @ norm(c)) < .15
            for j, (q, Q) in enumerate(L):
                if j != i: keep &= np.linalg.norm((mid - q) / sq, axis=1) > Q * .8
            w = w[keep]; nn = nn[keep]; y = p0[keep][..., 1]; l = np.clip(nn @ sd * .55 + .30 + .35 * y, 0, 1); C = mix(np.broadcast_to(dark, w.shape), light, l); C = mix(C, haze, hz) if haze is not None else C; s.add(w + c, 'a_sky', C, fl=RAW | SKY)
    def stars(s, n, col=(1, .96, .9), r=98, seed=5, low=8):
        rr = np.random.default_rng(seed); T = []; C = []
        for _ in range(n): d = norm(np.array([rr.normal(), abs(rr.normal()) + math.sin(math.radians(low)), rr.normal()])); x = norm(np.cross(d, [0, 1, .1])); y = np.cross(x, d); k = r * rr.uniform(.0014, .0034); p = d * r * .98; T += [[p - x * k, p + x * k, p + y * k * 1.6]]; C.append(mix(np.array([.35, .38, .6]), col, rr.random()))
        T = np.array(T); n_ = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); f = (n_ * T.mean(1)).sum(1) > 0; T[f] = T[f][:, ::-1]; s.add(T, 'a_sky', np.repeat(np.array(C)[:, None], 3, 1), fl=RAW | SKY)
    def shaft(s, p, d, length, w0, w1, col, m='a_shaft', cross=True):
        """light in the air from p along d: two crossed soft strips. col: how much light is added (black = none)"""
        p = np.asarray(p, 'f8'); d = norm(d); e = p + d * length; x = norm(np.cross(d, [0, 1, 0.01])); y = np.cross(d, x)
        for v in ((x, y) if cross else (x,)): q = [p - v * w0, p + v * w0, e + v * w1, e - v * w1]; s.add(np.array([[q[0], q[1], q[2]], [q[0], q[2], q[3]]]), m, col, uv=[[[0, 1], [1, 1], [1, 0]], [[0, 1], [1, 0], [0, 0]]], fl=RAW | NOCAST | FIX)
    def puff(s, p, x, y, col, m='a_puff'):
        p, x, y = map(lambda v: np.asarray(v, 'f8'), (p, x, y)); s.add([[p - x - y, p + x - y, p + x + y], [p - x - y, p + x + y, p - x + y]], m, col, uv=[[[0, 0], [1, 0], [1, 1]], [[0, 0], [1, 1], [0, 1]]], fl=RAW | NOCAST | FIX)

def split(A, L, Lm, Pm, Nm, Cm, mk, li):
    """cut the marked edges (0: corner 0 to 1, ...); the longest edge li is marked wherever any is"""
    P, N, C, T, M, F = A; Tm = (T + np.roll(T, -1, 1)) / 2; n = len(P); r = np.arange(n)[:, None]; o = (li[:, None] + np.arange(3)) % 3
    q = lambda a: a[r, o]                              # longest edge first
    vals = [(q(a), q(b)) for a, b in ((P, Pm), (N, Nm), (C, Cm), (T, Tm), (L, Lm))]; mk = mk[r, o]; out = [[] for _ in range(5)]; MM, FF = [], []
    pat = {(0, 0, 0): [(0, 1, 2)], (1, 0, 0): [(0, 3, 2), (3, 1, 2)], (1, 1, 0): [(0, 3, 2), (3, 1, 4), (3, 4, 2)], (1, 0, 1): [(0, 3, 5), (5, 3, 2), (3, 1, 2)], (1, 1, 1): [(0, 3, 5), (5, 3, 2), (3, 1, 4), (3, 4, 2)]}
    for k, ts in pat.items():
        sel = (mk == np.array(k, bool)).all(1)
        if not sel.any(): continue
        for t in ts:
            for i, (v, m) in enumerate(vals): al = np.concatenate([v[sel], m[sel]], 1); out[i].append(al[:, list(t)])
            MM.append(M[sel]); FF.append(F[sel])
    P, N, C, T, L = [np.concatenate(x) for x in out]; return [P, N, C, T, np.concatenate(MM), np.concatenate(FF)], L

def blender(name, P, C, M, mats, N=None, T=None, col=None, T2=None):
    """triangles to a Blender mesh. C: paint for baking (sRGB, stored as light); col: final colours, stored as they are"""
    n = len(P); me = bpy.data.meshes.new(name); q = P.reshape(-1, 3); co = np.stack([q[:, 0], -q[:, 2], q[:, 1]], 1).astype('f4'); me.vertices.add(n * 3); me.vertices.foreach_set('co', co.ravel()); me.loops.add(n * 3); me.loops.foreach_set('vertex_index', np.arange(n * 3, dtype='i4')); me.polygons.add(n); me.polygons.foreach_set('loop_start', np.arange(n, dtype='i4') * 3); me.polygons.foreach_set('material_index', np.asarray(M, 'i4'))
    if N is not None: me.polygons.foreach_set('use_smooth', np.ones(n, bool))
    me.update(calc_edges=True)
    if N is not None: v = norm(N.reshape(-1, 3)); me.normals_split_custom_set(np.stack([v[:, 0], -v[:, 2], v[:, 1]], 1).astype('f4'))
    if C is not None: a = me.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER'); a.data.foreach_set('color', np.concatenate([lin(C.reshape(-1, 3)), np.ones((n * 3, 1))], 1).astype('f4').ravel())
    if T is not None: u = me.uv_layers.new(name='UV'); u.uv.foreach_set('vector', T.reshape(-1, 2).astype('f4').ravel())
    if T2 is not None: u = me.uv_layers.new(name='UV2'); u.uv.foreach_set('vector', T2.reshape(-1, 2).astype('f4').ravel())
    if col is not None: a = me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER'); a.data.foreach_set('color_srgb', np.concatenate([np.clip(col.reshape(-1, 3), 0, 1), np.ones((n * 3, 1))], 1).astype('f4').ravel())
    for m in mats: b = bpy.data.materials.get(m) or bpy.data.materials.new(m); b.use_nodes = True; me.materials.append(b)
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); return o
def picture(name, a, space='Non-Color'):
    """rows from above; values as they are"""
    h, w = a.shape[:2]; im = bpy.data.images.new(name, w, h, float_buffer=True, alpha=True); im.colorspace_settings.name = space; b = np.ones((h, w, 4), 'f4'); b[..., :a.shape[2]] = a; im.pixels.foreach_set(b[::-1].ravel()); im.pack(); return im
def findmesh(name):
    for d in (ll.OUT, '/home/user/wt/props/assets/out'):
        p = os.path.join(d, name + '.mesh')
        if os.path.exists(p): return p
def readmesh(path):
    """[(material, P, N, colour with alpha, uv, uv2 or None)], flags; game axes"""
    d = open(path, 'rb').read(); _, nv, np_, ni, fl = struct.unpack('>4sHHII', d[:16]); o = 40; parts = []
    for i in range(np_): m, a, c = struct.unpack('>24sII', d[o:o + 32]); parts.append((m.split(b'\0')[0].decode(), a, c)); o += 32
    dt = np.dtype([('p', '>f4', 3), ('n', 'i1', 3), ('z', 'u1'), ('c', 'u1', 4), ('t', '>i2', 2)] + ([('t2', '>i2', 2)] if fl & 1 else [])); v = np.frombuffer(d, dt, nv, o); ix = np.frombuffer(d, '>u2', ni, o + nv * dt.itemsize).astype(int); out = []
    for m, a, c in parts: i = ix[a:a + c].reshape(-1, 3); out.append((m, v['p'][i].astype('f8'), v['n'][i] / 64., v['c'][i] / 255., v['t'][i] / 1024., v['t2'][i] / 1024. if fl & 1 else None))
    return out, fl
def materials():
    """rewrite this area's block in materials.txt"""
    p = os.path.join(ll.OUT, 'materials.txt'); old = open(p).read().split('\n') if os.path.exists(p) else []; out = []; skip = False
    for l in old:
        if l.startswith('#'): skip = l.strip() == '# arenas'
        if not skip: out.append(l)
    while out and not out[-1].strip(): out.pop()
    out += ['# arenas'] + [' '.join(x for x in (n, t, '-', f) if x) for n, (t, _, f) in MATS.items() if n[:2] == 'a_']
    with open(p, 'w') as f: f.write('\n'.join(out) + '\n')
