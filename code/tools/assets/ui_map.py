"""ui/map: the campaign map, ink and thin colours on parchment, 1024 x 512, and ui/map.txt: the seven places and the road between them.
The paint is a sheet of its own (white = bare paper) that is multiplied with the parchment at the end."""
from ui_lib import *
K = 3; W, H = 1024, 512
INK_ = (58, 38, 30); RND = np.random.RandomState(12)
PLACES = [('village', 176, 366, 'the village and its yard, fighting pit'), ('forest', 322, 236, 'camp of the bandits in the forest'), ('crypt', 452, 392, 'old graves, ruined chapel'), ('mountains', 566, 168, 'ruined courtyard in the snow'),
          ('bridge', 672, 318, 'stone bridge over the gorge'), ('city', 824, 398, 'the city with the arena'), ('castle', 890, 148, 'castle of the king')]
ROAD = ["176,366 ~214,338 ~246,300 ~280,272 322,236", "322,236 ~366,262 ~376,312 ~404,352 452,392", "452,392 ~500,366 ~498,300 ~520,240 566,168", "566,168 ~602,214 ~606,270 ~628,306 672,318", "672,318 ~716,326 ~738,372 ~776,398 824,398", "824,398 ~880,372 ~892,308 ~862,248 ~872,196 890,148"]

class Paint:
    def __init__(s): s.im = Image.new('RGB', (W * K, H * K), (255, 255, 255)); s.d = ImageDraw.Draw(s.im); s.o = (0, 0, 1)
    def at(s, x, y, k=1): s.o = (x, y, k); return s
    def P(s, P): P = pts(P) if isinstance(P, str) else P; x, y, k = s.o; return [((x + a * k) * K, (y + b * k) * K) for a, b in P]
    def fill(s, P, c, ink=1.1):
        P = s.P(P); s.d.polygon(P, fill=c)
        if ink: s.d.line(P + P[:2], fill=INK_, width=max(1, round(ink * K)), joint='curve')
        return s
    def line(s, P, w=1.1, c=INK_):
        P = s.P(path(P) if isinstance(P, str) else P); s.d.line(P, fill=c, width=max(1, round(w * K)), joint='curve'); return s
    def dot(s, x, y, r, c, ink=0, ry=None): return s.fill(arc(x, y, r, 0, 351, 24, ry), c, ink)

STONE, SHADE, ROOF, ROOFD, WOOD, SNOW = (226, 218, 206), (168, 158, 156), (196, 74, 52), (148, 50, 42), (176, 128, 84), (252, 252, 255)
def mountain(p, x, y, w, h, snow=.45, dark=0):
    r = RND.rand; L, R = -w / 2, w / 2; px = (r() - .5) * w * .16; n = 5; left = [(L + (px - L) * i / n + (r() - .5) * w * .05 * (0 < i < n), -h * i / n * (1 - .10 * math.sin(i / n * pi)) - (r() - .5) * h * .06 * (0 < i < n)) for i in range(n + 1)]; right = [(px + (R - px) * i / n + (r() - .5) * w * .06 * (0 < i < n), -h * (1 - i / n) * (1 - .16 * math.sin(i / n * pi)) + (r() - .5) * h * .07 * (0 < i < n)) for i in range(n + 1)]
    a, b = ((214, 204, 200), (150, 140, 148)) if not dark else ((176, 152, 148), (112, 94, 104)); ridge = [(px, -h), (px + w * .04, -h * .74), (px - w * .03, -h * .50), (px + w * .07, -h * .24), (px + w * .01, 0)]; p.at(x, y).fill(left + right[1:], a, 0).fill(ridge[:] + right[::-1], b, 0)
    if snow:
        z = int(n * (1 - snow)) or 1; zig = lambda A, B, m: [(A[0] + (B[0] - A[0]) * i / m, A[1] + (B[1] - A[1]) * i / m + (h * .10 if i % 2 else -h * .02)) for i in range(1, m)]
        ql, qr = left[z], right[n - z]; p.fill(left[z:] + right[1:n - z + 1] + zig(qr, ql, 6), SNOW, 0).fill([(px, -h)] + right[1:n - z + 1] + zig(qr, (ridge[1][0], ridge[1][1] * .92), 3) + [ridge[1]], (196, 204, 222), 0)
    p.line(left + right[1:], 1.5)
    for i in range(3): t = .25 + .22 * i; q = (px + (R - px) * t, -h * (1 - t) * .92); p.line([q, (q[0] - w * .05, q[1] + h * .10), (q[0] - w * .03, q[1] + h * .22)], .9)
    p.line(ridge[:4], .9)
