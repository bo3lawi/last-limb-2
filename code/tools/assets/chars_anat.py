"""The shapes of the medium man (shared by the bodies and by the armour that has to fit over them) and the common ways to paint cloth, skin, leather, steel."""
from chars_kit import *
J = dict(pelvis=(0, .95, 0), chest=(0, 1.06, 0), head=(0, 1.47, 0), uarm=(.215, 1.41, 0), farm=(.235, 1.13, 0), thigh=(.095, .94, 0), shin=(.1, .5, 0))

# ---- left side shapes (the right side is mirrored)
def torso(): return U(.04,
    loft([(1.0, 0, 0, .139, .097, .092), (1.08, 0, 0, .145, .102, .094), (1.17, 0, .002, .164, .118, .106), (1.27, 0, .004, .190, .132, .124), (1.345, 0, 0, .200, .126, .124), (1.41, 0, -.004, .172, .096, .106), (1.45, 0, -.008, .115, .070, .082)], 2.35, .03),
    pair(ell((.080, 1.290, .078), (.092, .060, .050), rx=-8), .03), pair(cap((.180, 1.412, -.008), (.03, 1.475, -.020), .046, .054), .03), pair(ell((.205, 1.392, -.001), (.072, .068, .074))), pair(ell((.10, 1.33, -.075), (.085, .10, .050)), .03))
def hips(): return U(.03, loft([(.84, 0, -.004, .130, .085, .100), (.90, 0, -.004, .156, .104, .116), (.97, 0, 0, .152, .106, .108), (1.09, 0, 0, .143, .101, .093)], 2.3, .03))
def uarm(): return U(.02, ell((.226, 1.398, 0), (.067, .070, .073)),
    loft([(1.12, .2355, 0, .036, .037, .037), (1.17, .2345, 0, .043, .046, .044), (1.25, .233, .002, .051, .058, .052), (1.33, .230, .002, .056, .062, .058), (1.41, .224, 0, .058, .064, .064)], 2.1, .02), cap((.236, 1.130, -.001), (.236, 1.134, -.001), .0395))
def farm(): return U(.016, cap((.2355, 1.132, 0), (.2355, 1.126, 0), .0465),
    loft([(.865, .24, .004, .029, .034, .032), (.91, .24, .002, .031, .036, .034), (.98, .240, .002, .040, .042, .042), (1.055, .240, .001, .050, .050, .048), (1.10, .238, 0, .047, .047, .044), (1.14, .236, 0, .038, .038, .038)], 2.15, .02), ell((.262, 1.065, .012), (.026, .058, .032), rz=-6))
def fist(s=1.12, c=(.24, .80, .008)):
    """closed round a grip that runs along z through c"""
    def q(x, y, z=0): return (c[0] + x * s, c[1] + y * s, c[2] + z * s)
    r = [U(.012, box(q(.020, .026, -.002), (.0165 * s, .046 * s, .043 * s), .014 * s, rz=5), cap(q(.004, .080, -.004), q(.012, .050, -.004), .034 * s, .036 * s))]
    for z, k in ((.032, 1.), (.0105, 1.04), (-.011, 1.0), (-.0315, .9)):
        r.append(chain([q(.020, -.012, z), q(.012 * k, -.032 * k, z), q(-.017 * k, -.030 * k, z), q(-.0285 * k, -.003, z), q(-.014, .016, z)], [.0135 * s * k] * 5, .004))
    r.append(chain([q(.016, .056, .030), q(-.012, .044, .047), q(-.030, .022, .040), q(-.030, .008, .022)], [.017 * s, .0155 * s, .0135 * s, .012 * s], .008))
    return U(.006, *r)
def thigh(): return U(.02, ell((.095, .935, -.002), (.088, .088, .094)),
    loft([(.485, .1, 0, .046, .049, .047), (.53, .1, .003, .055, .061, .054), (.62, .099, .005, .067, .077, .067), (.74, .098, .005, .080, .090, .084), (.85, .096, .001, .086, .093, .095), (.95, .095, 0, .080, .084, .086)], 2.15, .02), cap((.1, .502, .001), (.1, .498, .001), .0520))
