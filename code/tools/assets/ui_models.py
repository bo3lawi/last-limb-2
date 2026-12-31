"""Pictures made from the models: ui/weapons, ui/things and ui/motions (the remote with arrows). python ui_models.py [weapons things motions]"""
import sys, os, math, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import props_lib as pl
from props_lib import *
import ui_lib as U
from mathutils import Euler

def load(name):
    """a finished .mesh as a Blender object (game axes turned back)"""
    b = open(os.path.join(ll.OUT, name + '.mesh'), 'rb').read(); _, nv, np_, ni, fl = struct.unpack('>4sHHII', b[:16]); o = 40; parts = []
    for i in range(np_): m, a, c = struct.unpack('>24sII', b[o:o + 32]); parts.append((m.split(b'\0')[0].decode(), a, c)); o += 32
    dt = np.dtype([('p', '>f4', 3), ('n', 'i1', 3), ('z', 'u1'), ('c', 'u1', 4), ('t', '>i2', 2)] + ([('t2', '>i2', 2)] if fl & 1 else [])); v = np.frombuffer(b, dt, nv, o); ix = np.frombuffer(b, '>u2', ni, o + nv * dt.itemsize).astype('i4').reshape(-1, 3)
    p = v['p'].astype('f4'); me = bpy.data.meshes.new(name); me.from_pydata(np.stack([p[:, 0], -p[:, 2], p[:, 1]], 1).tolist(), [], ix.tolist()); li = ix.reshape(-1)
    n = v['n'].astype('f4') / 64; me.normals_split_custom_set(np.stack([n[:, 0], -n[:, 2], n[:, 1]], 1)[li].tolist())
    c = me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER'); c.data.foreach_set('color_srgb', (v['c'][li].astype('f4') / 255).reshape(-1)); t = v['t'][li].astype('f4') / 1024; t[:, 1] = 1 - t[:, 1]; me.uv_layers.new(name='UVMap').uv.foreach_set('vector', t.reshape(-1))
    for q, (m, a, k) in enumerate(parts):
        if '.' in m: slot(*m.split('.'))
        me.materials.append(pl.shader(m))
        for f in range(a // 3, (a + k) // 3): me.polygons[f].material_index = q
    me.update(); ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob); return ob

def shoot(objs, w, h, view=(68, 28), k=4, fit=.92, samples=16, persp=0, frame=None, sun=(52, -48)):
    """the objects on nothing, w x h dots: h x w x 4. frame: (centre, width in metres) instead of filling the picture"""
    s = bpy.context.scene; E = Euler((math.radians(view[0]), 0, math.radians(view[1]))).to_matrix(); bpy.context.view_layer.update()
    for o in s.objects: o.hide_render = o.type == 'MESH' and o not in objs
    q = [E.transposed() @ (o.matrix_world @ v.co) for o in objs for v in o.data.vertices]; lo = Vector([min(a[i] for a in q) for i in range(3)]); hi = Vector([max(a[i] for a in q) for i in range(3)])
    wide = max(hi.x - lo.x, (hi.y - lo.y) * w / h) / fit; c = E @ ((lo + hi) / 2)
    if frame: c, wide = Vector(frame[0]), frame[1]
    cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); s.collection.objects.link(cam); cam.rotation_euler = E.to_euler(); s.camera = cam; cd.sensor_fit = 'HORIZONTAL'
    if persp: cd.lens = persp; cam.location = c + E @ Vector((0, 0, wide * persp / 36))
    else: cd.type = 'ORTHO'; cd.ortho_scale = wide; cam.location = c + E @ Vector((0, 0, 30))
    li = [cam]
    for e, col, en, an in (((sun[0], 0, view[1] + sun[1]), (1, .91, .78), 3.6, .1), ((60, 0, view[1] + 130), (.55, .7, 1), 1.5, .3)):
        ld = bpy.data.lights.new('l', 'SUN'); ld.energy = en; ld.color = col; ld.angle = an; l = bpy.data.objects.new('l', ld); s.collection.objects.link(l); l.rotation_euler = [math.radians(a) for a in e]; li.append(l)
    wd = s.world or bpy.data.worlds.new('w'); s.world = wd; wd.use_nodes = True; bg = wd.node_tree.nodes.get('Background') or wd.node_tree.nodes.new('ShaderNodeBackground'); bg.inputs[0].default_value = (.42, .45, .54, 1); bg.inputs[1].default_value = 1.0
    s.render.engine = 'CYCLES'; s.cycles.samples = samples; s.cycles.max_bounces = 1; s.cycles.use_denoising = False; s.render.threads_mode = 'FIXED'; s.render.threads = 3
    s.render.resolution_x, s.render.resolution_y = w * k, h * k; s.view_settings.view_transform = 'Standard'; s.render.film_transparent = True; s.render.image_settings.color_mode = 'RGBA'; f = U.SRC + '/ui_shoot.png'; s.render.filepath = f; bpy.ops.render.render(write_still=True)
    for o in li: bpy.data.objects.remove(o)
    return np.asarray(U.Image.open(f).convert('RGBA'), 'f4') / 255

