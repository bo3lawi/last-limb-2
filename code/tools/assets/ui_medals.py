"""ui/medals: the medals of the challenges, 96 x 96 each, side by side in 512 x 128: none bronze silver gold crown."""
from ui_lib import *
SS = 5; W = 96
SWORD = "0,-27 3.4,-21 3.0,9 9.5,9 9.5,13 2.4,13 2.4,22 4,24.5 0,28 -4,24.5 -2.4,22 -2.4,13 -9.5,13 -9.5,9 -3.0,9 -3.4,-21"
CROWN = "-25,17 -28,-13 -15,-1 -9,-20 0,-5 9,-20 15,-1 28,-13 25,17"
def medal(i):
    """0 an empty place, 1 bronze, 2 silver, 3 gold, 4 the crown"""
    a = empty(W * SS, W * SS); y, x = np.mgrid[0:W * SS, 0:W * SS].astype('f4') / SS; c = W / 2
    if i == 0:
        m = Ink(W, W, SS).dot(c, c, 36).m(); r = Ink(W, W, SS).ring(c, c, 36, 5).m(); a = over(a, (.12, .08, .08), m * .42); return down(over(a, (.20, .13, .11), r * .62), SS)
    base = [None, (.72, .38, .20), (.72, .75, .80), (.95, .68, .20), (.95, .68, .20)][i]; k = Ink(W, W, SS)
    if i == 4: # a sun behind the disc
        for q in range(16): t = q * pi / 8; k.fill([(c + 46 * cos(t), c + 46 * sin(t)), (c + 36 * cos(t + .17), c + 36 * sin(t + .17)), (c + 30 * cos(t), c + 30 * sin(t)), (c + 36 * cos(t - .17), c + 36 * sin(t - .17))])
        k.dot(c, c, 38)
    else: k.dot(c, c, 40 if i < 3 else 41)
    m = k.m(); inn = Ink(W, W, SS).dot(c, c, 31).m(); s = Ink(W, W, SS)
    if i == 1: s.at(c, c, .95, 45).fill(SWORD)
    if i == 2: s.at(c, c, .92, 45).fill(SWORD); s.at(c, c, .92, -45).fill(SWORD)
    if i == 3: s.at(c, c).fill([(28 * (1 if q % 2 == 0 else .46) * sin(q * pi / 5), -28 * (1 if q % 2 == 0 else .46) * cos(q * pi / 5)) for q in range(10)])
    if i == 4: s.at(c, c + 1, .92).fill(CROWN); s.cut([(-24, 9.5), (24, 9.5), (24, 11.5), (-24, 11.5)]); [s.dot(u, v, 3.6) for u, v in ((-28, -15), (-9, -22), (9, -22), (28, -15))]
    f = np.ones((W * SS, W * SS, 1), 'f4') * np.array(base, 'f4'); red = (.62, .06, .06) if i == 4 else tuple(b * .52 for b in base); f = lerp(f, np.array(red), inn * (1 - s.m()))
    h = bevel(m, 4, SS) - bevel(inn, 2.4, SS) * 1.0 + bevel(s.m(), 4.5, SS, 'flat') * 1.5
    a = over(a, (.06, .03, .03), np.clip(shadow(m, 0, 2 * SS, 3 * SS) * 1.1, 0, 1) * .8); a = over(a, (.10, .05, .04), step(.02, .5, blur(m, 1.0 * SS)))
    return down(over(a, forge(h, f, SS, 20 + i, hammer=.25, gloss=1.0, wear=.9, dirt=.55), m), SS)
if __name__ == '__main__':
    A = np.zeros((128, 512, 4), 'f4')
    for i, n in enumerate(('none', 'bronze', 'silver', 'gold', 'crown')): A[:96, i * 102:i * 102 + 96] = medal(i); cell('medals', n, i * 102, 0, 96, 96)
    cells('medals'); save('medals', A, 'RGB5A3'); png('ui_medals.png', view(A, (.70, .62, .46), 1))
