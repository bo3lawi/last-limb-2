"""Tiling detail textures of the arenas, all drawn here from noise. Light greys and soft colours: the baked light multiplies them.
/tmp/bl/v/bin/python tools/assets/arena_tex.py [names]   (picture of all in /tmp/arw/tex_<name>.png)"""
import sys, os
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
N = 512; TMP = '/tmp/arw'; os.makedirs(TMP, exist_ok=True)
fy, fx = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N, indexing='ij')
Y, X = np.meshgrid((np.arange(N) + .5) / N, (np.arange(N) + .5) / N, indexing='ij')          # 0..1, y down

def noise(seed, lo, hi, sx=1, sy=1, beta=1):
    """repeats at the borders; waves between lo and hi per tile; sx, sy > 1 stretch it along that axis; mean 0, deviation 1"""
    r = np.random.default_rng(seed); f = np.hypot(fx * sx, fy * sy); g = np.fft.fft2(r.normal(size=(N, N)))
    w = np.where((f >= lo) & (f <= hi), np.maximum(f, 1e-6) ** -beta, 0); a = np.real(np.fft.ifft2(g * w)); return (a - a.mean()) / a.std()
def blur(a, s): return np.real(np.fft.ifft2(np.fft.fft2(a) * np.exp(-2 * (np.pi * s / N) ** 2 * (fx ** 2 + fy ** 2))))
def step(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def relief(h, k):
    """light from the upper left on a height picture"""
    dx = np.roll(h, -1, 1) - np.roll(h, 1, 1); dy = np.roll(h, -1, 0) - np.roll(h, 1, 0); return np.clip((dx * .6 + dy * .8) * k, -1, 1)
def voronoi(seed, n, wob=.004, relax=2, ax=1.0):
    """nearest, second and the number of the nearest cell; repeats"""
    r = np.random.default_rng(seed); p = r.random((n, 2)); wx = X + noise(seed + 1, 2, 10) * wob; wy = Y + noise(seed + 2, 2, 10) * wob
    def dist(p, gx, gy):
        d1 = np.full(gx.shape, 9.); d2 = d1.copy(); i1 = np.zeros(gx.shape, int)
        for i in range(len(p)):
            dx = gx - p[i, 0]; dx -= np.round(dx); dy = gy - p[i, 1]; dy -= np.round(dy); d = np.hypot(dx * ax, dy)
            m = d < d1; d2 = np.where(m, d1, np.minimum(d2, d)); i1 = np.where(m, i, i1); d1 = np.where(m, d, d1)
        return d1, d2, i1
    c = slice(None, None, 8)
    for _ in range(relax):
        _, _, i = dist(p, X[c, c], Y[c, c])
        for k in range(n):
            m = i == k
            if m.any():
                dx = X[c, c][m] - p[k, 0]; dx -= np.round(dx); dy = Y[c, c][m] - p[k, 1]; dy -= np.round(dy); p[k] = (p[k] + [dx.mean(), dy.mean()]) % 1
    return dist(p, wx, wy)
def blocks(seed, rows, widths, gap=.012, rad=.02, wob=.003, shift=True):
    """rows of stones; returns distance to the border (positive inside) and a number per stone. rows: heights, sum 1; widths: how many per row"""
    r = np.random.default_rng(seed); wx = (X + noise(seed + 1, 2, 14) * wob) % 1; wy = (Y + noise(seed + 2, 2, 14) * wob) % 1
    d = np.zeros((N, N)); num = np.zeros((N, N), int); y0 = 0; k = 0
    for j, h in enumerate(rows):
        c = widths[j % len(widths)]; w = 1 + (r.random(c) - .5) * .7; w /= w.sum(); e = np.concatenate([[0], np.cumsum(w)]) + (r.random() if shift else 0)
        inrow = (wy >= y0) & (wy < y0 + h); cy = y0 + h / 2
        for i in range(c):
            cx = (e[i] + e[i + 1]) / 2; dx = wx - cx; dx -= np.round(dx); hw = w[i] / 2 - gap / 2; hh = h / 2 - gap / 2
            qx = np.abs(dx) - (hw - rad); qy = np.abs(wy - cy) - (hh - rad); sd = rad - (np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0))
            m = inrow & (np.abs(dx) <= w[i] / 2 + 1e-6); d = np.where(m, sd, d); num = np.where(m, k, num); k += 1
        y0 += h
    return d, num, k
