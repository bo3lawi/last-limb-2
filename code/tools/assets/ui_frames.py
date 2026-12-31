"""Forged iron, parchment and blood red: panels, buttons, glow, bars, slots, boon cards. Units are the dots of the finished picture."""
from ui_lib import *
SS = 4
OUTL = (.045, .035, .04)

def sheetmetal(P_or_mask, w, h): 
    if isinstance(P_or_mask, Ink): return P_or_mask.m()
    k = Ink(w, h, SS); k.fill(P_or_mask); return k.m()
def rim(a, m, r=1.6, c=OUTL, al=.95): d = dist(m, r * SS + SS) / SS; return over(a, c, np.clip((r - d) * 2 + .5, 0, 1) * al)
def rivets(k_list, w, h, r=2.6):
    """height of round nail heads"""
    y, x = np.mgrid[0:h * SS, 0:w * SS].astype('f4') / SS; H = np.zeros((h * SS, w * SS), 'f4')
    for cx, cy, *q in k_list: rr = q[0] if q else r; H = np.maximum(H, np.sqrt(np.clip(rr * rr - (x + .125 - cx) ** 2 - (y + .125 - cy) ** 2, 0, None)) * .85)
    return H
def cham(x0, y0, x1, y1, c): return [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c), (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c)]
def mask(P, w, h, holes=()):
    k = Ink(w, h, SS); k.fill(P)
    for q in holes: k.cut(q)
    return k.m()
