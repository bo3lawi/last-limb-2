"""The cover of Last Limb 2 from the game's own models. python cover2.py <background.png> <logo.png> <out.png> [height] [samples]
Background: arena_view.py with the same camera (CAM below, see cover2.sh)."""
import sys, os, math, random
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../assets'))
import bpy, ll, chars_show as cs
from chars_show import *
back, logo, out = sys.argv[1:4]; H = int(sys.argv[4]) if len(sys.argv) > 4 else 600; N = int(sys.argv[5]) if len(sys.argv) > 5 else 16; random.seed(5)
EYE, AT, FOV = [Vector(v) for v in ((0, .62, 5.4), (.10, 1.74, 0))] + [36.5]
ll.reset(); materials(); S = bpy.context.scene; g = lambda v: Vector((v[0], -v[2], v[1]))
POSES['cheer'] = dict(pelvis=(2, -10, 0), chest=(-8, 16, -4), head=(2, -18, 0), uarm_r=(-172, 0, -14), farm_r=(-14, 0, 0), uarm_l=(-6, 0, 30), thigh_l=(-14, 14, 14), shin_l=(12, 0, 0), thigh_r=(8, -14, -14), shin_r=(8, 0, 0))
POSES['loom'] = dict(pelvis=(0, 6, 0), chest=(14, -8, 4), head=(10, 6, -8), uarm_l=(-30, 0, 62), farm_l=(-28, 0, 40), uarm_r=(-24, 0, -34), farm_r=(-50, 0, 0), thigh_l=(-10, 8, 10), shin_l=(10, 0, 0), thigh_r=(4, -8, -10), shin_r=(6, 0, 0))
hero = figure(who(armor=['gladiator', 'plate/uarm'], head='0', hair='0', beard='0', cloth='9a2620', trim='4a3626', hairc='35241a', skin='d9a582', weapon='longsword', mood='angry'), 'cheer', (0, 0, 0), 14)
king = figure(who(armor=['gold'], helm='crown', head='2', beard='2', hair='4', hairc='c8c0b4', cloth='4a1458', trim='e0d8c8', scale=1.9, off='greatsword', mood='angry'), 'loom', (1.0, 0, -2.6), -10)
def wrist(obs, name, s, deg, side=0):      # the blade further along the arm than in a guard
    X = Matrix.Translation((s * .24, .80, .01)) @ Matrix.Rotation(math.pi, 4, 'Y'); Y = Matrix.Translation((s * .24, .80, .01)) @ Matrix.Rotation(math.radians(side), 4, 'Z') @ Matrix.Rotation(math.radians(deg), 4, 'X') @ Matrix.Rotation(math.pi, 4, 'Y')
    for o in obs:
        if name in o.name: o.matrix_world = o.matrix_world @ C @ X.inverted() @ Y @ C.inverted()
wrist(hero, 'longsword', -1, 72, -8); wrist(king, 'greatsword', 1, 35)
# the arm that is missing: his left one, below the shoulder
def cut(obs, names):
    r = []
    for o in obs:
        if any(n in o.name for n in names): bpy.data.objects.remove(o)
        else: r.append(o)
    return r
lost = figure(who(armor=['gladiator', 'plate/uarm'], cloth='9a2620', trim='4a3626', skin='d9a582'), 'ref'); lost = [o for o in lost if 'farm_l' in o.name] + ([] if cut([o for o in lost if 'farm_l' not in o.name], ['']) else [])
hero = cut(hero, ['farm_l']); king = cut(king, ['farm_r', 'uarm_r'])
def joint(pose, bone, at, turn, scale, local):      # a point of a bone in the world
    q = POSES[pose]; G = {}
    for b in BONES:
        r = [math.radians(a) for a in q.get(b, (0, 0, 0))]; R = Matrix.Rotation(r[1], 4, 'Y') @ Matrix.Rotation(r[2], 4, 'Z') @ Matrix.Rotation(r[0], 4, 'X'); j = Matrix.Translation(JO[b]); X = j @ R @ j.inverted(); G[b] = G[PA[b]] @ X if b in PA else X
    low = min((G[b] @ Vector((JO[b][0], 0, z))).y for b in ('shin_l', 'shin_r') for z in (-.05, .12)); return Matrix.Translation(at) @ Matrix.Rotation(math.radians(turn), 4, 'Y') @ Matrix.Scale(scale, 4) @ Matrix.Translation((0, -low, 0)) @ G[bone] @ Vector(local)