def tones(seed, n, k): return 1 + (np.random.default_rng(seed).random(n) - .5) * 2 * k
def rgb(g, c=(1, 1, 1)): return np.clip(g[..., None] * np.array(c), 0, 1)
def strokes(seed, n, length, width, angle, spread, lo, hi, base):
    """many thin pointed strokes, wrapped"""
    from PIL import Image, ImageDraw
    r = np.random.default_rng(seed); im = Image.fromarray(np.clip(base * 255, 0, 255).astype('u1')); d = ImageDraw.Draw(im)
    for _ in range(n):
        x, y = r.random(2) * N; a = angle + (r.random() - .5) * 2 * spread; l = length * (.5 + r.random()); w = width * (.6 + .8 * r.random()); v = int(255 * (lo + (hi - lo) * r.random()))
        ex, ey = x + np.cos(a) * l, y - np.sin(a) * l; nx, ny = np.sin(a) * w, np.cos(a) * w
        for ox in (-N, 0, N):
            for oy in (-N, 0, N):
                if -l < x + ox < N + l and -l < y + oy < N + l: d.polygon([(x + ox - nx, y + oy - ny), (x + ox + nx, y + oy + ny), (ex + ox, ey + oy)], fill=v)
    return np.asarray(im).astype('f4') / 255

def sand():
    g = .87 + .030 * noise(1, 3, 10) + .028 * noise(2, 30, 120, beta=0) ; rip = np.sin(2 * np.pi * (Y * 9 + noise(3, 1, 4) * .32)); g += .030 * rip * step(-.6, 1, noise(4, 1, 4))
    d1, d2, i = voronoi(5, 90, 0, 0); s = np.random.default_rng(6).random(90) * .008 + .003; m = 1 - step(.7, 1.0, d1 / s[i]); sh = 1 - step(.8, 1.5, np.roll(d1, (3, 3), (0, 1)) / s[i])
    g = g * (1 - .22 * sh * (1 - m)); g = g * (1 - m) + m * (tones(7, 90, .1)[i] * .88); return rgb(g, (1, .985, .955))
def cobble():
    d1, d2, i = voronoi(11, 46, .004); e = d2 - d1; h = step(0, .05, e) ** .6; m = step(.006, .022, e)
    g = .86 * tones(12, 46, .10)[i] + .018 * noise(13, 6, 60) + relief(blur(h, 3), 1.7) * .20; g = g * m + (.44 + .03 * noise(14, 10, 80)) * (1 - m); g *= .8 + .2 * step(0, .035, e); return rgb(g, (1, .985, .965))
def stone():
    d, i, n = blocks(21, [.26, .22, .29, .23], [3, 4, 3, 4], .014, .03, .0035); m = step(-.002, .006, d); h = step(0, .022, d)
    g = .86 * tones(22, n, .09)[i] + .022 * noise(23, 2, 9) + .015 * noise(24, 20, 90, beta=.3) + relief(blur(h, 2), 1.8) * .17
    chip = step(1.25, 1.9, noise(25, 8, 30)) * step(.004, .02, d); g -= .09 * chip; g = g * m + (.50 + .02 * noise(26, 10, 80)) * (1 - m); return rgb(g, (1, .985, .96))
