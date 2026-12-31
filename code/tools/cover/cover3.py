"""The second cover of Last Limb 2, from the game's own models: he stops the black knight's blow before the castle. python cover3.py <out folder> [height] [samples]
Writes fight.png (with alpha) and spot.txt (where the blades meet, in parts of the picture) for compose3.py."""
import sys, os, math, random
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../assets'))
import bpy, ll, chars_show as cs
from chars_show import *
from bpy_extras.object_utils import world_to_camera_view
out = sys.argv[1]; H = int(sys.argv[2]) if len(sys.argv) > 2 else 700; N = int(sys.argv[3]) if len(sys.argv) > 3 else 16; random.seed(7)
ll.reset(); materials(); S = bpy.context.scene; g = lambda v: Vector((v[0], -v[2], v[1])); V = Vector
MEET = V((.02, 2.02, .30))
POSES['press'] = dict(pelvis=(8, 0, 0), chest=(14, -14, 0), head=(-10, 8, 0), uarm_l=(18, 0, 26), farm_l=(-88, 0, 10), thigh_l=(-30, 0, 8), shin_l=(34, 0, 0), thigh_r=(20, 0, -8), shin_r=(20, 0, 0))
POSES['bear'] = dict(pelvis=(6, 0, 0), chest=(16, 14, -4), head=(4, -12, 0), uarm_l=(-16, 0, 30), farm_l=(-20, 0, 0), thigh_l=(-20, 0, 8), shin_l=(24, 0, 0), thigh_r=(16, 0, -8), shin_r=(16, 0, 0))
def frame(pose, at, turn, scale):           # every bone and the whole man, as figure() does it
    q = POSES[pose]; G = {}
    for b in BONES:
        r = [math.radians(a) for a in q.get(b, (0, 0, 0))]; R = Matrix.Rotation(r[1], 4, 'Y') @ Matrix.Rotation(r[2], 4, 'Z') @ Matrix.Rotation(r[0], 4, 'X'); j = Matrix.Translation(JO[b]); X = j @ R @ j.inverted(); G[b] = G[PA[b]] @ X if b in PA else X
    low = min((G[b] @ V((JO[b][0], 0, z))).y for b in ('shin_l', 'shin_r') for z in (-.05, .12)); return G, Matrix.Translation(at) @ Matrix.Rotation(math.radians(turn), 4, 'Y') @ Matrix.Scale(scale, 4) @ Matrix.Translation((0, -low, 0))
def put(obs, name, M):
    for o in obs:
        if name in o.name: o.matrix_world = C @ M @ C.inverted()
def basis(x, d): y = -d; z = x.cross(y); return Matrix(((x.x, y.x, z.x, 0), (x.y, y.y, z.y, 0), (x.z, y.z, z.z, 0), (0, 0, 0, 1)))
def reach(obs, fr, scale, hand, blade, flat, pole, weapon):
    """the right hand at a point of the world, the elbow towards `pole`, the blade along `blade`"""
    G, B = fr; s = B @ G['chest'] @ V(JO['uarm_r']); a, b = .281 * scale, .331 * scale; t = hand - s; l = min(t.length, (a + b) * .995); t.normalize(); hand = s + t * l
    p = (pole - t * pole.dot(t)).normalized(); k = (a * a + l * l - b * b) / (2 * a * l); e = s + t * a * k + p * a * math.sqrt(1 - k * k); d1, d2 = (e - s).normalized(), (hand - e).normalized(); x = -d1.cross(d2).normalized(); Z = Matrix.Scale(scale, 4)
    put(obs, 'uarm_r', Matrix.Translation(s) @ basis(x, d1) @ Z @ Matrix.Translation(-V(JO['uarm_r']))); put(obs, 'farm_r', Matrix.Translation(e) @ basis(x, d2) @ Z @ Matrix.Translation(-V(JO['farm_r'])))
    f = blade.normalized(); r = f.cross(flat).normalized(); u = r.cross(f); put(obs, 'weapon/' + weapon, Matrix.Translation(hand) @ Matrix(((r.x, u.x, -f.x, 0), (r.y, u.y, -f.y, 0), (r.z, u.z, -f.z, 0), (0, 0, 0, 1))) @ Z); return hand
A = dict(pose='press', at=(-.52, 0, .12), turn=62, scale=1.); K = dict(pose='bear', at=(.50, 0, -.10), turn=-40, scale=1.14)
hero = figure(who(armor=['gladiator', 'plate/uarm'], head='0', hair='0', beard='0', cloth='a81e1a', trim='4a3626', hairc='35241a', skin='d9a582', weapon='longsword', mood='angry'), *[A[k] for k in ('pose', 'at', 'turn')])
dark = figure(who(armor=['dark'], helm='horned', head='2', beard='2', hairc='16141a', skin='b98a70', mood='angry', cloth='1c1a26', trim='30303c', metal='6a7088', scale=K['scale'], weapon='greatsword'), *[K[k] for k in ('pose', 'at', 'turn')])
FA, FK = frame(**A), frame(**K); up = V((0, 1, 0))
h1 = V((-.34, 1.62, .46)); h2 = V((.40, 2.25, .16)); reach(hero, FA, 1., h1, MEET - h1, V((0, 0, 1)), V((-.6, -.8, .3)), 'longsword'); reach(dark, FK, K['scale'], h2, MEET + V((0, 0, -.03)) - h2, V((0, 0, 1)), V((-.3, -.2, 1)), 'greatsword')
# his left forearm is on its way
fly = [o for o in dark if 'farm_l' in o.name]; j = V(JO['farm_l']); X = Matrix.Translation((.17, .95, .85)) @ Matrix.Rotation(math.radians(-52), 4, 'Z') @ Matrix.Rotation(math.radians(-35), 4, 'X') @ Matrix.Rotation(math.radians(40), 4, 'Y') @ Matrix.Scale(K['scale'], 4) @ Matrix.Translation((-j.x, -j.y + .16, 0))
for o in fly: o.matrix_world = C @ X @ C.inverted()
G, B = FK; stump = B @ G['uarm_l'] @ V((.235, 1.15, 0)); away = (stump - B @ G['uarm_l'] @ V(JO['uarm_l'])).normalized()
def mat(name, col, rough, glow=0):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); b.inputs['Base Color'].default_value = (*col, 1); b.inputs['Roughness'].default_value = rough
    if glow: b.inputs['Emission Color'].default_value = (*col, 1); b.inputs['Emission Strength'].default_value = glow
    return m