def shin(): return U(.016, cap((.1, .501, .001), (.1, .496, .001), .0575),
    loft([(.05, .1, -.006, .038, .042, .040), (.13, .1, -.004, .040, .043, .045), (.24, .101, -.002, .049, .048, .058), (.35, .102, 0, .057, .051, .066), (.44, .101, .002, .053, .052, .056), (.51, .1, .002, .046, .048, .046)], 2.15, .02))
def foot(g=0.0):
    """a stout boot, sole at y = 0"""
    up = U(.03, loft([(0, .104, .046, .050, .112, .122), (.03, .104, .044, .051, .116, .124), (.058, .103, .032, .046, .100, .108), (.085, .102, .012, .040, .066, .078), (.12, .1, -.004, .040, .046, .048)], 2.5, .014), ell((.105, .038, .112), (.049, .037, .056)))
    return (up.grow(g) if g else up) & above(0)
MAN = dict(chest=torso, pelvis=hips, uarm=uarm, farm=farm, thigh=thigh, shin=shin)

# ---- paint
def folds(P, d, f, amp, warp=.6, nf=9., sharp=1.):
    """soft pleats along a direction, in metres of height"""
    a = (P @ V(*d)) * f + (noise(P, nf) - .5) * 2 * np.pi * warp; s = .5 + .5 * np.sin(a); return amp * (s ** sharp)
def cloth(P, t, v=.80, dirt=None, seed=0.):
    """light grey woven cloth; dirt: height below which the hem gets muddy"""
    c = v * (.93 + .12 * fbm(P + seed, 14, 3)) * (.985 + .03 * np.sign(np.sin(P[:, 1] * 1500)) * 0 + .05 * (noise(P * V(1, 6, 1) + seed, 90) - .5) + .05 * (noise(P * V(6, 1, 6) + seed, 90) - .5))
    r = np.stack([c, c, c], 1)
    if dirt is not None: k = step(dirt + .16, dirt - .03, P[:, 1] + .09 * (fbm(P, 22) - .5)); r = mix(r, r * V(.62, .54, .46), k * .85)
    return r
def flesh(P, t, v=.90, red=0.):
    c = v * (.96 + .07 * fbm(P, 16, 2)); r = np.stack([c * 1.02, c * .975, c * .95], 1); r = r * (1 - .16 * (t.cave if hasattr(t, 'cave') else 0)[:, None] * V(.4, 1, 1)); return r if np.isscalar(red) and red == 0 else r * (1 - np.asarray(red)[:, None] * V(.02, .20, .20))
BROWN = V(.44, .285, .185); DARKB = V(.27, .18, .13); TAN = V(.62, .44, .28)
def leather(P, t, col=BROWN, wear=.5):
    n = fbm(P, 24, 3); c = np.asarray(col) * (.80 + .36 * n)[:, None]; return mix(c, c * 1.35 + .05, np.clip(t.edge * wear + step(.62, .8, n) * .22, 0, 1))
def steel(P, t, v=.74, scratch=.5, rust=0., col=(1, 1.01, 1.04)):
    n = fbm(P * V(1, .35, 1), 30, 3); s = noise(P * V(9, 1, 9), 40); c = v * (.90 + .14 * n + .06 * (s - .5) * scratch); r = c[:, None] * V(*col); r = mix(r, V(.42, .25, .15) * (.6 + .6 * n[:, None]), step(.55, .75, fbm(P + 3, 26, 3)) * rust); return r * (1 - .25 * t.cave[:, None])
def dots(P, pts, r):
    """rivets: 1 at the points"""
    d = np.min([np.linalg.norm(P - V(*p), axis=1) for p in pts], axis=0); return 1 - step(r * .7, r, d)
def rivet(P, pts, r, h=.003): d = np.min([np.linalg.norm(P - V(*p), axis=1) for p in pts], axis=0); return h * np.sqrt(np.clip(1 - (d / r) ** 2, 0, 1))
def stitch(P, d, w=.0022, pitch=.011, along=None): return np.exp(-(d / w) ** 2) * (np.sin(along * 2 * np.pi / pitch) > -.2)
