"""Modelling kit for weapons, shields, items and props (props_*.py). A P is a set of faces with material, colour and wear;
shapes are built from lofts, lathes, plates and boxes, bevelled (bevel faces get the worn, bright edge), painted per corner and
darkened by their own ambient occlusion. build() makes one Blender object of them, ship() writes it with ll.mesh and keeps it for the previews."""
import sys, os, math, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ll, bpy, bmesh
import numpy as np
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
from mathutils import noise as mnoise
SHOTS = '/tmp/shots/props'
os.makedirs(SHOTS, exist_ok=True)
sin, cos, pi = math.sin, math.cos, math.pi

# material: texture, metres per repeat, matcap strength for the preview, matcap
MATS = {
    'p_steel': ('t_metal', .25, .55, 'steel'), 'p_iron': ('t_metal', .22, .28, 'iron'), 'p_gold': ('t_metal', .25, .55, 'gold'),
    'p_wood': ('t_wood', .40, 0, None), 'p_plank': ('t_plank', .80, 0, None), 'p_leather': ('t_leather', .20, 0, None), 'p_wrap': ('t_wrap', .05, 0, None),
    'p_paint': ('t_paint', .50, 0, None), 'p_cloth': ('t_cloth', .30, 0, None), 'p_stone': ('t_stone', .80, 0, None), 'p_straw': ('t_straw', .40, 0, None),
    'p_soft': (None, 1, 0, None), 'p_wet': (None, 1, .25, 'wet'), 'p_glass': (None, 1, .5, 'wet'), 'p_ice': ('t_ice', .3, .45, 'wet'), 'p_glow': (None, 1, 0, None),
    'p_bone': ('t_stone', .30, 0, None),
    'p_plank:s': ('t_plank', .36, 0, None), 'p_plank:m': ('t_plank', .55, 0, None), 'p_stone:l': ('t_stone', 1.6, 0, None), 'p_cloth:l': ('t_cloth', .9, 0, None), 'p_straw:s': ('t_straw', .2, 0, None),   # the game sees the name before ':'
}
MAT = list(MATS); FNS = [None]
INK = (.10, .08, .09)

def mix(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))
def mul(a, k):
    return tuple(min(1, c * k) for c in a)
def smooth(a, b, x):
    x = min(1, max(0, (x - a) / (b - a))); return x * x * (3 - 2 * x)