red = mat('blood', (.50, .004, .008), .16)
def tube(points, m):       # one smooth body along points (place, radius)
    c = bpy.data.curves.new('t', 'CURVE'); c.dimensions = '3D'; c.bevel_depth = 1; c.bevel_resolution = 4; c.use_fill_caps = True; s = c.splines.new('NURBS'); s.points.add(len(points) - 1); s.use_endpoint_u = True; s.order_u = 4; s.resolution_u = 6
    for q, (p, r) in zip(s.points, points): q.co = (*g(p), 1); q.radius = r
    o = bpy.data.objects.new('t', c); c.materials.append(m); S.collection.objects.link(o)
def ball(p, r, m, d=None, l=1.):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, radius=1, location=g(p)); o = bpy.context.object; o.scale = (r, r, r * l); o.data.materials.append(m); o.data.polygons.foreach_set('use_smooth', [True] * len(o.data.polygons))
    if d is not None: o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = g(d).to_track_quat('Z', 'Y')
def jet(p, d, speed, n, r0):
    p = V(p); v = d.normalized() * speed; pts = []; w = random.random() * 6
    for i in range(n):
        u = i / n; r = r0 * (1 - u) ** .7 * (1 + .45 * math.sin(i * 1.9 + w) * u) + .0015; pts.append((p.copy(), r)); v.y -= 9.8 * .016; p = p + v * .016 + V([random.gauss(0, .004) for _ in 'xyz']) * u
        if random.random() < .8: ball(p + V([random.gauss(0, 1) for _ in 'xyz']) * (.012 + .07 * u), r0 * random.uniform(.12, .42), red, v, random.uniform(1.1, 2.4))
    tube(pts, red); ball(p, r0 * .5, red, v, 1.8)
for d, s, n, r in ((away + V((-1.1, 1.75, .7)), 3.0, 30, .030), (away + V((-1.3, .9, 1.0)), 2.2, 26, .026), (away + V((.3, 1.5, .8)), 2.6, 24, .020), (away + V((.0, .0, .5)), 1.6, 16, .024)): jet(stump, d, s, n, r)
jet(X @ V((j.x, j.y, 0)), V((.9, 1.2, .1)), 1.7, 16, .020)
# sparks where the blades meet
hot = mat('hot', (1, .55, .16), .5, 16)
for i in range(150):
    d = V([random.gauss(0, 1) for _ in 'xyz']); d.y += .4; d.normalize(); q = random.uniform(.04, .62) ** 1.2; ball(MEET + d * q + V((0, -.35 * q * q, 0)), random.uniform(.0016, .0042), hot, d, random.uniform(3, 14))
def light(p, e, col, r=.05): L = bpy.data.lights.new('p', 'POINT'); L.energy = e; L.color = col; L.shadow_soft_size = r; o = bpy.data.objects.new('p', L); o.location = g(p); S.collection.objects.link(o)
def area(p, at, size, e, col): L = bpy.data.lights.new('a', 'AREA'); L.energy = e; L.size = size; L.color = col; o = bpy.data.objects.new('a', L); o.location = g(p); o.rotation_euler = (g(p) - g(at)).to_track_quat('Z', 'Y').to_euler(); S.collection.objects.link(o)
light(MEET + V((0, .02, .22)), 34, (1, .55, .22), .06)
area((-2.6, 2.6, 2.6), (-.4, 1.4, 0), 1.6, 170, (1, .86, .74)); area((2.6, 2.2, 2.8), (.5, 1.3, 0), 1.6, 95, (.62, .74, 1)); area((-1.9, 2.8, -2.4), (-.4, 1.5, 0), 1, 320, (.5, .68, 1)); area((2.4, 2.8, -2.2), (.6, 1.7, 0), 1, 420, (.55, .60, 1))
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.30, .36, .52, 1); bg.inputs[1].default_value = .6
EYE, AT = V((0, 1.30, 4.5)), V((.03, 1.83, 0)); cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); S.collection.objects.link(cam); S.camera = cam; cam.location = g(EYE); cam.rotation_euler = (g(EYE) - g(AT)).to_track_quat('Z', 'Y').to_euler(); cd.sensor_fit = 'VERTICAL'; cd.angle = math.radians(33.5)
r = S.render; r.engine = 'CYCLES'; S.cycles.samples = N; S.cycles.use_denoising = True; S.cycles.max_bounces = 4; r.film_transparent = True; r.resolution_y = H; r.resolution_x = round(H / 1.4145); S.view_settings.view_transform = 'Standard'
bpy.context.view_layer.update(); p = world_to_camera_view(S, cam, g(MEET)); open(out + '/spot.txt', 'w').write('%f %f' % (p.x, 1 - p.y))
r.filepath = os.path.abspath(out) + '/fight.png'; bpy.ops.render.render(write_still=True)