def put(a, m, h, base, seed=1, **o):
    """metal of height h where the mask is; only the part of the picture that needs it is worked out"""
    ys, xs = np.where(m.any(1))[0], np.where(m.any(0))[0]
    if not len(ys): return a
    q = 4 * SS; y0, y1, x0, x1 = max(0, ys[0] // q * q - q), ys[-1] + q, max(0, xs[0] // q * q - q), xs[-1] + q; s = np.s_[y0:y1, x0:x1]; b = np.asarray(base); a[s] = over(a[s], forge(h[s], b[s] if b.ndim == 3 else b, SS, seed, **o), m[s]); return a

def panel():
    w = h = 128; a = empty(w * SS, h * SS); full = mask(cham(3, 3, 125, 125, 9), w, h); a = rim(a, full, 2)
    y, x = np.mgrid[0:h * SS, 0:w * SS].astype('f4') / SS; e = np.minimum(np.minimum(x, w - x), np.minimum(y, h - y)); f = (.62 + .38 * step(12, 34, e))[..., None] * np.array((.125, .100, .098)); f = f * (1 + .10 * fbm(w * SS, h * SS, 9, 9, 3) * (1 - step(30, 40, e)))[..., None]
    a = over(a, f, full); fr = mask(cham(3, 3, 125, 125, 9), w, h, [cham(13, 13, 115, 115, 5)]); a = over(a, (0, 0, 0), shadow(fr, 1 * SS, 2 * SS, 2.5 * SS) * full * .65); a = put(a, fr, bevel(fr, 2.4, SS) + .4, IRON, 3)
    ln = mask(cham(16.2, 16.2, 111.8, 111.8, 4), w, h, [cham(17.4, 17.4, 110.6, 110.6, 3.6)]); a = over(a, np.array(BLOOD) * .85, ln * .75)
    C = "1.5,10 10,1.5 ~26,1.5 38,5 33,9 38,13 ~28,15 ~21,18 ~18,21 ~15,28 13,38 9,33 5,38 ~1.5,26"; k = Ink(w, h, SS)
    for fx in (0, 1):
        for fy in (0, 1): k.fill([(w - px if fx else px, h - py if fy else py) for px, py in pts(C)])
    m = k.m(); a = over(a, (0, 0, 0), shadow(m, 1 * SS, 1.5 * SS, 1.6 * SS) * full * .8); a = rim(a, m, 1.1); hh = bevel(m, 2.6, SS) + rivets([(w - c if fx else c, h - d if fy else d) for c, d in ((12, 12), (27, 7.5), (7.5, 27)) for fx in (0, 1) for fy in (0, 1)], w, h, 2.7)
    a = put(a, m, hh, np.array(IRON) * 1.35, 9, rust=.35); return down(a, SS)

def paperpanel():
    w = h = 128; W = w * SS; y, x = np.mgrid[0:W, 0:W].astype('f4') / SS; e = np.minimum(np.minimum(x, w - x), np.minimum(y, h - y)); q = e - 5 + fbm(W, W, 7, 7, 21, 4) * 4.2 + noise(W, W, 40, 40, 7) * .8
    c = np.maximum(np.abs(x - 64), np.abs(y - 64)); m = np.clip(q * SS * .6 + .5, 0, 1); keep = step(20, 34, e); p = paper(W, W, 5, scale=1.6); flat = np.array(PAPER) * .985; p = lerp(p, flat, keep * .86)
    p = p * lerp(np.array((.42, .27, .16)), np.array((1, 1, 1)), np.clip(step(-.5, 13, q) * .62 + .38 * step(-.2, 3.2, q), 0, 1)); gy, gx = np.gradient(blur(np.minimum(q, 3) + noise(W, W, 60, 60, 3) * .25, 3)); p = np.clip(p * (1 - np.clip((gx * .5 + gy) * SS * .28, -.3, .3))[..., None], 0, 1)
    a = over(empty(W, W), (0, 0, 0), shadow(m, 0, 1.2 * SS, 1.7 * SS) * .8); return down(over(a, p, m), SS)

def button(on):
    w, h = 256, 64; out = cham(4, 5, 252, 58, 10); full = mask(out, w, h); a = over(empty(w * SS, h * SS), (0, 0, 0), shadow(full, 0, 2 * SS, 1.6 * SS) * .7); a = rim(a, full, 1.6)
    inn = cham(11, 12, 245, 51, 7); fr = mask(out, w, h, [inn]); fi = mask(inn, w, h); y, x = np.mgrid[0:h * SS, 0:w * SS].astype('f4') / SS
    if on: a = over(a, (np.array((.70, .065, .05)) * (1.18 - .55 * step(10, 54, y))[..., None]) * (1 + .10 * fbm(w * SS, h * SS, 30, 8, 5))[..., None], fi)
    else: a = put(a, fi, fbm(w * SS, h * SS, 40, 10, 5, 2) * .2, (.135, .125, .135), 5, hammer=.35, gloss=.2)
    a = over(a, (0, 0, 0), shadow(1 - fi, .5 * SS, 2 * SS, 2.0 * SS) * fi * .62); a = put(a, fr, bevel(fr, 2.6, SS) + .3, GOLD if on else IRON, 7, hammer=.35, gloss=.7 if on else .5)
    if on: hi = mask(cham(15, 14.2, 241, 24, 5), w, h); a = over(a, (1, .62, .45), hi * step(26, 13, y) * .20)
    P = "1,31.5 8,18 ~14,15 ~22,17 27,9 33,8 ~31,20 ~31,43 33,55 27,54 ~22,46 ~14,48 8,45"; k = Ink(w, h, SS); k.fill(P); k.fill([(w - px, py) for px, py in pts(P)]); m = k.m(); a = over(a, (0, 0, 0), shadow(m, 0, 1 * SS, 1.6 * SS) * full * .8); a = rim(a, m, 1.1)
    hh = bevel(m, 2.6, SS) + rivets([(18, 31.5, 4.2), (238, 31.5, 4.2)], w, h); a = put(a, m, hh, np.array(GOLD) * .95 if on else np.array(IRON) * 1.4, 11, rust=0 if on else .3); return down(a, SS)

def glow():
    """nine-patch of light around a box: white, to be tinted and added"""
    w = 128; y, x = np.mgrid[0:w, 0:w].astype('f4') + .5; dx, dy = np.abs(x - 64) - 28, np.abs(y - 64) - 28; d = np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) + np.minimum(np.maximum(dx, dy), 0)
    return np.clip(np.where(d > 0, np.exp(-d / 9.5) * .85 * step(35, 22, d), np.exp(d / 4.2) * .85), 0, 1)

