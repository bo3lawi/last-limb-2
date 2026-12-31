"""head/skull, head/brute, head/ghoul"""
from chars_head import *
def skull():
    S = Set('headskull', (128, 128)); p = S.part('head/skull')
    f = U(.016, ell((0, 1.712, -.012), (.080, .084, .097)), ell((0, 1.655, .030), (.058, .050, .058)), pair(cap((.045, 1.690, .070), (.070, 1.655, .030), .010, .010)), pair(ell((.046, 1.640, .062), (.022, .013, .022), rz=15)), ell((0, 1.612, .058), (.036, .022, .034)))
    f = U(.008, f, pair(chain([(.008, 1.697, .088), (.034, 1.700, .083), (.060, 1.690, .062)], [.0085, .010, .008], .01), .006), pair(chain([(.066, 1.648, .045), (.076, 1.648, .005), (.074, 1.655, -.02)], [.007, .0055, .006], .006)))
    f = U(.012, f, ell((0, 1.655, .052), (.050, .040, .040))); f = D(.007, f, pair(ell((.066, 1.625, .030), (.016, .022, .030))))
    teeth = U(.010, loft([(1.545, 0, .050, .030, .038, .04), (1.606, 0, .056, .036, .038, .04)], 2.6, .006), f)
    jaw = U(.012, pair(chain([(.069, 1.650, -.006), (.062, 1.572, .012), (.030, 1.538, .066), (0, 1.533, .078)], [.009, .0125, .0125, .0125], .01), .01), loft([(1.532, 0, .054, .024, .034, .03), (1.568, 0, .054, .0255, .034, .03)], 2.6, .006))
    neck = U(.008, *[ell((0, y, -.022 - (y - 1.47) * .06), (.030, .0145, .032)) for y in (1.440, 1.470, 1.50, 1.53, 1.56, 1.59, 1.62)], cap((0, 1.43, -.02), (0, 1.62, -.03), .020))
    def paint(P, N, t):
        c = bonepaint(P, t); y = P[:, 1]
        cr = line(np.abs(P[:, 0] - .030 - .010 * np.sin(y * 160) - (y - 1.75) * .3), .0018) * step(1.715, 1.73, y) * (P[:, 2] > .0); return mix(c, V(.25, .18, .12), cr)
    d = lambda P: .15 + 1.6 * step(.02, .06, P[:, 2]) * step(1.75, 1.71, P[:, 1])
    p.shell(teeth, 'headskull', 300, ('face', .25, .02, 1.56, .45), paint, h=.0040, dense=d, sym=True, sharp=50); p.shell(jaw, 'headskull', 110, ('face', .25, .02, 1.5, .45), paint, h=.0042, sym=True); p.shell(neck, 'headskull', 64, ('cyl', (0, 0, -.022), (0, 1, -.022)), paint, h=.0045, res=.45, sym=True)
    S.finish()
def bonepaint(P, t, v=V(.90, .84, .70)):
    n = fbm(P, 22, 3); c = v * (.74 + .34 * n)[:, None]; c = mix(c, V(.50, .36, .22), step(.60, .36, n) * .30); c = mix(c, V(.34, .22, .13), np.clip(1.25 - t.ao * 1.25, 0, 1) * .8); return c * (1 + .25 * t.edge - .30 * t.cave)[:, None]