class P:
    """a set of faces. After making it: .bevel(w), .move/.rot/.scale, .paint(fn), + joins"""
    def __init__(s):
        s.bm = bmesh.new(); s.lay()
    def lay(s):
        F = s.bm.faces.layers; L = s.bm.loops.layers
        s.m = F.int.get('m') or F.int.new('m'); s.fn = F.int.get('fn') or F.int.new('fn'); s.c = [F.float.get(k) or F.float.new(k) for k in ('r', 'g', 'b')]
        s.w = F.float.get('w') or F.float.new('w'); s.sm = F.float.get('sm') or F.float.new('sm'); s.un = F.int.get('un') or F.int.new('un'); s.uv = L.uv.get('UVMap') or L.uv.new('UVMap')
        F = s.bm.faces.layers  # making a layer can move the others
        s.m = F.int['m']; s.fn = F.int['fn']; s.c = [F.float[k] for k in ('r', 'g', 'b')]; s.w = F.float['w']; s.sm = F.float['sm']; s.un = F.int['un']; s.uv = s.bm.loops.layers.uv['UVMap']
    def add(s, verts, faces, mat, col, uvs=None, sharp=38, uvdone=False):
        vs = [s.bm.verts.new(v) for v in verts]
        for k, f in enumerate(faces):
            q = [];
            for i in f:
                if not q or vs[i] is not q[-1]: q.append(vs[i])
            if len(set(q)) < 3: continue
            fc = s.bm.faces.new(q); fc[s.m] = MAT.index(mat); fc[s.sm] = sharp; fc[s.un] = 1 if uvs else 0
            for i in range(3): fc[s.c[i]] = col[i]
            if uvs:
                for l, u in zip(fc.loops, uvs[k]): l[s.uv].uv = u
        s.bm.normal_update(); return s
    def out(s):
        """faces look outwards"""
        bmesh.ops.recalc_face_normals(s.bm, faces=s.bm.faces[:]); return s
    def weld(s, d=1e-5):
        bmesh.ops.remove_doubles(s.bm, verts=s.bm.verts[:], dist=d); return s
    def bevel(s, w, ang=40, seg=1, wear=1, pick=None):
        s.bm.normal_update()
        ed = [e for e in s.bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > math.radians(ang) and (not pick or pick(e))]
        r = bmesh.ops.bevel(s.bm, geom=ed, offset=w, segments=seg, profile=.6, affect='EDGES', clamp_overlap=True, offset_type='OFFSET')
        for f in r['faces']: f[s.w] = wear
        s.bm.normal_update(); return s
    def wear(s, k, pick=None):
        for f in s.bm.faces:
            if not pick or pick(f): f[s.w] = k
        return s
    def paint(s, fn, pick=None):
        """fn(p, n, c, w) -> colour; p in the coordinates it has when build() is called"""
        FNS.append(fn)
        for f in s.bm.faces:
            if not pick or pick(f): f[s.fn] = len(FNS) - 1
        return s
    def color(s, c, pick=None, mat=None):
        for f in s.bm.faces:
            if not pick or pick(f):
                for i in range(3): f[s.c[i]] = c[i]
                if mat: f[s.m] = MAT.index(mat)
        return s
    def tr(s, M):
        s.bm.transform(M)
        if M.determinant() < 0: bmesh.ops.reverse_faces(s.bm, faces=s.bm.faces[:])
        s.bm.normal_update(); return s
    def move(s, x, y, z): return s.tr(Matrix.Translation((x, y, z)))
    def rot(s, deg, axis='Z', about=(0, 0, 0)):
        T = Matrix.Translation(about); return s.tr(T @ Matrix.Rotation(math.radians(deg), 4, axis) @ T.inverted())
    def scale(s, x, y=None, z=None):
        y = x if y is None else y; z = x if z is None else z; return s.tr(Matrix.Diagonal((x, y, z, 1)))
    def box_uv(s, pick=None):
        for f in s.bm.faces: f[s.un] = 0
        return s
    def grain(s, g, c=(0, 0, 0)):
        """texture laid on from the sides as it stands now, long way along axis g; c shifts it, so that no two boards look the same"""
        o = (c[0] * 1.7 + c[1] * 2.9 + c[2] * 3.7, c[0] * 5.1 + c[1] * 3.3 + c[2] * 1.9)
        for f in s.bm.faces:
            n = f.normal; a = max(range(3), key=lambda i: abs(n[i])); f[s.un] = 1; v = g if a != g else (g + 1) % 3; u = 3 - a - v
            for l in f.loops: l[s.uv].uv = (l.vert.co[u] + o[0], l.vert.co[v] + o[1])
        return s
    def copy(s):
        r = P.__new__(P); r.bm = s.bm.copy(); r.lay(); return r
    def __add__(s, o):
        me = bpy.data.meshes.new('t'); o.bm.to_mesh(me); s.bm.from_mesh(me); bpy.data.meshes.remove(me); s.lay(); return s
    def warp(s, fn):
        """moves every corner: fn(Vector) -> 3 numbers"""
        for v in s.bm.verts: v.co = fn(v.co.copy())
        s.bm.normal_update(); return s
    def cut(s, p, n):
        """cuts edges in along a plane, keeps both sides: more corners for paint and bends"""
        bmesh.ops.bisect_plane(s.bm, geom=s.bm.verts[:] + s.bm.edges[:] + s.bm.faces[:], plane_co=p, plane_no=n); s.bm.normal_update(); return s
    def jitter(s, a, seed=0):
        for v in s.bm.verts: v.co += Vector(mnoise.noise_vector(v.co * 9.7 + Vector((seed * 3.1, 7, seed)))) * a
        s.bm.normal_update(); return s

def join(parts):
    r = P()
    for p in parts: r + p
    return r

