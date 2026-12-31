"""ui/cards: boon cards in four ranks, 256 x 384 each, side by side in 1024 x 512; below them the seals, ribbons and backs."""
from ui_frames import *
W, H = 256, 384
RANK = [                                               # metal, second metal, enamel of the round field and seams, light of the field
    ('common', IRON, np.array(IRON) * 1.3, (.13, .13, .15), (.36, .38, .44)),
    ('rare', STEEL_D, STEEL, (.05, .13, .26), (.22, .50, .86)),
    ('epic', (.27, .25, .30), (.52, .10, .09), (.20, .03, .05), (.86, .16, .12)),
    ('legendary', (.62, .42, .15), GOLD, (.26, .13, .02), (1.0, .66, .18))]

def card(i):
    name, met, met2, deep, light = RANK[i]; w, h = W, H; W4, H4 = w * SS, h * SS; cx, cy = 128, 104
    body = "12,86 ~26,64 60,58 ~70,40 ~128,16 ~186,40 196,58 ~230,64 244,86 244,352 226,372 146,372 128,381 110,372 30,372 12,352"
    full = mask(body, w, h); m0 = Ink(w, h, SS); m0.fill(body)
    # what sticks out grows with the rank
    k = Ink(w, h, SS)
    if i == 1: k.sym("10,88 26,62 ~20,48 8,38 ~4,60 4,96", c=128).sym("8,344 26,374 ~14,378 3,370 ~2,356", c=128)
    if i == 2: k.sym("12,96 28,60 22,36 13,54 3,30 ~2,62 4,112", c=128).sym("7,190 1,204 1,214 7,232 14,232 14,190", c=128).sym("8,336 30,374 14,372 3,383 ~3,356", c=128)
    if i == 3: k.sym("14,104 40,60 ~34,34 14,10 17,34 3,26 9,48 1,50 7,70 1,76 ~4,92", c=128).sym("8,330 34,373 18,372 5,383 ~2,350", c=128).sym("7,196 1,207 7,218 1,229 7,240 14,240 14,196", c=128)
    orn = k.m(); a = empty(W4, H4); sil = np.maximum(full, orn); a = rim(a, sil, 2)
    if orn.max(): a = put(a, orn, bevel(orn, 5, SS), met2, 71 + i, hammer=.4, gloss=.7)
    a = rim(a, full, 1.4); a = over(a, (.10, .075, .07), full)
    y, x = np.mgrid[0:H4, 0:W4].astype('f4') / SS
    # parchment with a dark rim
    pa = mask("24,176 232,176 232,344 218,360 38,360 24,344", w, h); d = inside(pa, 26 * SS) / SS; p = paper(W4, H4, 12 + i, scale=2.2) * lerp(np.array((.40, .25, .16)), np.array((1, 1, 1)), step(-3, 24, d + 5 * fbm(W4, H4, 9, 13, 4)))
    a = over(a, p, pa)
    # frame
    fr = mask(body, w, h, ["26,92 ~34,76 ~128,30 ~222,76 230,92 230,176 26,176", "26,182 230,182 230,341 215,358 41,358 26,341"]); back = mask("26,92 ~34,76 ~128,30 ~222,76 230,92 230,176 26,176", w, h)
    r = np.hypot(x - cx, y - cy); ray = .5 + .5 * np.cos(np.arctan2(y - cy, x - cx) * 16); g = np.exp(-(r / 92) ** 2); a = over(a, np.clip(np.array(deep) * (.55 + 1.5 * g + .35 * ray * g)[..., None] + np.array(light) * (.16 * ray * g)[..., None], 0, 1), back)
    a = over(a, (0, 0, 0), shadow(fr, 1 * SS, 3 * SS, 3 * SS) * full * .62); hh = bevel(fr, 3.2, SS) + .4
    a = put(a, fr, hh, met, 81 + i, hammer=.6, rust=.35 if i == 0 else 0, gloss=.55)
    e = inside(full, 9 * SS) / SS; ln = np.clip((.95 - np.abs(e - 6.6)) * SS * .7 + .5, 0, 1) * fr; a = over(a, np.clip(np.array(light) * 1.05, 0, 1) if i else (.09, .08, .09), ln * (.85 if i else .7)) if i != 0 else a
    # band for the name
    b = Ink(w, h, SS).fill("6,158 20,152 236,152 250,158 250,190 236,196 20,196 6,190"); m = b.m(); a = over(a, (0, 0, 0), shadow(m, 0, 2.5 * SS, 3 * SS) * np.maximum(full, orn) * .7); a = rim(a, m, 1.5); inn = mask("15,162 24,159 232,159 241,162 241,186 232,189 24,189 15,186", w, h)
    a = over(a, np.array(BLOOD) * .62 if i in (0, 2) else np.array(deep) * .95, m) if 0 else over(a, (np.array((.115, .085, .085)) if i == 0 else np.array(deep) * .8) * np.ones((H4, W4, 1)) * (1.25 - .5 * step(158, 190, y))[..., None], m); a = put(a, np.clip(m - inn, 0, 1), bevel(np.clip(m - inn, 0, 1), 2.4, SS) + rivets([(11.5, 174, 2.6), (244.5, 174, 2.6)], w, h), met2, 91 + i, hammer=.35, gloss=.65)
    # ring that holds the sign
    k = Ink(w, h, SS).ring(cx, cy, 45, 11)
    if i >= 1:
        for q in range(8 if i == 1 else 12 if i == 2 else 16): ang = q * 2 * pi / (8 if i == 1 else 12 if i == 2 else 16); L = (54, 58, 58)[i - 1]; c, s = cos(ang), sin(ang); t = 5.5 if i < 3 else 4.6; k.fill([(cx + c * 47 - s * t, cy + s * 47 + c * t), (cx + c * L, cy + s * L), (cx + c * 47 + s * t, cy + s * 47 - c * t)])
    k.dot(cx, cy, 39.5, 0); m = k.m(); disc = Ink(w, h, SS).dot(cx, cy, 40).m(); a = over(a, (0, 0, 0), shadow(np.maximum(m, disc), 0, 3 * SS, 3 * SS) * full * .7); a = rim(a, np.maximum(m, disc), 1.5)
    a = over(a, np.clip(np.array(deep) * .6 + np.array(light) * (.50 * np.exp(-(np.hypot(x - cx, y - cy - 10) / 30) ** 2))[..., None], 0, 1), disc); a = over(a, (0, 0, 0), shadow(m, 0, 3 * SS, 3 * SS) * disc * .7)
    nr = (6, 8, 12, 8)[i]; a = put(a, m, bevel(m, 3.6, SS) + rivets([(cx + 45 * cos((q + .5) * 2 * pi / nr), cy + 45 * sin((q + .5) * 2 * pi / nr), 2.4) for q in range(nr)], w, h), met2, 101 + i, hammer=.35, gloss=.75)
    # nails and the stone at the foot
    nl = [(33, 168)] if 0 else []; c4 = [(18.5, 106), (237.5, 106), (18.5, 330), (237.5, 330)] + ([(18.5, 218), (237.5, 218), (80, 365.5), (176, 365.5)] if i in (0, 2) else []); m = rivets(c4, w, h, 3.6 if i in (0, 2) else 0.01); a = put(a, (m > .05).astype('f4'), m, met2 if i != 2 else IRON, 5, hammer=0) if i in (0, 2) else a
    P = "128,346 146,362 128,379 110,362"; m = mask("128,340 152,362 128,384 104,362", w, h) * 1.; q = mask(P, w, h); a = rim(a, m, 1.3); a = put(a, np.clip(m - q, 0, 1), bevel(np.clip(m - q, 0, 1), 2.4, SS), met2, 111 + i, hammer=.2)
    f = np.where(x + y * .0 < 128, 1.0, .62) * np.where(y < 362, 1.25, .75) + .9 * np.exp(-(((x - 121) / 3.2) ** 2 + ((y - 356) / 2.6) ** 2)); a = over(a, np.clip(np.array(light) * (1 if i else .55) * f[..., None], 0, 1), q)
    return down(a, SS)

