"""Six ideas for a cover, as drafts, from the game's own models. python ideas.py <arm|helm|eyes|gate|print|joke> <work folder> [height] [samples]: writes <idea>.png with alpha; ideas_compose.py makes the covers."""
import sys, os, math, random
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../assets'))
import bpy, ll, chars_show as cs
from chars_show import *
idea, out = sys.argv[1:3]; H = int(sys.argv[3]) if len(sys.argv) > 3 else 1000; N = int(sys.argv[4]) if len(sys.argv) > 4 else 16; random.seed(3)
ll.reset(); materials(); S = bpy.context.scene; g = lambda v: Vector((v[0], -v[2], v[1])); V = Vector; J = {b: V(p) for b, p in JO.items()}; rad = math.radians
T = Matrix.Translation; Rx = lambda a: Matrix.Rotation(rad(a), 4, 'X'); Ry = lambda a: Matrix.Rotation(rad(a), 4, 'Y'); Rz = lambda a: Matrix.Rotation(rad(a), 4, 'Z')
def named(obs, *n): return [o for o in obs if any(k in o.name for k in n)]
def gone(obs, *n):
    for o in named(obs, *n): obs.remove(o); bpy.data.objects.remove(o)
def move(obs, M):          # a world move in the game's axes
    for o in obs: o.matrix_world = C @ M @ C.inverted() @ o.matrix_world
def place(obs, M):
    for o in obs: o.matrix_world = C @ M @ C.inverted()
def blade(obs, side, deg, tilt=0):     # turns the weapon in the fist
    s = -1 if side == 'r' else 1; X = T((s * .24, .80, .01)) @ Ry(180); Y = T((s * .24, .80, .01)) @ Rz(tilt) @ Rx(deg) @ Ry(180)
    for o in named(obs, 'weapon/'): o.matrix_world = o.matrix_world @ C @ X.inverted() @ Y @ C.inverted()
def mat(name, col, rough, glow=0):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); b.inputs['Base Color'].default_value = (*col, 1); b.inputs['Roughness'].default_value = rough
    if glow: b.inputs['Emission Color'].default_value = (*col, 1); b.inputs['Emission Strength'].default_value = glow
    return m
