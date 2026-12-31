"""ui/buttons: signs for the buttons of remote and Nunchuk, the stick, and marks for menus and the map. 64 dots each, 8 per row."""
from ui_frames import *
from PIL import ImageFont
import ll
BONE_ = (.80, .77, .70); DARK = (.12, .10, .11); RED = (.72, .08, .06)
FONT = os.path.join(ll.ROOT, 'fonts/data_AlegreyaSansSC-Bold.ttf')

def letter(s, cx, cy, size, bold=1.0):
    im = Image.new('L', (64 * SS, 64 * SS), 0); d = ImageDraw.Draw(im); f = ImageFont.truetype(FONT, int(size * SS)); b = d.textbbox((0, 0), s, font=f, stroke_width=int(bold * SS / 2)); d.text((cx * SS - (b[0] + b[2]) / 2, cy * SS - (b[1] + b[3]) / 2), s, font=f, fill=255, stroke_width=int(bold * SS / 2)); return np.asarray(im, 'f4') / 255
def I(): return Ink(64, 64, SS)
def cap(m, base=BONE_, w=5, seed=1, a=None, **o):
    """a key: dark rim, ring of iron, worn bone"""
    a = empty(64 * SS, 64 * SS) if a is None else a; a = over(a, (0, 0, 0), shadow(m, 0, 2 * SS, 1.5 * SS) * .7); a = rim(a, m, 1.5)
    k = dict(hammer=.08, scratch=.12, gloss=.35, wear=.35, dirt=.3); k.update(o); return put(a, m, bevel(m, w, SS), base, seed, **k)
def engrave(a, g, c=DARK): a = over(a, (1, .98, .9), np.clip(np.roll(g, SS, 0) - g, 0, 1) * .55); return over(a, c, g)
def key(m, s, size, cx=32, cy=32, base=BONE_, col=DARK, bold=1.0, **o): return engrave(cap(m, base, **o), letter(s, cx, cy, size, bold), col)
def rrect(x0, y0, x1, y1, r): return arc(x1 - r, y0 + r, r, -90, 0) + arc(x1 - r, y1 - r, r, 0, 90) + arc(x0 + r, y1 - r, r, 90, 180) + arc(x0 + r, y0 + r, r, 180, 270)

CROSS = "23,6 41,6 41,23 58,23 58,41 41,41 41,58 23,58 23,41 6,41 6,23 23,23"
def pad(lit=''):
    m = I().fill(CROSS).m(); a = cap(m, w=3.5); a = over(a, (.55, .52, .47), I().dot(32, 32, 6.5).m() * .7)
    for d, t in (('u', 0), ('r', 90), ('d', 180), ('l', 270)):
        g = I().at(32, 32, 1, t).fill("0,-22 6.5,-12.5 -6.5,-12.5").m()
        if d in lit:
            z = I().at(32, 32, 1, t).fill("-9,-9.5 -9,-26 9,-26 9,-9.5").m(); q = put(empty(64 * SS, 64 * SS), z, bevel(z, 3.5, SS), RED, 3, hammer=.08, gloss=.6, wear=.4); a = over(a, q[..., :3], q[..., 3]); a = over(a, (1, .93, .82), g)
        else: a = engrave(a, g, (.30, .27, .26))
    return a
def stick(dx=0, dy=0, around=False):
    m = I().fill([(32 + 25 * cos(i * pi / 4 + pi / 8), 32 + 25 * sin(i * pi / 4 + pi / 8)) for i in range(8)]).m(); a = cap(m, (.62, .60, .56), 3); hole = I().dot(32, 32, 19).m(); a = over(a, (.10, .085, .09), hole); X, Y = 32 + dx * 8, 32 + dy * 8
    t = I().dot(X, Y, 14.5).m(); a = over(a, (0, 0, 0), shadow(t, 0, 2.5 * SS, 2 * SS) * hole * .8); a = rim(a, t, 1.1); y, x = np.mgrid[0:256, 0:256] / 4.; r = np.hypot(x - X, y - Y); h = bevel(t, 4, SS) - 2.0 * np.exp(-(r / 8.5) ** 4); a = put(a, t, h, BONE_, 5, hammer=.05, gloss=.35, wear=.3, dirt=.3)
    A = [q * 90 for q in range(4)] if around else [math.degrees(math.atan2(dx, -dy))] if dx or dy else []
    for q in A: a = cap(I().at(32, 32, 1, q).fill("0,-30.5 8.5,-20.5 -8.5,-20.5" if around else "0,-30.5 11,-17 -11,-17").m(), (.85, .10, .07), 2.5, a=a, gloss=.6)
    return a

def red(P, base=RED, w=4, extra=None, **o):
    k = I(); (k.fill(P) if isinstance(P, str) else P(k)); return cap(k.m(), base, w, gloss=.7, **o)
def lock():
    k = I().line(arc(32, 24, 11.5, 180, 360) + [(43.5, 34)], 6.5); k.line([(20.5, 24), (20.5, 34)], 6.5); a = cap(k.m(), np.array(IRON) * 1.4, 3); b = I().fill(rrect(12, 30, 52, 58, 5)).m(); a = cap(b, GOLD, 4, a=a, gloss=.7); return over(a, DARK, I().dot(32, 41, 4.2).fill("30.2,42 33.8,42 35.5,52 28.5,52").m())
