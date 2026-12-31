"""What is inside of Sir Aldous, and what holds him (source/captive.cpp): python captive_parts.py [names]. In the axes of the game: x to his left, y up, z to the front,
where things lie in a man of 1.80 m. Writes assets/out/captive/*.mesh. SHOT=/tmp/x.png also takes a picture."""
import sys, os, math, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ll, bpy
import numpy as np
from mathutils import noise, Vector
S, C, pi = math.sin, math.cos, math.pi
V = lambda *a: np.array(a, float)
def n3(p, f): return noise.noise(Vector((p[0] * f + 7, p[1] * f - 3, p[2] * f + 11)))

class M:
    def __init__(s): s.v = []; s.f = []; s.c = []; s.m = []; s.uv = []
    def add(s, v, f, col, mat):
        b = len(s.v); s.v += [V(*p) for p in v]; s.f += [[i + b for i in q] for q in f]; s.c += [col] * len(f); s.m += [mat] * len(f); return s
    def ball(s, at, r, col, mat, n=10, k=7, fn=None, cut=None):
        """an egg; fn(unit direction) -> factor of the radius"""
        r = V(*r) if hasattr(r, '__len__') else V(r, r, r); v = []; f = []
        for i in range(k + 1):
            a = pi * i / k
            for j in range(n):
                t = 2 * pi * j / n; d = V(S(a) * S(t), C(a), S(a) * C(t)); v.append(V(*at) + d * r * (fn(d) if fn else 1))
        for i in range(k):
            for j in range(n):
                q = [i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n]
                f.append(q[1:] if i == 0 else q[:3] if i == k - 1 else q)
        return s.add(v, f, col, mat)
    def tube(s, pts, r, col, mat, n=6, flat=1, ends=True):
        """along points; r: number or one for each; flat: height against width"""
        pts = [V(*p) for p in pts]; r = r if hasattr(r, '__len__') else [r] * len(pts); v = []; f = []; up = None
        for i, p in enumerate(pts):
            d = pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]; d /= np.linalg.norm(d) + 1e-9
            if up is None: up = V(0, 1, 0) if abs(d[1]) < .8 else V(0, 0, 1)
            x = np.cross(d, up); x /= np.linalg.norm(x) + 1e-9; up = np.cross(x, d)
            for j in range(n): t = 2 * pi * (j + .5) / n; v.append(p + x * C(t) * r[i] + up * S(t) * r[i] * flat)
        for i in range(len(pts) - 1):
            for j in range(n): f.append([i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j])
        if ends: f.append(list(range(n))[::-1]); f.append([(len(pts) - 1) * n + j for j in range(n)])
        return s.add(v, f, col, mat)
    def box(s, a, b, col, mat):
        v = [(x, y, z) for x in (a[0], b[0]) for y in (a[1], b[1]) for z in (a[2], b[2])]
        return s.add(v, [[0, 1, 3, 2], [4, 6, 7, 5], [0, 4, 5, 1], [2, 3, 7, 6], [0, 2, 6, 4], [1, 5, 7, 3]], col, mat)
    def lathe(s, pr, at, col, mat, n=14):
        v = []; f = []
        for r, y in pr:
            for j in range(n): t = 2 * pi * j / n; v.append((at[0] + r * S(t), at[1] + y, at[2] + r * C(t)))
        for i in range(len(pr) - 1):
            for j in range(n): f.append([i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j])
        return s.add(v, f, col, mat)
OBJ = []; STEP = {}
def out(name, m, rough=.18, sharp=50, bevel=0, ao=.10, uv=6):
    me = bpy.data.meshes.new(name); me.from_pydata([(p[0], -p[2], p[1]) for p in m.v], [], m.f); o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    mats = sorted(set(m.m)); [me.materials.append(ll.material(k)) for k in mats]
    for p, k in zip(me.polygons, m.m): p.material_index = mats.index(k)
    bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.object.mode_set(mode='OBJECT')
    cols = [tuple(min(1, x * 1.38) for x in c) if k == W else c for c, k in zip(m.c, m.m)]; a = me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER'); l = me.uv_layers.new(name='UVMap')
    for p, c in zip(me.polygons, cols):
        for i in p.loop_indices:
            q = me.vertices[me.loops[i].vertex_index].co; g = (q.x, q.z, -q.y); k = 1 + rough * 2 * n3(g, 22) + rough * n3(g, 60); a.data[i].color_srgb = (*[min(1, max(0, x * k)) for x in c], 1)
            n = p.normal; ax = max(range(3), key=lambda t: abs(n[t])); u = [q[t] * uv for t in range(3) if t != ax]; l.data[i].uv = u
    if bevel:
        b = o.modifiers.new('b', 'BEVEL'); b.width = bevel; b.segments = 1; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(40)
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(sharp)); o.select_set(False)
    if ao: ll.bake_ao([o], .7, 24, ao)
    ll.mesh('captive/' + name, o); OBJ.append(o); return o
