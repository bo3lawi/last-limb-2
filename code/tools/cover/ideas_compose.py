"""The six drafts of ideas.py as covers: ideas_compose.py <work folder> <out folder>. Work also holds logo.png and the arena pictures <idea>_bg.png"""
import sys, os, math, numpy as np
from PIL import Image, ImageFilter, ImageDraw
w, out = sys.argv[1:3]; im = lambda n: Image.open('%s/%s.png' % (w, n)); f = lambda p: np.asarray(p, 'f4') / 255; col = lambda *c: np.array(c, 'f4'); logo = im('logo').convert('RGBA'); logo = logo.crop(logo.getbbox())
pic = lambda a: Image.fromarray((np.clip(a, 0, 1) * 255).astype('u1'))
def name(P, y=.018, wide=.90, l=logo, dark=(10, 4, 14), soft=True):
    W, H = P.size; lw = int(W * wide); l = l.resize((lw, lw * l.height // l.width), Image.LANCZOS); y = int(H * y); x = (W - lw) // 2; P = P.convert('RGBA')
    if soft:
        s = Image.new('RGBA', (W, H)); s.paste((*dark, 255), (x, y + H // 180), l.split()[3])
        for d in (80, 170): P.alpha_composite(s.filter(ImageFilter.GaussianBlur(H / d)))
    P.alpha_composite(l, (x, y)); return P.convert('RGB')
for k in ('arm', 'helm', 'eyes', 'gate', 'print', 'joke'):
    if not os.path.exists('%s/%s.png' % (w, k)): continue
    o = im(k).convert('RGBA'); W, H = o.size; blur = lambda p, d: p.filter(ImageFilter.GaussianBlur(H / d)); yy, xx = np.mgrid[0:H, 0:W].astype('f4'); u, v = xx / W, yy / H; r = np.random.default_rng(5); a, p = f(o)[..., 3:], f(o)[..., :3]
    circle = lambda x, y, q, s=.002: np.clip((q - np.hypot((u - x) / 1.4145, v - y)) / s, 0, 1)[..., None]
    vig = lambda k: (1 - k * np.clip(np.hypot((u - .5) * 1.1, v - .5) - .34, 0, 1) ** 1.2)[..., None]
    def dots(n, small, big, d, lo=0):
        q = Image.new('L', (W, H)); D = ImageDraw.Draw(q)
        for _ in range(n): x, y, s = r.random() * W, H * r.uniform(lo, 1), H / 1000 * r.uniform(small, big); D.ellipse((x - s, y - s, x + s, y + s), fill=int(r.uniform(60, 230)))
        return f(blur(q, d))[..., None]
    def splats(places):
        q = Image.new('L', (W, H)); D = ImageDraw.Draw(q)
        for x, y, s in places:
            for _ in range(90): t, m = r.uniform(0, 6.283), abs(r.normal(0, 1)) * s; z = s * .34 * math.exp(-m / s) * r.uniform(.2, 1.1); X, Y = (x * W + math.cos(t) * m * W), (y * H + math.sin(t) * m * W); z *= W; D.ellipse((X - z, Y - z, X + z, Y + z), fill=255)
        q = blur(q, 260); return np.clip((f(q)[..., None] - .45) * 8, 0, 1)
    glow = lambda b, k=.9, t=.76: 1 - (1 - np.clip(b, 0, 1)) * (1 - f(blur(pic(np.clip(b - t, 0, 1)), 60)) * k)
    if k == 'arm':
        t = v[..., None]; b = col(.52, .05, .06) * (1 - t) + col(.16, .01, .04) * t; b = b * (1 - circle(.5, .50, .285)) + col(.97, .83, .60) * circle(.5, .50, .285); fl = np.clip((v - .845) / .003, 0, 1)[..., None]; b = b * (1 - fl) + col(.10, .01, .03) * fl; b = b * (1 - a) + p * a; b = b + dots(120, .4, 1.6, 1400) * col(1, .6, .4) * .5; P = name(pic(b * vig(.6)))
    if k == 'helm':
        n = sum(f(Image.fromarray((r.random((s * 3 // 2, s)) * 255).astype('u1')).resize((W, H), Image.BICUBIC)) / 2 ** i for i, s in enumerate((3, 6, 12, 24))) / 1.9; m = np.clip((n - .42) * 2.4, 0, 1)[..., None]
        b = col(.035, .02, .04) + m * col(.42, .03, .02) * np.exp(-(((u - .72) / .42) ** 2 + ((v - .34) / .42) ** 2))[..., None]; b = b * (1 - a) + p * 1.1 * a; b = b + dots(110, .5, 2.2, 700) * col(1, .35, .10) * 1.1; b = b * (1 - np.clip((v - .62) / .2, 0, 1) * .88)[..., None]; P = name(pic(glow(b) * vig(.7)), .715)
    if k in ('eyes', 'gate', 'joke'):
        g = im(k + '_bg').convert('RGB').resize((W, H), Image.LANCZOS); b = f(blur(g, {'eyes': 300, 'gate': 700, 'joke': 360}[k])); sh = f(blur(o.split()[3], 40))[..., None]
        if k == 'eyes': l = (b * (.3, .59, .11)).sum(-1, keepdims=True); b = (.7 * b + .3 * l) * col(1.0, .84, .72) * .9; b = b * (1 - .3 * sh); b = b * (1 - a) + p * a; b = b + dots(150, .4, 1.8, 900) * col(1, .8, .5) * .7
        if k == 'gate':
            c = np.exp(-(((u - .5) / .34) ** 2 + ((v - .42) / .30) ** 2))[..., None]; b = b * (1 - np.clip((v - .74) / .15, 0, 1))[..., None]; b = b * (.45 + .9 * c) + col(1, .62, .30) * .32 * c; b = b * (1 - a) + p * .92 * a; e = np.clip(f(blur(o.split()[3], 200)) - f(o.split()[3]), 0, 1)[..., None]; b = b + col(1, .7, .4) * .5 * e * c + dots(170, .4, 1.8, 900) * col(1, .8, .55) * .7
        if k == 'joke': b = np.clip(b * 1.12 + .03, 0, 1); b = b * (1 - .16 * sh); b = b * (1 - a) + p * 1.04 * a
        b = b * (1 - (.10 if k == 'joke' else .45) * np.clip((.28 - v) / .28, 0, 1))[..., None]; b = glow(b); b = b * b * (3 - 2 * b) * .4 + b * .6; P = name(pic(b * vig(.25 if k == 'joke' else .8)))
    if k == 'print':
        paper, ink, blood = col(.93, .86, .71), col(.09, .06, .07), col(.74, .07, .06); b = np.ones((H, W, 3), 'f4') * paper; s = circle(.5, .47, .25); b = b * (1 - s) + blood * s
        fl = np.clip((v - (.872 + .004 * np.sin(u * 23) + .003 * np.sin(u * 61))) / .002, 0, 1)[..., None]; b = b * (1 - fl) + ink * fl; b = b * (1 - a) + ink * a; q = splats([(.56, .36, .030), (.70, .52, .034), (.44, .60, .024)]); b = b * (1 - q) + blood * q
        n = f(blur(Image.fromarray((r.random((H, W)) * 255).astype('u1')), 1100)); wear = np.clip((n - .66) * 9, 0, 1)[..., None]; b = b * (1 - .55 * wear) + paper * .55 * wear
        L = f(logo); red = np.clip((L[..., 0] - 1.9 * np.maximum(L[..., 1], L[..., 2])) * 6 + .1, 0, 1)[..., None]; L = np.concatenate([ink * (1 - red) + blood * red, L[..., 3:]], -1); steel = np.clip((logo_ := f(logo))[..., 2:3] * 4 - 1.9, 0, 1); L[..., :3] = L[..., :3] * (1 - steel) + paper * steel; P = name(pic(b), l=pic(L), soft=False)
    P.save('%s/%s.png' % (out, k))