def tree(p, x, y, s, pine):
    g = RND.rand(); c = (int(128 + 34 * g), int(158 + 26 * g), int(92 + 20 * g)); d = tuple(int(v * .68) for v in c); p.at(x, y, s).fill([(-1, 0), (1, 0), (1, -4), (-1, -4)], (130, 92, 66), .6)
    if pine: p.fill([(-5, -3), (5, -3), (2.8, -8), (4, -8), (0, -17), (-4, -8), (-2.8, -8)], c, 1).fill([(0, -3.4), (4.6, -3.4), (2.4, -8.2), (3.4, -8.2), (0, -16)], d, 0)
    else: p.fill("~0,-15 ~5,-11.5 ~5.6,-6 ~2,-3.4 ~-2,-3.4 ~-5.6,-6 ~-5,-11.5", c, 1).fill("~1.4,-13.6 ~4.4,-11 ~4.8,-6.2 ~1.6,-4 ~2.6,-8", d, 0)
def house(p, x, y, s, roof=ROOF):
    p.at(x, y, s).fill([(-7, 0), (3, 0), (3, -6), (-2, -11), (-7, -6)], (238, 224, 196), .9).fill([(3, 0), (11, -2), (11, -8), (3, -6)], (190, 172, 150), .9).fill([(-2, -12), (6.5, -14), (12.5, -7.5), (4, -5.5)], roof, .9).fill([(-3.4, 0), (-.8, 0), (-.8, -4), (-3.4, -4)], (96, 62, 48), .5)
def tower(p, x, y, w, h, roof=None, c=STONE, d=SHADE, flag=None):
    p.at(x, y).fill([(-w, 0), (w, 0), (w, -h), (-w, -h)], c, 0).fill([(w * .15, 0), (w, 0), (w, -h), (w * .15, -h)], d, 0).line([(-w, 0), (-w, -h), (w, -h), (w, 0)], 1.1); q = w * 1.3
    p.fill([(-q, -h), (q, -h), (q, -h - w * .9), (q * .5, -h - w * .9), (q * .5, -h - w * .45), (q * .18, -h - w * .45), (q * .18, -h - w * .9), (-q * .18, -h - w * .9), (-q * .18, -h - w * .45), (-q * .5, -h - w * .45), (-q * .5, -h - w * .9), (-q, -h - w * .9)], c, 1).line([(w * .1, -h * .72), (w * .1, -h * .55)], 1.4)
    if roof: p.fill([(-q, -h - w * .3), (0, -h - w * 3.3), (q, -h - w * .3)], roof, 1.1).fill([(0, -h - w * 3.2), (q * .94, -h - w * .35), (q * .1, -h - w * .35)], tuple(int(v * .72) for v in roof), 0)
    if flag: t = -h - w * (3.3 if roof else .9); p.line([(0, t), (0, t - 9)], 1).fill([(0, t - 9), (9, t - 7), (6, t - 5), (9, t - 3), (0, t - 3)], flag, .7)