red = mat('blood', (.13, .0010, .0016), .20)
soaked = mat('pool', (.1, .001, .002), .1); _t = soaked.node_tree; _d, _g, _m = (_t.nodes.new('ShaderNode' + n) for n in ('BsdfDiffuse', 'BsdfGlossy', 'MixShader')); _d.inputs[0].default_value = (.060, .0007, .0012, 1); _g.inputs[0].default_value = (1, .10, .10, 1); _g.inputs['Roughness'].default_value = .09; _m.inputs[0].default_value = .16
_t.links.new(_d.outputs[0], _m.inputs[1]); _t.links.new(_g.outputs[0], _m.inputs[2]); _t.links.new(_m.outputs[0], next(n for n in _t.nodes if n.type == 'OUTPUT_MATERIAL').inputs[0])     # a dark puddle that only mirrors in red
# Blood the way a camera catches it: it soaks what it touches and runs down it, and what flies is drawn out into fine streaks by its own speed. No round beads.
wet = []          # place, radius, way of flight (None: it lies on the ground), length to width
def soak(obs, p, r, run=.3, wide=1.2, up=0):    # colours the figure itself round a wound
    c = g(p)
    for o in obs:
        for sl in o.material_slots:
            m = sl.material
            if not m or not m.use_nodes: continue
            m = sl.material = m.copy(); t = m.node_tree; L = t.links; q = next((n for n in t.nodes if n.type == 'BSDF_PRINCIPLED'), None)
            if not q: continue
            def M(op, *x):
                n = t.nodes.new('ShaderNodeMath'); n.operation = op
                for i, v in enumerate(x): (L.new(v, n.inputs[i]) if hasattr(v, 'links') else setattr(n.inputs[i], 'default_value', v))
                return n.outputs[0]
            def noise(scale, x, y, z, detail=3):
                k = t.nodes.new('ShaderNodeCombineXYZ'); [L.new(M('MULTIPLY', v, f), k.inputs[i]) for i, (v, f) in enumerate(((X, x), (Y, y), (Z, z)))]; n = t.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = scale; n.inputs['Detail'].default_value = detail; L.new(k.outputs[0], n.inputs['Vector']); return n.outputs[0]
            step = lambda v, soft: M('MINIMUM', M('MAXIMUM', M('DIVIDE', v, soft), 0.), 1.)
            sep = t.nodes.new('ShaderNodeSeparateXYZ'); L.new(t.nodes.new('ShaderNodeNewGeometry').outputs['Position'], sep.inputs[0]); X, Y, Z = (M('SUBTRACT', sep.outputs[i], c[i]) for i in range(3))
            flat = M('SQRT', M('ADD', M('MULTIPLY', X, X), M('MULTIPLY', Y, Y))); far = M('SQRT', M('ADD', M('MULTIPLY', flat, flat), M('MULTIPLY', Z, Z)))
            a = step(M('ADD', M('SUBTRACT', r, far), M('MULTIPLY', M('SUBTRACT', noise(22, 1, 1, 1 if not up else .35), .5), r * 1.5)), .006)
            b = step(M('SUBTRACT', M('SUBTRACT', noise(1, 75, 75, 2.2, 1), .46), M('ADD', M('MULTIPLY', M('ABSOLUTE', Z), .30 / run), M('MULTIPLY', M('MAXIMUM', M('SUBTRACT', flat, r * wide), 0.), 5.))), .02)
            if not up: b = M('MULTIPLY', b, step(M('MULTIPLY', Z, -1.), .01))
            d = step(M('SUBTRACT', noise(120, 1, 1, 1, 1), M('ADD', .66, M('MULTIPLY', far, .30 / run))), .01)      # spatter
            k = M('MAXIMUM', M('MAXIMUM', a, b), d); deep = M('MULTIPLY', noise(30, 1, 1, .4), 1.)
            col = t.nodes.new('ShaderNodeMix'); col.data_type = 'RGBA'; col.inputs[6].default_value = (.075, .0008, .0012, 1); col.inputs[7].default_value = (.20, .002, .003, 1); L.new(deep, col.inputs[0])
            for name, v in (('Base Color', col.outputs[2]), ('Roughness', .20), ('Metallic', 0.)):
                i = q.inputs[name]; x = t.nodes.new('ShaderNodeMix'); rgb = name == 'Base Color'; x.data_type = 'RGBA' if rgb else 'FLOAT'; A, B, O = (6, 7, 2) if rgb else (2, 3, 0); L.new(k, x.inputs[0])
                if i.links: L.new(i.links[0].from_socket, x.inputs[A])
                else: x.inputs[A].default_value = i.default_value
                if rgb: L.new(v, x.inputs[B])
                else: x.inputs[B].default_value = v
                L.new(x.outputs[O], i)
def stream(p, long, r0=.006, lean=(0, 0)):   # pours: smooth and thick where it leaves, thinner as it falls faster, then it breaks
    p = V(p); a = [random.random() * 6.283 for _ in range(4)]; n = 90; k = 10; vs, fs = [], []; at = lambda y: V((p.x + lean[0] * math.sqrt(y) + .0035 * math.sin(y * 19 + a[0]) * min(1, y * 8), p.y - y, p.z + lean[1] * math.sqrt(y) + .003 * math.sin(y * 23 + a[1])))
    for i in range(n + 1):
        u = i / n; q = r0 / (1 + 14 * u * long) ** .5 * (1 + (.10 + .30 * u) * math.sin(u * long * 95 + a[2]) * math.sin(u * long * 41 + a[3])) * min(1, (1 - u) * 9 + .02); c = at(u * long)
        vs += [g(c + V((math.cos(b) * q, 0, math.sin(b) * q))) for b in [j * 6.2832 / k for j in range(k)]]
    for i in range(n): fs += [(i * k + j, i * k + (j + 1) % k, (i + 1) * k + (j + 1) % k, (i + 1) * k + j) for j in range(k)]
    me = bpy.data.meshes.new('st'); me.from_pydata(vs, [], fs); me.materials.append(red); me.polygons.foreach_set('use_smooth', [True] * len(me.polygons)); S.collection.objects.link(bpy.data.objects.new('st', me)); y = long
    while p.y - y > .03: y += random.uniform(.025, .10); l = random.uniform(.006, .020); q = random.uniform(.0016, .0032); (p.y - y > .02) and wet.append((at(y) + V((random.gauss(0, .003), 0, 0)), q, V((0, -1, 0)), l / q))
def splash(x, z, r, n=60):              # what has landed: flat drops, longer the further from the middle
    for _ in range(n): a = random.random() * 6.283; q = r * (1 + abs(random.gauss(0, .55))); wet.append((V((x + math.cos(a) * q, .001, z + math.sin(a) * q * .85)), min(.012, random.lognormvariate(-5.6, .6)) * r / q, None, (a, random.uniform(1, 2.6))))
