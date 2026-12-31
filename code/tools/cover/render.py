"""Lights the posed models from scene.cpp and renders them. python render.py scene.txt title.png out.png [width] [samples]"""
import bpy, sys, math, random
from mathutils import Vector as V
src, title, out = sys.argv[1:4]; W = int(sys.argv[4]) if len(sys.argv) > 4 else 400; N = int(sys.argv[5]) if len(sys.argv) > 5 else 24
random.seed(4)
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene
g = lambda x, y, z: V((x, -z, y))                       # the game's y is up
lin = lambda c: (c / 255) ** 2.2
TURN = math.radians(-52); far = lambda v: V((v.x * math.cos(TURN) - v.y * math.sin(TURN), v.x * math.sin(TURN) + v.y * math.cos(TURN), v.z))   # turns the arena so that the crowd is behind him
P = {}; torches = []; stump = sdir = None
for l in open(src):
    t = l.split(); f = list(map(float, t[1:]))
    if t[0] == 'torch': torches.append(far(g(*f)))
    elif t[0] == 'stump': stump, sdir = g(*f[:3]), g(*f[3:]).normalized()
    elif t[0] == 'grip': pass
    else:
        u = far if t[0] in ('still', 'crowd', 'flag') else (lambda v: v)
        if t[0] == 'still' and math.hypot(f[4], f[6]) > 8.35 and f[5] > 1.25: k = .62 if f[5] > 3.2 else .50; f[0] *= k; f[1] *= k * .92; f[2] *= k * 1.12   # dark stands, so that the people stand out
        if t[0] == 'crowd': f[:3] = [min(255, c * 1.3) for c in f[:3]]
        P.setdefault(t[0], []).append((f[:3], [u(g(*f[4 + i * 3:7 + i * 3])) for i in range(int(f[3]))]))
def material(name, rough=.8, metal=0, emit=0, col=None):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
    if col: b.inputs['Base Color'].default_value = (*col, 1)
    else:
        a = m.node_tree.nodes.new('ShaderNodeVertexColor'); a.layer_name = 'Col'; m.node_tree.links.new(a.outputs[0], b.inputs['Base Color'])
    if emit: b.inputs['Emission Color'].default_value = (*col, 1); b.inputs['Emission Strength'].default_value = emit
    return m
def mesh(name, faces, mat, bevel=0):
    vs, fs = [], []
    for _, p in faces: fs.append(range(len(vs), len(vs) + len(p))); vs += p
    m = bpy.data.meshes.new(name); m.from_pydata(vs, [], fs); a = m.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER'); i = 0
    for c, p in faces:
        for _ in p: a.data[i].color = (*map(lin, c), 1); i += 1
    o = bpy.data.objects.new(name, m); S.collection.objects.link(o); m.materials.append(mat); return o
is_steel = lambda c: abs(c[0] - c[2]) < 34 and abs(c[0] - c[1]) < 14 and c[0] > 105
cloth, steel, gold = material('cloth', .85), material('steel', .34, .85), material('gold', .35, .8)
is_gold = lambda c: c[0] > 205 and 155 < c[1] < 180 and c[2] < 90
for k, f in P.items():
    if k in ('hero', 'loose', 'steel'):
        mesh(k, [x for x in f if not is_steel(x[0]) and not is_gold(x[0])], cloth); mesh(k + 's', [x for x in f if is_steel(x[0])], steel); mesh(k + 'g', [x for x in f if is_gold(x[0])], gold)
    else: mesh(k, f, cloth)
# blood: low poly drops along the paths they would fly, long in the direction of flight
blood = material('blood', .16, 0, 0, (.50, .004, .010))
ico = [V(v) for v in [(0, 0, 1), (.894, 0, .447), (.276, .851, .447), (-.724, .526, .447), (-.724, -.526, .447), (.276, -.851, .447), (.724, .526, -.447), (-.276, .851, -.447), (-.894, 0, -.447), (-.276, -.851, -.447), (.724, -.526, -.447), (0, 0, -1)]]
icf = [(0, 1, 2), (0, 2, 3), (0, 3, 4), (0, 4, 5), (0, 5, 1), (1, 6, 2), (2, 7, 3), (3, 8, 4), (4, 9, 5), (5, 10, 1), (2, 6, 7), (3, 7, 8), (4, 8, 9), (5, 9, 10), (1, 10, 6), (11, 7, 6), (11, 8, 7), (11, 9, 8), (11, 10, 9), (11, 6, 10)]
bf = []
def drop(p, d, r, l=1):
    q = d.to_track_quat('Z', 'Y'); v = [p + q @ V((a.x * r, a.y * r, a.z * r * l)) for a in ico]; bf.extend(((0, 0, 0), [v[i] for i in t]) for t in icf)
