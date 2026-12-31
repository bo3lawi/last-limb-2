"""Castle, fight, sparks and name: compose3.py <work folder> <out folder>. Work: fight.png and spot.txt of cover3.py, bridge_cam.png of arena_view.py, logo.png"""
import sys, os, numpy as np
from PIL import Image, ImageFilter, ImageDraw
w, out = sys.argv[1:3]; im = lambda n: Image.open('%s/%s' % (w, n)); f = lambda p: np.asarray(p, 'f4') / 255
fight = im('fight.png').convert('RGBA'); W, H = fight.size; su, sv = map(float, open(w + '/spot.txt').read().split()); blur = lambda p, d: p.filter(ImageFilter.GaussianBlur(H / d))
yy, xx = np.mgrid[0:H, 0:W].astype('f4'); u, v = xx / W, yy / H; col = lambda *c: np.array(c, 'f4'); dist = np.hypot((u - su) / 1.4145, v - sv)[..., None]; ang = np.arctan2(v - sv, (u - su) / 1.4145)
# the castle in the evening: violet in the shade, further away the paler
b = f(blur(im('bridge_cam.png').convert('RGB').resize((W, H), Image.LANCZOS), 420)); lum = (b * (.3, .59, .11)).sum(-1, keepdims=True); b = (.8 * b + .2 * lum) ** 1.18 * col(.92, .74, 1.02)
haze = np.clip((v - .30) / .55, 0, 1)[..., None]; b = b * (1 - .42 * haze) + col(.34, .20, .40) * .42 * haze
# rays and glow from the blades
r = np.random.default_rng(3); ray = sum(r.uniform(.3, 1) * np.abs(np.cos((ang - a) * .5)) ** p for a, p in zip(r.uniform(-3.14, 3.14, 34), r.uniform(500, 6000, 34)))[..., None]
b = b + col(1, .52, .20) * (.85 * np.exp(-(dist / .11) ** 1.2) + .42 * np.exp(-(dist / .34) ** 1.4) + .30 * ray * np.exp(-dist / .20))
def dust(n, seed, small, big, d):
    r = np.random.default_rng(seed); q = Image.new('L', (W, H)); D = ImageDraw.Draw(q)
    for _ in range(n): x, y, s = r.random() * W, H * r.random(), H / 1000 * r.uniform(small, big); D.ellipse((x - s, y - s, x + s, y + s), fill=int(r.uniform(50, 220)))
    return f(blur(q, d))[..., None]
b = b + dust(200, 4, .4, 1.6, 1400) * col(1, .66, .4) * .8
# a dark edge behind the two keeps them apart from the wall
a = f(fight)[..., 3:]; shade = f(blur(fight.split()[3], 30))[..., None]; b = b * (1 - .42 * shade * np.clip(dist / .25, 0, 1)); p = f(fight)[..., :3]; b = b * (1 - a) + p * a
b = b + col(1, .60, .28) * .55 * np.exp(-(dist / .045) ** 1.1) + dust(26, 9, 2.5, 6, 260) * col(1, .5, .2) * .5
b *= (1 - .9 * np.clip(np.hypot((u - .5) * 1.1, v - .50) - .36, 0, 1) ** 1.2)[..., None]; b *= (1 - .40 * np.clip((.26 - v) / .26, 0, 1))[..., None]
B = blur(Image.fromarray((np.clip(b - .74, 0, 1) * 255).astype('u1')), 60); b = 1 - (1 - np.clip(b, 0, 1)) * (1 - f(B) * .9); b = b * b * (3 - 2 * b) * .5 + b * .5
P = Image.fromarray((np.clip(b, 0, 1) * 255).astype('u1')).convert('RGBA')
L = im('logo.png').convert('RGBA'); L = L.crop(L.getbbox()); lw = int(W * .90); lh = lw * L.height // L.width; l = L.resize((lw, lh), Image.LANCZOS); x, y = (W - lw) // 2, int(H * .016)
s = Image.new('RGBA', (W, H)); s.paste((14, 4, 22, 255), (x, y + H // 180), l.split()[3]); P.alpha_composite(blur(s, 70)); P.alpha_composite(blur(s, 160)); P.alpha_composite(l, (x, y)); P = P.convert('RGB')
sharp = lambda p, k=60: p.filter(ImageFilter.UnsharpMask(1, k, 1)); P.save(out + '/Last Limb 2 cover.png'); sharp(P.resize((320, 448), Image.LANCZOS)).save(out + '/Last Limb 2.cover.png')
# the banner in Dolphin's list, 192 x 64
bw, bh = 768, 256; t = int(H * (sv - .09)); n = blur(P.crop((0, t, W, t + W * bh // bw)).resize((bw, bh), Image.LANCZOS), 700); n = Image.fromarray((f(n) * .62 * 255).astype('u1')).convert('RGBA'); q = min(bw * .94 / L.width, bh * .92 / L.height); l = L.resize((int(L.width * q), int(L.height * q)), Image.LANCZOS)
n.alpha_composite(l, ((bw - l.width) // 2, (bh - l.height) // 2)); sharp(n.convert('RGB').resize((192, 64), Image.LANCZOS)).save(out + '/Last Limb 2.png')
