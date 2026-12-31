"""Pictures of the engine: particles, marks on the ground, flames, ribbons, stains, what is inside of cut things.
Only numpy, no Blender scene. Contact sheet in /tmp/shots/engine/fx.png. Writes assets/out/fx/*."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import ll
R = np.random.default_rng(5); sheet = []
def show(name, a):
    from PIL import Image
    a = np.asarray(a, 'f4'); a = a[..., None].repeat(3, 2) if a.ndim == 2 else a
    if a.shape[2] == 4: a = a[..., :3] * a[..., 3:] + np.array([.25, .28, .34]) * (1 - a[..., 3:])
    sheet.append(Image.fromarray((np.clip(a, 0, 1) * 255).astype('u1')))
def grid(w, h=None): h = h or w; y, x = np.mgrid[0:h, 0:w]; return (x + .5) / w * 2 - 1, (y + .5) / h * 2 - 1
def smooth(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def noise(n, freq, seed, octaves=4, gain=.5):
    """soft noise that repeats, 0..1"""
    out = np.zeros((n, n)); amp = 1; tot = 0; r = np.random.default_rng(seed)
    for o in range(octaves):
        f = freq * 2 ** o; g = r.random((f, f)); p = np.arange(n) / n * f; i = p.astype(int); t = p - i; t = t * t * t * (t * (t * 6 - 15) + 10); j = (i + 1) % f; i %= f
        a = g[np.ix_(i, i)]; b = g[np.ix_(i, j)]; c = g[np.ix_(j, i)]; d = g[np.ix_(j, j)]; tx = t[None, :]; ty = t[:, None]
        out += amp * ((a * (1 - tx) + b * tx) * (1 - ty) + (c * (1 - tx) + d * tx) * ty); tot += amp; amp *= gain
    out /= tot; return (out - out.min()) / (out.max() - out.min())
def cells(n, k, seed):
    """distance to the nearest and second nearest of k points, repeats"""
    r = np.random.default_rng(seed); p = r.random((k, 2)); y, x = np.mgrid[0:n, 0:n] / n; d = np.full((k, n, n), 9.)
    for i, (a, b) in enumerate(p): dx = np.abs(x - a); dy = np.abs(y - b); dx = np.minimum(dx, 1 - dx); dy = np.minimum(dy, 1 - dy); d[i] = np.hypot(dx, dy)
    d.sort(0); return d[0], d[1]
def blur(a, s):
    k = int(s * 3) + 1; w = np.exp(-np.arange(-k, k + 1) ** 2 / (2 * s * s)); w /= w.sum()
    for ax in (0, 1): p = np.pad(a, [(k, k) if i == ax else (0, 0) for i in (0, 1)], 'edge'); a = np.apply_along_axis(lambda v: np.convolve(v, w, 'valid'), ax, p)
    return a
def la(l, a): return np.stack([l, l, l, a], -1)

# ------------------------------------------------------------------ fx/bits: 4 x 4 pictures of 64
S = 64; x, y = grid(S); rad = np.hypot(x, y); atlas = np.zeros((256, 256, 4)); atlas[..., :3] = 1
def cell(i, l, a): a = a * smooth(1, .86, np.maximum(np.abs(x), np.abs(y))); atlas[i // 4 * S:(i // 4 + 1) * S, i % 4 * S:(i % 4 + 1) * S] = la(np.clip(l, 0, 1), np.clip(a, 0, 1))
for i in range(4):                                                      # puffs, lit from above
    h = np.zeros((S, S)); r = np.random.default_rng(40 + i)
    for k in range(9):
        a = r.random() * 6.28; d = r.random() ** .6 * .42; q = .25 + r.random() * .22; cx, cy = np.cos(a) * d, np.sin(a) * d * .9
        h = np.maximum(h, np.sqrt(np.clip(1 - ((x - cx) ** 2 + (y - cy) ** 2) / q ** 2, 0, None)) * q + (.45 - d) * .4 * (((x - cx) ** 2 + (y - cy) ** 2) < q ** 2))
    n = noise(S, 5, 60 + i, 3); h2 = h + (n - .5) * .14 * (h > 0); gy, gx = np.gradient(h2, 2 / S); nz = 1 / np.sqrt(1 + gx ** 2 + gy ** 2)
    lit = .74 + .26 * (gy * nz * .75 - gx * nz * .3); cell(i, blur(lit, 1.2), blur(smooth(.02, .34, h2), 2.2) * (.75 + .25 * n))
for i in range(4):                                                      # licks of fire
    r = np.random.default_rng(80 + i); n = noise(S, 4, 90 + i, 3); w = .46 * np.clip((1 - y) / 2, 0, 1) ** .0; t = (y + 1) / 2             # t 0 top .. 1 bottom
    mid = .22 * np.sin(t * 5 + i * 2) * (1 - t); wide = .50 * np.sqrt(np.clip(t, 0, 1)) * np.sqrt(np.clip(1.06 - t, 0, 1)) * 1.25; d = np.abs(x - mid) / np.maximum(wide, .01); a = smooth(1.05, .35, d + (n - .5) * .7)
    cell(4 + i, .55 + .45 * a, a * smooth(0, .15, t) * smooth(1, .9, t))
cell(8, np.ones((S, S)), np.clip(1 - rad, 0, 1) ** 2.2)
cell(9, np.ones((S, S)), np.clip(1 - np.abs(x) ** 2.0, 0, 1) * np.exp(-(y / .20) ** 2) * (.55 + .45 * smooth(-1, 1, x)) + .8 * np.exp(-((x - .55) ** 2 * 14 + y ** 2 * 40)))
cell(10, np.ones((S, S)), np.exp(-((rad - .74) / .085) ** 2) + .25 * np.clip(rad / .74, 0, 1) ** 3 * (rad < .78))
st = np.maximum(np.exp(-np.abs(y) * 26) * np.clip(1 - np.abs(x), 0, 1) ** 1.5, np.exp(-np.abs(x) * 26) * np.clip(1 - np.abs(y), 0, 1) ** 1.5); u, v = (x + y) * .7071, (x - y) * .7071
st = np.maximum(st, .55 * np.maximum(np.exp(-np.abs(v) * 30) * np.clip(1 - np.abs(u) * 1.7, 0, 1), np.exp(-np.abs(u) * 30) * np.clip(1 - np.abs(v) * 1.7, 0, 1))); cell(11, np.ones((S, S)), st + np.exp(-(rad / .2) ** 2))
d = np.hypot(np.where(x > .3, (x - .3) / .5, (x - .3) / 1.15), y / .5); cell(12, .72 + .5 * np.exp(-((x - .35) ** 2 + (y + .18) ** 2) / .035) - .25 * smooth(.3, 1, d), smooth(1, .82, d))                                 # a drop, head to the right
d = np.max([x * np.cos(a) + y * np.sin(a) - b for a, b in zip(np.arange(7) * .92 + .2, [.62, .7, .5, .66, .72, .55, .6])], 0); face = np.argmax([x * np.cos(a) + y * np.sin(a) for a in np.arange(7) * .92 + .2], 0)
cell(13, .62 + .36 * ((face * 5) % 7) / 7 - .2 * (y > .2), smooth(.04, -.04, d))
cell(14, np.ones((S, S)), np.clip(1.15 - rad * 1.3, 0, 1) ** 1.4)
d = np.maximum(np.abs(y) - .20 * (1 - .8 * np.abs(x)) - .03, np.abs(x) - .9); cell(15, .78 + .22 * (y < 0) - .1 * (np.sin(x * 9) > .4), smooth(.03, -.05, d))
ll.texture('fx/bits', atlas, 'IA8', mips=False, wrap=False); show('bits', atlas)

# ------------------------------------------------------------------ fx/marks: 4 x 2 pictures of 128
M = 128; x, y = grid(M); rad = np.hypot(x, y); ang = np.arctan2(y, x); marks = np.zeros((256, 512, 4)); marks[..., :3] = 1
def mark(i, l, a): a = a * smooth(1, .92, np.maximum(np.abs(x), np.abs(y))); marks[i // 4 * M:(i // 4 + 1) * M, i % 4 * M:(i % 4 + 1) * M] = la(np.clip(l, 0, 1), np.clip(a, 0, 1))
def blood(h):
    """edge dark and wet, a glint of light on the upper left"""
    a = smooth(.46, .54, h); gy, gx = np.gradient(blur(h, 1.5), 2 / M); g = np.clip((gx * .7 + gy * .7) * .16, 0, 1); return .78 - .28 * smooth(.75, .5, h) + .75 * g * smooth(.5, .6, h), a
for i in range(4):                                                      # splashes: a middle, arms and drops
    r = np.random.default_rng(100 + i); h = np.zeros((M, M)); n = noise(M, 5, 120 + i, 3)
    def blob(cx, cy, s, p=1.0): return np.exp(-(((x - cx) ** 2 + (y - cy) ** 2) / s ** 2) ** p)
    h += 1.15 * blob(0, 0, .30 + .06 * r.random())
    for k in range(13):
        a = k * .4833 + r.random() * .35; l = .30 + r.random() ** 1.6 * .52; s = .045 + .05 * r.random() * (1 - l * .7)
        for t in np.linspace(.15, 1, 9): h += .34 * blob(np.cos(a) * l * t, np.sin(a) * l * t, s * (1.25 - .75 * t) + .012)
        h += .95 * blob(np.cos(a) * l, np.sin(a) * l, s * (.8 + .5 * r.random()))
    for k in range(16): a = r.random() * 6.28; l = .45 + .45 * r.random(); h += 1.0 * blob(np.cos(a) * l, np.sin(a) * l, .015 + .03 * r.random())
    mark(i, *blood(h + (n - .5) * .22))
h = 1.25 - (rad + .16 * np.sin(ang * 3 + 1) + .09 * np.sin(ang * 7)) + (noise(M, 4, 140, 3) - .5) * .5; mark(4, *blood(h * .85))
n = noise(M, 6, 150, 4); rays = noise(M, 9, 151, 2); mark(5, .5 + .5 * n, smooth(.98, .15, rad + (n - .5) * .55) * (.55 + .45 * rays))
e = lambda a, rx, ry: np.hypot((x - a) / rx, y / ry); foot = np.maximum(smooth(1.05, .55, e(.22, .56, .30)), smooth(1.05, .5, e(-.60, .26, .23))); gap = 1; mark(6, np.ones((M, M)), foot * gap * (.7 + .3 * noise(M, 8, 160, 3)))
mark(7, np.ones((M, M)), np.clip(1 - rad, 0, 1) ** 1.3)                # a soft round one: contact shadow, pools of light
ll.texture('fx/marks', marks, 'IA8', mips=True, wrap=False); show('marks', marks)

# ------------------------------------------------------------------ noise for stains; flames; ribbons; insides
c1, c2 = cells(128, 34, 11); stain = noise(128, 4, 12, 5, .62) * .7 + (1 - np.clip(c1 / .13, 0, 1)) * .45; stain = (stain - stain.min()) / (stain.max() - stain.min()); ll.texture('fx/stain', stain[..., None].repeat(3, 2), 'I8'); show('stain', stain)
f = noise(128, 5, 21, 4, .55); f = np.clip((f - .5) * 1.25 + .5, 0, 1); ll.texture('fx/flicker', f[..., None].repeat(3, 2), 'I8'); show('flicker', f)
x, y = grid(64, 128); t = (y + 1) / 2; w = .72 * np.clip(t, 0, 1) ** .62 * np.sqrt(np.clip(1.02 - t ** 5, 0, 1)); d = np.abs(x) / np.maximum(w, .02); flame = np.clip(1.12 - d, 0, 1) ** .9 * smooth(0, .3, t) * smooth(1.0, .90, t) * (.35 + .65 * t); ll.texture('fx/flame', flame[..., None].repeat(3, 2), 'I8', mips=False, wrap=False); show('flame', flame)
x, y = grid(64, 32); v = (y + 1) / 2                                    # v 0 at the tip of the blade, 1 near the hand; u along the way
rib = smooth(0, .17, v) * (1 - v) ** 1.5 + .60 * np.exp(-((v - .15) / .06) ** 2); streak = np.repeat(noise(32, 8, 31, 3)[:, :1], 64, 1); rib = np.clip(rib * (.62 + .62 * streak), 0, 1); ll.texture('fx/ribbon', rib[..., None].repeat(3, 2), 'I8', mips=False, wrap=False); show('ribbon', rib)
c1, c2 = cells(128, 60, 41); fl = .62 + .55 * smooth(.0, .035, c2 - c1) * (.55 + .45 * noise(128, 6, 42, 4)); fl = fl * .8 + .32 * smooth(.62, .8, noise(128, 5, 43, 4)); ll.texture('fx/flesh', np.clip(np.stack([fl, fl * .97, fl * .95], -1), 0, 1)); show('flesh', np.clip(fl, 0, 1))
xx, yy = grid(128); ring = .80 + .16 * np.sin(np.hypot(xx * 1 + (noise(128, 3, 51, 2) - .5) * .3, yy) * 40) * .6 + .1 * (noise(128, 12, 52, 3) - .5); ll.texture('fx/rings', ring[..., None].repeat(3, 2)); show('rings', ring)
g = .86 + .28 * (noise(128, 16, 61, 4) - .5) + .1 * (noise(128, 40, 62, 2) - .5); ll.texture('fx/grain', np.clip(g, 0, 1)[..., None].repeat(3, 2)); show('grain', g)

# the edge of things seen in the chip's own way (by the normal): rgb light along the edge, alpha the glint of something wet
x, y = grid(64); r = np.hypot(x, y); edge = smooth(.60, 1.0, r) * (.45 + .55 * smooth(.75, -.6, y)); wet = np.exp(-(((x + .33) ** 2 + (y + .42) ** 2) / .030)) + .45 * np.exp(-(((x - .42) ** 2 + (y + .2) ** 2) / .02)); ll.texture('fx/rim', la(edge, np.clip(wet * .42, 0, 1)), 'IA8', mips=False, wrap=False); show('rim', edge)

# dark corners of the picture
x, y = grid(64); c = smooth(.62, 1.42, np.hypot(x, y * .94)); ll.texture('fx/corners', la(np.ones_like(c), c), 'IA8', mips=False, wrap=False); show('corners', c)

from PIL import Image
W = 1100; s = Image.new('RGB', (W, 700), (30, 30, 34)); px = py = hh = 0
for im in sheet:
    if px + im.width > W: px = 0; py += hh + 6; hh = 0
    s.paste(im, (px, py)); px += im.width + 6; hh = max(hh, im.height)
os.makedirs('/tmp/shots/engine', exist_ok=True); s.crop((0, 0, W, py + hh)).save('/tmp/shots/engine/fx.png')