def village(p, x, y):
    for dx, dy, s, r in ((-24, -10, 1.0, ROOF), (0, -17, .95, (206, 160, 84)), (22, -9, 1.05, ROOF), (-34, 7, 1.1, (206, 160, 84)), (32, 8, 1.1, ROOFD)): house(p, x + dx, y + dy, s, r)
    p.at(x, y).fill(arc(0, 8, 15, 0, 351, 24, 7.5), (232, 206, 156), 1.2)
    for a in range(0, 360, 20): cx, cy = 15 * cos(math.radians(a)), 8 + 7.5 * sin(math.radians(a)); p.line([(cx, cy), (cx, cy - 4.5)], 1.7, (120, 82, 58))
    p.line([(-3, 10), (3, 4)], 1.3).line([(3, 10), (-3, 4)], 1.3); p.at(x - 58, y + 2).fill([(-3, 0), (4, 0), (3, -18), (-2, -18)], STONE, 1).fill([(-4, -18), (5, -18), (.5, -24)], ROOF, 1).line([(.5, -14), (-10, -24)], 1.5).line([(.5, -14), (11, -23)], 1.5).line([(.5, -14), (9, -3)], 1.5).line([(.5, -14), (-9, -4)], 1.5)
def camp(p, x, y):
    p.at(x, y).fill("~-34,6 ~0,-10 ~36,4 ~30,18 ~0,22 ~-32,17", (222, 204, 150), 0)
    for dx, dy, s, c in ((-19, 4, 1.05, (222, 190, 140)), (20, 3, 1.0, ROOF), (2, -7, .85, (222, 190, 140))): p.at(x + dx, y + dy, s).fill([(-10, 0), (0, -15), (3, 1)], c, 1.1).fill([(3, 1), (0, -15), (11, -3)], tuple(int(v * .7) for v in c), 1.1).fill([(-5, .3), (-1, -10), (0, .7)], (92, 58, 46), 0)
    p.at(x + 1, y + 14).line([(-6, 0), (6, -3)], 2, (120, 80, 56)).line([(6, 0), (-6, -3)], 2, (120, 80, 56)).fill("0,-13 ~4,-6 ~3,-1 ~-3,-1 ~-4,-6", (238, 128, 44), .9)
def crypt(p, x, y):
    p.at(x, y).fill("~-40,8 ~0,-6 ~40,6 ~34,18 ~0,22 ~-36,18", (196, 196, 160), 0).fill([(-22, 4), (-22, -20), (-17, -26), (-14, -20), (-9, -29), (0, -36), (5, -30), (8, -34), (9, -22), (15, -18), (15, 4)], STONE, 1.2).fill([(6, 4), (6, -31), (8, -34), (9, -22), (15, -18), (15, 4)], SHADE, 0).line([(-22, 4), (15, 4)], 1.1)
    p.fill("-9,4 -9,-7 ~-5,-14 -1,-7 -1,4", (70, 50, 58), 1).dot(-5, -22, 3.4, (70, 50, 58), 1).line([(11, -14), (11, -7)], 1.8).line([(-18, -13), (-18, -6)], 1.8)
    for dx, dy, k in ((-32, 13, 1), (-20, 17, .9), (24, 9, 1.05), (35, 14, .95), (12, 17, 1)): p.at(x + dx, y + dy, k).fill("-3.6,0 -3.6,-7 ~0,-11 3.6,-7 3.6,0", (212, 206, 198), 1).line([(0, -8.5), (0, -3)], .9).line([(-1.8, -6.6), (1.8, -6.6)], .9)
    p.at(x + 27, y - 4).line([(0, 0), (-1, -14), (-7, -22)], 1.8).line([(-1, -13), (6, -22), (5, -28)], 1.4).line([(-4, -18), (-3, -27)], 1.1)
def ruin(p, x, y):
    p.at(x, y).fill("~-34,4 ~0,-8 ~34,2 ~26,14 ~-28,14", SNOW, .8)
    for dx, h in ((-22, 20), (-9, 25), (6, 14), (19, 22)): p.at(x + dx, y + 5).fill([(-3.4, 0), (3.4, 0), (3.4, -h), (1, -h - 3), (-1, -h + 1), (-3.4, -h)], STONE, 1).fill([(.8, 0), (3.4, 0), (3.4, -h), (1, -h - 3)], SHADE, 0)
    p.at(x, y + 5).fill([(-27, -21), (-5, -26), (-5, -30), (-27, -25)], SNOW, 1)