def jet(dirn, speed, n, r0, wob):
    p = stump.copy(); v = dirn.normalized() * speed; dt = .011; pts = []
    for i in range(n):
        u = i / n; r = r0 * (1 - .55 * u) * (.75 + .5 * random.random()); pts.append((p.copy(), v.copy(), r)); v.z -= 9.8 * dt; p += v * dt + V((random.gauss(0, wob), random.gauss(0, wob), random.gauss(0, wob))) * u
        if p.z < .01: break
    for i, (p, v, r) in enumerate(pts):
        drop(p, v, r, 1.5 + (speed * .30 if i < len(pts) * .6 else 1.3))
        if random.random() < .55: o = V((random.gauss(0, 1), random.gauss(0, 1), random.gauss(0, 1))) * (.02 + .10 * i / n); drop(p + o, v, r * random.uniform(.2, .55), random.uniform(1.2, 2.6))
R = V((1, 0, 0))
jet(V((1, -.25, .95)), 3.6, 60, .034, .004); jet(V((1, -.05, .45)), 3.0, 46, .026, .005); jet(V((.8, -.5, 1.5)), 3.3, 58, .022, .006); jet(V((1, .1, .1)), 1.9, 34, .020, .005)
for i in range(150):
    d = V((random.uniform(.25, 1.2), random.uniform(-.8, .3), random.uniform(-.2, 1.5))); s = random.uniform(1.2, 4.6); t = random.uniform(.03, .5); v = d.normalized() * s; p = stump + v * t + V((0, 0, -4.9 * t * t)); v.z -= 9.8 * t
    if p.z > .02: drop(p, v, random.uniform(.004, .02) * random.uniform(.5, 1.1), random.uniform(1.1, 2.4))
mesh('blood', bf, blood)
def splat(x, y, r, z):
    a0 = random.random() * 6; k = 11; ring = [V((x + math.cos(a0 + i * 6.2832 / k) * r * random.uniform(.55, 1.2), y + math.sin(a0 + i * 6.2832 / k) * r * random.uniform(.45, .9), z)) for i in range(k)]; return ((0, 0, 0), ring)
sp = [splat(.62, -1.02, .17, .010), splat(.80, -.62, .24, .011), splat(1.02, -.30, .20, .012), splat(-.74, -1.05, .20, .010), splat(-.55, -1.25, .07, .011), splat(.45, -.75, .09, .013), splat(1.25, -.75, .12, .014)]
for i in range(60): sp.append(splat(random.gauss(.8, .45), random.gauss(-.75, .45), random.uniform(.012, .05), .015 + i * .0001))
mesh('pool', sp, material('pool', .28, 0, 0, (.30, .004, .008)))
# flames
fl = material('flame', 1, 0, 14, (1, .36, .06)); ff = []
for t in torches:
    for k in range(4): a = k * 1.571; b = a + 1.571; e = lambda a, r, z: t + V((math.cos(a) * r, math.sin(a) * r, z)); ff += [((0, 0, 0), [t, e(b, .06, .1), e(a, .06, .1)]), ((0, 0, 0), [e(a, .06, .1), e(b, .06, .1), t + V((.02, 0, .34))])]
    L = bpy.data.lights.new('t', 'POINT'); L.energy = 26; L.color = (1, .45, .15); L.shadow_soft_size = .08; o = bpy.data.objects.new('t', L); o.location = t + V((0, 0, .15)); S.collection.objects.link(o)
mesh('flames', ff, fl)
# sky: a big setting sun behind him, drawn in flat bands
SUN = V((.05, 1, .33)).normalized()
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; nt = w.node_tree; bg = nt.nodes['Background']; tc = nt.nodes.new('ShaderNodeTexCoord')
def ramp(sock, stops, mode='LINEAR'):
    r = nt.nodes.new('ShaderNodeValToRGB'); r.color_ramp.interpolation = mode; e = r.color_ramp.elements
    while len(e) < len(stops): e.new(.5)
    for x, (p, c) in zip(e, stops): x.position = p; x.color = (*c, 1)
    nt.links.new(sock, r.inputs[0]); return r.outputs[0]