def bricks():
    d, i, n = blocks(31, [.125] * 8, [4, 5, 4], .016, .014, .0028); m = step(-.001, .006, d); h = step(0, .016, d)
    g = .84 * tones(32, n, .14)[i] + .02 * noise(33, 3, 12) + .02 * noise(34, 25, 100, beta=.3) + relief(blur(h, 2), 1.6) * .16; r = np.random.default_rng(35).random(n)[i][..., None]
    c = np.array([1, .90, .84]) * (1 - r) + np.array([1, .96, .93]) * r; a = np.clip(g[..., None] * c, 0, 1); return a * m[..., None] + (np.array([.60, .57, .54]) + .02 * noise(36, 10, 80)[..., None]) * (1 - m[..., None])
def planks():
    n = 5; r = np.random.default_rng(41); wx = X * n + noise(42, 1, 5, 1, 4) * .012; k = np.floor(wx).astype(int) % n; u = wx - np.floor(wx); off = r.random(n)[k]
    grain = np.zeros((N, N)); fine = np.zeros((N, N))
    for j in range(n): grain = np.where(k == j, noise(43 + j, 4, 70, 1, 14, .4), grain); fine = np.where(k == j, noise(60 + j, 20, 200, 1, 20, 0), fine)
    g = .84 * tones(44, n, .10)[k] + .040 * grain + .02 * fine; e = np.minimum(u, 1 - u); g += .06 * step(.10, .02, u) - .07 * step(.90, .99, u); g *= .42 + .58 * step(.004, .035, e)
    v = (Y + off) % 1; j = np.abs(v - .5); g *= .5 + .5 * step(.002, .007, j)                        # butt joints
    for s in (-.025, .025):
        for c in (.22, .78): q = np.hypot((u - c) / n, v - .5 - s); g = np.where(q < .0065, .42, g); g = np.where((q >= .0065) & (q < .010), g * 1.05, g)
    return rgb(g, (1, .955, .90))
def logs():
    n = 4; wx = X * n; k = np.floor(wx).astype(int) % n; u = wx - np.floor(wx); g = np.zeros((N, N))
    for j in range(n): g = np.where(k == j, noise(143 + j, 3, 60, 1, 12, .5), g)
    s = np.sin(np.pi * u); return rgb((.66 + .26 * s ** .7) * (1 + .05 * g) * tones(149, n, .07)[k] * (.75 + .25 * step(0, .08, np.minimum(u, 1 - u))), (1, .95, .89))
def snow():
    g = .945 + .018 * noise(51, 2, 7) + .010 * noise(52, 30, 160, beta=0) + relief(noise(53, 3, 12), .6) * .028; a = rgb(g, (.985, .995, 1)); sp = step(3.0, 3.5, noise(54, 60, 200, beta=0)); return np.clip(a + sp[..., None] * .06, 0, 1)
def grass():
    b = .66 + .035 * noise(61, 2, 8) + .02 * noise(62, 20, 60); b = strokes(63, 2600, 24, 1.7, np.pi / 2, .7, .58, .92, b); return rgb(b, (.97, 1, .86))
def dirt():
    g = .83 + .035 * noise(71, 2, 8) + .028 * noise(72, 8, 40) + .02 * noise(73, 40, 160, beta=0) + relief(noise(74, 4, 30), .35) * .05
    d1, d2, i = voronoi(75, 130, 0, 1); s = np.random.default_rng(76).random(130) ** 2 * .018 + .004; t = d1 / s[i]; m = 1 - step(.75, 1.0, t); sh = 1 - step(.8, 1.45, np.roll(t, (4, 3), (0, 1)))
    st = .87 * tones(77, 130, .1)[i] + relief(blur(1 - np.clip(t, 0, 1), 1.5), 1.6) * .14; g = g * (1 - .26 * sh); g = g * (1 - m) + st * m; return rgb(g, (1, .965, .92))
def rock():
    d1, d2, i = voronoi(81, 26, .015, 1, 1.0); r = np.random.default_rng(82); t = r.random((26, 2)) - .5
    f = t[i, 0] * (X * 0 + 1) * .16; g = .84 + f + relief(noise(83, 2, 22, beta=1.1), 1.3) * .085 + .02 * noise(84, 20, 120, beta=.2) + .02 * noise(85, 1, 5); g -= .12 * (1 - step(0, .012, d2 - d1)); g += .05 * step(.012, .02, d2 - d1) * (1 - step(.02, .04, d2 - d1)); return rgb(g, (1, .99, .975))