def bridge(p, x, y):
    p.at(x, y).fill([(-46, -4), (-30, -11), (30, -11), (46, -4), (46, 4), (30, -1), (22, -1), (20, 15), (10, 15), (9, 2), (-9, 2), (-10, 15), (-20, 15), (-22, -1), (-30, -1), (-46, 4)], STONE, 1.3).fill([(-46, -4), (-30, -11), (30, -11), (46, -4), (30, -8), (-30, -8)], (244, 238, 226), 1)
    for dx in (-15, 15): p.fill([(dx + 1, -1), (dx + 5, -1), (dx + 5, 15), (dx + 1, 15)], SHADE, 0).line([(dx - 5, 3), (dx + 5, 3)], .8).line([(dx - 5, 9), (dx + 5, 9)], .8)
    for dx in (-30, 30): tower(p, x + dx, y - 4, 4, 12, None)
def city(p, x, y):
    p.at(x, y).fill("~-66,10 ~-50,-20 ~0,-34 ~52,-20 ~68,10 ~40,30 ~-40,30", (226, 204, 156), 0)
    for dx in (-48, 0, 48): tower(p, x + dx * .92, y - 18 - (dx == 0) * 9, 4.5, 14, ROOF)
    for dx, dy in ((-52, -6), (-38, -14), (38, -15), (52, -5), (-22, -20), (20, -21), (-54, 8), (54, 9)): house(p, x + dx, y + dy, .95, ROOF if (dx + dy) % 3 else ROOFD)
    p.at(x, y - 2)                                   # the arena
    a = lambda r, ry, dy, f, t: arc(0, dy, r, f, t, 30, ry)
    p.fill(a(33, 13, 9, 0, 180) + a(33, 13, -7, 180, 0), (238, 220, 186), 1.4).fill(a(33, 13, -7, 0, 354), (246, 230, 200), 1.3).fill(a(26, 9.5, -6, 0, 354), (206, 176, 130), 1.1).fill(a(19, 6.4, -4.5, 0, 354), (240, 214, 160), 1.1).fill(a(33, 13, 9, 0, 62) + a(33, 13, -7, 62, 0), (190, 160, 128), 0).line(a(33, 13, 9, 0, 180), 1.4).line(a(33, 13, 1.5, 4, 176), .8)
    for t in range(14, 170, 12):
        c, s_ = cos(math.radians(t)), sin(math.radians(t)); X = 33 * c; w = 1.0 + 1.5 * s_
        for dy in (8, .6): Y = dy + 13 * s_; p.fill([(X - w, Y), (X + w, Y), (X + w, Y - 3.2), (X, Y - 5), (X - w, Y - 3.2)], (86, 54, 48), 0)
    for t in (200, 235, 270, 305, 340): X, Y = 33 * cos(math.radians(t)), -7 + 13 * sin(math.radians(t)); p.line([(X, Y), (X, Y - 11)], 1).fill([(X, Y - 11), (X + 8, Y - 9), (X, Y - 6.5)], (204, 44, 36), .7)
    p.at(x, y).fill("~-66,14 ~-40,33 ~0,38 ~40,33 ~66,14 66,24 ~40,43 ~0,48 ~-40,43 -66,24", STONE, 1.2).fill("~20,37 ~40,33 ~66,14 66,24 ~40,43 ~20,47", SHADE, 0).line("~-66,24 ~-40,43 ~0,48 ~40,43 ~66,24", 1.2).fill("-7,48 -7,41 ~0,35 7,41 7,48", (84, 54, 46), 1.1)
    for dx, dy in ((-66, 24), (-36, 44), (36, 44), (66, 24)): tower(p, x + dx, y + dy, 5, 17, ROOF)