def loft(rings, mat, col, cap=(True, True), closed=True, wrap=0, sharp=38, uoff=0, jc=None):
    """rings: lists of points (same number, or one point). wrap: that many repeats of the texture around instead of metres.
    jc(i, j): colour (or None) and wear of the face in row i, strip j"""
    V = []; R = []; F = []; U = []; K = []
    for r in rings:
        R.append(list(range(len(V), len(V) + len(r)))); V += [Vector(p) for p in r]
    n = max(len(r) for r in rings); v = 0; vl = [0]
    cen = [sum((Vector(p) for p in r), Vector()) / len(r) for r in rings]
    big = max(range(len(rings)), key=lambda i: len(rings[i]) * 1000 + sum((Vector(rings[i][j]) - Vector(rings[i][j - 1])).length for j in range(len(rings[i]))))
    arc = [0]
    for j in range(n): arc.append(arc[-1] + (Vector(rings[big][(j + 1) % n]) - Vector(rings[big][j])).length)
    if wrap: arc = [a / arc[-1] * wrap * MATS[mat][1] for a in arc]
    for i in range(1, len(rings)):
        a, b = rings[i - 1], rings[i]; d = max((Vector(a[j % len(a)]) - Vector(b[j % len(b)])).length for j in range(n)) if len(a) > 1 and len(b) > 1 else (Vector(a[0]) - Vector(b[0])).length
        vl.append(vl[-1] + d)
    for i in range(1, len(rings)):
        a, b = R[i - 1], R[i]
        for j in range(n if closed else n - 1):
            k = (j + 1) % n; u0, u1 = arc[j] + uoff, arc[j + 1] + uoff
            if len(a) == 1 and len(b) == 1: continue
            K.append((i - 1, j))
            if len(a) == 1: F.append((a[0], b[k], b[j])); U.append(((u0, vl[i - 1]), (u1, vl[i]), (u0, vl[i])))
            elif len(b) == 1: F.append((a[j], a[k], b[0])); U.append(((u0, vl[i - 1]), (u1, vl[i - 1]), (u0, vl[i])))
            else: F.append((a[j], a[k], b[k], b[j])); U.append(((u0, vl[i - 1]), (u1, vl[i - 1]), (u1, vl[i]), (u0, vl[i])))
    p = P().add(V, F, mat, col, U, sharp)
    caps = [k for k, on in ((0, cap[0]), (-1, cap[1])) if on and len(rings[k]) > 2]
    p.bm.verts.ensure_lookup_table()
    if jc:
        for f, (i, j) in zip(p.bm.faces, K):
            c, w = jc(i, j); f[p.w] = w
            for q in range(3): f[p.c[q]] = (c or col)[q]
    for k in caps:
        fc = p.bm.faces.new([p.bm.verts[i] for i in (R[k][::-1] if k == 0 else R[k])]); fc[p.m] = MAT.index(mat); fc[p.sm] = sharp; fc[p.un] = 0
        for i in range(3): fc[p.c[i]] = col[i]
    return p.out() if closed else p

def ring(n, r, z, sx=1, sy=1, ph=0, sq=0):
    """n points around z. sq: 0 round .. 1 nearly square"""
    out = []
    for i in range(n):
        a = (i + ph) * 2 * pi / n; c, s = cos(a), sin(a); k = 1 + sq * (1 / max(abs(c), abs(s)) - 1); out.append((c * r * k * sx, s * r * k * sy, z))
    return out

def lathe(prof, n, mat, col, sx=1, sy=1, ph=0, sq=0, wrap=0, sharp=38, cap=(True, True)):
    """prof: (radius, height) from bottom to top"""
    return loft([ring(n, r, z, sx, sy, ph, sq) if r > 1e-5 else [(0, 0, z)] for r, z in prof], mat, col, cap, True, wrap, sharp)

def tube(path, r, n, mat, col, up=(0, 0, 1), cap=(True, True), wrap=0, sharp=50, ph=0, sx=1, sy=1):
    """path: points; r: number or list, 0 = point"""
    path = [Vector(p) for p in path]; rs = r if isinstance(r, (list, tuple)) else [r] * len(path); rings = []; u = None
    for i, p in enumerate(path):
        t = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        if u is None:
            u = Vector(up).cross(t)
            if u.length < .05: u = Vector((1, 0, 0)).cross(t)
        u = (u - t * u.dot(t)).normalized(); w = t.cross(u)
        rings.append([p + u * (cos((k + ph) * 2 * pi / n) * rs[i] * sx) + w * (sin((k + ph) * 2 * pi / n) * rs[i] * sy) for k in range(n)] if rs[i] > 1e-5 else [p])
    return loft(rings, mat, col, cap, True, wrap, sharp)

