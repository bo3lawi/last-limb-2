"""Small repeating textures for the materials p_* (grey-white paint strokes: the colour itself is in the corners of the models) and their matcaps."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ll, numpy as np
from PIL import Image
SRC = '/tmp/shots/props/src'; os.makedirs(SRC, exist_ok=True)

def noise(w, h, fx, fy, seed):
    """soft noise that repeats, about -1..1, fx by fy cells"""
    r = np.random.RandomState(seed); g = r.rand(fy, fx) * 2 - 1
    x = np.arange(w) * fx / w; y = np.arange(h) * fy / h; xi = x.astype(int); yi = y.astype(int); u = x - xi; v = y - yi; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v)
    a = g[np.ix_(yi % fy, xi % fx)]; b = g[np.ix_(yi % fy, (xi + 1) % fx)]; c = g[np.ix_((yi + 1) % fy, xi % fx)]; d = g[np.ix_((yi + 1) % fy, (xi + 1) % fx)]
    return (a * (1 - u) + b * u) * (1 - v)[:, None] + (c * (1 - u) + d * u) * v[:, None]
def fbm(w, h, fx, fy, seed, n=4):
    return sum(noise(w, h, fx << k, fy << k, seed + k) * .5 ** k for k in range(n)) / 1.6
def cells(w, h, n, seed, asp=1):
    """distance to the nearest and second nearest of n points, repeats"""
    r = np.random.RandomState(seed); p = r.rand(n, 2); y, x = np.mgrid[0:h, 0:w]; x = (x + .5) / w; y = (y + .5) / h; d = []
    for px, py in p:
        dx = np.abs(x - px); dx = np.minimum(dx, 1 - dx); dy = np.abs(y - py); dy = np.minimum(dy, 1 - dy); d.append(np.hypot(dx * asp, dy))
    d = np.array(d); k = d.argmin(0); s = np.sort(d, 0); return s[0], s[1], k
def save(name, g, tint=(1, 1, 1), fmt='CMPR'):
    a = np.clip(g if g.ndim == 3 else g[..., None] * np.array(tint), 0, 1); Image.fromarray((a * 255 + .5).astype('u1')).save('%s/%s.png' % (SRC, name.split('/')[-1] if not name.startswith('mc/') else name.replace('/', '_'))); return a

def tex(name, g, **k):
    ll.texture('prop/' + name, save(name, g), 'CMPR')

N = 128
# wood: long strokes along v, some dark lines, softly painted light edges
warp = fbm(N, N, 2, 2, 5) * 6; y, x = np.mgrid[0:N, 0:N]; g = fbm(N, N, 14, 1, 11, 3); X = ((x + warp).astype(int)) % N; g = np.take_along_axis(g, X, 1)
ln = noise(N, N, 9, 2, 31); ln = np.take_along_axis(ln, X, 1); ln = np.exp(-(ln / .10) ** 2)
fine = noise(N, N, 48, 5, 44); w = .86 + g * .20 - ln * .20 + fine * .05
tex('t_wood', np.stack([w, w * .985, w * .96], 2))
# boards: four to a repeat, each of its own tone, dark joints with a light edge, butt joints and nails
b = np.zeros((N, N)); xx = np.mgrid[0:N, 0:N][1]; yy = np.mgrid[0:N, 0:N][0]
for i, (t, sh) in enumerate(((1.0, 0), (.88, 41), (.96, 83), (.82, 19))):
    k = xx // 32 == i; b = np.where(k, t * np.roll(w, sh * 3, 0)[:, ::1 if i & 1 else -1], b); j = (yy - sh * 2) % N
    b = np.where(k & (j == 0), b * .55, b); b = np.where(k & (j == 1), b * 1.08, b)
    for nx in (8, 23): b = np.where((np.abs(xx - i * 32 - nx) < 1.6) & ((np.abs(j - 5) < 1.6) | (np.abs(j - N + 5) < 1.6)), .45, b)
b = np.where(xx % 32 == 0, .42, np.where(xx % 32 == 31, b * .72, np.where(xx % 32 == 1, b * 1.08, b)))
tex('t_plank', np.stack([b, b * .985, b * .955], 2))
# metal: hammer marks and long scratches
a, b, k = cells(N, N, 38, 3); d = .90 + np.clip((b - a) * 1.2, 0, .10) - .05 + fbm(N, N, 4, 4, 9) * .10
r = np.random.RandomState(4); sc = np.zeros((N, N))
for i in range(34):
    x0, y0, an, L = r.rand() * N, r.rand() * N, r.rand() * .5 + (0 if r.rand() < .7 else 1.6), 8 + r.rand() * 34
    for t in np.linspace(0, L, 60): sc[int(y0 + np.cos(an) * t) % N, int(x0 + np.sin(an) * t) % N] = (.13 if i % 3 else -.16) * np.sin(np.pi * t / L)
tex('t_metal', d + sc)
# leather
a, b, k = cells(N, N, 120, 6); g = .84 + np.clip((b - a) * 3.0, 0, .14) + fbm(N, N, 3, 3, 21) * .16; tex('t_leather', g)
# strap wound around a grip: one turn is one repeat, slanting
y, x = np.mgrid[0:64, 0:64]; s = ((y + x) % 64) / 64.; p = np.where(s < .86, .70 + .30 * np.sin(np.pi * np.clip(s / .86, 0, 1)) ** .6 * (.75 + .25 * s), .34); p = p + noise(64, 64, 16, 16, 2) * .05
ll.texture('prop/t_wrap', save('t_wrap', p), 'CMPR')
# paint on wood: mostly even, chipped, thin joints of the boards
g = .93 + fbm(N, N, 5, 2, 61) * .10; j = ((x_ := np.mgrid[0:N, 0:N][1]) % 32); g = np.where(j == 0, g * .72, np.where(j == 1, g * 1.05, g)); ch = fbm(N, N, 12, 8, 70); g = np.where(ch > .56, g * .86, np.where(ch > .53, g * 1.07, g)); tex('t_paint', g)
# cloth: weave and soft folds
y, x = np.mgrid[0:N, 0:N]; g = .90 + .05 * np.sin(x * np.pi / 2) * np.sin(y * np.pi / 2) + fbm(N, N, 4, 2, 81) * .14 + noise(N, N, 32, 64, 5) * .035; tex('t_cloth', g)
# stone: chips with light upper edges
a, b, k = cells(N, N, 26, 8); f = np.random.RandomState(1).rand(26)[k]; e = b - a; g = .84 + (f - .5) * .14 + fbm(N, N, 6, 6, 90) * .20 - np.exp(-(e / .012) ** 2) * .13; g += np.clip(np.roll(g, 1, 0) - g, -.05, .05); tex('t_stone', g)
# straw: many stalks
r = np.random.RandomState(12); g = np.full((N, N), .55)
for i in range(420):
    x0, y0, an, L, c = r.rand() * N, r.rand() * N, (r.rand() - .5) * .9, 20 + r.rand() * 40, .62 + r.rand() * .42
    for t in np.linspace(0, L, 80):
        yy = int(y0 + np.cos(an) * t) % N; xx = int(x0 + np.sin(an) * t) % N; g[yy, xx] = c; g[yy, (xx + 1) % N] = c * .86; g[yy, (xx + 2) % N] = min(g[yy, (xx + 2) % N], c * .55)
tex('t_straw', g)
# ice: bright cracks
a, b, k = cells(N, N, 14, 15); e = b - a; f = np.random.RandomState(2).rand(14)[k]; g = .80 + (f - .5) * .16 + np.exp(-(e / .02) ** 2) * .28 + fbm(N, N, 4, 4, 33) * .10; tex('t_ice', np.stack([g * .96, g, g * 1.02], 2))

# matcaps, 64 x 64: what a ball of it would show. Middle = towards the viewer, top = up
def ball(fn):
    y, x = np.mgrid[0:64, 0:64]; x = (x - 31.5) / 31; y = (31.5 - y) / 31; r = np.hypot(x, y); k = np.minimum(1, .999 / np.maximum(r, 1e-6)); x = x * k; y = y * k; z = np.sqrt(np.maximum(0, 1 - x * x - y * y)); return np.clip(fn(x, y, z), 0, 1)
def sm(a, b, t): t = np.clip((t - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def spot(x, y, z, d, s, soft=.02):
    d = np.array(d) / np.linalg.norm(d); return sm(s, s + soft, x * d[0] + y * d[1] + z * d[2])
def metal(dark, mid, sky, hot, warm):
    def f(x, y, z):
        h = y + .22 * x; c = np.zeros(x.shape + (3,)); hor = sm(-.12, .06, h)[..., None]
        low = np.array(dark) * (1 - sm(-.95, -.1, h)[..., None] * .4) + np.array(warm) * sm(-.55, -.98, h)[..., None]; up = np.array(mid) + (np.array(sky) - np.array(mid)) * sm(.0, .9, h)[..., None]
        c = low + (up - low) * hor; c = c + np.array(hot) * (spot(x, y, z, (-.45, .62, .64), .90, .07)[..., None] * .9 + spot(x, y, z, (.7, .15, .3), .95, .04)[..., None] * .35)
        return c
    return f
for n, f in {'steel': metal((.10, .11, .15), (.42, .45, .52), (.74, .82, .95), (.9, .85, .72), (.30, .20, .14)), 'iron': metal((.07, .07, .09), (.24, .25, .29), (.50, .55, .66), (.7, .66, .58), (.24, .14, .09)),
             'gold': metal((.16, .07, .03), (.62, .40, .13), (.98, .80, .42), (1, .92, .66), (.42, .18, .06)),
             'wet': lambda x, y, z: np.stack([(.46 + sm(.0, 1, 1 - z) ** 2 * .12 + spot(x, y, z, (-.4, .6, .7), .95, .02) * .46 + spot(x, y, z, (.5, -.4, .75), .975, .02) * .12) * k for k in (.96, .98, 1)], 2)}.items():
    a = save('mc/' + n, ball(f)); ll.texture('mc/p_' + n, a, 'CMPR', mips=False, wrap=False)
