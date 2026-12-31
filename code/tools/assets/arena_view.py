"""Pictures of the exported arenas as the game shows them: vertex colours times texture (times light picture), no lights, fog from the description.
/tmp/bl/v/bin/python tools/assets/arena_view.py <name> [out folder] [cams...]     cams: views from the file by name, eye, third, top, or ex,ey,ez,ax,ay,az,fov"""
import sys, os, math
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, ll
from arena_kit import *

def desc(name):
    d = {}
    for l in open(os.path.join(ll.OUT, 'arena/%s.txt' % name)):
        w = l.split()
        if w and w[0][0] != '#': d.setdefault(w[0], []).append(w[1:])
    return d
def matinfo():
    m = {}
    for d in ('/home/user/wt/props/assets/out', ll.OUT):
        p = os.path.join(d, 'materials.txt')
        if os.path.exists(p):
            for l in open(p):
                w = l.split()
                if w and w[0][0] != '#': m[w[0]] = (w[1] if len(w) > 1 else '-', w[3:])
    return m
def nodes(m, tex, flags, fog, light=None, cull=True):
    m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); n = nt.nodes.new; k = nt.links.new; out = n('ShaderNodeOutputMaterial'); a = n('ShaderNodeVertexColor'); a.layer_name = 'Col'; c = a.outputs[0]; alpha = None
    def mul(x, y): v = n('ShaderNodeMix'); v.data_type = 'RGBA'; v.blend_type = 'MULTIPLY'; v.inputs[0].default_value = 1; k(x, v.inputs[6]); k(y, v.inputs[7]); return v.outputs[2]
    if tex != '-':
        p = ll.findtex(tex)
        if p: i = n('ShaderNodeTexImage'); i.image = tex_image(tex, p); u = n('ShaderNodeUVMap'); u.uv_map = 'UV'; k(u.outputs[0], i.inputs[0]); c = mul(c, i.outputs[0]); alpha = i.outputs[1]
    if light: i = n('ShaderNodeTexImage'); i.extension = 'EXTEND'; i.image = tex_image(light, ll.findtex(light)); u = n('ShaderNodeUVMap'); u.uv_map = 'UV2'; k(u.outputs[0], i.inputs[0]); c = mul(c, i.outputs[0])
    add = 'add' in flags
    if fog:
        cam = n('ShaderNodeCameraData'); mr = n('ShaderNodeMapRange'); mr.inputs[1].default_value = fog[0]; mr.inputs[2].default_value = fog[1]; k(cam.outputs[1], mr.inputs[0]); mx = n('ShaderNodeMix'); mx.data_type = 'RGBA'; k(mr.outputs[0], mx.inputs[0]); k(c, mx.inputs[6]); mx.inputs[7].default_value = (0, 0, 0, 1) if add else (*fog[2:5], 1); c = mx.outputs[2]
    e = n('ShaderNodeEmission'); k(c, e.inputs[0]); s = e.outputs[0]; tr = n('ShaderNodeBsdfTransparent')
    if add: x = n('ShaderNodeAddShader'); k(s, x.inputs[0]); k(tr.outputs[0], x.inputs[1]); s = x.outputs[0]
    if 'cutout' in flags or 'alpha' in flags: x = n('ShaderNodeMixShader'); (k(alpha, x.inputs[0]) if alpha else None); k(tr.outputs[0], x.inputs[1]); k(s, x.inputs[2]); s = x.outputs[0]
    if cull and 'twosided' not in flags: g = n('ShaderNodeNewGeometry'); x = n('ShaderNodeMixShader'); k(g.outputs['Backfacing'], x.inputs[0]); k(s, x.inputs[1]); k(tr.outputs[0], x.inputs[2]); s = x.outputs[0]
    k(s, out.inputs[0])
_im = {}
def tex_image(name, p):
    if name not in _im: _im[name] = picture(name, readtex(p)[2])
    return _im[name]
ll.findtex = findtex
def raw(name, P, C, M, mats, T, T2=None):
    o = blender(name, P, None, M, mats, None, T, None, T2); a = o.data.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER'); a.data.foreach_set('color', np.concatenate([C.reshape(-1, 3), np.ones((len(P) * 3, 1))], 1).astype('f4').ravel()); return o