def step(f): STEP[f.__name__] = f; return f

BONE = (.80, .72, .55); OLD = (.62, .52, .38); RED = (.50, .10, .09); DARK = (.30, .05, .06); WOOD = (.44, .30, .20); ROPE = (.66, .54, .36); SKIN = (.60, .62, .52)
W, B = 'cap_wet', 'cap_bone'
RIBS = [(1.405, .118, .078, .098), (1.352, .142, .094, .108), (1.299, .152, .100, .112), (1.246, .150, .098, .106), (1.196, .140, .090, .094)]   # height at the back, half width, depth to the front, depth to the back
def ribpath(k, side, a0, a1, n):
    y, w, f, b = RIBS[k]; o = []
    for i in range(n):
        t = a0 + (a1 - a0) * i / (n - 1); z = C(t); o.append((side * max(w * S(t), .016), y - .055 * (1 - z) * .5 * -1 - .055 * (1 + z) * .75, (f if z > 0 else b * .75) * z))
    return o
@step
def ribs():
    for s, side in (('l', 1), ('r', -1)):
        for k in range(5): out('rib_%s%d' % (s, k), M().tube(ribpath(k, side, .20, 1.9, 9), [.0095, .0085, .008, .008, .008, .008, .0085, .009, .009], BONE, B, 5, 1.35), ao=.03)
    m = M(); m.tube([(0, 1.395, .070), (0, 1.36, .088), (0, 1.27, .100), (0, 1.20, .092), (0, 1.165, .080)], [.020, .023, .018, .017, .007], BONE, B, 6, .55); out('sternum', m, ao=.03)
@step
def spine():
    m = M(); y = .93; k = 0
    while y < 1.50:
        z = -.082 + .018 * S((y - .93) * 8); r = .025 - .006 * (y - .93); m.ball((0, y, z), (r, .0165, r * .9), BONE, B, 5, 3); m.tube([(-.036, y, z - .012), (.036, y, z - .012)], .0055, OLD, B, 3); m.tube([(0, y, z - .015), (0, y - .012, z - .038)], .006, OLD, B, 4); y += .036; k += 1
    for side in (1, -1):
        for q in range(5): m.tube(ribpath(q, side, 1.86, 3.0, 4), .0085, OLD, B, 4, 1.3)
    out('spine', m, ao=.05)
@step
def heart():
    m = M(); m.ball((0, -.004, 0), (.040, .052, .036), (.56, .09, .09), W, 12, 9, lambda d: 1 + .16 * d[1] * abs(d[0]) - .13 * max(0, -d[1]) ** 2 + .10 * max(0, d[0]) * max(0, d[1]))
    m.ball((-.020, .034, .006), (.022, .018, .020), (.46, .10, .12), W, 8, 5); m.tube([(.004, .030, 0), (.006, .062, .004), (.022, .078, 0), (.040, .072, -.006)], [.013, .013, .012, .011], (.66, .20, .16), W, 7); m.tube([(-.016, .035, -.004), (-.018, .076, -.008)], [.011, .010], (.26, .16, .32), W, 6)
    m.tube([(.010, .02, .033), (.014, 0, .037), (.010, -.024, .032)], .0032, (.66, .42, .22), W, 4); m.tube([(-.004, .02, .034), (-.014, .004, .034), (-.020, -.014, .028)], .003, (.26, .12, .28), W, 4); out('heart', m, .25, 70, ao=.03)
@step
def lungs():
    for s, side in (('l', 1), ('r', -1)):
        m = M(); m.ball((0, 0, 0), (.047, .100, .062), (.52, .28, .27), W, 12, 9, lambda d, side=side: (1 - .28 * max(0, d[1]) ** 2) * (1 - (.20 * max(0, -d[0] * side))) * (1 + .05 * S(9 * d[1])))
        m.tube([(-side * .030, .03, 0), (-side * .052, .052, -.004)], [.011, .010], (.62, .50, .42), W, 6); out('lung_' + s, m, .30, 70, ao=.04)
@step
def liver():
    m = M(); m.ball((0, 0, 0), (.088, .042, .046), (.34, .10, .07), W, 12, 8, lambda d: 1 - .45 * max(0, d[0]) ** 1.5 + .10 * max(0, -d[0]) - .22 * max(0, d[1]) * max(0, d[0])); m.ball((.012, -.036, .024), (.012, .018, .012), (.30, .34, .12), W, 6, 5); out('liver', m, .22, 70, ao=.04)