def castle(p, x, y):
    D, DD = (150, 134, 144), (98, 82, 96); R = (112, 34, 40)
    p.at(x, y).fill("-62,26 ~-52,6 -40,0 -34,-10 34,-10 42,0 ~52,8 62,28 ~30,38 ~-28,38", (158, 136, 130), 1.3).fill("6,-10 34,-10 42,0 ~52,8 62,28 ~30,38 ~14,20", (112, 92, 96), 0)
    for q in ((-44, 10), (-28, 18), (-10, 24), (16, 26), (36, 20)): p.line([(q[0], q[1]), (q[0] + 4, q[1] + 8), (q[0] + 1, q[1] + 14)], 1)
    tower(p, x, y - 26, 9, 44, R, D, DD, (204, 30, 30)); tower(p, x - 20, y - 18, 6.5, 32, R, D, DD); tower(p, x + 21, y - 18, 6.5, 36, R, D, DD); p.at(x, y).fill([(-32, 0), (32, 0), (32, -24), (-32, -24)], D, 1.2).fill([(8, 0), (32, 0), (32, -24), (8, -24)], DD, 0)
    for i in range(8): p.fill([(-32 + i * 8.4, -24), (-27.6 + i * 8.4, -24), (-27.6 + i * 8.4, -28), (-32 + i * 8.4, -28)], D if i < 5 else DD, 1)
    tower(p, x - 34, y + 3, 6, 28, R, D, DD, (204, 30, 30)); tower(p, x + 35, y + 3, 6, 28, R, D, DD, (204, 30, 30)); p.at(x, y).fill("-7,0 -7,-11 ~0,-18 7,-11 7,0", (52, 28, 34), 1.2)
    for dx in (-17, 15): p.fill([(dx - 2, -19), (dx + 2, -19), (dx + 2, -7), (dx, -4), (dx - 2, -7)], (204, 30, 30), .8)

def ship(p, x, y, s): p.at(x, y, s).fill("-16,0 16,0 ~21,-7 13,-4 -13,-4 -20,-8", (150, 98, 66), 1.1).line([(0, -4), (0, -32)], 1.5).fill("-11,-27 11,-27 ~14,-17 11,-8 -11,-8 ~-7,-17", (250, 240, 222), 1.1).fill("-3,-27 3,-27 ~6,-17 3,-8 -3,-8 ~1,-17", (208, 60, 48), 0).fill([(0, -32), (9, -30), (0, -28)], (208, 60, 48), .8).line("~-22,3 ~-12,1 ~0,4 ~12,1 ~24,3", 1)
def serpent(p, x, y, s):
    c = (142, 172, 142); p.at(x, y, s)
    for cx, r in ((22, 9), (42, 6.5), (57, 4.5)): p.fill(arc(cx, 0, r, 180, 360, 14) + arc(cx, 0, r * .45, 360, 180, 10), c, 1.1)
    p.fill("-4,0 ~-6,-12 ~2,-24 ~-2,-28 -16,-24 -15,-28 ~-6,-35 ~6,-33 ~10,-24 ~4,-12 6,0", c, 1.2).dot(-4, -30, 1.1, INK_).line([(4, -34), (9, -39)], 1.2).line([(-16, -24), (-21, -22), (-24, -24)], 1, (190, 50, 44)).line("~-12,2 ~0,4 ~14,1 ~32,4 ~50,1 ~66,3", 1)
def compass(p, x, y, r):
    p.at(x, y).dot(0, 0, r * .72, (236, 226, 204), 1.1).dot(0, 0, r * .60, (250, 244, 230), .8)
    for i in range(8):
        a = i * pi / 4; L = r * (1.12 if i % 2 == 0 else .66); w = r * (.17 if i % 2 == 0 else .13); q = lambda t, b: (cos(t) * b, sin(t) * b); A = a - pi / 2
        if i % 2: p.fill([(0, 0), q(A, L), q(A - pi / 8, w * 1.2)], (240, 226, 200), .8).fill([(0, 0), q(A, L), q(A + pi / 8, w * 1.2)], (120, 86, 66), .8)
    for i in range(4): A = i * pi / 2 - pi / 2; L = r * (1.30 if i == 0 else 1.1); q = lambda t, b: (cos(t) * b, sin(t) * b); p.fill([(0, 0), q(A, L), q(A - pi / 4, r * .24)], (250, 244, 230), .9).fill([(0, 0), q(A, L), q(A + pi / 4, r * .24)], (190, 46, 38), .9)

