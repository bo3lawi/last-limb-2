"""Looks at the finished files: reads assets/out/*.mesh back, hangs the parts on the joints as the game does and renders.
  chars_show.py pose <out.png> <who>[:pose] ...      whole figures side by side (WHO below)
  chars_show.py part <out.png> <mesh name> ...       single meshes, front and three quarter
Pictures are read from the finished .tex files. ALSO=<folder like assets/out>: where to find weapons and shields that are not in this branch.
options: -s pixels (height), -a degrees (turns the figures), -z zoom, -y height of the middle, -w width factor, -n samples"""
import sys, os, math, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, bpy, ll
from mathutils import Matrix, Vector, Euler
JO = dict(pelvis=(0, .95, 0), chest=(0, 1.06, 0), head=(0, 1.47, 0), uarm_l=(.215, 1.41, 0), uarm_r=(-.215, 1.41, 0), farm_l=(.235, 1.13, 0), farm_r=(-.235, 1.13, 0), thigh_l=(.095, .94, 0), thigh_r=(-.095, .94, 0), shin_l=(.1, .5, 0), shin_r=(-.1, .5, 0))
PA = dict(chest='pelvis', head='chest', uarm_l='chest', uarm_r='chest', farm_l='uarm_l', farm_r='uarm_r', thigh_l='pelvis', thigh_r='pelvis', shin_l='thigh_l', shin_r='thigh_r')
POSES = dict(ref={},
    ready=dict(chest=(4, -8, 0), head=(2, 4, 0), uarm_r=(-14, 0, -20), farm_r=(-92, 0, 14), uarm_l=(-10, 0, 16), farm_l=(-38, 0, 0), thigh_l=(-14, 10, 8), shin_l=(16, 0, 0), thigh_r=(8, -14, -9), shin_r=(12, 0, 0)),
    shield=dict(pelvis=(4, 14, 0), chest=(6, -4, 0), head=(-2, -10, 0), uarm_r=(-20, 0, -26), farm_r=(-96, 0, 10), uarm_l=(-34, -10, 14), farm_l=(-62, -48, 0), thigh_l=(-26, 0, 8), shin_l=(30, 0, 0), thigh_r=(14, -6, -9), shin_r=(18, 0, 0)),
    hunch=dict(pelvis=(6, 0, 0), chest=(14, 6, 0), head=(-14, -4, 0), uarm_r=(-24, 0, -26), farm_r=(-74, 0, 6), uarm_l=(-8, 0, 28), farm_l=(-52, 0, 0), thigh_l=(-26, 8, 11), shin_l=(28, 0, 0), thigh_r=(-6, -14, -13), shin_r=(20, 0, 0)),
    two=dict(pelvis=(2, 12, 0), chest=(6, 6, 0), head=(0, -14, 0), uarm_r=(-34, 0, 4), farm_r=(-84, 0, 26), uarm_l=(-46, 0, -10), farm_l=(-66, 0, -34), thigh_l=(-24, 6, 8), shin_l=(26, 0, 0), thigh_r=(14, -10, -10), shin_r=(16, 0, 0)),
    guard=dict(pelvis=(8, 22, 0), chest=(6, -12, 0), head=(-6, -8, 0), uarm_r=(-38, 0, -16), farm_r=(-80, 0, 12), uarm_l=(-48, 0, 24), farm_l=(-95, 0, -25), thigh_l=(-38, 0, 8), shin_l=(42, 0, 0), thigh_r=(16, 0, -10), shin_r=(26, 0, 0)),
    strike=dict(pelvis=(4, -20, 0), chest=(14, -18, 6), head=(-10, 20, 0), uarm_r=(-150, 0, -25), farm_r=(-60, 0, 0), uarm_l=(20, 0, 45), farm_l=(-50, 0, 0), thigh_l=(-55, 0, 6), shin_l=(60, 0, 0), thigh_r=(28, 0, -8), shin_r=(35, 0, 0)),
    idle=dict(chest=(3, 0, 0), uarm_l=(-6, 0, 9), uarm_r=(-6, 0, -9), farm_l=(-22, 0, 0), farm_r=(-22, 0, 0), thigh_l=(-7, 8, 6), thigh_r=(5, -8, -6), shin_l=(9, 0, 0), shin_r=(8, 0, 0), head=(4, -6, 0)))