def plate(poly, z0, z1, mat, col, sharp=38, top=None):
    """poly: points (x, y), any simple shape, thick from z0 to z1. top: another outline for the upper side"""
    n = len(poly); top = top or poly; V = [(x, y, z0) for x, y in poly] + [(x, y, z1) for x, y in top]
    F = [tuple(range(n))[::-1], tuple(range(n, 2 * n))] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
    return P().add(V, F, mat, col, None, sharp).out()

def inset(poly, d):
    """the outline moved inwards by d (counterclockwise or not)"""
    n = len(poly); A = sum(poly[i][0] * poly[(i + 1) % n][1] - poly[(i + 1) % n][0] * poly[i][1] for i in range(n)); g = 1 if A > 0 else -1; out = []
    for i in range(n):
        a, b, c = Vector(poly[i - 1]), Vector(poly[i]), Vector(poly[(i + 1) % n]); u = (b - a).normalized(); v = (c - b).normalized(); m = Vector((-u.y - v.y, u.x + v.x)) * g
        k = m.length; m = m / k if k > 1e-6 else Vector((-u.y, u.x)) * g; q = b + m * d / max(.35, k / 2); out.append((q.x, q.y))
    return out

def dplate(poly, t, ins, mat, col, edge=0, sharp=25, col2=None):
    """plate of thickness t (in z, around 0) whose rim is ground to an edge (thickness edge) over the width ins"""
    n = len(poly); q = inset(poly, ins); r = [[(x, y, -t / 2) for x, y in q], [(x, y, -edge / 2) for x, y in poly]] + ([[(x, y, edge / 2) for x, y in poly]] if edge else []) + [[(x, y, t / 2) for x, y in q]]
    return loft(r, mat, col, sharp=sharp, jc=lambda i, j: (col2, 1)).box_uv()

def box(c, s, mat, col, bev=0, taper=1, sharp=38, wear=1):
    """centre, sizes. taper: size of the top against the bottom"""
    x, y, z = [a / 2 for a in s]; t = taper if isinstance(taper, tuple) else (taper, taper)
    p = plate([(-x, -y), (x, -y), (x, y), (-x, y)], -z, z, mat, col, sharp, [(-x * t[0], -y * t[1]), (x * t[0], -y * t[1]), (x * t[0], y * t[1]), (-x * t[0], y * t[1])])
    if bev: p.bevel(bev, wear=wear)
    return p.grain(max(range(3), key=lambda i: s[i]), c).move(*c)

def ball(r, mat, col, n=8, m=5, sx=1, sy=1, sz=1, sharp=60):
    """m: rings between the poles"""
    return lathe([(r * sin(pi * i / (m + 1)), -r * cos(pi * i / (m + 1)) * sz) for i in range(m + 2)], n, mat, col, sx, sy, sharp=sharp)

def ico(r, mat, col, sub=1, sharp=60):
    p = P(); t = bmesh.new(); bmesh.ops.create_icosphere(t, subdivisions=sub, radius=r); t.verts.ensure_lookup_table()
    p.add([v.co for v in t.verts], [[v.index for v in f.verts] for f in t.faces], mat, col, None, sharp); t.free(); return p.out()

def between(p, a, b):
    """puts a shape made along +z from 0 to 1 (or any length) so that z looks from a to b"""
    a = Vector(a); b = Vector(b); return p.tr(Matrix.Translation(a) @ (b - a).to_track_quat('Z', 'Y').to_matrix().to_4x4())

def weapon(p):
    """weapons are made with x = thickness, y = edge, z = towards the tip; in Blender's axes the tip is +y and the edge z"""
    return p.tr(Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, 1, 0, 0), (0, 0, 0, 1))))

# ---------------------------------------------------------------------------------------------- painting
def nz(p, f, seed=0):
    return mnoise.noise(Vector(p) * f + Vector((seed * 13.7, seed * 5.1, seed * 9.3)))