def pour():
    if not wet: return
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=1); b = bpy.context.object; co = np.array([v.co[:] for v in b.data.vertices]); fa = np.array([f.vertices[:] for f in b.data.polygons]); bpy.data.objects.remove(b); vs, fs = [], []
    for i, (p, r, d, l) in enumerate(wet):
        if d is None: a, l = l; c, s_ = math.cos(a), math.sin(a); q = co * [r * l, r, .0012]; q = np.stack([q[:, 0] * c - q[:, 1] * s_, -(q[:, 0] * s_ + q[:, 1] * c), q[:, 2]], 1)
        else: R = np.array(g(d).to_track_quat('Z', 'Y').to_matrix()); z = co[:, 2:]; q = (np.concatenate([co[:, :2] * (.62 + .38 * z), z * l], 1) * r) @ R.T
        vs.append(q + np.array(g(p))); fs.append(fa + i * len(co))
    me = bpy.data.meshes.new('wet'); me.from_pydata(np.concatenate(vs).tolist(), [], np.concatenate(fs).tolist()); me.materials.append(red); me.materials.append(soaked); me.polygons.foreach_set('use_smooth', [True] * len(me.polygons)); me.polygons.foreach_set('material_index', [int(w[2] is None) for w in wet for _ in range(len(fa))]); S.collection.objects.link(bpy.data.objects.new('wet', me))
def pool(x, z, r):
    k = 90; y = .003 + random.random() * .002; w = [random.random() * 6 for _ in range(3)]; ring = [r * (1 + .16 * math.sin(a * 2 + w[0]) + .10 * math.sin(a * 5 + w[1]) + .05 * math.sin(a * 9 + w[2]) + .035 * math.sin(a * 17 + w[0]) * math.sin(a * 4 + w[1])) for a in [i * 6.2832 / k for i in range(k)]]
    me = bpy.data.meshes.new('p'); me.from_pydata([g((x + math.cos(i * 6.2832 / k) * ring[i], y, z + math.sin(i * 6.2832 / k) * ring[i] * .8)) for i in range(k)], [], [tuple(range(k))[::-1]]); me.materials.append(soaked); S.collection.objects.link(bpy.data.objects.new('p', me))
def ground(): me = bpy.data.meshes.new('f'); me.from_pydata([(-40, -40, 0), (40, -40, 0), (40, 40, 0), (-40, 40, 0)], [], [(0, 1, 2, 3)]); o = bpy.data.objects.new('f', me); me.materials.append(mat('f', (.4, .4, .4), 1)); S.collection.objects.link(o); o.is_shadow_catcher = True
def area(p, at, size, e, col): L = bpy.data.lights.new('a', 'AREA'); L.energy = e; L.size = size; L.color = col; o = bpy.data.objects.new('a', L); o.location = g(p); o.rotation_euler = (g(p) - g(at)).to_track_quat('Z', 'Y').to_euler(); S.collection.objects.link(o)
def sun(d, e, col, ang=.03): L = bpy.data.lights.new('s', 'SUN'); L.energy = e; L.color = col; L.angle = ang; o = bpy.data.objects.new('s', L); o.rotation_euler = g(d).to_track_quat('Z', 'Y').to_euler(); S.collection.objects.link(o)
def world(col, e): w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; b = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); b.inputs[0].default_value = (*col, 1); b.inputs[1].default_value = e
def camera(eye, at, fov): cd = bpy.data.cameras.new('c'); c = bpy.data.objects.new('c', cd); S.collection.objects.link(c); S.camera = c; c.location = g(eye); c.rotation_euler = (g(eye) - g(at)).to_track_quat('Z', 'Y').to_euler(); cd.sensor_fit = 'VERTICAL'; cd.angle = rad(fov)

if idea == 'arm':          # an arm alone, sword still up
    POSES['up'] = dict(); o = figure(who(armor=['plate'], weapon='longsword', metal='d8dce8', cloth='a81e1a'), 'up'); [o.remove(x) or bpy.data.objects.remove(x) for x in list(o) if 'farm_r' not in x.name and 'weapon' not in x.name]
    e = J['farm_r']; blade(o, 'r', 84, 4); move(o, T((0, .055, 0)) @ Ry(20) @ Rz(176) @ T((-e.x, -e.y, 0))); pool(.02, .04, .30); pool(.34, .16, .07); pool(-.30, .20, .05); ground(); soak(o, (0, .035, 0), .095, .26, up=1); splash(.02, .04, .34, 150); splash(.42, .1, .06, 40)
    area((-1.6, 1.6, 1.8), (0, .6, 0), .8, 70, (1, .93, .85)); area((1.5, 1.2, -1.2), (0, .6, 0), .8, 110, (1, .35, .25)); world((.5, .25, .22), .5); camera((0, .55, 3.6), (0, .86, 0), 32)