@step
def stomach():
    P = [(-.050, .020, 0), (-.030, .032, 0), (0, .030, .004), (.024, .012, .006), (.026, -.016, .006), (.004, -.034, .004), (-.024, -.036, 0), (-.046, -.028, -.002)]
    m = M().tube(P, [.010, .020, .033, .037, .034, .026, .017, .011], (.66, .40, .30), W, 9); m.tube([(-.004, .062, -.004), (-.002, .034, 0)], [.010, .014], (.58, .32, .26), W, 7); out('stomach', m, .22, 75, ao=.04)
@step
def guts():
    m = M(); rnd = random.Random(4); P = []; T = 0
    for row in range(5):                                       # to and fro, from top to bottom
        y = .044 - row * .022; a = (-1, 1) if row % 2 == 0 else (1, -1); w = .088 - .010 * abs(row - 2) ** 1.4
        for i in range(7): x = a[0] + (a[1] - a[0]) * i / 6; P.append((x * w, y + .006 * S(i * 2.2 + row) - .004 * x * a[1], .014 - .034 * abs(x) ** 2.2 + .009 * S(i * 1.9 + row * 2)))
    m.tube(P, [.0145 + .0016 * S(i * 2.5) for i in range(len(P))], (.66, .37, .30), W, 6); m.tube([(-.104, -.05, -.02), (-.112, 0, -.014), (-.100, .052, -.008), (0, .066, -.006), (.100, .054, -.008), (.112, 0, -.014), (.102, -.052, -.02)], [.017, .021, .020, .018, .020, .021, .016], (.50, .27, .24), W, 6); out('guts', m, .22, 80, ao=.03)
    m = M(); m.tube([(0, 0, 0), (0, .012, 0), (0, .030, 0), (0, .046, 0), (0, .058, 0)], [.011, .0165, .0155, .0165, .011], (.66, .37, .30), W, 6); out('link', m, .2, 80, ao=.03)
@step
def brain():
    m = M(); 
    for side in (1, -1): m.ball((side * .029, 0, 0), (.036, .044, .076), (.74, .56, .50), W, 12, 9, lambda d, side=side: 1 + .075 * S(11 * d[1] + 6 * S(5 * d[2]) + side) - (.16 if d[0] * side < -.55 else 0))
    m.ball((0, -.028, -.050), (.036, .022, .026), (.62, .42, .38), W, 9, 5); m.tube([(0, -.03, -.03), (0, -.075, -.036)], [.014, .010], (.70, .56, .46), W, 6); out('brain', m, .20, 75, ao=.025)
@step
def hands():
    """wrist at the origin, fingers up (+y), palm to the front. The fingers are pieces from joint to joint, each with its joint at the origin and along +y: source/captive_hand.cpp puts them together and cuts them"""
    white = (.94, .90, .88); red = (.86, .74, .70); H = 'skin.skin'
    for s, side in (('l', 1), ('r', -1)):
        m = M(); m.tube([(0, -.02, 0), (0, .02, 0), (0, .055, .002), (0, .083, .003), (0, .091, .003)], [.026, .030, .037, .0375, .030], white, H, 9, .46)
        m.ball((side * .024, .034, .010), (.014, .026, .011), white, H, 7, 5); m.ball((-side * .022, .036, .008), (.012, .028, .009), white, H, 7, 5)      # the balls of the thumb and of the little finger
        for i in range(4): x = side * (.026 - i * .0175); m.ball((x, .084, -.010), (.0085, .010, .0075), red, H, 6, 4); m.tube([(x * .5, .030, -.0145), (x, .080, -.0150)], .0030, white, H, 4)
        out('palm_' + s, m, .10, 62, ao=0)
    for name, l, r0, r1 in (('a', .042, .0100, .0092), ('b', .028, .0092, .0084)):
        m = M(); m.tube([(0, -.003, 0), (0, .002, 0), (0, l * .30, .0006), (0, l * .55, .0006), (0, l * .90, 0), (0, l + .002, 0)], [r0 * .80, r0 * 1.06, r0 * .94, r0 * .92, r1 * 1.05, r1 * .84], white, H, 8)
        for k in (-1, 0, 1): m.tube([(-r0 * .55, k * .0026 + .001, -r0 * .98), (r0 * .55, k * .0026 + .001, -r0 * .98)], .0009, red, H, 3)      # the folds over the knuckle
        out('seg_' + name, m, .10, 62, ao=0)
    m = M(); m.tube([(0, -.003, 0), (0, .002, 0), (0, .010, .0008), (0, .017, .0006), (0, .022, 0), (0, .0245, -.0004)], [.0068, .0086, .0084, .0080, .0060, .0026], white, H, 8)
    m.ball((0, .0150, -.0066), (.0052, .0072, .0022), (.98, .90, .84), H, 7, 4); out('seg_c', m, .08, 62, ao=0)
    m = M(); n = 10; v = [(0, 0, 0)]; W2 = 'cap_meat'      # what a cut shows, radius 1: a ring of skin, meat, bone in the middle. Towards +y is outside
    m.lathe([(1.0, -.10), (.96, .06), (.42, .10), (.34, .10)], (0, 0, 0), (.56, .12, .11), W2, n); m.lathe([(.36, .06), (.34, .34), (.16, .38), (.001, .30)], (0, 0, 0), BONE, B, 8); out('cut_end', m, .16, 60, ao=0)