_rays = None
def _hemi(n):
    global _rays
    if _rays is None or len(_rays) != n:
        g = pi * (3 - 5 ** .5); _rays = [(cos(i * g) * ((i + .5) / n) ** .5, sin(i * g) * ((i + .5) / n) ** .5, (1 - (i + .5) / n) ** .5) for i in range(n)]
    return _rays

def occlusion(bm, dist, ground=None, rays=40):
    """one value for each corner, 0 dark .. 1 open"""
    bvh = BVHTree.FromBMesh(bm); R = _hemi(rays); res = {}
    for f in bm.faces:
        n = f.normal; t = n.orthogonal().normalized(); b = n.cross(t); c = f.calc_center_median()
        for l in f.loops:
            p = l.vert.co; d = c - p; o = p + d * min(.12, .02 / max(d.length, 1e-6) + .04) + n * 4e-4; s = 0; inside = 0
            for x, y, z in R:
                v = t * x + b * y + n * z; h = bvh.ray_cast(o, v, dist)
                k = 0
                if h[0] is not None:
                    k = 1 - (h[3] / dist) ** 1.2 * .8
                    if h[1].dot(v) > 0: inside += 1
                if ground is not None and v.z < -1e-3:
                    g = (o.z - ground) / -v.z
                    if g < dist: k = max(k, 1 - (max(g, 0) / dist) ** 1.2 * .8)
                s += k
            res[l] = .45 if inside > rays * .45 else 1 - s / rays
    return res

def build(name, p, ao=.14, strength=.85, ground=None, var=.10, grad=None, rays=40, tone=(.86, .80, .92)):
    """one Blender object. ao: how far away things still darken; grad: (z0, z1, k) darker towards the ground; tone: colour of the dark"""
    bm = p.bm; p.out() if False else None; bm.normal_update()
    if any(len(f.verts) > 4 for f in bm.faces): bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
    bm.normal_update(); occ = occlusion(bm, ao, ground, rays)
    for l_, f in enumerate(bm.faces): f.smooth = True
    used = sorted({f[p.m] for f in bm.faces}); col = {}; uv = {}; nor = {}
    for f in bm.faces:
        m = MAT[f[p.m]]; base = tuple(f[c] for c in p.c); sc = MATS[m][1]; fn = FNS[f[p.fn]]; seed = 1
        n = f.normal; a = max(range(3), key=lambda i: abs(n[i]))
        for l in f.loops:
            q = l.vert.co; w = f[p.w]; c = base
            if w > 0: c = mix(c, mix(mul(c, 1.75), (1, .97, .92), .22), w * (.62 + .38 * smooth(-.35, .35, nz(q, 14, 2))))
            elif w < 0: c = mix(c, INK, -w)
            c = mul(c, 1 + var * nz(q, 7) * 1.6 + var * .5 * nz(q, 23, 1))
            if fn: c = fn(q, n, c, w)
            if grad: c = mul(c, grad[2] + (1 - grad[2]) * smooth(grad[0], grad[1], q.z))
            k = 1 - strength * (1 - occ[l]); c = tuple(c[i] * (k + (1 - k) * (tone[i] - .55) * .55) for i in range(3)) if m != 'p_glow' else c
            col[l] = tuple(max(0, min(1, x)) for x in c)
            if f[p.un]: u = l[p.uv].uv; uv[l] = (u[0] / sc, u[1] / sc)
            else: uv[l] = ((q[1], q[2]) if a == 0 else (q[0], q[2]) if a == 1 else (q[0], q[1])); uv[l] = (uv[l][0] / sc, uv[l][1] / sc)
    # normals: faces that meet at less than their angle are rounded together, large faces count more
    for v in bm.verts:
        done = set()
        for l in v.link_loops:
            if l in done: continue
            grp = [l]; done.add(l); i = 0
            while i < len(grp):
                g = grp[i]; i += 1
                for e in (g.edge, g.link_loop_prev.edge):
                    if len(e.link_faces) != 2: continue
                    lim = math.radians(max(x[p.sm] for x in e.link_faces))
                    if e.calc_face_angle(9) > lim: continue
                    for h in v.link_loops:
                        if h not in done and h.face in e.link_faces: grp.append(h); done.add(h)
            s = Vector()
            for g in grp: s += g.face.normal * (g.face.calc_area() * g.calc_angle() ** .5 + 1e-9)
            s = s.normalized() if s.length > 1e-9 else l.face.normal
            for g in grp: nor[g] = s
            by = {}
            for g in grp: by.setdefault((g.face[p.m], g.face[p.fn], round(g.face[p.w], 2), *(round(g.face[c], 2) for c in p.c)), []).append(g)
            for q in by.values():                                            # one colour where nothing changes: fewer corners to store
                c = tuple(sum(col[g][i] for g in q) / len(q) for i in range(3))
                for g in q: col[g] = c
    order = [(l, f) for f in bm.faces for l in f.loops]
    me = bpy.data.meshes.new(name); idx = {k: i for i, k in enumerate(used)}
    for f in bm.faces: f.material_index = idx[f[p.m]]
    C = [col[l] for l, f in order]; U = [uv[l] for l, f in order]; N = [nor[l] for l, f in order]
    bm.to_mesh(me); 
    for k in ('m', 'fn', 'r', 'g', 'b', 'w', 'sm', 'un'):
        if k in me.attributes: me.attributes.remove(me.attributes[k])
    a = me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER'); a.data.foreach_set('color_srgb', np.array([(*c, 1) for c in C], 'f4').reshape(-1))
    me.uv_layers[0].uv.foreach_set('vector', np.array([(u, 1 - v) for u, v in U], 'f4').reshape(-1)); me.normals_split_custom_set(N)
    for k in used: me.materials.append(shader(MAT[k]))
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); return o