def person(h=1.8, cloth=(.62, .22, .18), arm=False):
    """a stand in: triangles, normals, colours"""
    a = Arena('p'); c2 = np.array(cloth) * .6; sk = (.86, .66, .52); L = lambda pr, x=0, z=0, col=cloth: a.lathe(pr, 8, 'a_plain', col, x, 0, z)
    for g in (-1, 1): L([(.05, 0), (.075, .08), (.06, .4), (.085, .9)], g * .1, 0, c2); a.tube([[g * .2, 1.42, 0], [g * .27, 1.15, .02], [g * .24, .85, .1]] if not arm else [[g * .2, 1.42, 0], [g * .34, 1.6, .02], [g * .36, 1.95, .05]], [.06, .05, .045], 6, 'a_plain', sk)
    L([(.0, .82), (.17, .88), (.15, 1.05), (.2, 1.35), (.14, 1.47), (.0, 1.5)]); L([(0, 1.45), (.085, 1.52), (.10, 1.65), (.08, 1.77), (0, 1.81)], 0, .01, sk); P, N, C, *_ = a.data(); return P * h / 1.8, N, C
def main(name, out='/tmp/shots/arenas', cams=(), size=(960, 540), spp=6):
    d = desc(name); f3 = lambda k: np.array([float(x) for x in d[k][0]]); info = matinfo(); ll.reset(); sc = bpy.context.scene; fog = [float(x) for x in d['fog'][0]] if 'fog' in d else None
    def put(path, tag, fg, M=np.eye(3), O=np.zeros(3), lit=False, light=None):
        for i, (m, P, N, C, T, T2) in enumerate(readmesh(path)[0]):
            tex, fl = info.get(m.split('.')[0], ('-', [])); C = C[..., :3]
            if lit and 'emissive' not in fl: C = lightup(C, norm(N @ M.T))
            P = P @ M.T + O; key = tag + ':' + m + ('+' if T2 is not None else ''); mm = bpy.data.materials.get(key)
            T = T * [1, -1] + [0, 1]; T2 = T2 * [1, -1] + [0, 1] if T2 is not None else None
            if not mm: mm = bpy.data.materials.new(key); nodes(mm, tex, fl, fg, light if T2 is not None else None)
            raw(tag, P, C, np.zeros(len(P), int), [key], T, T2)
    sun = f3('sun'); ab, be = f3('above'), f3('below')
    def lightup(C, N): h = N[..., 1:2] * .5 + .5; return np.clip(C * (sun[3:] * np.maximum(0, N @ sun[:3])[..., None] + ab * h + be * (1 - h)), 0, 1)
    if 'sky' in d: put(os.path.join(ll.OUT, d['sky'][0][0] + '.mesh'), 'sky', None)
    lt = d['lightmap'][0][0] if 'lightmap' in d else None
    for m in d['mesh']: put(os.path.join(ll.OUT, m[0] + '.mesh'), 'still', fog, light=lt)
    miss = set()
    for p in d.get('prop', []):
        q = findmesh(p[0])
        if not q: miss.add(p[0]); continue
        put(q, 'prop', fog, ry(float(p[4])) * float(p[5]), np.array([float(x) for x in p[1:4]]), True)
    if miss: print('not there yet:', ' '.join(sorted(miss)))
    r = np.random.default_rng(3); g = bpy.data.materials.new('who'); nodes(g, '-', [], fog); PP, CC = [], []
    def who(x, y, z, yaw, h=1.8, col=(.62, .22, .18), arm=False, legs=True, k0=1): P, N, C = person(h, col, arm); m = ry(yaw); k = slice(None) if legs else P[..., 1].mean(1) > .6; PP.append(P[k] @ m.T + [x, y - (0 if legs else .45), z]); CC.append(lightup(C, N @ m.T)[k] * k0)
    cl = [(.60, .24, .20), (.38, .40, .28), (.72, .52, .25), (.31, .35, .48), (.50, .34, .26), (.72, .64, .50), (.44, .23, .36), (.28, .44, .44)]
    for c in d.get('crowd', []):
        v = [float(x) for x in c]; n = int(v[6])
        for i in range(n):
            t = (i + .5 + r.uniform(-.2, .2)) / n; p = np.array(v[:3]) * (1 - t) + np.array(v[3:6]) * t; who(*p, math.degrees(math.atan2(-p[0], -p[2])), 1.7 * r.uniform(.9, 1.08), cl[r.integers(8)], r.random() < .25, len(v) > 8, v[7] if len(v) > 7 else 1)
    spawns = d.get('spawn', []); pl = [s for s in spawns if s[0] == 'player']; en = [s for s in spawns if s[0] == 'enemy']
    for s in pl[:1]: who(float(s[1]), 0, float(s[2]), float(s[3]), 1.8, (.30, .36, .62))
    for s in en[:3]: who(float(s[1]), 0, float(s[2]), float(s[3]), 1.8, (.62, .22, .18))
    for t in d.get('torch', []):                      # flames
        x, y, z, s = [float(q) for q in t]; a = Arena('t'); a.lathe([(0, -.05), (.09, .06), (.05, .22), (0, .42)], 5, 'a_plain', (1, .72, .30), 0, 0, 0); P, N, C, *_ = a.data(); PP.append(P * s + [x, y, z]); CC.append(C)
    if PP and not os.environ.get('EMPTY'): P = np.concatenate(PP); raw('who', P, np.concatenate(CC), np.zeros(len(P), int), ['who'], P[..., :2])
    s = sc.render; s.engine = 'CYCLES'; sc.cycles.samples = spp; sc.cycles.max_bounces = 0; sc.cycles.transparent_max_bounces = 24; sc.cycles.use_denoising = False; sc.view_settings.view_transform = 'Raw'; s.image_settings.file_format = 'PNG'; s.threads_mode = 'FIXED'; s.threads = 3; s.dither_intensity = 0
    w = bpy.data.worlds.new('w'); sc.world = w; sc.display_settings.display_device = 'sRGB'
    from mathutils import Vector
    cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); sc.collection.objects.link(cam); sc.camera = cam; cd.clip_start = .05; cd.clip_end = 400; cd.sensor_fit = 'VERTICAL'
    px, pz, yaw = [float(q) for q in pl[0][1:4]]; f = pol(yaw, 1); rt = np.array([-f[2], 0, f[0]]); pp = np.array([px, 0, pz]); views = {v[0]: [float(q) for q in v[1:8]] for v in d.get('view', [])}
    back = pp - f * 1.7 + [0, 2.1, 0] + rt * .45
    views['third'] = [*back, *(pp + f * 3.2 + [0, 1.15, 0]), 50]; views['eye'] = [*(pp + f * .3 + [0, 1.65, 0]), *(pp + f * 6 + [0, 1.6, 0]), 60]; views['left'] = [*(pp + [0, 2.1, 0]), *(pp + rt * -4 + f * 1.5 + [0, 1.6, 0]), 60]; views['right'] = [*(pp + [0, 2.1, 0]), *(pp + rt * 4 + f * 1.5 + [0, 1.6, 0]), 60]; views['top'] = [0.01, 34, 14, 0, 0, 1, 45]; views['turn'] = [*(-pp * .3 + [0, 2.1, 0]), *(pp * 1.2 + [0, 1.7, 0]), 60]
    os.makedirs(out, exist_ok=True)
    for c in cams or ['third', 'eye']:
        v = views[c] if c in views else [float(q) for q in c.split(',')]; e, a = np.array(v[:3]), np.array(v[3:6]); B = lambda q: Vector((q[0], -q[2], q[1])); cam.location = B(e); cam.rotation_euler = (B(a) - B(e)).to_track_quat('-Z', 'Y').to_euler(); cd.angle_y = math.radians(v[6]); cd.lens_unit = 'FOV'
        for o in sc.objects: 
            if o.name.startswith('sky'): o.location = cam.location
        s.resolution_x, s.resolution_y = size; s.filepath = '%s/%s_%s.png' % (out, name, c if c in views else 'cam'); bpy.ops.render.render(write_still=True); print(s.filepath)
if __name__ == '__main__': main(sys.argv[1], *( [sys.argv[2]] if len(sys.argv) > 2 else []), cams=sys.argv[3:], size=tuple(int(x) for x in os.environ.get('SIZE', '960x540').split('x')))