def marble():
    q = 2; e = np.minimum((X * q) % 1, 1 - (X * q) % 1); f = np.minimum((Y * q) % 1, 1 - (Y * q) % 1); k = (np.floor(X * q) + np.floor(Y * q)).astype(int) % 2
    v = np.zeros((N, N))
    for s, w in ((91, .035), (92, .05), (93, .03)): a = noise(s, 1, 9, beta=1.4); v += np.exp(-(a / w) ** 2) * step(-.4, 1, noise(s + 9, 1, 5))
    g = .90 + .012 * noise(94, 2, 8) - .10 * np.clip(v, 0, 1); g *= np.where(k == 0, 1, .90); m = np.minimum(e, f); g += .035 * (step(.03, .012, m)); g *= .62 + .38 * step(.004, .012, m); return rgb(g, (1, .985, .97))
def roof():
    rows = 8; cols = 8; y = Y * rows; j = np.floor(y).astype(int); v = y - j; r = np.random.default_rng(101); g = np.zeros((N, N)); wob = noise(102, 2, 12) * .03
    x = X * cols + (j % 2) * .5 + wob; i = np.floor(x).astype(int) % cols; u = x - np.floor(x); c = 1 - (2 * u - 1) ** 2 * .22; t = tones(103, rows * cols, .13)[(j % rows) * cols + i]
    g = .84 * t * (.80 + .22 * v) + .02 * noise(104, 3, 60, 1, 5, .5); g = np.where(v > c, .44, g); g = np.where((v <= c) & (v > c - .09), g * 1.10, g); g *= .5 + .5 * step(.0, .05, np.minimum(u, 1 - u)); g *= .62 + .38 * step(0, .26, v); return rgb(g, (1, .95, .92))
def bark():
    g = .76 + .10 * noise(111, 3, 40, 1, 5, .6); h = np.abs(noise(112, 2, 14, 1, 4, .6)); g *= .55 + .45 * step(0, .35, h); return rgb(g, (1, .96, .90))
def hay():
    b = np.full((N, N), .62); b = strokes(121, 5200, 46, 1.6, .15, .8, .55, .98, b); return rgb(b, (1, .95, .74))
def plaster():
    g = .90 + .018 * noise(131, 2, 8) + .012 * noise(132, 15, 80, beta=.3) + relief(noise(133, 3, 20), .5) * .03; c = np.exp(-(noise(134, 1, 12, beta=1.5) / .012) ** 2) * step(.8, 1.4, noise(135, 1, 4)); return rgb(g - .16 * c, (1, .98, .95))
def cloth():
    g = .90 + .03 * noise(161, 1, 6, 1, 3) + .02 * np.sin(X * 2 * np.pi * 64) * np.sin(Y * 2 * np.pi * 64); return rgb(g)
def lava():
    d1, d2, i = voronoi(151, 24, .03, 1); e = np.clip((d2 - d1) * 9, 0, 1); h = noise(152, 2, 20); t = np.clip(1.05 - e * .85 + .10 * h, 0, 1)[..., None]
    a = np.array([.70, .13, .03]); b = np.array([1, .46, .07]); c = np.array([1, .90, .42]); return np.where(t < .5, a + (b - a) * t * 2, b + (c - b) * (t * 2 - 1))
def water():
    g = .72 + .10 * noise(171, 4, 60, 1, 9, .6) + .16 * step(.9, 1.8, noise(172, 5, 60, 1, 7, .5)); return rgb(g, (.92, .98, 1))