stump = joint('cheer', 'uarm_l', (0, 0, 0), 14, 1, (.235, 1.16, 0)); shoulder = joint('cheer', 'uarm_l', (0, 0, 0), 14, 1, (.215, 1.41, 0)); away = (stump - shoulder).normalized()
c = JO['farm_l']; X = Matrix.Translation((.98, .98, .35)) @ Matrix.Rotation(math.radians(-62), 4, 'Z') @ Matrix.Rotation(math.radians(30), 4, 'Y') @ Matrix.Rotation(math.radians(35), 4, 'X') @ Matrix.Translation((-c[0], -c[1] + .16, -c[2]))
for o in lost: o.matrix_world = C @ X @ C.inverted()
# blood
def mat(name, col, rough): m = bpy.data.materials.new(name); m.use_nodes = True; b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); b.inputs['Base Color'].default_value = (*col, 1); b.inputs['Roughness'].default_value = rough; return m
red = mat('blood', (.42, .004, .008), .12); vs, fs = [], []
ico = [(0, 0, 1), (.894, 0, .447), (.276, .851, .447), (-.724, .526, .447), (-.724, -.526, .447), (.276, -.851, .447), (.724, .526, -.447), (-.276, .851, -.447), (-.894, 0, -.447), (-.276, -.851, -.447), (.724, -.526, -.447), (0, 0, -1)]
icf = [(0, 1, 2), (0, 2, 3), (0, 3, 4), (0, 4, 5), (0, 5, 1), (1, 6, 2), (2, 7, 3), (3, 8, 4), (4, 9, 5), (5, 10, 1), (2, 6, 7), (3, 7, 8), (4, 8, 9), (5, 9, 10), (1, 10, 6), (11, 7, 6), (11, 8, 7), (11, 9, 8), (11, 10, 9), (11, 6, 10)]
def drop(p, d, r, l=1.):
    q = g(d).to_track_quat('Z', 'Y'); n = len(vs); vs.extend(g(p) + q @ Vector((a[0] * r, a[1] * r, a[2] * r * l)) for a in ico); fs.extend(tuple(n + i for i in t) for t in icf)
def jet(p, d, speed, n, r0, wob):
    p = Vector(p); v = d.normalized() * speed; dt = .011
    for i in range(n):
        u = i / n; r = r0 * (1 - .5 * u) * random.uniform(.7, 1.25); drop(p, v, r, 1.6 + speed * .25 if u < .6 else 2)
        if random.random() < .6: drop(p + Vector([random.gauss(0, 1) for _ in 'xyz']) * (.015 + .09 * u), v, r * random.uniform(.2, .5), random.uniform(1.2, 2.6))
        v.y -= 9.8 * dt; p += v * dt + Vector([random.gauss(0, wob) for _ in 'xyz']) * u
        if p.y < .01: break
for d, s, n, r, w in ((away + Vector((.5, 1.0, .25)), 3.4, 62, .030, .004), (away + Vector((.7, .5, .5)), 3.0, 50, .024, .005), (away + Vector((.1, 1.5, .3)), 3.3, 58, .020, .006), (away + Vector((.9, .1, .1)), 2.2, 36, .020, .005)): jet(stump, d, s, n, r, w)
hand = X @ Vector((c[0], c[1], c[2]))
jet(hand, Vector((-.9, .5, .1)), 1.6, 24, .018, .006)
for i in range(170):
    d = Vector((random.uniform(-.1, 1.2), random.uniform(-.2, 1.6), random.uniform(-.4, .9))); v = d.normalized() * random.uniform(1.2, 4.8); t = random.uniform(.03, .5); p = stump + v * t + Vector((0, -4.9 * t * t, 0)); v.y -= 9.8 * t
    if p.y > .02: drop(p, v, random.uniform(.004, .018) * random.uniform(.5, 1.1), random.uniform(1.1, 2.4))