def rimmed(a, k, r=1.5, glow=None):
    m = a[..., 3]; o = U.empty(a.shape[1], a.shape[0]); d = U.dist(m, r * k + k) / k; o = U.over(o, (.04, .03, .035), np.clip((r - d) * k * .6 + .5, 0, 1) * .92); return U.over(o, a[..., :3], m)

WEAPONS = 'longsword axe mace spear dagger twin greatsword halberd warhammer flail rapier scimitar falx cleaver club torch scythe bow arrow throwknife throwaxe emberblade frostbrand kingsword bonesaw fish katana warpick morningstar trident sickle anchor pan flamberge thirst stormhammer'.split()
THINGS = ['shield/' + n for n in 'round buckler heater kite tower spiked pavise'.split()] + ['item/' + n for n in 'apple bread meat potion bandage bottle rock bomb coin moneybag key rose tomato chest'.split()] + ['prop/' + n for n in 'candle barrel_boom pumpkin'.split()]

def weapons():
    A = np.zeros((512, 1024, 4), 'f4')           # cells of 168 x 84, 6 per row: larger than on the screen, so that the hard rim of CMPR stays smooth
    for i, n in enumerate(WEAPONS):
        if n == 'flail':
            a, b = load('weapon/flail_handle'), load('weapon/flail_ball'); ob = [a, b]; tip = max(-0.0 + v.co.y for v in a.data.vertices); L = [load('weapon/flail_link') for _ in range(5)]; q = Vector((0, tip - .01, 0)); ang = 0
            size = max(v.co.y for v in L[0].data.vertices) - min(v.co.y for v in L[0].data.vertices)
            for j, l in enumerate(L): ang -= .30; d = Vector((0, math.cos(ang), math.sin(ang))); q2 = q + d * size * .72; l.matrix_world = Matrix.Translation((q + q2) / 2 - d * 0) @ Matrix.Rotation(ang, 4, 'X') @ Matrix.Rotation(j % 2 * pi / 2, 4, 'Y'); q = q2
            r = -min(v.co.y for v in b.data.vertices); b.matrix_world = Matrix.Translation(q + Vector((0, math.cos(ang), math.sin(ang))) * r * .95) @ Matrix.Rotation(ang, 4, 'X'); ob += L
        elif n in ('twin', 'sickle'):
            a, b = load('weapon/' + n), load('weapon/' + n); ob = [a, b]; b.matrix_world = Matrix.Translation((.05, .30, 0)) @ Matrix.Rotation(math.radians(38), 4, 'X') @ Matrix.Translation((0, -.30, 0)); a.matrix_world = Matrix.Translation((0, .30, 0)) @ Matrix.Rotation(math.radians(-38), 4, 'X') @ Matrix.Translation((0, -.30, 0)); b.matrix_world = b.matrix_world
        else: ob = [load('weapon/' + n)]
        if n not in ('twin', 'sickle'):                       # lying from the lower left to the upper right, the edge up
            tilt = {'dagger': 24, 'throwknife': 24, 'cleaver': 20, 'bow': -68, 'fish': 12, 'spear': 21, 'halberd': 18, 'arrow': 22}.get(n, 20); R = Matrix.Rotation(math.radians(tilt), 4, 'X')
            for o in ob: o.matrix_world = R @ o.matrix_world
        img = shoot(ob, 168, 84, (90 - 6, 90 - 12), fit=.93, sun=(38, -52)); U.cell('weapons', n, i % 6 * 168, i // 6 * 84, 168, 84); A[i // 6 * 84:i // 6 * 84 + 84, i % 6 * 168:i % 6 * 168 + 168] = U.down(rimmed(img, 4, 1.8), 4)
        for o in ob: o.hide_render = True
    U.save('weapons', A, 'CMPR'); U.png('ui_weapons.png', U.view(A[:504], (.30, .28, .30)))

def things():
    A = np.zeros((192, 512, 4), 'f4')
    for i, n in enumerate(THINGS):
        o = [load(n)] + ([load('item/chest_lid')] if n == 'item/chest' else [])
        U.cell('things', n.split('/')[1], i % 8 * 64, i // 8 * 64, 64, 64); img = shoot(o, 64, 64, (78, 196) if n.startswith('shield') else (72, 24), fit=.88); A[i // 8 * 64:i // 8 * 64 + 64, i % 8 * 64:i % 8 * 64 + 64] = U.down(rimmed(img, 4), 4)
    B = np.zeros((256, 512, 4), 'f4'); B[:192] = A; U.save('things', B, 'CMPR'); U.png('ui_things.png', U.view(A, (.30, .28, .30), 2))

# ------------------------------------------------------------------ the remote, made with its front end along +y, buttons on +z, metres x 10
def remote():
    W = (.90, .89, .86); G = (.62, .61, .60); D = (.13, .12, .14); p = box((0, 0, 0), (.36, 1.48, .30), 'p_soft', W, .055, wear=.5)
    p + box((0, .75, 0), (.27, .03, .17), 'p_soft', D, .006) + box((0, -.80, 0), (.30, .16, .24), 'p_soft', (.80, .79, .77), .03, wear=.4)
    cr = plate([(-.035, -.10), (.035, -.10), (.035, -.035), (.10, -.035), (.10, .035), (.035, .035), (.035, .10), (-.035, .10), (-.035, .035), (-.10, .035), (-.10, -.035), (-.035, -.035)], 0, .03, 'p_soft', G).bevel(.008); p + cr.move(0, .54, .148)
    p + lathe([(.078, 0), (.078, .022), (.062, .032)], 14, 'p_soft', (.72, .10, .08), sharp=30).move(0, .27, .148)
    for x in (-.10, 0, .10): p + lathe([(.034, 0), (.030, .018)], 10, 'p_soft', G, sharp=30).move(x, .06, .148)
    for y in (-.33, -.50): p + lathe([(.046, 0), (.040, .020)], 12, 'p_soft', G, sharp=30).move(0, y, .148)
    for i, x in enumerate((-.09, -.03, .03, .09)): p + box((x, -.66, .150), (.028, .028, .010), 'p_glow' if i == 0 else 'p_soft', (.30, .75, 1) if i == 0 else G)
    p + box((0, .42, -.17), (.20, .26, .10), 'p_soft', (.78, .77, .75), .03, wear=.4); return build('remote', p, ao=.12, strength=.6, var=.02)
def nunchuk():
    W = (.90, .89, .86); G = (.62, .61, .60); r = [(.10, -.62, 0), (.155, -.42, 0), (.175, -.10, .01), (.19, .16, .03), (.185, .36, .05), (.13, .50, .07), (0, .54, .08)]
    p = loft([ring(12, a, y, 1, .92) if a else [(0, 0, y)] for a, y, _ in r], 'p_soft', W, sharp=70).rot(-90, 'X'); p.move(0, 0, 0)
    p + lathe([(.125, 0), (.125, .03), (.10, .035)], 8, 'p_soft', G, sharp=30).move(0, .22, .15) + lathe([(.05, .02), (.045, .09), (.085, .10), (.075, .13), (.03, .12)], 12, 'p_soft', W, sharp=60).move(0, .22, .15)
    p + box((0, .52, .06), (.15, .06, .09), 'p_soft', G, .02) + box((0, .53, -.07), (.20, .06, .13), 'p_soft', G, .02) + tube([(0, -.60, 0), (0, -.78, -.02), (.03, -.95, -.10), (.12, -1.05, -.22)], .025, 7, 'p_soft', G); return build('nunchuk', p, ao=.12, strength=.6, var=.02)

def swoosh(P, w0, w1, head, n=128, ss=4, col=(.86, .10, .07)):
    """arrow along the points P that grows from w0 to w1, with a dark rim and a light side; the tail fades out"""
    k = U.Ink(n, n, ss); T = U.Ink(n, n, ss); P = U.path(P) if isinstance(P, str) else P; m = len(P) - 1
    for i in range(m):
        t0, t1 = i / m, (i + 1) / m; k.line([P[i], P[i + 1]], w0 + (w1 - w0) * t0, w1=w0 + (w1 - w0) * t1, cap=i > 0); T.line([P[i], P[i + 1]], 60, v=min(1, .12 + t1 * 1.5), cap=False)
    (x0, y0), (x1, y1) = P[-3], P[-1]; L = math.hypot(x1 - x0, y1 - y0); d = ((x1 - x0) / L, (y1 - y0) / L); q = lambda a, b: (x1 + d[0] * a - d[1] * b, y1 + d[1] * a + d[0] * b); H = [q(head, 0), q(-head * .35, head * .82), q(0, 0), q(-head * .35, -head * .82)]; H = [q(head, 0), q(-head * .30, head * .85), q(-head * .30, -head * .85)]; k.fill(H); T.fill(U.arc(x1, y1, head * 1.5, 0, 360))
    on = k.m(); hh = U.bevel(on, 3.2, ss); c = U.forge(hh, col, ss, 1, hammer=.05, scratch=0, gloss=.6, wear=.5, dirt=.2); D = U.dist(on, 2 * ss + ss) / ss; fade = np.clip(U.blur(T.m(), 6), 0, 1); fade = np.where(U.dist(k.fill(H).m() * 0 + U.Ink(n, n, ss).fill(H).m(), 3 * ss) < 2.6 * ss, 1, fade)
    a = U.over(U.empty(n * ss, n * ss), (.05, .03, .035), np.clip((1.9 - D) * 2 + .5, 0, 1) * .92 * fade); return U.over(a, c, on * fade)

MOTIONS = 'left right up down stab raise tilt nunchuk'.split()
def motions():
    R, N = remote(), nunchuk(); Ex = lambda x, y, z: Euler([math.radians(a) for a in (x, y, z)]).to_matrix().to_4x4()
    def pose(o, M, frame=((0, 0, 0), 2.15), view=(62, 0), persp=70): o.matrix_world = M; return shoot([o], 128, 128, view, persp=persp, frame=frame)
    def cell(*layers):
        a = U.empty(512, 512)
        for l in layers:
            if isinstance(l, tuple): l, al = l; a = U.over(a, l[..., :3], l[..., 3] * al)
            else: a = U.over(a, l[..., :3], l[..., 3])
        return U.down(a, 4)
    rr = lambda o, M, **k: rimmed(pose(o, M, **k), 4, 1.7); T = lambda x, y, z: Matrix.Translation((x, y, z))
    piv = T(0, -.70, 0); up = T(0, .70, 0)          # turned about the hand
    side = lambda a, x: T(x, -.35, 0) @ Ex(0, 0, a) @ up
    left, right = rr(R, side(34, -.10)), rr(R, side(-34, .10))
    hi, lo = [rr(R, T(-.02, -.80, -.50) @ Ex(e, 0, 0) @ up, view=(80, 72), frame=((0, .06, .10), 2.1)) for e in (64, 6)]
    out = []
    out.append(cell((right, .36), left, swoosh("110,46 ~95,24 ~66,14 ~34,24", 4, 13, 17))); out.append(cell((left, .36), right, swoosh("18,46 ~33,24 ~62,14 ~94,24", 4, 13, 17)))
    out.append(cell((lo, .36), hi, swoosh("107,84 ~112,58 ~102,36 ~84,24", 4, 13, 16))); out.append(cell((hi, .36), lo, swoosh("80,16 ~102,30 ~112,52 ~108,78", 4, 13, 16)))
    st = rr(R, T(0, -.15, -.35) @ Ex(4, 0, 0), frame=((0, .22, -.18), 2.3), view=(50, 0), persp=32); out.append(cell(st, swoosh([(64, 62 - i * 2.4) for i in range(16)], 15, 9, 13), swoosh([(34, 88 - i * 2.8) for i in range(12)], 2, 5, 6), swoosh([(94, 88 - i * 2.8) for i in range(12)], 2, 5, 6)))
    ra = rr(R, T(-.15, 0, .0) @ Ex(82, 0, 0), view=(78, 28), frame=((0, 0, 0), 2.0)); out.append(cell(ra, swoosh("104,104 ~105,70 ~104,40", 7, 14, 17)))
    ti = lambda a: rr(R, T(0, -.2, .0) @ Ex(0, a, 0) @ Ex(28, 0, 0), view=(66, 0), frame=((0, 0, .1), 2.2)); out.append(cell(ti(-32), swoosh("30,34 ~48,18 ~76,17 ~94,28", 5, 12, 15), swoosh("98,96 ~82,112 ~52,114 ~34,102", 5, 12, 15)))
    nu = rr(N, T(-.18, 0, -.08) @ Ex(58, 0, 0), view=(70, 26), frame=((0, 0, -.1), 1.9)); out.append(cell(nu, swoosh("103,100 ~105,70 ~103,42", 7, 14, 17)))
    A = np.zeros((256, 512, 4), 'f4')
    for i, a in enumerate(out): U.cell('motions', MOTIONS[i], i % 4 * 128, i // 4 * 128, 128, 128); A[i // 4 * 128:i // 4 * 128 + 128, i % 4 * 128:i % 4 * 128 + 128] = a
    U.save('motions', A, 'RGB5A3'); U.png('ui_motions.png', U.view(A, (.32, .28, .28), 2))

if __name__ == '__main__':
    pick = sys.argv[1:] or ['weapons', 'things', 'motions']
    for p in pick: globals()[p](); U.cells(p)