SLOT = {}   # material index -> slot, set by slot()
def slot(mat, s):
    """name of a material coloured by a tint slot"""
    n = mat + '.' + s
    if n not in MATS: MATS[n] = MATS[mat]; MAT.append(n)
    return n
TINT = {'skin': (.86, .62, .48), 'cloth': (.62, .10, .11), 'trim': (.90, .78, .50), 'hair': (.30, .17, .09), 'metal': (.75, .77, .8)}

COUNT = {}; SHOWN = []
def ship(name, p, **k):
    """builds, writes and remembers it for sheet()"""
    o = build(name, p, **k); COUNT[name] = ll.mesh(name, o); SHOWN.append(o); return o

# ---------------------------------------------------------------------------------------------- preview like the game draws: light x colour x texture + matcap
PIC = {}
def _img(name):
    if name in PIC: return PIC[name]
    f = os.path.join(SHOTS, 'src', name + '.png')
    if not os.path.exists(f): return None
    PIC[name] = bpy.data.images.load(f); return PIC[name]

def shader(name):
    m = bpy.data.materials.get(name)
    if m: return m
    base = name.split('.')[0].split(':')[0]; tex, sc, mk, mc = MATS[name]; m = bpy.data.materials.new(name); m.use_nodes = True; T = m.node_tree; N = T.nodes; N.clear(); L = T.links
    out = N.new('ShaderNodeOutputMaterial'); vc = N.new('ShaderNodeVertexColor'); vc.layer_name = 'Col'; c = vc.outputs[0]
    def times(a, b):
        x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; L.new(a, x.inputs[6])
        if isinstance(b, tuple): x.inputs[7].default_value = (*[v ** 2.2 for v in b], 1)
        else: L.new(b, x.inputs[7])
        return x.outputs[2]
    if '.' in name: c = times(c, TINT[name.split('.')[1]])
    if tex and _img(tex):
        t = N.new('ShaderNodeTexImage'); t.image = _img(tex); c = times(c, t.outputs[0])
    if base == 'p_glow':
        e = N.new('ShaderNodeEmission'); L.new(c, e.inputs[0]); e.inputs[1].default_value = 1.6; L.new(e.outputs[0], out.inputs[0]); return m
    d = N.new('ShaderNodeBsdfDiffuse'); L.new(c, d.inputs[0]); s = d.outputs[0]
    if mc and _img('mc_' + mc):
        g = N.new('ShaderNodeNewGeometry'); v = N.new('ShaderNodeVectorTransform'); v.vector_type = 'NORMAL'; v.convert_from = 'WORLD'; v.convert_to = 'CAMERA'; L.new(g.outputs['Normal'], v.inputs[0])
        mp = N.new('ShaderNodeMapping'); mp.inputs['Location'].default_value = (.5, .5, 0); mp.inputs['Scale'].default_value = (.49, .49, 0); L.new(v.outputs[0], mp.inputs[0])
        t = N.new('ShaderNodeTexImage'); t.image = _img('mc_' + mc); t.extension = 'EXTEND'; L.new(mp.outputs[0], t.inputs[0])
        e = N.new('ShaderNodeEmission'); L.new(times(t.outputs[0], c) if base != 'p_wet' else t.outputs[0], e.inputs[0]); e.inputs[1].default_value = mk * 1.5; a = N.new('ShaderNodeAddShader'); L.new(s, a.inputs[0]); L.new(e.outputs[0], a.inputs[1]); s = a.outputs[0]
    L.new(s, out.inputs[0]); return m