ALL = dict(sand=sand, cobble=cobble, stone=stone, bricks=bricks, planks=planks, logs=logs, snow=snow, grass=grass, dirt=dirt, rock=rock, marble=marble, roof=roof, bark=bark, hay=hay, plaster=plaster, cloth=cloth, lava=lava, water=water)
def shaft():
    """soft strip for light that falls in: bright in the middle, faded at the ends"""
    n = 64; y, x = np.meshgrid((np.arange(n) + .5) / n, (np.arange(n) + .5) / n, indexing='ij'); return step(0, .45, np.minimum(x, 1 - x)) * step(0, .06, y) * step(1, .35, y)
def puff():
    n = 128; y, x = np.meshgrid((np.arange(n) + .5) / n * 2 - 1, (np.arange(n) + .5) / n * 2 - 1, indexing='ij'); r = np.hypot(x, y); return np.clip((1 - r) * 1.3, 0, 1) ** 2

def crowd():
    """two rows of eight onlookers, waist up, as cut out pictures for the far seats"""
    from PIL import Image, ImageDraw
    r = np.random.default_rng(7); S = 4; W, H = 256 * S, 128 * S; im = Image.new('RGBA', (W, H), (90, 60, 50, 0)); cl = [(170, 66, 54), (112, 122, 82), (206, 150, 74), (92, 104, 150), (146, 100, 78), (214, 192, 156), (130, 68, 108), (82, 130, 130), (226, 214, 196), (190, 92, 50)]
    sk = [(232, 182, 144), (214, 160, 122), (178, 124, 90), (240, 196, 160)]; hr = [(78, 50, 36), (50, 38, 36), (172, 118, 64), (160, 150, 142), (120, 66, 40)]; mul = lambda c, k: tuple(int(min(255, v * k)) for v in c) + (255,)
    for row in range(2):
        L = Image.new('RGBA', (W, H // 2), (90, 60, 50, 0))
        for i in range(8):
            q = Image.new('RGBA', (W, H // 2), (90, 60, 50, 0)); d = ImageDraw.Draw(q); u = S; cx = (i * 32 + 16 + r.uniform(-3, 3)) * S; y0 = r.uniform(18, 27) * S; k = r.uniform(.92, 1.08); c = cl[r.integers(10)]; s = sk[r.integers(4)]; h = hr[r.integers(5)]; w = 11.5 * k * S; H2 = H // 2
            up = r.random() < .42
            for g in (-1, 1):                          # arms
                if up and (g > 0 or r.random() < .6): d.line([(cx + g * w * .8, y0 + 17 * u), (cx + g * w * 1.25, y0 + 4 * u), (cx + g * w * 1.1, y0 - 9 * u)], fill=mul(c, .84 if g > 0 else 1.0), width=int(5.5 * u), joint='curve'); d.ellipse([cx + g * w * 1.1 - 3.4 * u, y0 - 14 * u, cx + g * w * 1.1 + 3.4 * u, y0 - 7 * u], fill=mul(s, 1))
                else: d.line([(cx + g * w * .85, y0 + 17 * u), (cx + g * w * 1.1, H2)], fill=mul(c, .74 if g > 0 else .94), width=int(6 * u))
            d.rounded_rectangle([cx - w, y0 + 12 * u, cx + w, H2 + 40], 7 * u, fill=mul(c, 1)); d.rectangle([cx + w * .25, y0 + 19 * u, cx + w, H2], fill=mul(c, .80)); d.ellipse([cx - 4 * u, y0 + 10 * u, cx + 4 * u, y0 + 17 * u], fill=mul(s, .78))
            d.ellipse([cx - 7 * u, y0 - 3 * u, cx + 7 * u, y0 + 13.5 * u], fill=mul(s, 1)); d.chord([cx - 7 * u, y0 - 3 * u, cx + 7 * u, y0 + 13.5 * u], -62, 62, fill=mul(s, .84))
            m = r.random()
            if m < .3: d.pieslice([cx - 9 * u, y0 - 6 * u, cx + 9 * u, y0 + 10 * u], 180, 360, fill=mul(cl[r.integers(10)], .9))
            elif m < .5: d.rounded_rectangle([cx - 8.6 * u, y0 - 6 * u, cx + 8.6 * u, y0 + 15 * u], 7 * u, fill=mul(c, .72)); d.ellipse([cx - 5.4 * u, y0 - 1 * u, cx + 5.4 * u, y0 + 12 * u], fill=mul(s, .95))
            else: d.pieslice([cx - 7.8 * u, y0 - 5 * u, cx + 7.8 * u, y0 + 11 * u], 175, 365, fill=mul(h, 1))
            for g in (-1, 1): d.rectangle([cx + g * 3 * u - u * .9, y0 + 5 * u, cx + g * 3 * u + u * .9, y0 + 7 * u], fill=(60, 36, 30, 255))
            if up: d.ellipse([cx - 2 * u, y0 + 8.4 * u, cx + 2 * u, y0 + 11.6 * u], fill=(110, 40, 36, 255))
            L.alpha_composite(q)
        im.paste(L, (0, row * H // 2))
    return np.asarray(im.resize((256, 128), Image.LANCZOS))

def chain():
    """one link seen from the front, one from the side; repeats upwards"""
    from PIL import Image, ImageDraw
    S = 8; W, H = 32 * S, 64 * S; im = Image.new('RGBA', (W, H), (110, 105, 108, 0)); d = ImageDraw.Draw(im); q = lambda x0, y0, x1, y1, r, c: d.rounded_rectangle([x0 * S, y0 * S, x1 * S, y1 * S], r * S, fill=c); no = (110, 105, 108, 0)
    q(5, -6, 27, 38, 11, (150, 145, 150, 255)); q(5, 58, 27, 102, 11, (150, 145, 150, 255)); q(6, -5, 15, 36, 9, (222, 216, 218, 255)); q(6, 59, 15, 101, 9, (222, 216, 218, 255)); q(12, 1, 20, 31, 4, no); q(12, 65, 20, 95, 4, no); q(12.5, 27, 19.5, 69, 3.5, (175, 170, 174, 255)); q(13, 28, 16, 68, 1.5, (235, 230, 232, 255)); q(12.5, -37, 19.5, 5, 3.5, (175, 170, 174, 255)); q(13, -36, 16, 4, 1.5, (235, 230, 232, 255))
    return np.asarray(im.resize((32, 64), Image.LANCZOS))
if __name__ == '__main__':
    import ll, arena_kit
    from PIL import Image
    want = sys.argv[1:]
    for n, f in ALL.items():
        if want and n not in want: continue
        a = np.asarray(f(), 'f4'); mean = a.mean(); a = a.reshape(N // 2, 2, N // 2, 2, 3).mean((1, 3)) if n in ('cloth', 'lava', 'water', 'snow', 'plaster', 'roof') else a; a = np.clip(a, 0, 1) ** (np.log(.80) / np.log(mean)) if mean < .78 and n not in ('lava', 'water') else a      # bright enough to carry painted colours
        Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype('u1')).save('%s/tex_%s.png' % (TMP, n)); arena_kit.texture('tex/a_' + n, a)
    if not want or 'shaft' in want: ll.texture('tex/a_shaft', np.repeat(shaft()[..., None], 3, 2), 'I8', wrap=False)
    if not want or 'puff' in want: ll.texture('tex/a_puff', np.repeat(puff()[..., None], 3, 2), 'I8', wrap=False)
    if not want or 'crowd' in want: arena_kit.texture('tex/a_crowd', crowd()); Image.fromarray(crowd()).save(TMP + '/tex_crowd.png')
    if not want or 'chain' in want: arena_kit.texture('tex/a_chain', chain()); Image.fromarray(chain()).resize((256, 512)).save(TMP + '/tex_chain.png')
    s = Image.new('RGB', (256 * 6, 256 * 3))
    for k, n in enumerate(ALL): s.paste(Image.open('%s/tex_%s.png' % (TMP, n)).resize((256, 256)), (k % 6 * 256, k // 6 * 256))
    s.save(TMP + '/sheet.png')
