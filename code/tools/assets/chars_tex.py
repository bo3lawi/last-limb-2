"""Small tiling pictures (light grey, so that vertex colours and tints show) and the block of the people in materials.txt."""
from chars_kit import *
def save(name, g, tint=(1, 1, 1), fmt='CMPR'):
    from PIL import Image
    a = np.clip(g[..., None] * np.array(tint), 0, 1); os.makedirs(CACHE + '/tex', exist_ok=True); Image.fromarray((a * 255 + .5).astype('u1')).save(CACHE + '/tex/%s.png' % name); ll.texture('tex/' + name, a, fmt)
def tn(n, f, seed=0, oct=3, fy=None):
    """tiling noise n x n with f cells across (fy down)"""
    r = np.random.default_rng(seed); out = 0; tot = 0; fy = fy or f
    for k in range(oct):
        a, b = f * 2 ** k, fy * 2 ** k; g = r.random((b, a)); y, x = np.mgrid[0:n, 0:n]; u = x / n * a; v = y / n * b; i = u.astype(int); j = v.astype(int); s = u - i; t = v - j; s = s * s * (3 - 2 * s); t = t * t * (3 - 2 * t)
        out = out + .5 ** k * (g[j % b, i % a] * (1 - s) * (1 - t) + g[j % b, (i + 1) % a] * s * (1 - t) + g[(j + 1) % b, i % a] * (1 - s) * t + g[(j + 1) % b, (i + 1) % a] * s * t); tot += .5 ** k
    return out / tot
def textures():
    n = 64; y, x = np.mgrid[0:n, 0:n] + .5
    # cloth: a plain weave, threads 8 pixels wide
    p = 8; i = (x // p).astype(int); j = (y // p).astype(int); u = (x % p) / p - .5; v = (y % p) / p - .5; warp = (i + j) % 2 == 0; h = np.where(warp, np.cos(u * np.pi) * (.80 + .20 * np.cos(v * np.pi)), np.cos(v * np.pi) * (.80 + .20 * np.cos(u * np.pi))); save('cloth', .62 + .30 * h ** .7 + .10 * (tn(n, 4, 1) - .5) + .05 * warp)
    # mail: rows of rings that overlap, every second row shifted
    g = np.zeros((n, n)); c = 16.
    for row in range(-1, 9):
        for col in range(-1, 6):
            cx = (col + .5 * (row % 2)) * c + c / 2; cy = row * c / 2 + c / 4; dx = x - cx; dy = (y - cy) * 1.12; r = np.hypot(dx, dy); k = np.clip(1 - np.abs(r - 6.6) / 2.5, 0, 1); lit = .62 + .42 * (-dy / 8) + .10 * (dx / 8); up = (dx > 0) if row % 2 else (dx < 0); g = np.where((k > .05) & (up | (g < .1)), np.clip(k * 1.7, 0, 1) * lit, g)
    save('mail', .10 + .95 * np.maximum(g, .10), (1, 1, 1.02))
    # leather: grain of small cells
    r = np.random.default_rng(4); pts = r.random((90, 2)) * n; d = np.full((90, n, n), 9.)
    for k, (a, b) in enumerate(pts): dx = (x - a + n / 2) % n - n / 2; dy = (y - b + n / 2) % n - n / 2; d[k] = np.hypot(dx, dy)
    d.sort(0); e = np.clip((d[1] - d[0]) / 2.2, 0, 1); save('leather', .62 + .24 * e + .22 * (tn(n, 4, 5) - .5) + .10 * (tn(n, 16, 6, 1) - .5))
    # hair: strands along v; fur: short tufts
    a = tn(n, 16, 7, 2, 1) * .6 + tn(n, 8, 8, 2, 2) * .4; save('hair', .50 + .75 * (a - .22)); 
    g = np.zeros((n, n)); r = np.random.default_rng(9)
    for k in range(260):
        cx, cy, L, w, b = r.random() * n, r.random() * n, 9 + 7 * r.random(), 1.6 + 1.4 * r.random(), .45 + .55 * r.random(); dx = (x - cx + n / 2) % n - n / 2; dy = (y - cy + n / 2) % n - n / 2; t = dy / L; m = (t > -.5) & (t < .5) & (np.abs(dx - 2 * np.sin(cx) * t * t * 2) < w * (.5 - t) + .4); g = np.where(m, b * (.55 + .55 * (t + .5)), g)
    save('fur', .30 + .70 * g)
    # steel: faint hammering and scratches; bone: pores and cracks
    s = .86 + .16 * (tn(n, 6, 11, 2) - .5) + .10 * (tn(n, 2, 12, 2, 32) - .5); save('steel', s)
    save('bone', .84 + .22 * (tn(n, 6, 13, 3) - .5) - .30 * np.clip(.34 - tn(n, 5, 14, 2, 16), 0, 1) * 2)
MATS = """skin - mc/skin
cloth tex/cloth mc/cloth
leather tex/leather mc/leather
steel tex/steel mc/steel shiny
darksteel tex/steel mc/darksteel shiny
gold tex/steel mc/gold shiny
mail tex/mail mc/steel
fur tex/fur mc/hair
hair tex/hair mc/hair
bone tex/bone mc/bone
eye tex/eye mc/eye shiny
eyeglow tex/eye - emissive
ember - - emissive"""
def atlas(name, kinds): return ['%s_%s tex/%s mc/%s%s' % (name, k, name, m, f) for k, m, f in kinds]
K = dict(skin=('skin', 'skin', ''), cloth=('cloth', 'cloth', ''), leather=('leather', 'leather', ''), metal=('metal', 'gold', ' shiny'), steel=('steel', 'steel', ' shiny'), dark=('dark', 'darksteel', ' shiny'), gold=('gold', 'gold', ' shiny'), bone=('bone', 'bone', ''), hair=('hair', 'hair', ''))
def materials():
    r = MATS.split('\n')
    for s, k in (('man', 'skin cloth leather metal'), ('woman', 'skin cloth leather metal'), ('brute', 'skin cloth leather metal'), ('skeleton', 'bone cloth leather metal')): r += atlas(s, [K[x] for x in k.split()])
    r += ['head%s tex/head%s mc/skin' % (n, n) for n in range(8)] + ['headskull tex/headskull mc/bone', 'headbrute tex/headbrute mc/skin', 'headghoul tex/headghoul mc/skin']
    try: from chars_list import EXTRA; r += [l for s, k in EXTRA for l in atlas(s, [K[x] for x in k.split()])]
    except ImportError: pass
    p = os.path.join(ll.OUT, 'materials.txt'); old = open(p).read().split('\n') if os.path.exists(p) else []; keep = []; mine = False
    for l in old:
        if l.startswith('#'): mine = l.strip() == '# chars'
        if not mine and l.strip(): keep.append(l)
    os.makedirs(ll.OUT, exist_ok=True); open(p, 'w').write('\n'.join(keep + ['# chars'] + r) + '\n')
if __name__ == '__main__':
    if 'mats' not in sys.argv: textures()
    materials()