@step
def tools():
    m = M(); m.tube([(0, -.075, 0), (0, .02, .004), (0, .04, .002)], [.0040, .0032, .005], (.72, .70, .62), 'steel', 5); m.ball((0, .060, 0), (.016, .025, .006), (.74, .72, .66), 'steel', 8, 5); out('spoon', m, .1, 60, ao=0)
    m = M().lathe([(.02, .004), (.060, .0), (.066, .012), (.120, .040), (.150, .078), (.156, .080), (.158, .074), (.128, .030), (.070, -.006), (0.001, -.006)][::-1], (0, 0, 0), (.62, .58, .48), 'steel', 16); m.lathe([(.001, .0062), (.062, .0062)], (0, 0, 0), (.62, .58, .48), 'steel', 16); out('bowl', m, .16, 40, ao=.12)
    m = M(); 
    for k in range(3): r = .046; m.tube([(r * C(t * pi / 5), (k - 1) * .015 + .004 * S(t * pi / 5), r * S(t * pi / 5)) for t in range(11)], .0085, ROPE, 'cap_rope', 5, ends=False)
    m.ball((0, 0, .055), (.016, .019, .014), ROPE, 'cap_rope', 6, 4); out('rope', m, .2, 60, ao=.03)
    m = M(); m.tube([(0, 0, .052), (0, 0, .040), (0, -.001, 0), (0, .001, -.040), (0, 0, -.058)], [.006, .0088, .0080, .0086, .0070], (.30, .19, .13), 'leather', 8, 1.25)      # the small knife, along -z like all weapons: a long narrow blade
    m.tube([(0, 0, -.056), (0, 0, -.066)], [.0088, .0080], (.72, .60, .34), 'steel', 8, 1.3); z = [-.064, -.110, -.160, -.205, -.240]; up = [.0070, .0078, .0074, .0050, -.0050]; lo = [-.0070, -.0096, -.0104, -.0092, -.0056]; v = []; f = []
    for i in range(5): v += [(-.0016, up[i], z[i]), (.0016, up[i], z[i]), (0, lo[i], z[i])]
    for i in range(4):
        for a in range(3): b = (a + 1) % 3; f.append([i * 3 + a, i * 3 + b, i * 3 + 3 + b, i * 3 + 3 + a])
    f += [[2, 1, 0], [12, 13, 14]]; m.add(v, f, (.80, .82, .86), 'steel'); out('knife', m, .05, 40, ao=0)
    m = M().box((-.5, -.012, -.003), (.5, .012, .003), (.40, .26, .16), 'leather'); out('strap', m, .1, 30, ao=0)
@step
def frame():
    m = M(); w = 'p_wood'
    for x in (-.80, .80): m.box((x - .045, 0, -.055), (x + .045, 2.08, .035), WOOD, w); m.box((x - .06, 0, -.50), (x + .06, .08, .48), WOOD, w); m.tube([(x, .62, -.03), (x, .06, -.42)], .034, WOOD, w, 4); m.tube([(x, .62, 0), (x, .06, .40)], .030, WOOD, w, 4)
    m.box((-.92, 1.92, -.060), (.92, 2.01, .040), WOOD, w); m.box((-.80, .10, -.045), (.80, .18, .025), WOOD, w); m.box((-.05, .02, -.245), (.05, 1.98, -.165), WOOD, w); m.box((-.86, .02, -.245), (.86, .10, -.165), WOOD, w); m.box((-.20, 1.94, -.20), (.20, 1.985, -.02), WOOD, w)
    for x in (-.80, .80):
        for y in (.14, 1.965): m.ball((x, y, .042), (.014, .014, .010), (.30, .28, .28), 'p_iron', 6, 4)
    out('frame', m, .22, 35, .006, ao=.25, uv=2.5)

only = sys.argv[1:]
ll.reset()
for k, f in STEP.items():
    if not only or k in only: f()
if os.environ.get('SHOT'): ll.preview(OBJ, os.environ['SHOT'], 1000, (80, 20))
