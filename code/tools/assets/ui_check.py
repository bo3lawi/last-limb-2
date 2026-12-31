"""Puts the finished ui/*.tex together the way the game will (nine patches, atlases, windows of the bars) on four made-up screens of 640 x 480: /tmp/shots/props/ui_mock.png.
Shows that formats, borders and positions of ui/README.txt are right. Reads only assets/out."""
import struct
from ui_lib import *
from PIL import ImageFont
import ll
def dec(name):
    b = open(ll.OUT + '/ui/' + name + '.tex', 'rb').read(); _, w, h, fm, lv, _, _ = struct.unpack('>4sHHBBBB', b[:12]); d = np.frombuffer(b, 'u1', offset=32); n = w * h
    tile = lambda t, bw, bh: t.reshape(h // bh, w // bw, bh, bw, -1).transpose(0, 2, 1, 3, 4).reshape(h, w, -1)
    if fm == 1: i = tile(d[:n] / 255., 8, 4); return np.dstack([i, i, i, i])
    if fm == 2: t = d[:n]; i = tile((t & 15) / 15., 8, 4); return np.dstack([i, i, i, tile((t >> 4) / 15., 8, 4)])
    if fm == 5:
        t = np.frombuffer(d[:n * 2].tobytes(), '>u2').astype(int); a = np.stack([(t >> 10 & 31) / 31, (t >> 5 & 31) / 31, (t & 31) / 31, np.ones(n)], 1); e = np.stack([(t >> 8 & 15) / 15, (t >> 4 & 15) / 15, (t & 15) / 15, (t >> 12 & 7) / 7], 1); return tile(np.where((t >> 15)[:, None] == 1, a, e), 4, 4)
    q = d[:n // 2].reshape(-1, 8); c = q[:, :4].astype(int); c0, c1 = c[:, 0] * 256 + c[:, 1], c[:, 2] * 256 + c[:, 3]; rgb = lambda c: np.stack([(c >> 11) / 31, ((c >> 5) & 63) / 63, (c & 31) / 31], 1); a, e = rgb(c0), rgb(c1); g = (c0 > c1)[:, None]; m = len(q); P = np.ones((m, 4, 4)); P[:, 0, :3] = a; P[:, 1, :3] = e
    P[:, 2, :3] = np.where(g, (a * 5 + e * 3) / 8, (a + e) / 2); P[:, 3, :3] = np.where(g, (a * 3 + e * 5) / 8, 0); P[:, 3, 3] = g[:, 0]; ix = np.stack([(q[:, 4:] >> s) & 3 for s in (6, 4, 2, 0)], 2); T = P[np.arange(m)[:, None, None], ix]; return T.reshape(h // 8, w // 8, 2, 2, 4, 4, 4).transpose(0, 2, 4, 1, 3, 5, 6).reshape(h, w, 4)
TEX = {}
def tex(n): return TEX.setdefault(n, None) if TEX.get(n) is not None else TEX.__setitem__(n, dec(n).astype('f4')) or TEX[n]
def atlas(n): return {l.split()[0]: [int(v) for v in l.split()[1:] if v.lstrip('-').isdigit()] for l in open(ll.OUT + '/ui/%s.txt' % n) if l[0] != '#'}
Z = 2
class Screen:
    def __init__(s, bg): s.a = np.zeros((480 * Z, 640 * Z, 3), 'f4') + np.asarray(bg, 'f4')
    def pic(s, t, x, y, w, h, src=None, col=(1, 1, 1), k=1, add=False):
        t = tex(t) if isinstance(t, str) else t
        if src: t = t[src[1]:src[1] + src[3], src[0]:src[0] + src[2]]
        x0, y0, x1, y1 = [int(round(v * Z)) for v in (x, y, x + w, y + h)]
        if x1 <= x0 or y1 <= y0: return
        p = np.dstack([t[..., :3] * t[..., 3:], t[..., 3:]]); r = np.stack([np.asarray(Image.fromarray(p[..., i].astype('f4')).resize((x1 - x0, y1 - y0), Image.BILINEAR)) for i in range(4)], 2); cx0, cy0 = max(0, -x0), max(0, -y0); x0, y0 = max(0, x0), max(0, y0); r = r[cy0:cy0 + s.a.shape[0] - y0, cx0:cx0 + s.a.shape[1] - x0]; d = s.a[y0:y0 + r.shape[0], x0:x0 + r.shape[1]]
        d[:] = np.clip(d * (1 if add else (1 - r[..., 3:] * k)) + r[..., :3] * np.asarray(col) * k, 0, 1)
    def nine(s, t, x, y, w, h, b, c, **o):
        """b: border in the texture (dots), c: on the screen"""
        T = tex(t); W, H = T.shape[1], T.shape[0]
        for i, (sx, sw, dx, dw) in enumerate(((0, b, x, c), (b, W - 2 * b, x + c, w - 2 * c), (W - b, b, x + w - c, c))):
            for j, (sy, sh, dy, dh) in enumerate(((0, b, y, c), (b, H - 2 * b, y + c, h - 2 * c), (H - b, b, y + h - c, c))): s.pic(T, dx, dy, dw, dh, (sx, sy, sw, sh), **o)
    def three(s, t, x, y, w, h, b, src=None, **o):
        """ends keep their shape, the middle is stretched; h sets the scale"""
        T = tex(t); r = src or (0, 0, T.shape[1], T.shape[0]); k = h / r[3]; e = b * k; s.pic(T, x, y, e, h, (r[0], r[1], b, r[3]), **o); s.pic(T, x + e, y, w - 2 * e, h, (r[0] + b, r[1], r[2] - 2 * b, r[3]), **o); s.pic(T, x + w - e, y, e, h, (r[0] + r[2] - b, r[1], b, r[3]), **o)
    def text(s, t, x, y, size, col=(1, .95, .85), al=0, pirata=False):
        im = Image.fromarray((s.a * 255).astype('u1')); d = ImageDraw.Draw(im); f = ImageFont.truetype(ll.ROOT + '/fonts/data_' + ('PirataOne-Regular' if pirata else 'AlegreyaSansSC-Bold') + '.ttf', int(size * Z)); w = d.textlength(t, font=f); X = x * Z - (w / 2 if al == 0 else w if al > 0 else 0); c = tuple(int(v * 255) for v in col)
        if sum(col) > 1.4: d.text((X + 2, y * Z + 3), t, font=f, fill=(20, 12, 12))
        d.text((X, y * Z), t, font=f, fill=c); s.a = np.asarray(im, 'f4') / 255
    def bar(s, name, x, y, w, frac, lost=0, fill=None):
        """a frame drawn w wide with the fill in its window"""
        B = atlas('bars'); r = B[name]; e = {'health': 60, 'breath': 24, 'fury': 24}[name]; x0, y0, x1, y1 = r[4:]; W = (w - (r[2] - (x1 - x0))); s.three('bars', x, y, w, r[3], e, r[:4]); q = lambda f, n: s.pic('bars', x + x0, y + y0, W * f, y1 - y0, (B[n][0] + 4, B[n][1], B[n][2] - 8, B[n][3])); q(frac + lost, 'fill_lost'); q(frac, 'fill_' + name)

def main():
    I, G, W, TH, M, B, C = [atlas(n) for n in ('icons', 'buttons', 'weapons', 'things', 'motions', 'bars', 'cards')]; y, x = np.mgrid[0:480 * Z, 0:640 * Z] / Z; sky = np.dstack([.62 - y / 900, .47 - y / 1100, .36 - y / 1500]) * (1 - .5 * np.hypot((x - 320) / 520, (y - 240) / 420)[..., None])
    a = Screen(sky); a.bar('health', 16, 8, 230, .62, .14); a.pic('icons', 22.5, 18, 36, 36, I['swords'], (1, .85, .55)); a.bar('breath', 62, 48, 180, .8); a.bar('fury', 58, 70, 184, .45)
    for i in range(3): a.pic('bars', 24 + i * 12, 58 + i * 13 * (i < 2), 20, 20, B['charge_on' if i < 1 else 'charge_off']) if i < 2 else None
    a.bar('health', 380, 420, 240, .9); a.pic('icons', 386.5, 430, 36, 36, I['skull'], (1, .4, .3)); a.text('the butcher', 520, 408, 17)
    for i, n in enumerate(('flame', 'lightning', 'fangs')): a.pic('bars', 16 + i * 40, 428, 40, 40, B[('slot', 'slot_gold', 'slot_red')[i]]); a.pic('icons', 24 + i * 40, 436, 24, 24, I[n], ((1, .6, .2), (.6, .8, 1), (1, .3, .3))[i])
    a.pic('weapons', 480, 20, 144, 72, W['emberblade']); a.pic('things', 440, 34, 40, 40, TH['bomb']); a.nine('panel', 190, 150, 260, 130, 40, 26); a.pic('motions', 206, 162, 104, 104, M['stab']); a.text('Stab!', 370, 172, 34, pirata=True); a.text('push the remote', 370, 212, 17); a.text('straight ahead', 370, 230, 17); a.pic('buttons', 610 - 24, 100, 24, 24, G['z']); a.text('shield', 580, 102, 17, al=1)
    b = Screen(np.dstack([.20 - y / 3500, .15 - y / 4500, .17 - y / 4500])); b.text('Choose a boon', 320, 14, 40, (1, .82, .5), pirata=True)
    for i, (rk, ic, n, t, col) in enumerate((('rare', 'frost', "Winter's edge", ('Your blade slows', 'whom it wounds', 'for 3 seconds'), (.8, .93, 1)), ('legendary', 'heart', 'Second heart', ('You rise once', 'when you fall,', 'with half your life'), (1, .9, .6)), ('epic', 'arm', 'Butcher', ('Every limb you', 'take gives back', 'a little life'), (1, .75, .7)))):
        w = 184 if i == 1 else 168; h = w * 1.5; X = 320 + (i - 1) * 196 - w / 2; Y = 232 - h / 2
        if i == 1: b.nine('glow', X - 22, Y + 14, w + 44, h + 2, 48, 34, col=(1, .62, .2), k=.9, add=True)
        k = w / 256; r = C[rk]; b.pic('cards', X, Y, w, h, r); b.pic('icons', X + (128 - 36) * k, Y + (104 - 36) * k, 72 * k, 72 * k, I[ic], col); b.text(n, X + w / 2, Y + 160 * k, 18); [b.text(l, X + w / 2, Y + (206 + 32 * j) * k, 15.5, (.24, .13, .09)) for j, l in enumerate(t)]
    for i, (g, t) in enumerate((('pad_sides', 'choose'), ('a', 'take'), ('minus', 'new cards'))): b.pic('buttons', 130 + i * 140, 420, 32, 32, G[g]); b.text(t, 168 + i * 140, 426, 18, al=-1)
    c = Screen((.05, .04, .04)); c.pic('map', 0, 60, 640, 320); P = [l.split() for l in open(ll.OUT + '/ui/map.txt') if l.startswith('place')]
    for i, p in enumerate(P): n = 'place_done' if i < 2 else 'place_next' if i == 2 else 'place_boss' if i == 6 else 'place_shut'; z = 30 if i == 2 else 24; c.pic('buttons', int(p[3]) * .625 - z / 2, 60 + int(p[4]) * .625 - z / 2 - 22, z, z, G[n])
    c.nine('paper', 150, 350, 340, 110, 40, 30); c.text('The silent chapel', 320, 366, 32, (.42, .07, .05), pirata=True); c.text('Three waves of the dead. Reward: 120 gold', 320, 406, 17, (.24, .13, .09)); c.pic('cards', 452, 414, 40, 40, C['seal_epic']); c.text('The road to the king', 320, 10, 36, (1, .82, .5), pirata=True)
    d = Screen(sky * .55); d.pic('logo', 70, 6, 500, 250)
    for i, t in enumerate(('Campaign', 'Gauntlet', 'Two players', 'Armoury')):
        on = i == 1; Y = 262 + i * 50; w = 250 if on else 230
        if on: d.nine('glow', 320 - w / 2 - 22, Y - 16, w + 44, 80, 48, 30, col=(1, .55, .2), k=.8, add=True)
        d.three('button_on' if on else 'button', 320 - w / 2, Y, w, 48, 44); d.text(t, 320, Y + 9, 27, (1, .93, .80) if on else (.80, .74, .66), pirata=True)
    d.pic('crest', 30, 330, 84, 84, (0, 0, 128, 128), (.62, .08, .07)); d.pic('signs', 42, 340, 60, 60, atlas('signs')['armsword'], (1, .85, .5)); d.pic('crest', 30, 330, 84, 84, (128, 0, 128, 128)); d.pic('crest', 526, 330, 84, 84, (0, 0, 128, 128), (.12, .24, .55)); d.pic('signs', 538, 340, 60, 60, atlas('signs')['eagle'], (1, .92, .8)); d.pic('crest', 526, 330, 84, 84, (128, 0, 128, 128))
    png('ui_mock.png', np.concatenate([np.concatenate([a.a, b.a], 1), np.concatenate([c.a, d.a], 1)])[::1, ::1])
if __name__ == '__main__': main()
