"""Puts sky, king, hero and name together: compose2.py <work folder> <out folder>"""
import sys, os, numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../assets'))
from PIL import Image, ImageFilter, ImageChops, ImageDraw, ImageFont
w, out = sys.argv[1:3]; im = lambda n: Image.open('%s/%s' % (w, n)); f = lambda p: np.asarray(p, 'f4') / 255
hero, king = im('c.hero.png').convert('RGBA'), im('c.king.png').convert('RGBA'); W, H = hero.size; back = im('colosseum_cam.png').convert('RGB').resize((W, H), Image.LANCZOS)
yy, xx = np.mgrid[0:H, 0:W].astype('f4'); u, v = xx / W, yy / H
# the arena at dusk: warm where the light comes from, blue in the shade, out of focus
b = f(back.filter(ImageFilter.GaussianBlur(H / 380))); lum = (b * (.3, .59, .11)).sum(-1, keepdims=True); sky = np.clip((b[..., 2:3] - b[..., :1]) * 3.2, 0, 1) * np.clip((.42 - v) / .1, 0, 1)[..., None]
b = (.62 * b + .38 * lum) ** 1.3; b = b * (np.array((.42, .27, .36)) * (1 - lum) + np.array((1.25, .74, .46)) * lum) * 1.12; t = np.clip(v / .36, 0, 1)[..., None]
b = b * (1 - sky) + sky * (np.array((.36, .07, .16)) * (1 - t) + np.array((1.0, .42, .13)) * t) * (.8 + .4 * lum)
glow = np.exp(-(((u - .56) / .42) ** 2 + ((v - .34) / .26) ** 2))[..., None]; b = b * .88 + glow * np.array((.66, .24, .07)) * .62
def over(b, p, k=1.): a = f(p); return b * (1 - a[..., 3:] * k) + a[..., :3] * k * (1 if False else a[..., 3:])
# the king: a dark giant in the haze
k = f(king).copy(); rgb = k[..., :3]; l = (rgb * (.3, .59, .11)).sum(-1, keepdims=True); rgb = (.62 * rgb + .38 * l) * np.array((1.0, .70, .66)) * .80; haze = np.clip((v - .28) / .52, 0, 1)[..., None]; rgb = rgb * (1 - .6 * haze) + np.array((.40, .16, .09)) * .6 * haze; a = k[..., 3:] * (1 - .12 * haze)
rim = f(king.split()[3].filter(ImageFilter.GaussianBlur(H / 40)))[..., None]; b = b * (1 - .35 * rim) + np.array((.75, .22, .06)) * .28 * rim * (1 - a); b = b * (1 - a) + rgb * a
# light behind the hero, then he himself
halo = f(hero.split()[3].filter(ImageFilter.GaussianBlur(H / 28)))[..., None]; b = b + np.array((1, .45, .16)) * .20 * halo; b = over(b, hero)
# dust in the light
r = np.random.default_rng(4); d = Image.new('L', (W, H)); D = ImageDraw.Draw(d)
for _ in range(240): x, y, s = r.random() * W, H * r.random() ** .8, H / 1000 * r.uniform(.4, 1.9); D.ellipse((x - s, y - s, x + s, y + s), fill=int(r.uniform(40, 190)))
b = b + f(d.filter(ImageFilter.GaussianBlur(H / 1400)))[..., None] * np.array((1, .62, .3)) * .8
b *= (1 - .55 * np.clip(np.hypot((u - .5) * 1.15, (v - .52) * 1.0) - .32, 0, 1) ** 1.3 * 1.6)[..., None]; b = b * (1 - .45 * np.clip((.24 - v) / .24, 0, 1)[..., None])
# bloom and a little contrast
B = Image.fromarray((np.clip(b - .72, 0, 1) * 255).astype('u1')).filter(ImageFilter.GaussianBlur(H / 60)); b = 1 - (1 - np.clip(b, 0, 1)) * (1 - f(B) * .8); b = np.clip(b * 1.12 - .02, 0, 1); b = b * b * (3 - 2 * b) * .35 + b * .65
P = Image.fromarray((b * 255).astype('u1')).convert('RGBA')
L = im('logo.png').convert('RGBA'); L = L.crop(L.getbbox()); lw = int(W * .94); lh = lw * L.height // L.width; L = L.resize((lw, lh), Image.LANCZOS); x, y = (W - lw) // 2, int(H * .018)
sh = Image.new('RGBA', (W, H)); sh.paste((8, 2, 6, 255), (x, y + H // 180), L.split()[3]); P.alpha_composite(sh.filter(ImageFilter.GaussianBlur(H / 90))); P.alpha_composite(L, (x, y))
P.convert('RGB').save(out + '/Last Limb 2 cover.png'); P.convert('RGB').resize((320, 448), Image.LANCZOS).filter(ImageFilter.UnsharpMask(1, 60, 1)).save(out + '/Last Limb 2.cover.png')
# the banner in Dolphin's list, 192 x 64
s = 4; bw, bh = 192 * s, 64 * s; c = P.crop((0, int(H * .30), W, int(H * .30) + W * bh // bw)).resize((bw, bh), Image.LANCZOS).filter(ImageFilter.GaussianBlur(3)); n = f(c.convert('RGB')) * .55; n = Image.fromarray((n * 255).astype('u1')).convert('RGBA')
q = min(bw * .94 / L.width, bh * .92 / L.height); l = L.resize((int(L.width * q), int(L.height * q)), Image.LANCZOS); n.alpha_composite(l, ((bw - l.width) // 2, (bh - l.height) // 2)); n.convert('RGB').resize((192, 64), Image.LANCZOS).filter(ImageFilter.UnsharpMask(1, 60, 1)).save(out + '/Last Limb 2.png')