if idea == 'helm':         # the helmet and nothing else
    o = figure(who(armor=['dark'], helm='greathelm', metal='c4c8d4', cloth='7a1614'), 'ref', turn=-24); gone(o, 'farm', 'shin', 'weapon')
    area((-1.1, 2.0, .7), (0, 1.6, 0), .5, 26, (1, .80, .58)); area((1.0, 1.9, -.7), (0, 1.6, 0), .5, 60, (1, .10, .06)); area((.2, 2.6, .2), (0, 1.6, 0), .5, 9, (.8, .85, 1)); world((.1, .1, .14), .25); camera((.02, 1.50, 1.75), (.02, 1.56, 0), 28)
if idea == 'eyes':         # what the player sees: his sword and everybody who wants him
    POSES['a'] = dict(chest=(12, -10, 0), head=(-6, 6, 0), uarm_r=(-160, 0, -24), farm_r=(-40, 0, 0), uarm_l=(-50, 0, 20), farm_l=(-50, 0, 0), thigh_l=(-40, 0, 6), shin_l=(40, 0, 0), thigh_r=(24, 0, -8), shin_r=(34, 0, 0))
    POSES['b'] = dict(chest=(10, 12, 0), head=(-4, -8, 0), uarm_r=(-100, 0, -46), farm_r=(-50, 0, 0), uarm_l=(-30, 0, 34), farm_l=(-70, 0, 0), thigh_l=(-30, 0, 8), shin_l=(36, 0, 0), thigh_r=(20, 0, -8), shin_r=(30, 0, 0))
    for w, p, at, t in ((who(armor=['mail'], helm='nasal', weapon='axe', cloth='33507a', shield='round', mood='angry'), 'b', (-.62, 0, -1.5), 24), (who(armor=['dark'], helm='horned', head='2', beard='2', hairc='16141a', weapon='mace', cloth='1c1a26', scale=1.25, mood='angry'), 'a', (.10, 0, -2.2), -2), (who(armor=['gambeson'], helm='kettle', head='1', beard='1', weapon='longsword', cloth='7a5a24', mood='angry'), 'a', (.72, 0, -1.4), -26), (who(armor=['rags'], head='brute', scale=1.35, weapon='club', skin='c98f72', mood='angry'), 'b', (-1.05, 0, -3.8), 10), (who(armor=['plate'], helm='greathelm', weapon='greatsword', cloth='7a1614'), 'a', (1.12, 0, -3.7), -12)): f = figure(w, p, at, t); blade(f, 'r', 60)
    h = figure(who(armor=['plate'], weapon='longsword', metal='d8dce8'), 'ref'); [h.remove(x) or bpy.data.objects.remove(x) for x in list(h) if 'farm_r' not in x.name and 'weapon' not in x.name]; e = J['farm_r']; blade(h, 'r', 68, 10); move(h, T((.24, 1.00, 1.86)) @ Ry(12) @ Rx(140) @ T((-e.x, -e.y, 0)))
    ground(); sun((-.6, .8, .5), 3.6, (1, .82, .6)); area((0, 3, -6), (0, 1.4, -2), 3, 900, (1, .6, .3)); world((.42, .40, .52), .7); camera((0, 1.42, 2.7), (.05, 1.66, -1.5), 42)
if idea == 'gate':         # from behind, on his way into the arena
    POSES['go'] = dict(chest=(2, 6, 0), head=(0, -4, 0), uarm_r=(10, 0, -16), farm_r=(-10, 0, 0), uarm_l=(-10, 0, 14), farm_l=(-20, 0, 0), thigh_l=(-20, 0, 3), shin_l=(8, 0, 0), thigh_r=(16, 0, -3), shin_r=(14, 0, 0))
    o = figure(who(armor=['gladiator', 'plate/uarm'], helm='barbute', cloth='a81e1a', trim='4a3626', weapon='greatsword', metal='c8ccd6'), 'go', turn=172); blade(o, 'r', 62, -10)
    ground(); sun((.25, .55, -1), 7, (1, .72, .42)); area((-1.5, 2, 2), (0, 1, 0), 1.5, 26, (.55, .6, 1)); world((.40, .32, .42), .45); camera((0, .70, 4.6), (0, 1.35, 0), 36)