sep = nt.nodes.new('ShaderNodeSeparateXYZ'); nt.links.new(tc.outputs['Generated'], sep.inputs[0])
sky = ramp(sep.outputs[2], [(0, (1.0, .36, .13)), (.20, (.98, .27, .10)), (.36, (.66, .11, .12)), (.56, (.24, .045, .13)), (.8, (.075, .025, .10))])
dp = nt.nodes.new('ShaderNodeVectorMath'); dp.operation = 'DOT_PRODUCT'; dp.inputs[1].default_value = SUN; nt.links.new(tc.outputs['Generated'], dp.inputs[0])
c = lambda deg: math.cos(math.radians(deg))
halo = ramp(dp.outputs['Value'], [(0, (0, 0, 0)), (c(27), (.05, .016, .005)), (c(20.5), (.16, .06, .015)), (c(15.5), (1.0, .52, .10))], 'CONSTANT')
add = nt.nodes.new('ShaderNodeVectorMath'); add.operation = 'ADD'; nt.links.new(sky, add.inputs[0]); nt.links.new(halo, add.inputs[1]); nt.links.new(add.outputs[0], bg.inputs[0]); bg.inputs[1].default_value = 1.0
def sun(d, e, col, ang): L = bpy.data.lights.new('s', 'SUN'); L.energy = e; L.color = col; L.angle = ang; o = bpy.data.objects.new('s', L); o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler(); S.collection.objects.link(o)
sun(V((.55, .75, .55)), 5.5, (1, .55, .25), .03); sun(V((-.5, -1, .5)), 1.9, (1, .80, .72), .2)
def area(p, at, size, e, col): L = bpy.data.lights.new('a', 'AREA'); L.energy = e; L.size = size; L.color = col; o = bpy.data.objects.new('a', L); o.location = p; o.rotation_euler = (V(p) - V(at)).to_track_quat('Z', 'Y').to_euler(); S.collection.objects.link(o)
area((-2.6, -3.6, 2.6), (0, 0, 1.1), 1.6, 120, (1, .78, .62)); area((2.8, -2.2, .8), (0, 0, 1.1), 1.4, 45, (.55, .55, 1)); area((-1.9, 1.6, 2.4), (0, 0, 1.4), .8, 130, (1, .5, .25))
# haze over the stands
v = bpy.data.materials.new('haze'); v.use_nodes = True; n = v.node_tree; n.nodes.clear(); o = n.nodes.new('ShaderNodeOutputMaterial'); e = n.nodes.new('ShaderNodeEmission'); tr = n.nodes.new('ShaderNodeBsdfTransparent'); mx = n.nodes.new('ShaderNodeMixShader'); mx.inputs[0].default_value = .10; e.inputs[0].default_value = (1, .30, .12, 1); e.inputs[1].default_value = .75
n.links.new(tr.outputs[0], mx.inputs[1]); n.links.new(e.outputs[0], mx.inputs[2]); n.links.new(mx.outputs[0], o.inputs[0])
h = mesh('haze', [((0, 0, 0), [V((-9, 5.6, 0)), V((9, 5.6, 0)), V((9, 5.6, 7)), V((-9, 5.6, 7))])], v); h.visible_shadow = h.visible_diffuse = h.visible_glossy = False
# the name stands behind him, so that his sword is in front of it
img = bpy.data.images.load(title); tm = bpy.data.materials.new('title'); tm.use_nodes = True; n = tm.node_tree; n.nodes.clear(); o = n.nodes.new('ShaderNodeOutputMaterial'); e = n.nodes.new('ShaderNodeEmission'); tr = n.nodes.new('ShaderNodeBsdfTransparent'); mx = n.nodes.new('ShaderNodeMixShader'); it = n.nodes.new('ShaderNodeTexImage'); it.image = img
n.links.new(it.outputs[0], e.inputs[0]); n.links.new(it.outputs[1], mx.inputs[0]); n.links.new(tr.outputs[0], mx.inputs[1]); n.links.new(e.outputs[0], mx.inputs[2]); n.links.new(mx.outputs[0], o.inputs[0])
tw = 2.50; th = tw * img.size[1] / img.size[0]; me = bpy.data.meshes.new('title'); me.from_pydata([(-tw / 2, 0, -th / 2), (tw / 2, 0, -th / 2), (tw / 2, 0, th / 2), (-tw / 2, 0, th / 2)], [], [(0, 1, 2, 3)]); uv = me.uv_layers.new(); [setattr(uv.data[i], 'uv', c_) for i, c_ in enumerate([(0, 0), (1, 0), (1, 1), (0, 1)])]
to = bpy.data.objects.new('title', me); me.materials.append(tm); to.location = (.05, .75, 3.06); to.rotation_euler = (math.radians(-6), 0, 0); S.collection.objects.link(to); to.visible_shadow = to.visible_diffuse = to.visible_glossy = False
cam = bpy.data.cameras.new('c'); cam.lens_unit = 'FOV'; cam.sensor_fit = 'VERTICAL'; cam.angle = math.radians(38); co = bpy.data.objects.new('c', cam); co.location = (.08, -5.05, .70); co.rotation_euler = (V(co.location) - V((.06, 0, 1.44))).to_track_quat('Z', 'Y').to_euler(); S.collection.objects.link(co); S.camera = co
S.render.engine = 'CYCLES'; S.cycles.samples = N; S.cycles.use_denoising = True; S.cycles.max_bounces = 5; S.render.threads_mode = 'AUTO'; S.render.resolution_x = W; S.render.resolution_y = round(W * 1.4145); S.view_settings.view_transform = 'Standard'; S.view_settings.look = 'None'; S.render.filepath = out; S.render.image_settings.file_format = 'PNG'
bpy.ops.render.render(write_still=True)