def main():
    w, h = W * K, H * K; y, x = np.mgrid[0:h, 0:w].astype('f4') / K
    # land: a rough outline, frayed
    k = Ink(W, H, 1); k.fill("~70,130 ~120,96 ~150,50 ~230,30 ~330,38 ~420,22 ~520,34 1034,-10 1034,530 ~740,520 ~716,478 ~640,470 ~600,500 ~520,480 ~450,474 ~380,490 ~320,462 ~250,468 ~190,440 ~120,424 ~104,380 ~120,330 ~96,290 ~118,240 ~84,190").fill("~52,300 ~72,310 ~70,336 ~50,344 ~38,322").fill("~250,498 ~282,492 ~300,506 ~270,514")
    sd = np.asarray(Image.fromarray((blur(k.m(), 5) * 255).astype('u1')).resize((w, h), Image.BILINEAR), 'f4') / 255 + fbm(w, h, 26, 13, 4, 5) * .32; edge = np.minimum(np.minimum(x, W - x), np.minimum(y, H - y)); land = (sd > .5).astype('f4')
    small = down(land, K); ds = dist(small, 40); up = lambda a: np.asarray(Image.fromarray(a.astype('f4')).resize((w, h), Image.BILINEAR)); ds = up(ds); di = up(inside(small, 30))
    lines = sum(np.clip((.55 - np.abs(ds + noise(w, h, 90, 45, 6) * 1.0 - r)) * K * .8 + .5, 0, 1) * a for r, a in ((5, .8), (10.5, .55), (17.5, .36), (26, .22))); sea = lerp(np.array((.58, .77, .82)), np.array((.78, .89, .89)), step(0, 38, ds)) * (1 + .10 * fbm(w, h, 12, 8, 31))[..., None]; c = lerp(np.ones((h, w, 3), 'f4'), sea, 1 - land)
    def wash(col, cx, cy, rx, ry, a, seed): nonlocal c; d = np.hypot((x - cx) / rx, (y - cy) / ry) + fbm(w, h, 14, 7, seed, 4) * .55; c = lerp(c, c * np.array(col), step(1.05, .55, d) * a * land)
    wash((.90, .93, .66), 230, 330, 210, 150, .8, 1); wash((.70, .85, .56), 316, 224, 130, 88, .95, 2); wash((.80, .82, .72), 455, 392, 100, 74, .9, 3); wash((.84, .86, .92), 570, 140, 190, 110, .95, 4); wash((.97, .88, .62), 800, 395, 190, 110, .9, 5); wash((.82, .66, .62), 895, 140, 160, 120, .95, 6); wash((.92, .86, .70), 660, 330, 110, 100, .7, 7)
    c = lerp(c, c * np.array((.80, .70, .56)), step(12, 0, di) * land * .55); c = lerp(c, np.array(INK_) / 255., np.clip(lines, 0, 1) * (1 - land) * .75); coast = np.clip((.95 - np.abs((sd - .5) / np.maximum(np.hypot(*np.gradient(blur(sd, 2))) * K, 1e-4))) * K * .6 + .5, 0, 1) * (edge > 0); c = lerp(c, np.array(INK_) / 255., np.clip(coast, 0, 1))
    p = Paint(); p.im = Image.fromarray((np.clip(c, 0, 1) * 255).astype('u1')); p.d = ImageDraw.Draw(p.im)
    # rivers and the gorge
    p.at(0, 0); R1 = "648,146 ~634,196 ~632,240 ~668,282 ~676,330 ~656,372 ~672,420 650,505"; R2 = "330,300 ~300,340 ~310,380 ~280,420 296,500"
    def river(R, w0, w1):
        Q = path(R); n = len(Q) - 1; f = lambda i: w0 + (w1 - w0) * min(1, i / n * 1.6)
        for o, c_ in ((2.4, INK_), (0, (140, 186, 200))):
            for i in range(n): p.line([Q[i], Q[i + 1]], f(i) + o, c_).dot(*Q[i + 1], (f(i) + o) / 2, c_)
    river(R1, 6, 11); river(R2, 1, 5); p.im.paste(Image.fromarray((np.clip(c, 0, 1) * 255).astype('u1')), mask=Image.fromarray(((land < .5) * 255).astype('u1'))); p.d = ImageDraw.Draw(p.im); G = path(R1)[10:30]
    for i, (a, b) in enumerate(G):
        for s in (1, -1): p.line([(a + s * 7, b), (a + s * (13 + RND.rand() * 5), b + 2 + RND.rand() * 3)], 1.1)
    # everything that stands, from the back to the front
    T = []
    for X, Y, w_, h_, sn in ((462, 104, 80, 62, .4), (516, 98, 92, 70, .5), (584, 102, 116, 76, .6), (650, 106, 94, 72, .5), (706, 98, 78, 56, .35), (484, 138, 72, 50, .35), (646, 152, 84, 58, .4), (696, 146, 70, 46, .2), (742, 124, 62, 42, 0), (512, 176, 60, 38, .2), (620, 198, 54, 32, 0), (436, 118, 60, 40, .2)): T.append((Y, lambda X=X, Y=Y, w_=w_, h_=h_, sn=sn: mountain(p, X, Y, w_, h_, sn)))
    for X, Y, w_, h_ in ((792, 104, 62, 46), (832, 88, 70, 56), (952, 96, 76, 62), (974, 150, 60, 48), (796, 150, 52, 32), (968, 206, 58, 40), (940, 232, 46, 28)): T.append((Y, lambda X=X, Y=Y, w_=w_, h_=h_: mountain(p, X, Y, w_, h_, 0, 1)))
    road = [q for r in ROAD for q in path(r)]; clear = lambda X, Y, r=13: all(math.hypot(X - a, (Y - 4 - b) * 1.3) > r for a, b in road) and all(math.hypot(X - q[1], (Y - 4 - q[2]) * 1.25) > (74 if q[0] == 'city' else 62 if q[0] == 'castle' else 46) for q in PLACES) and all(math.hypot(X - a, Y - b) > 14 for a, b in path(R1) + path(R2))
    def grove(cx, cy, rx, ry, n, pine, gap=9):
        got = []
        for _ in range(n * 12):
            a, r = RND.rand() * 2 * pi, RND.rand() ** .5; X, Y = cx + cos(a) * r * rx, cy + sin(a) * r * ry
            if len(got) < n and clear(X, Y) and all(math.hypot(X - u, (Y - v) * 1.4) > gap for u, v in got) and small[min(H - 1, max(0, int(Y)))][min(W - 1, max(0, int(X)))] > .5: got.append((X, Y)); T.append((Y, lambda X=X, Y=Y, s=.95 + RND.rand() * .35, k=RND.rand() < pine: tree(p, X, Y, s, k)))
    grove(312, 200, 128, 96, 150, .45); grove(392, 176, 60, 60, 26, .8); grove(214, 408, 60, 34, 12, 0, 14); grove(560, 420, 60, 40, 22, .2, 11); grove(760, 300, 60, 34, 16, .3, 12); grove(940, 330, 50, 60, 20, .4, 12); grove(740, 210, 60, 40, 14, .9, 11); grove(880, 474, 90, 20, 12, .1, 13); grove(500, 440, 40, 30, 8, .1, 12)
    for f, (n, X, Y, _) in zip((village, camp, crypt, ruin, bridge, city, castle), PLACES): T.append((Y + (34 if n in ('city', 'castle') else 8), lambda f=f, X=X, Y=Y: f(p, X, Y)))
    # the road first: it runs under all that stands
    p.at(0, 0); q = road; s_ = 0; seg = []
    for a, b in zip(q, q[1:]):
        L = math.hypot(b[0] - a[0], b[1] - a[1]); n = max(1, int(L / 1.0))
        for i in range(n): seg.append((a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n))
    for i in range(0, len(seg) - 8, 13): p.line(seg[i:i + 9], 4.4, (246, 226, 190)).line(seg[i:i + 9], 2.6, (178, 44, 34))
    for _, f in sorted(T, key=lambda t: t[0]): f()
    for X, Y in ((400, 440), (226, 292), (360, 420), (590, 268), (580, 450), (744, 440), (930, 280), (140, 300), (520, 300), (150, 220), (190, 200)):
        for i in range(3): p.at(X + i * 5 - 5, Y + (i % 2) * 2).line([(-1.5, 0), (-2.4, -4)], .8).line([(0, 0), (0, -5)], .8).line([(1.5, 0), (2.4, -4)], .8)
    compass(p, 52, 446, 30); ship(p, 46, 222, 1.0); serpent(p, 470, 498, .62) if 0 else None; serpent(p, 24, 380, .55) if 0 else serpent(p, 34, 148, .72)
    # frame
    p.at(0, 0)
    for m, t in ((9, 1.6), (17, 1.1)): p.line([(m, m), (W - m, m), (W - m, H - m), (m, H - m), (m, m)], t)
    for i in range(0, 1006 // 32 + 1):
        a = 9 + i * 32.0; b = min(a + 16, W - 9)
        if a < W - 9: p.fill([(a, 10.6), (b, 10.6), (b, 16), (a, 16)], (146, 58, 44), 0).fill([(a, H - 16), (b, H - 16), (b, H - 10.6), (a, H - 10.6)], (146, 58, 44), 0)
    for i in range(0, 494 // 32 + 1):
        a = 17 + i * 32.0; b = min(a + 16, H - 17)
        if a < H - 17: p.fill([(10.6, a), (16, a), (16, b), (10.6, b)], (146, 58, 44), 0).fill([(W - 16, a), (W - 10.6, a), (W - 10.6, b), (W - 16, b)], (146, 58, 44), 0)
    C = np.asarray(p.im, 'f4') / 255; gr = fbm(w, h, 60, 30, 77, 4); C = np.clip(C + (1 - C) * (gr * .28)[..., None], 0, 1); C = down(C, K)
    pa = paper(W, H, 9, scale=1.5); e = down(edge, K) + fbm(W, H, 14, 7, 55) * 14; pa = pa * lerp(np.array((.50, .34, .22)), np.array((1, 1, 1)), step(-10, 40, e)) ** .9
    Y, X = np.mgrid[0:H, 0:W].astype('f4'); fold = sum(np.exp(-((X - f) / 1.6) ** 2) * .13 - np.exp(-((X - f - 4) / 5) ** 2) * .07 for f in (256, 512, 768)) + np.exp(-((Y - 256) / 1.6) ** 2) * .11 - np.exp(-((Y - 260) / 5) ** 2) * .06
    out = np.clip(pa * C * (1 - fold)[..., None] * 1.10, 0, 1); save('map', out, 'CMPR', False); png('ui_map.png', out)
    import ll
    with open(os.path.join(ll.OUT, 'ui/map.txt'), 'w') as f:
        f.write('# ui/map.tex, 1024 x 512. place number name x y (dots from the upper left, middle of the place) meaning\n'); [f.write('place %d %s %d %d %s\n' % (i, n, a, b, t)) for i, (n, a, b, t) in enumerate(PLACES)]
        f.write('# road from to: points x,y along the red line, for a marker that travels\n'); [f.write('road %d %d %s\n' % (i, i + 1, ' '.join('%d,%d' % q for q in path(r)[::3] + [path(r)[-1]]))) for i, r in enumerate(ROAD)]
if __name__ == '__main__': main()