def disc(base, met, sign, col=(.96, .90, .80), sc=1.0, dy=0):
    """a round plate that stands on a place of the map, sign: 64 unit outline drawn with Ink"""
    m = I().dot(32, 32, 28).m(); a = cap(m, met, 3, hammer=.3, gloss=.7); i = I().dot(32, 32, 22.5).m(); y = np.mgrid[0:256, 0:256][0] / 256.; a = over(a, np.clip(np.array(base) * (1.35 - .8 * y)[..., None], 0, 1), i); a = over(a, (0, 0, 0), shadow(1 - i, 0, 2 * SS, 2 * SS) * i * .7)
    if sign:
        import ui_icons as ic
        k = Ink(64, 64, 8); getattr(ic, sign)(k); s = down(ic.la_full(k), 2); s = np.asarray(Image.fromarray((s * 255).astype('u1')).resize((int(256 * sc), int(256 * sc)), Image.LANCZOS), 'f4') / 255; p = np.zeros((256, 256, 4), 'f4'); o = (256 - s.shape[0]) // 2; p[o + int(dy * 4):o + int(dy * 4) + s.shape[0], o:o + s.shape[0]] = s; a = over(a, p[..., :3] * np.array(col), p[..., 3])
    return a

CELLS = [('a', lambda: key(I().dot(32, 32, 27).m(), 'A', 42)), ('b', lambda: key(I().fill("~32,4 ~49,8 56,20 ~57,38 ~46,58 ~32,60 ~18,58 ~7,38 8,20 ~15,8").m(), 'B', 40, cy=33)), ('c', lambda: key(I().dot(32, 32, 22).m(), 'C', 34)), ('z', lambda: key(I().fill(rrect(6, 10, 58, 54, 11)).m(), 'Z', 38)),
    ('1', lambda: key(I().dot(32, 32, 21).m(), '1', 34, bold=1.6)), ('2', lambda: key(I().dot(32, 32, 21).m(), '2', 34)), ('plus', lambda: engrave(cap(I().dot(32, 32, 19).m()), I().fill("29,20 35,20 35,29 44,29 44,35 35,35 35,44 29,44 29,35 20,35 20,29 29,29").m())), ('minus', lambda: engrave(cap(I().dot(32, 32, 19).m()), I().fill("20,28.8 44,28.8 44,35.2 20,35.2").m())),
    ('pad', pad), ('pad_up', lambda: pad('u')), ('pad_down', lambda: pad('d')), ('pad_left', lambda: pad('l')), ('pad_right', lambda: pad('r')), ('pad_sides', lambda: pad('lr')), ('pad_updown', lambda: pad('ud')), ('home', lambda: engrave(cap(I().dot(32, 32, 19).m()), I().fill("32,19 45,31 41,31 41,43 23,43 23,31 19,31").m())),
    ('stick', stick), ('stick_up', lambda: stick(0, -1)), ('stick_down', lambda: stick(0, 1)), ('stick_left', lambda: stick(-1, 0)), ('stick_right', lambda: stick(1, 0)), ('stick_any', lambda: stick(around=True)),
    ('arrow_left', lambda: red("6,32 38,6 34,24 58,24 58,40 34,40 38,58", w=5)), ('arrow_right', lambda: red("58,32 26,6 30,24 6,24 6,40 30,40 26,58", w=5)),
    ('lock', lock), ('done', lambda: red("6,34 16,25 26,36 50,8 59,16 27,55", (.30, .52, .16))), ('no', lambda: red("8,17 17,8 32,23 47,8 56,17 41,32 56,47 47,56 32,41 17,56 8,47 23,32")),
    ('place', lambda: disc((.42, .40, .40), IRON, 'swords', sc=.60)), ('place_next', lambda: disc((.70, .07, .05), GOLD, 'swords', sc=.60)), ('place_done', lambda: disc((.20, .36, .12), np.array(IRON) * 1.3, 'crown', sc=.56)), ('place_boss', lambda: disc((.16, .03, .04), (.60, .10, .08), 'skull', sc=.60)), ('place_shut', lambda: over(disc((.12, .11, .12), np.array(IRON) * .8, None), *(lambda q: (q[..., :3], q[..., 3]))(small(lock(), .52))))]
def small(a, k):
    n = int(256 * k); p = np.concatenate([a[..., :3] * a[..., 3:], a[..., 3:]], 2); s = np.asarray(Image.fromarray((p * 255).astype('u1')).resize((n, n), Image.LANCZOS), 'f4') / 255; o = (256 - n) // 2; q = np.zeros((256, 256, 4), 'f4'); s = np.dstack([s[..., :3] / np.maximum(s[..., 3:], 1e-3), s[..., 3]]); q[o:o + n, o:o + n] = s; return q

if __name__ == '__main__':
    A = np.zeros((256, 512, 4), 'f4'); assert len(CELLS) == 32
    for i, (n, f) in enumerate(CELLS): cell('buttons', n, i % 8 * 64, i // 8 * 64, 64, 64); A[i // 8 * 64:i // 8 * 64 + 64, i % 8 * 64:i % 8 * 64 + 64] = down(f(), SS)
    save('buttons', A, 'RGB5A3'); png('ui_buttons.png', view(A, (.34, .30, .28), 2))
    cells('buttons')