if idea == 'print':        # black shapes only
    POSES['l'] = dict(pelvis=(6, 0, 0), chest=(14, -26, 0), head=(-8, 14, 0), uarm_r=(-150, 0, -10), farm_r=(-46, 0, 0), uarm_l=(36, 0, 24), farm_l=(-40, 0, 0), thigh_l=(-58, 0, 6), shin_l=(56, 0, 0), thigh_r=(38, 0, -6), shin_r=(14, 0, 0))
    a = figure(who(armor=['gladiator', 'plate/uarm'], hair='0', beard='0', weapon='longsword'), 'l', (-.56, 0, 0), 82); b = figure(who(armor=['dark'], helm='horned', weapon='axe'), 'l', (.56, 0, 0), -84); blade(a, 'r', 66); blade(b, 'r', 52); fly = named(b, 'farm_l'); e = J['farm_l']
    place(fly, T((.05, 1.95, .1)) @ Rz(140) @ T((-e.x, -e.y, 0)))
    world((0, 0, 0), 0); camera((0, 1.0, 9), (0, 1.58, 0), 23.5)
if idea == 'joke':         # one leg, one arm, not finished yet
    POSES['hop'] = dict(pelvis=(2, 0, -5), chest=(-4, 10, 4), head=(-2, -10, 4), uarm_r=(-84, 0, -22), farm_r=(-10, 0, 0), thigh_r=(-4, 0, -3), shin_r=(6, 0, 0), thigh_l=(-30, 0, 22))
    o = figure(who(armor=['plate'], helm='sallet', cloth='c43a22', trim='4a3626', metal='dfe4ee', weapon='longsword'), 'hop', turn=8); blade(o, 'r', 40, 0); arm = named(o, 'farm_l', 'uarm_l'); leg = named(o, 'shin_l'); e = J['uarm_l']; k = J['shin_l']
    G = {b: None for b in BONES}
    place(arm, T((.52, .09, .50)) @ Ry(-24) @ Rz(94) @ Rx(80) @ T((-e.x, -e.y, 0))); place(leg, T((-.42, .09, .62)) @ Ry(34) @ Rz(-88) @ T((-k.x, -k.y, 0))); pool(.50, .55, .16); pool(-.70, .42, .15); pool(.27, .22, .20); ground()
    sh, kn = V((.215, 1.37, .02)), None; rest = [x for x in o if x not in arm and x not in leg]; low = sorted((C.inverted() @ x.matrix_world @ v.co for x in named(rest, 'thigh_l') for v in x.data.vertices), key=lambda v: v.y); low = low[:max(6, len(low) // 12)]; kn = sum(low, V((0, 0, 0))) / len(low); print('knee', kn); soak(rest, sh, .085, .40); soak(rest, kn, .085, .2); soak(arm, (.52, .09, .50), .10, .2, up=1); soak(leg, (-.42, .09, .62), .10, .2, up=1)
    for x, z, l, q in ((-.022, .02, .20, .0065), (.004, .03, .30, .008), (.026, .01, .16, .0055), (.012, -.02, .24, .006)): stream(kn + V((x, .012, z)), l, q, (x * .3, 0))
    for x, z, l, q in ((.022, .035, .24, .0055), (.036, .015, .42, .0070), (.044, -.01, .20, .0045)): stream(sh + V((x, -.045, z)), l, q, (.03, 0))
    splash(kn.x, .2, .15, 70); splash(.85, .35, .22, 90); splash(.50, .55, .12, 40); splash(-.66, .42, .12, 40)
    sun((-.7, .9, .8), 3.4, (1, .93, .82)); area((2.4, 2, -1.6), (0, 1, 0), 1.2, 170, (1, .8, .6)); world((.62, .66, .76), .8); camera((.10, 1.10, 5.4), (.14, 1.42, 0), 33.5)
pour(); r = S.render; r.engine = 'CYCLES'; S.cycles.samples = 1 if idea == 'print' else N; S.cycles.use_denoising = idea != 'print'; S.cycles.max_bounces = 4; r.film_transparent = True; r.resolution_y = H; r.resolution_x = round(H / 1.4145); S.view_settings.view_transform = 'Standard'
if idea == 'print': S.cycles.samples = 32
r.filepath = os.path.abspath(out) + '/%s.png' % idea; bpy.ops.render.render(write_still=True)