def slotframe(base, seed, n=8):
    """round frame, 64 dots, open in the middle"""
    w = 64; k = Ink(w, w, SS); k.ring(32, 32, 25.5, 7.5); m = k.m(); a = over(empty(w * SS, w * SS), (.085, .07, .075), Ink(w, w, SS).dot(32, 32, 24).m() * .85); a = over(a, (0, 0, 0), shadow(m, 0, 2 * SS, 2 * SS) * Ink(w, w, SS).dot(32, 32, 24).m() * .6); a = rim(a, m, 1.4)
    r = rivets([(32 + 25.5 * cos(i * 2 * pi / n + pi / n), 32 + 25.5 * sin(i * 2 * pi / n + pi / n), 1.9) for i in range(n)], w, w); return down(put(a, m, bevel(m, 2.2, SS) + r, base, seed, gloss=.6), SS)

BAR = {}                                              # name: x, y, w, h in the atlas; window x0 y0 x1 y1
def bars():
    """atlas 256 x 256: three frames, fills, slots"""
    A = np.zeros((256, 256, 4), 'f4'); y0 = 0
    def frame(name, h, win, base, L, R, knob, seed, spikes=0):
        nonlocal y0
        w = 256; x0, a0, x1, a1 = win; W = w * SS; H = h * SS; out = cham(x0 - 5, a0 - 5, x1 + 5, a1 + 5, 4); full = mask(out, w, h); fr = mask(out, w, h, [cham(x0, a0, x1, a1, 2)]); a = rim(empty(W, H), full, 1.5); inner = np.clip(full - fr, 0, 1)
        yy = np.mgrid[0:H, 0:W][0].astype('f4') / SS; a = over(a, np.array((.075, .05, .052)) * (1.25 - .5 * step(a0, a1, yy))[..., None], full); a[..., 3] = np.where(inner > .5, a[..., 3] * .80, a[..., 3])
        a = put(a, fr, bevel(fr, 2.0, SS) + .3, base, seed, hammer=.4)
        k = Ink(w, h, SS)
        if spikes:
            for x in range(int(x0) + 24, int(x1) - 10, spikes): k.fill([(x - 5, a0 - 2.5), (x, a0 - 10), (x + 5, a0 - 2.5)]).fill([(x - 5, a1 + 2.5), (x, a1 + 10), (x + 5, a1 + 2.5)])
        k.fill(L)
        if R: k.fill(R)
        m = k.m(); a = rim(a, m, 1.2); a = put(a, m, bevel(m, 2.4, SS) + rivets(knob, w, h), np.array(base) * 1.25, seed + 5, hammer=.4, rust=.2); a = down(a, SS); A[y0:y0 + h] = a; BAR[name] = (0, y0, w, h, *win); y0 += h
    # health: heavy, a round boss on the left for a sign, a point on the right
    big = arc(25, 28, 24, 0, 360, 40); frame('health', 56, (52, 18, 240, 38), IRON, big, "234,10 246,14 255.5,28 246,42 234,46 ~239,36 ~239,20", [(241.5, 17.5, 2), (241.5, 38.5, 2)], 21)
    w, h = 256, 56; hole = Ink(w, h, SS).dot(25, 28, 17.5).m(); a = np.zeros((h * SS, w * SS, 4), 'f4'); a = np.kron(A[:h], np.ones((SS, SS, 1), 'f4')); a = over(a, np.array((.17, .035, .035)), hole); rg = Ink(w, h, SS).ring(25, 28, 18.2, 2.2).m(); a = over(a, (0, 0, 0), shadow(1 - hole, 0, 2 * SS, 1.6 * SS) * hole * .7); a = over(a, forge(bevel(rg, 1.0, SS), GOLD, SS, 3, hammer=.2), rg); A[:h] = down(a, SS)
    frame('breath', 32, (18, 11, 238, 21), STEEL_D, "1,16 10,5 20,5 ~16,10 ~16,22 20,27 10,27", "255,16 246,5 236,5 ~240,10 ~240,22 236,27 246,27", [(9.5, 16, 2.4), (246.5, 16, 2.4)], 31)
    frame('fury', 40, (20, 14, 236, 26), (.40, .19, .12), "0.5,20 9,9 13,2 22,7 ~18,14 ~18,26 22,33 13,38 9,31", "255.5,20 247,9 243,2 234,7 ~238,14 ~238,26 234,33 243,38 247,31", [(10.5, 20, 2.8), (245.5, 20, 2.8)], 41, spikes=0)
    # fills: 256 x 16, stretched or cut to length. Light on top, dark below, moving veins may be laid over them
    y = (np.mgrid[0:64, 0:1024][0].astype('f4') + .5) / 64
    for n, c in (('fill_health', (.80, .075, .06)), ('fill_breath', (.42, .70, .80)), ('fill_fury', (1.0, .52, .10)), ('fill_lost', (1.0, .90, .72))):
        s = 1.12 - .75 * step(.25, 1, y) + .75 * np.exp(-((y - .20) / .085) ** 2) * .8; g = fbm(1024, 64, 40, 3, 9, 3); f = np.clip(np.array(c) * (s * (1 + .12 * g))[..., None] + (np.exp(-((y - .20) / .07) ** 2) * .22)[..., None], 0, 1); f = np.dstack([f, np.ones_like(y)]); A[y0:y0 + 16] = down(f, 4); BAR[n] = (0, y0, 256, 16, 0, 0, 0, 0); y0 += 16
    # three round slots and a diamond for charges
    for i, (n, b) in enumerate((('slot', IRON), ('slot_gold', GOLD), ('slot_red', (.42, .08, .07)))): A[y0:y0 + 64, i * 64:i * 64 + 64] = slotframe(b, 51 + i); BAR[n] = (i * 64, y0, 64, 64, 14, 14, 50, 50)
    for i, (n, c) in enumerate((('charge_off', (.12, .10, .11)), ('charge_on', (1.0, .50, .10)))):
        k = Ink(32, 32, SS); k.fill("16,2 28,16 16,30 4,16"); m = k.m(); inn = Ink(32, 32, SS).fill("16,8 23,16 16,24 9,16").m(); a = rim(empty(128, 128), m, 1.3); a = put(a, m, bevel(np.clip(m - inn, 0, 1), 2, SS), IRON if not i else GOLD, 60 + i, hammer=.2); yy, xx = np.mgrid[0:128, 0:128] / 128.
        a = over(a, np.clip(np.array(c) * (1.5 - 1.1 * step(.25, .8, yy) + .25 * (xx < .5))[..., None], 0, 1), inn); A[y0 + i * 32:y0 + i * 32 + 32, 192:224] = down(a, SS); BAR[n] = (192, y0 + i * 32, 32, 32, 0, 0, 0, 0)
    y0 += 64; print('bars use', y0); return A
STEEL_D = (.34, .36, .41)

if __name__ == '__main__':
    pick = sys.argv[1:]
    P, Q, B0, B1, G = panel(), paperpanel(), button(0), button(1), glow(); save('panel', P); save('paper', Q); save('button', B0); save('button_on', B1); save('glow', np.dstack([G] * 3), 'I8'); A = bars(); save('bars', A)
    for n, v in BAR.items(): cell('bars', n, *v)
    cells('bars')
    c = np.ones((560, 1060, 3), 'f4') * .32; c[:, 530:] = (.45, .36, .28)
    def at(a, x, y, k=2): a = np.kron(a, np.ones((k, k, 1), 'f4')); h, w = a.shape[:2]; c[y:y + h, x:x + w] = c[y:y + h, x:x + w] * (1 - a[..., 3:]) + a[..., :3] * a[..., 3:]
    at(P, 8, 8); at(Q, 8, 280); at(B0, 270, 8, 1); at(B1, 270, 80, 1); at(np.dstack([np.ones((128, 128, 3)) * (1, .7, .3), G]), 330, 150, 1); at(A, 540, 20)
    png('ui_frames.png', c)