def splat(x, z, r, y):
    a0 = random.random() * 6; k = 13; n = len(vs2); vs2.extend(g((x + math.cos(a0 + i * 6.2832 / k) * r * random.uniform(.6, 1.2), y, z + math.sin(a0 + i * 6.2832 / k) * r * random.uniform(.45, .9))) for i in range(k)); fs2.append(tuple(range(n, n + k))[::-1])
vs2, fs2 = [], []
for a in ((.62, .5, .17, .004), (.85, .1, .24, .005), (1.05, .6, .20, .006), (.4, .9, .12, .005), (.2, .55, .09, .007)): splat(*a)
for i in range(70): splat(random.gauss(.75, .4), random.gauss(.5, .4), random.uniform(.01, .045), .008 + i * .0001)
def obj(name, v, f, m): me = bpy.data.meshes.new(name); me.from_pydata(v, [], f); me.materials.append(m); o = bpy.data.objects.new(name, me); S.collection.objects.link(o); return o
obj('blood', vs, fs, red); obj('pool', vs2, fs2, mat('pool', (.24, .004, .006), .2))
# the ground only catches shadows
fl = obj('floor', [(-30, -30, 0), (30, -30, 0), (30, 30, 0), (-30, 30, 0)], [(0, 1, 2, 3)], mat('floor', (.4, .3, .2), 1)); fl.is_shadow_catcher = True
def area(p, at, size, e, col): L = bpy.data.lights.new('a', 'AREA'); L.energy = e; L.size = size; L.color = col; o = bpy.data.objects.new('a', L); o.location = g(p); o.rotation_euler = (g(p) - g(at)).to_track_quat('Z', 'Y').to_euler(); S.collection.objects.link(o)
def sun(d, e, col, ang): L = bpy.data.lights.new('s', 'SUN'); L.energy = e; L.color = col; L.angle = ang; o = bpy.data.objects.new('s', L); o.rotation_euler = g(d).to_track_quat('Z', 'Y').to_euler(); S.collection.objects.link(o)
sun((-.8, .75, -.5), 6.5, (1, .52, .22), .03); sun((.5, .5, 1), .7, (.75, .65, 1), .3)
area((-2.4, 2.4, 3.4), (0, 1.2, 0), 1.4, 190, (1, .80, .62)); area((2.6, .9, 2.0), (0, 1.1, 0), 1.2, 60, (.6, .5, 1)); area((3.4, 4.6, -4.6), (.4, 3.4, -2.8), 1.6, 900, (1, .28, .10)); area((-1.8, .4, -1.0), (.4, 3.6, -2.8), 1.2, 170, (1, .22, .08))
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.34, .20, .24, 1); bg.inputs[1].default_value = .55
cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); S.collection.objects.link(cam); S.camera = cam; cam.location = g(EYE); cam.rotation_euler = (g(EYE) - g(AT)).to_track_quat('Z', 'Y').to_euler(); cd.sensor_fit = 'VERTICAL'; cd.lens_unit = 'FOV'; cd.angle = math.radians(FOV)
r = S.render; r.engine = 'CYCLES'; S.cycles.samples = N; S.cycles.use_denoising = True; S.cycles.max_bounces = 4; r.film_transparent = True; r.resolution_y = H; r.resolution_x = round(H / 1.4145); S.view_settings.view_transform = 'Standard'; r.image_settings.color_mode = 'RGBA'
def layer(show, path):
    for o in king: o.hide_render = 'king' not in show
    for o in S.collection.objects:
        if o.type == 'MESH' and o not in king: o.hide_render = 'hero' not in show
    r.filepath = path; bpy.ops.render.render(write_still=True)
layer('hero', out + '.hero.png'); layer('king', out + '.king.png')