def brute():
    q = par(jaw=1.34, chin=.010, long=.002, cheek=.6, bone=1.3, brow=2.1, nose=1.15, nw=1.6, bridge=-.004, eye=.84, open=.62, neck=1.55, mouth=1.35, lips=.9, ear=1.0, frown=1.0, ex=.0325, bend=-.006); H, a = shape(q); at = V(0, 1.47, -.01); k = 1.13; H0 = H
    tusk = pair(U(.004, cap((.017, a.mx - .006, a.mz + .004), (.0195, a.mx + .013, a.mz + .009), .0055, .0025)), 0); W = lambda P: (P - at) / k + at
    S = Set('headbrute', (128, 128)); p = S.part('head/brute'); scars = [((-.055, 1.735, .062), (-.020, 1.660, .095)), ((.030, 1.640, .085), (.062, 1.585, .045)), ((.010, 1.775, .055), (.050, 1.765, .030))]
    def rel(P):
        P = W(P); r = np.zeros(len(P)); x = np.abs(P[:, 0]); Q = np.stack([x, P[:, 1], P[:, 2]], 1); r -= .003 * line(seg(Q, (.006, 1.690, .10), (.0095, 1.712, .097)), .0024) + .0025 * line(P[:, 1] - 1.728 - .003 * np.cos(x * 50), .0024) * (x < .045) * (P[:, 2] > 0)
        for s in scars: r = r + .003 * line(seg(P, *s), .0028)
        return r
    def paint(P0, N, t):
        P = W(P0); x = np.abs(P[:, 0]); y = P[:, 1]; z = P[:, 2]; Q = np.stack([x, y, z], 1); red = .6 * line(np.linalg.norm(Q - V(.055, 1.625, .070), axis=1), .024) + .5 * (x > .086) * (y < 1.69); c = flesh(P, t, .90, np.clip(red, 0, 1)); so = np.linalg.norm((Q - V(a.ex, a.ey + .001, .092)) * V(1 / 1.55, 1, .4), axis=1); pass
        lp = 0 * y; m = step(1.632, 1.606, y - x * .25) * step(1.50, 1.55, y) * step(-.03, .01, z) * (1 - lp); c = c * (1 - .34 * (m * (.7 + .6 * noise(P, 420)))[:, None] * V(.72, .6, .5))
        for s in scars:
            d = seg(P, *s); c = mix(c, V(1., .62, .58), line(d, .0045) * .85); v = V(*s[1]) - V(*s[0]); u = (P - V(*s[0])) @ (v / np.linalg.norm(v)); c = mix(c, V(.30, .12, .10), line(((u / .012) % 1 - .5) * .012, .0016) * step(.0075, .006, d) * .8)
        return c
    p.shell(H.size(k, at), 'headbrute.skin', 400, ('face', .30, .012, 1.50, .42), paint, rel, h=.0050, dense=lambda P: .12 + 2 * step(.03, .075, P[:, 2]) * step(1.53, 1.56, P[:, 1]) * step(1.78, 1.73, P[:, 1]), sharp=55, light=.9, ao=.85)
    S.finish(); moods('brute', q, a, H=H, at=at, k=k)
def ghoul():
    q = par(jaw=.90, long=.014, chin=.002, cheek=-1.4, bone=1.55, hollow=1.25, brow=1.5, nose=.62, nw=.9, bridge=-.008, eye=1.05, open=.95, neck=.80, mouth=1.2, lips=.2, ear=1.1, frown=.9); H, a = shape(q); S = Set('headghoul', (128, 128)); p = S.part('head/ghoul'); mo = a.mx - .004
    H = U(.006, H, pair(cap((.084, 1.665, -.010), (.112, 1.725, -.040), .011, .0025)))
    def rel(P): x = np.abs(P[:, 0]); Q = np.stack([x, P[:, 1], P[:, 2]], 1); n = noise(P, 34); return -.004 * line(seg(Q, (.018, 1.622, .10), (.036, 1.560, .070)), .003) + .0022 * line(n - .5, .03) * (P[:, 1] > 1.70) - .003 * line(P[:, 1] - 1.722, .002) * (x < .04) * (P[:, 2] > 0)
    def paint(P, N, t):
        x = np.abs(P[:, 0]); y = P[:, 1]; Q = np.stack([x, y, P[:, 2]], 1); c = flesh(P, t, .90) * V(.93, 1.0, .93); so = np.linalg.norm((Q - V(a.ex, a.ey + .001, .092)) * V(1 / 1.5, 1, .4), axis=1); v = line(noise(P, 34) - .5, .035) * step(.5, .7, noise(P + 7, 9)); c = mix(c, V(.46, .44, .56), v * .45); c = mix(c, V(.55, .45, .40), step(.62, .75, fbm(P, 28)) * .5)
        return c
    p.shell(H, 'headghoul.skin', 420, ('face', .28, .012, 1.50, .42), paint, rel, h=.0042, dense=lambda P: .13 + 2 * step(.03, .075, P[:, 2]) * step(1.52, 1.55, P[:, 1]) * step(1.735, 1.70, P[:, 1]), sharp=55, light=.9, ao=.9); S.finish()
if __name__ == '__main__':
    ll.reset(); w = sys.argv[1:] or ['skull', 'brute', 'ghoul']
    for x in w: globals()[x]()