def seal(i):
    """64 x 64: wax seal with the points of the rank"""
    k = Ink(64, 64, SS); r = np.random.RandomState(i + 3); P = [(32 + (26 + r.rand() * 4.5) * cos(t), 32 + (26 + r.rand() * 4.5) * sin(t), True) for t in np.arange(14) * 2 * pi / 14]; k.fill(' '.join('~%.2f,%.2f' % (a, b) for a, b, _ in P)); m = k.m(); c = [(.42, .40, .40), (.10, .26, .55), (.60, .05, .05), (.80, .50, .10)][i]
    inn = Ink(64, 64, SS).dot(32, 32, 20).m(); s = Ink(64, 64, SS); n = i + 1
    for q in range(n): cx = 32 + (q - (n - 1) / 2) * 9; s.fill([(cx, 23), (cx + 4.4, 32), (cx, 41), (cx - 4.4, 32)])
    hh = bevel(m, 6, SS) - bevel(inn, 2, SS) * 1.1 + bevel(s.m(), 2.5, SS) * 1.2; a = rim(empty(64 * SS, 64 * SS), m, 1.3); return down(put(a, m, hh, c, 9 + i, hammer=.1, scratch=0, gloss=.9, wear=.3), SS)

if __name__ == '__main__':
    A = np.zeros((512, 1024, 4), 'f4')
    for i in range(4): A[:384, i * 256:i * 256 + 256] = card(i); A[416:480, i * 64:i * 64 + 64] = seal(i); cell('cards', RANK[i][0], i * 256, 0, 256, 384)
    for i in range(4): cell('cards', 'seal_' + RANK[i][0], i * 64, 416, 64, 64)
    cells('cards'); save('cards', A, 'CMPR'); png('ui_cards.png', view(A, (.20, .17, .17)))
