"""The fine structure of cloth, leather and metal (fx/d_*) and the broad stains of walls and floors (fx/broad). Half grey changes nothing: the chip multiplies by them twice.
Only numpy. python tools/assets/fine_tex.py; looks: /tmp/shots/engine/fine.png"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import ll
from PIL import Image
N = 256; y, x = np.mgrid[0:N, 0:N] + .5; fy, fx = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N, indexing='ij')
def noise(seed, lo, hi, sx=1, sy=1, beta=1):
    """repeats, waves between lo and hi per picture, longer along the axis with the larger number; mean 0, deviation 1"""
    f = np.hypot(fx * sx, fy * sy); w = np.where((f >= lo) & (f <= hi), np.maximum(f, 1e-6) ** -beta, 0); a = np.real(np.fft.ifft2(np.fft.fft2(np.random.default_rng(seed).normal(size=(N, N))) * w)); return (a - a.mean()) / a.std()
def relief(h, k): return np.clip(((np.roll(h, -1, 1) - np.roll(h, 1, 1)) * .6 + (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * .8) * k, -1, 1)
def put(name, d, size=N, most=.34):
    """d: change round 0; no brighter or darker on the whole"""
    a = np.clip(.5 + np.clip(d - d.mean(), -most, most), 0, 1); a += .5 - a.mean(); ll.texture('fx/' + name, np.repeat(a[..., None], 3, 2), 'I8', size=(size, size)); sheet.append(Image.fromarray((np.clip(a, 0, 1) * 255).astype('u1')))
sheet = []
# threads over and under each other, some thicker, some pulled
p = 8; i = (x // p).astype(int); j = (y // p).astype(int); u = (x % p) / p - .5; v = (y % p) / p - .5; over = (i + j) % 2 == 0; r = np.random.default_rng(1); a = r.random(N // p)[i]; b = r.random(N // p)[j]
t = np.where(over, np.cos(u * np.pi) * (.72 + .28 * np.cos(v * np.pi)) * (.84 + .16 * a), np.cos(v * np.pi) * (.72 + .28 * np.cos(u * np.pi)) * (.84 + .16 * b)); put('d_cloth', t * .30 + .035 * noise(2, 2, 12))
# pores and creases
r = np.random.default_rng(4); q = r.random((260, 2)) * N; d = np.full((3, N, N), 1e9)
for cx, cy in q: dx = (x - cx + N / 2) % N - N / 2; dy = (y - cy + N / 2) % N - N / 2; d[2] = np.hypot(dx, dy); d.sort(0)
e = np.clip((d[1] - d[0]) / 5, 0, 1) ** .7; crease = np.exp(-(noise(5, 1, 9, beta=1.4) / .07) ** 2); put('d_leather', e * .11 + relief(e, .9) * .07 - crease * .09 + .03 * noise(6, 2, 9))
# hammer marks, scratches every way, a few deep ones with a bright rim
h = noise(7, 5, 18, beta=.6); m = relief(h, 1.1) * .11 + .035 * noise(8, 2, 8); s = np.zeros((N, N)); r = np.random.default_rng(9)
for k in range(210):
    cx, cy = r.random(2) * N; an = r.normal(.5, .55) if r.random() < .75 else r.random() * 3.14; L = 8 + 60 * r.random() ** 2; deep = k % 12 == 0
    for w in np.linspace(-.5, .5, int(L * 3)):
        X = int(cx + np.cos(an) * w * L) % N; Y = int(cy + np.sin(an) * w * L) % N; g = 1 - (2 * w) ** 2; s[Y, X] += (-.15 if deep else .07) * g
        if deep: s[(Y + 1) % N, X] += .12 * g
put('d_metal', m + np.clip(s, -.3, .3))
# metres wide: rubbed, dirty, damp; soft and weak
put('broad', .050 * noise(11, 1, 5, beta=1.2) + .024 * noise(12, 5, 22, beta=.8), 128, .13)
S = Image.new('L', (N * len(sheet), N)); [S.paste(a, (k * N, 0)) for k, a in enumerate(sheet)]; os.makedirs('/tmp/shots/engine', exist_ok=True); S.save('/tmp/shots/engine/fine.png')