def sheet(png, objs=None, cols=4, size=(1000, 750), angle=(68, 28), samples=12, rot=None, gap=1.12, cell=None):
    """all of them in one picture, each scaled to fill its cell"""
    objs = objs or SHOWN; s = bpy.context.scene; keep = []
    for o in s.objects: o.hide_render = o.type == 'MESH' and o not in objs
    from mathutils import Euler
    E = Euler((math.radians(angle[0]), 0, math.radians(angle[1]))).to_matrix(); rows = -(-len(objs) // cols)
    asp = size[0] / size[1] * rows / cols
    for i, o in enumerate(objs):
        keep.append((o, o.matrix_world.copy())); R = (Matrix.Rotation(math.radians(rot[1]), 4, rot[0]) if rot else Matrix.Identity(4))
        pts = [R @ Vector(v.co) for v in o.data.vertices]; q = [E.transposed() @ v for v in pts]
        lo = Vector([min(v[k] for v in q) for k in range(3)]); hi = Vector([max(v[k] for v in q) for k in range(3)]); w = max((hi.x - lo.x) / asp, hi.y - lo.y); k = 1 / (w * gap)
        c = E @ ((lo + hi) / 2); pos = E @ Vector(((i % cols - (cols - 1) / 2) * asp, ((rows - 1) / 2 - i // cols), 0))
        o.matrix_world = Matrix.Translation(pos) @ Matrix.Scale(k, 4) @ Matrix.Translation(-c) @ R
    cd = bpy.data.cameras.new('pv'); cam = bpy.data.objects.new('pv', cd); s.collection.objects.link(cam); cam.rotation_euler = Euler((math.radians(angle[0]), 0, math.radians(angle[1]))); cam.location = E @ Vector((0, 0, 30)); cd.type = 'ORTHO'; cd.ortho_scale = max(cols * asp, rows) if size[0] >= size[1] else rows; s.camera = cam
    li = []
    for e, col, en, an in (((52, 0, angle[1] - 48), (1, .90, .76), 3.1, .1), ((60, 0, angle[1] + 130), (.55, .7, 1), 1.0, .3)):
        ld = bpy.data.lights.new('pv', 'SUN'); ld.energy = en; ld.color = col; ld.angle = an; l = bpy.data.objects.new('pvl', ld); s.collection.objects.link(l); l.rotation_euler = [math.radians(a) for a in e]; li.append(l)
    w = s.world or bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; bg = w.node_tree.nodes.get('Background') or w.node_tree.nodes.new('ShaderNodeBackground'); bg.inputs[0].default_value = (.36, .40, .50, 1); bg.inputs[1].default_value = .75
    s.render.engine = 'CYCLES'; s.cycles.samples = samples; s.cycles.max_bounces = 1; s.cycles.use_denoising = True; s.render.threads_mode = 'FIXED'; s.render.threads = 2
    s.render.resolution_x, s.render.resolution_y = size; s.view_settings.view_transform = 'Standard'; s.render.film_transparent = False; s.render.filepath = png if png.startswith('/') else os.path.join(SHOTS, png); bpy.ops.render.render(write_still=True)
    for o in [cam] + li: bpy.data.objects.remove(o)
    for o, M in keep: o.matrix_world = M

def report(area):
    with open(os.path.join(SHOTS, 'src', 'count_%s.txt' % area), 'w') as f:
        for k, (v, t) in COUNT.items(): f.write('%s %d %d\n' % (k, v, t))

ll.reset()