def hexc(s): return tuple(int(s[i:i + 2], 16) / 255 for i in (0, 2, 4))
BONES = list(JO); SHIELD = -90
def who(body='man', head='0', hair=None, beard=None, helm=None, armor=(), skin='d9a582', cloth='8a3b2e', trim='4a4038', hairc='4a3020', metal='c8ccd6', eye=None, scale=1., weapon=None, off=None, shield=None, mood='calm'): return dict(locals())
WHO = {}
try: from chars_who import WHO as _w; WHO.update({k: who(**v) for k, v in _w.items()})
except ImportError: pass
ALSO = [ll.OUT] + [d for d in os.environ.get('ALSO', '').split(':') if d]
def find(name): return next((p for p in (os.path.join(d, name) for d in ALSO) if os.path.exists(p)), None)
def readtex(path):
    """the first level of a .tex as a picture 0..1 with alpha"""
    b = open(path, 'rb').read(); _, w, h, f, lv, wr, _ = struct.unpack('>4sHHBBBB', b[:12]); d = np.frombuffer(b, 'u1', offset=32)
    c5 = lambda v: np.stack([(v >> 11 & 31) / 31, (v >> 5 & 63) / 63, (v & 31) / 31, np.ones(v.shape)], -1)
    def tiles(a, bw, bh): W, H = -(-w // bw), -(-h // bh); return a[:W * H].reshape(H, W, bh, bw, -1).swapaxes(1, 2).reshape(H * bh, W * bw, -1)[:h, :w]
    if f == 14:
        n = max(w, 8) * max(h, 8) // 16; q = d[:n * 8].reshape(n, 8).astype(int); a, e = q[:, 0] << 8 | q[:, 1], q[:, 2] << 8 | q[:, 3]; A, E = c5(a), c5(e); m = (a > e)[:, None]; pal = np.stack([A, E, np.where(m, (2 * A + E) / 3, (A + E) / 2), np.where(m, (A + 2 * E) / 3, (A + E) / 2 * [1, 1, 1, 0])], 1)
        ix = np.stack([q[:, 4 + r] >> s_ & 3 for r in range(4) for s_ in (6, 4, 2, 0)], 1); px = pal[np.arange(n)[:, None], ix].reshape(-1, 4, 4, 4, 4); return tiles(px.reshape(-1, 2, 2, 4, 4, 4).swapaxes(2, 3).reshape(-1, 8, 8, 4), 8, 8)
    if f == 6: q = d[:w * h * 4].reshape(-1, 2, 16, 2) / 255.; return tiles(np.concatenate([q[:, 0, :, 1:], q[:, 1], q[:, 0, :, :1]], -1).reshape(-1, 4, 4, 4), 4, 4)
    if f in (4, 5): v = np.frombuffer(d[:w * h * 2].tobytes(), '>u2').astype(int); o = v >> 15; hi = np.stack([(v >> 10 & 31) / 31, (v >> 5 & 31) / 31, (v & 31) / 31, np.ones(v.shape)], -1); lo = np.stack([(v >> 8 & 15) / 15, (v >> 4 & 15) / 15, (v & 15) / 15, (v >> 12 & 7) / 7], -1); return tiles((c5(v) if f == 4 else np.where(o[:, None], hi, lo)).reshape(-1, 4, 4, 4), 4, 4)
    v = d[:w * h].reshape(-1, 4, 8, 1) / 255.; return tiles(np.concatenate([v] * 4, -1), 8, 4)
def teximage(name):
    p = find(name + '.tex')
    if not p: return None
    r = bpy.data.images.get(name)
    if not r: a = readtex(p).astype('f4'); r = bpy.data.images.new(name, a.shape[1], a.shape[0], alpha=True); r.colorspace_settings.name = 'sRGB'; r.pixels.foreach_set(a[::-1].reshape(-1)); r.update(); r.pack()
    return r
def readmesh(name):
    b = open(find(name + '.mesh'), 'rb').read(); _, nv, np_, ni, fl = struct.unpack('>4sHHII', b[:16]); o = 40; parts = []
    for i in range(np_): m, a, c = struct.unpack('>24sII', b[o:o + 32]); parts.append((m.rstrip(b'\0').decode(), a, c)); o += 32
    dt = np.dtype([('p', '>f4', 3), ('n', 'i1', 3), ('z', 'u1'), ('c', 'u1', 4), ('t', '>i2', 2)] + ([('t2', '>i2', 2)] if fl & 1 else [])); v = np.frombuffer(b, dt, nv, o); o += nv * dt.itemsize; return parts, v, np.frombuffer(b, '>u2', ni, o).astype(int)
MT = {}
def materials():
    for d in ALSO[::-1]:
        for l in open(os.path.join(d, 'materials.txt')):
            w = l.split('#')[0].split()
            if w: MT[w[0]] = (w[1], w[2] if len(w) > 2 else '-', w[3:])
def look(m, tint):
    key = m + ':' + ''.join('%02x' % int(c * 255) for c in tint); r = bpy.data.materials.get(key)
    if r: return r
    base = m.split('.')[0]; tx, mc, fl = MT.get(base, ('-', '-', [])); r = bpy.data.materials.new(key); r.use_nodes = True; N = r.node_tree.nodes; L = r.node_tree.links; b = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
    vc = N.new('ShaderNodeVertexColor'); vc.layer_name = 'Col'; c = vc.outputs['Color']
    def mul(a, col):
        x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; L.new(a, x.inputs[6])
        if isinstance(col, tuple): x.inputs[7].default_value = (*[t ** 2.2 for t in col], 1)
        else: L.new(col, x.inputs[7])
        return x.outputs[2]
    im = teximage(tx) if tx != '-' else None
    if im: t = N.new('ShaderNodeTexImage'); t.image = im; c = mul(c, t.outputs['Color'])
    if '.' in m: c = mul(c, tint)
    L.new(c, b.inputs['Base Color']); me = 1 if any(k in mc for k in ('steel', 'gold', 'bronze')) else 0
    b.inputs['Metallic'].default_value = .75 * me; b.inputs['Roughness'].default_value = .34 if me else .5 if 'eye' in mc or base == 'eye' else .62 if 'leather' in mc else .75
    if 'emissive' in fl: L.new(c, b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = 1.6
    if 'cutout' in fl and im: L.new(t.outputs['Alpha'], b.inputs['Alpha'])
    return r
def load(name, tints, M=None):
    parts, v, ix = readmesh(name); p = v['p'].astype('f4'); me = bpy.data.meshes.new(name); T = ix.reshape(-1, 3); me.from_pydata(np.stack([p[:, 0], -p[:, 2], p[:, 1]], 1).tolist(), [], T.tolist()); me.polygons.foreach_set('use_smooth', np.ones(len(T), bool))
    li = T.reshape(-1); u = me.uv_layers.new(name='uv'); t = v['t'][li].astype('f4') / 1024; t[:, 1] = 1 - t[:, 1]; u.uv.foreach_set('vector', t.reshape(-1)); a = me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER'); a.data.foreach_set('color_srgb', (v['c'][li].astype('f4') / 255).reshape(-1))
    mi = np.zeros(len(T), 'i4')
    for k, (m, f, c) in enumerate(parts): s = m.split('.')[-1] if '.' in m else ''; me.materials.append(look(m, tints.get(s, (1, 1, 1)))); mi[f // 3:(f + c) // 3] = k
    me.polygons.foreach_set('material_index', mi); n = v['n'][li].astype('f4') / 64; me.normals_split_custom_set(np.stack([n[:, 0], -n[:, 2], n[:, 1]], 1).tolist())
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    if M is not None: o.matrix_world = M
    o['tris'] = len(T); return o
C = Matrix(((1, 0, 0, 0), (0, 0, -1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))                # game -> Blender
def figure(w, pose, at=(0, 0, 0), turn=0):
    q = POSES[pose]; G = {}; obs = []; tint = {k: hexc(w[{'hair': 'hairc'}.get(k, k)]) for k in ('skin', 'cloth', 'trim', 'hair', 'metal')}; tint['eye'] = hexc(w['eye']) if w['eye'] else (1, 1, 1)
    for b in BONES:
        r = [math.radians(a) for a in q.get(b, (0, 0, 0))]; R = (Matrix.Rotation(r[1], 4, 'Y') @ Matrix.Rotation(r[2], 4, 'Z') @ Matrix.Rotation(r[0], 4, 'X')); j = Matrix.Translation(JO[b]); X = j @ R @ j.inverted(); G[b] = G[PA[b]] @ X if b in PA else X
    low = min((G[b] @ Vector((JO[b][0], 0, z))).y for b in ('shin_l', 'shin_r') for z in (-.05, .12)); base = Matrix.Translation(at) @ Matrix.Rotation(math.radians(turn), 4, 'Y') @ Matrix.Scale(w['scale'], 4) @ Matrix.Translation((0, -low, 0)); n = 0
    def put(name, b, X=None):
        nonlocal n
        if find(name + '.mesh'): big = Matrix.Translation((0, 1.47, -.01)) @ Matrix.Scale(1.13, 4) @ Matrix.Translation((0, -1.47, .01)) if w['head'] == 'brute' and name.split('/')[0] in ('helm', 'hair', 'beard') else X or Matrix(); o = load(name, tint, C @ base @ G[b] @ big @ C.inverted()); obs.append(o); n += o['tris']
    for b in BONES:
        if b != 'head': put('body/%s/%s' % (w['body'], b), b)
        for s in w['armor']:
            s, _, only = s.partition('/')
            if not only or b.split('_')[0] in only.split('+') or b in only.split('+'): put('armor/%s/%s' % (s, b), b)
    put('head/' + w['head'], 'head')
    if w['head'] not in ('skull', 'ghoul'): put('brow/%s_%s' % (w['head'], w.get('mood', 'calm')), 'head')
    for k in ('hair', 'beard', 'helm'):
        if w[k] is not None: put('%s/%s' % (k, w[k]), 'head')
    grip = lambda s: Matrix.Translation((s * .24, .80, .01)) @ Matrix.Rotation(math.pi, 4, 'Y')            # blades run along -z, out of the fist on the side of the thumb
    if w['weapon']: put('weapon/' + w['weapon'], 'farm_r', grip(-1))
    if w['off']: put('weapon/' + w['off'], 'farm_l', grip(1))
    if w['shield']: put('shield/' + w['shield'], 'farm_l', Matrix.Translation((.315, .93, .01)) @ Matrix.Rotation(math.radians(SHIELD), 4, 'Y'))
    print('figure of %d triangles' % n); return obs
def render(obs, png, h=640, wide=1., zoom=1., mid=None, samples=20, down=80, floor=True):
    s = bpy.context.scene; pts = [o.matrix_world @ Vector(c) for o in obs for c in o.bound_box]; lo = Vector(map(min, zip(*pts))); hi = Vector(map(max, zip(*pts))); c = (lo + hi) / 2
    if mid is not None: c.z = mid
    cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); s.collection.objects.link(cam); cam.rotation_euler = Euler((math.radians(down), 0, 0)); cd.lens = 70; cd.sensor_fit = 'VERTICAL'; cd.sensor_height = 24; asp = wide
    need = max((hi.z - lo.z) * 1.08, (hi.x - lo.x) * 1.04 / asp) / zoom; cam.location = c + cam.rotation_euler.to_matrix() @ Vector((0, 0, need * 70 / 24 + (hi.y - lo.y) * .5)); s.camera = cam
    for e, rot, col, ang in ((3.6, (48, 0, 38), (1, .87, .70), .06), (1.1, (62, 0, -140), (.62, .75, 1), .3)):
        ld = bpy.data.lights.new('l', 'SUN'); ld.energy = e; ld.angle = ang; ld.color = col; l = bpy.data.objects.new('l', ld); s.collection.objects.link(l); l.rotation_euler = [math.radians(a) for a in rot]
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; bg = next((n for n in w.node_tree.nodes if n.type == 'BACKGROUND'), None); bg.inputs[0].default_value = (.36, .38, .44, 1); bg.inputs[1].default_value = .75
    if floor:
        me = bpy.data.meshes.new('f'); me.from_pydata([(-30, -30, 0), (30, -30, 0), (30, 30, 0), (-30, 30, 0)], [], [(0, 1, 2, 3)]); m = bpy.data.materials.new('floor'); m.use_nodes = True; next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'].default_value = (.32, .27, .21, 1); me.materials.append(m); s.collection.objects.link(bpy.data.objects.new('f', me))
    s.render.engine = 'CYCLES'; s.cycles.samples = samples; s.cycles.use_denoising = True; s.cycles.max_bounces = 3; s.render.resolution_y = h; s.render.resolution_x = int(h * asp); s.view_settings.view_transform = 'Standard'; s.render.filepath = os.path.abspath(png); os.makedirs(os.path.dirname(os.path.abspath(png)), exist_ok=True); bpy.ops.render.render(write_still=True)
if __name__ == '__main__':
    a = sys.argv[1:]; opt = {}
    while any(x.startswith('-') and len(x) == 2 for x in a): i = next(i for i, x in enumerate(a) if x.startswith('-') and len(x) == 2); opt[a[i][1]] = float(a[i + 1]); del a[i:i + 2]
    mode, png, names = a[0], a[1], a[2:]; ll.reset(); materials(); obs = []; h = int(opt.get('s', 640)); turn = opt.get('a', 0)
    if mode == 'pose':
        for i, n in enumerate(names): n, _, p = n.partition(':'); obs += figure(WHO.get(n) or who(), p or 'idle', (i * 1.0 * opt.get('g', 1), 0, 0), turn)
        render(obs, png, h, opt.get('w', max(.55, .46 * len(names))), opt.get('z', 1), opt.get('y'), int(opt.get('n', 20)), opt.get('d', 82))
    else:
        t = dict(skin=hexc('d9a582'), cloth=hexc('8a3b2e'), trim=hexc('c8a860'), hair=hexc('6a4426'), metal=hexc('c8ccd6')); x = 0; angs = [float(v) for v in str(os.environ.get('ANG', '0,40')).split(',')]
        for n in names:
            for ang in angs:
                gr = [load(k, t) for k in n.split('+')]; pp = np.array([o.matrix_world @ Vector(c) for o in gr for c in o.bound_box]); m = (pp.min(0) + pp.max(0)) / 2; r = np.hypot(*(pp.max(0) - pp.min(0))[:2]) / 2; X = Matrix.Translation((x + r, 0, -m[2])) @ Matrix.Rotation(math.radians(ang), 4, 'Z') @ Matrix.Translation((-m[0], -m[1], 0)); x += 2 * r * 1.03
                for o in gr: o.matrix_world = X
                obs += gr
        bpy.context.view_layer.update(); render(obs, png, h, opt.get('w', 1.6), opt.get('z', 1), None, int(opt.get('n', 20)), opt.get('d', 85), False)
