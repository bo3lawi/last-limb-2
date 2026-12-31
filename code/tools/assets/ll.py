"""Shared by all asset scripts: turns Blender objects, pictures and text into the game's own files in assets/out.
Blender: x right, y away, z up. Game: x, y up, z towards the viewer; a person looks along +z and has the left side at +x.
So model people looking along -y with their left side at +x (Blender's usual front view); (x, y, z) becomes (x, z, -y).

  mesh(name, objs)        writes assets/out/<name>.mesh   ('/' in a name makes folders)
  texture(name, picture)  writes assets/out/<name>.tex    picture: path or numpy array h x w x 3/4, 0..1 or 0..255, sRGB
  bake_ao(objs)           multiplies ambient occlusion (and what else you ask for) into the vertex colours
  preview(objs, png)      a quick look

.mesh, big endian: 'LLM2', u16 vertices, u16 parts, u32 indices, u32 flags (1: second uv), f32 lo[3], hi[3];
  part: char material[24], u32 first, u32 count (indices, triangles);
  vertex: f32 p[3], s8 n[3] (64 = 1), u8 0, u8 rgba[4], s16 u, v (1024 = 1) and, with flag 1, s16 u2, v2; then u16 indices.
.tex, big endian: 'LLTX', u16 w, h, u8 GX format, u8 levels, u8 wrap (1 repeat, 0 clamp), u8 0, padded to 32 bytes, then GX texels.
Material names: "steel", or "cloth.cloth" = material cloth, coloured by the fighter's tint slot cloth. Slots: skin cloth trim hair metal."""
import bpy, bmesh, math, os, struct, subprocess, tempfile
import numpy as np
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..')); OUT = os.path.join(ROOT, 'assets/out')
CONV = '/opt/devkitpro/tools/bin/gxtexconv'
FMT = {'I4': 0, 'I8': 1, 'IA4': 2, 'IA8': 3, 'RGB565': 4, 'RGB5A3': 5, 'RGBA8': 6, 'CMPR': 14}

def _path(name, ext):
    p = os.path.join(OUT, name + ext); os.makedirs(os.path.dirname(p), exist_ok=True); return p

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)

def mesh(name, objs, color='Col', uv=None, uv2=None, weld=True, origin=(0, 0, 0)):
    """objs: evaluated with modifiers and world matrix, joined. color: colour attribute (missing = white). Sharp edges and flat faces are kept."""
    if not isinstance(objs, (list, tuple)): objs = [objs]
    dg = bpy.context.evaluated_depsgraph_get(); parts = {}
    for o in objs:
        e = o.evaluated_get(dg); me = e.to_mesh(); me.calc_loop_triangles()
        M = np.array(o.matrix_world); N = np.linalg.inv(M[:3, :3]).T; flip = np.linalg.det(M[:3, :3]) < 0
        nl = len(me.loops); nv = len(me.vertices)
        if not nl: continue
        co = np.zeros(nv * 3, 'f4'); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3] - np.array(origin)
        li = np.zeros(nl, 'i4'); me.loops.foreach_get('vertex_index', li)
        nr = np.zeros(nl * 3, 'f4'); me.corner_normals.foreach_get('vector', nr); nr = nr.reshape(-1, 3) @ N.T; nr /= np.maximum(np.linalg.norm(nr, axis=1, keepdims=True), 1e-9)
        col = np.ones((nl, 4), 'f4'); a = me.color_attributes.get(color) or (me.color_attributes[0] if len(me.color_attributes) else None)
        if a:
            c = np.zeros(len(a.data) * 4, 'f4'); a.data.foreach_get('color_srgb', c); c = c.reshape(-1, 4); col = c if a.domain == 'CORNER' else c[li]
        def layer(n):
            l = me.uv_layers.get(n) if n else (me.uv_layers[0] if len(me.uv_layers) else None)
            if not l: return np.zeros((nl, 2), 'f4')
            d = np.zeros(nl * 2, 'f4'); l.uv.foreach_get('vector', d); d = d.reshape(-1, 2).copy(); d[:, 1] = 1 - d[:, 1]; return d
        t1 = layer(uv); t2 = layer(uv2) if uv2 else None
        p = co[li]; p = np.stack([p[:, 0], p[:, 2], -p[:, 1]], 1); n = np.stack([nr[:, 0], nr[:, 2], -nr[:, 1]], 1)
        tr = np.zeros(len(me.loop_triangles) * 3, 'i4'); me.loop_triangles.foreach_get('loops', tr); tr = tr.reshape(-1, 3)
        if flip: tr = tr[:, ::-1]
        mi = np.zeros(len(me.loop_triangles), 'i4'); me.loop_triangles.foreach_get('material_index', mi)
        names = [m.name.split(':')[0] if m else 'plain' for m in o.data.materials] or ['plain']
        for k in np.unique(mi):
            s = tr[mi == k].reshape(-1); row = [p[s], n[s], col[s], t1[s]] + ([t2[s]] if uv2 else [])
            parts.setdefault(names[min(k, len(names) - 1)], []).append(np.concatenate(row, 1))
        e.to_mesh_clear()
    vs = []; idx = []; sub = []; base = 0; ni = 0; dt = np.dtype([('p', '>f4', 3), ('n', 'i1', 3), ('z', 'u1'), ('c', 'u1', 4), ('t', '>i2', 2)] + ([('t2', '>i2', 2)] if uv2 else []))
    for m, rows in parts.items():
        r = np.concatenate(rows); v = np.zeros(len(r), dt)
        v['p'] = np.round(r[:, 0:3], 5); v['n'] = np.clip(np.round(r[:, 3:6] * 64), -64, 64); v['c'] = np.clip(np.round(r[:, 6:10] * 255), 0, 255)
        t = r[:, 10:12].copy(); tri = t.reshape(-1, 3, 2); tri -= np.floor(tri.mean(1, keepdims=True) / 8) * 8 if np.abs(t).max(initial=0) > 30 else 0
        v['t'] = np.clip(np.round(t * 1024), -32767, 32767)
        if uv2: v['t2'] = np.clip(np.round(r[:, 12:14] * 1024), -32767, 32767)
        u, inv = np.unique(v.view('V%d' % dt.itemsize), return_inverse=True); inv = inv.reshape(-1); 
        order = np.full(len(u), -1); seen = []; 
        for i in inv:                                # in the order of first use
            if order[i] < 0: order[i] = len(seen); seen.append(i)
        vs.append(u[seen].tobytes()); ii = order[inv].reshape(-1, 3); ii = ii[(ii[:, 0] != ii[:, 1]) & (ii[:, 1] != ii[:, 2]) & (ii[:, 0] != ii[:, 2])]
        idx.append((ii.reshape(-1) + base).astype('>u4')); sub.append((m, ni, ii.size)); base += len(seen); ni += ii.size
    assert base < 65536, '%s: %d vertices, split it' % (name, base)
    allv = np.frombuffer(b''.join(vs), dt); lo = allv['p'].min(0); hi = allv['p'].max(0)
    with open(_path(name, '.mesh'), 'wb') as f:
        f.write(struct.pack('>4sHHII6f', b'LLM2', base, len(sub), ni, 1 if uv2 else 0, *lo, *hi))
        for m, a, c in sub: f.write(struct.pack('>24sII', m.encode()[:23], a, c))
        f.write(b''.join(vs)); f.write(np.concatenate(idx).astype('>u2').tobytes())
    print('%-34s %5d vertices %5d triangles  %s' % (name, base, ni // 3, ' '.join(s[0] for s in sub))); return base, ni // 3

def texture(name, pic, fmt='CMPR', mips=True, wrap=True, size=None):
    """sides must be powers of two. CMPR for most, I8 for grey masks (black = nothing), RGB5A3 for soft alpha, RGB565/RGBA8 for smooth gradients."""
    from PIL import Image
    if isinstance(pic, str): im = Image.open(pic)
    else:
        a = np.asarray(pic); a = a if a.dtype == np.uint8 else np.clip(a * (255 if a.max() <= 1.001 else 1) + .5, 0, 255).astype('u1'); im = Image.fromarray(a)
    im = im.convert('RGBA'); im = im.resize(size, Image.LANCZOS) if size else im; w, h = im.size
    assert w & (w - 1) == 0 and h & (h - 1) == 0 and max(w, h) <= 1024, (w, h)
    lv = 1
    while mips and min(w, h) >> lv >= 8: lv += 1
    with tempfile.TemporaryDirectory() as d:
        data = b''
        for k in range(lv):                          # each level by itself, so nothing depends on the converter's own filter
            im.resize((w >> k, h >> k), Image.BOX).save(d + '/i.png'); subprocess.run([CONV, '-i', d + '/i.png', '-o', d + '/o.tpl', 'colfmt=%d' % FMT[fmt]], check=True, capture_output=True)
            t = open(d + '/o.tpl', 'rb').read(); ih = struct.unpack('>I', t[12:16])[0]; off = struct.unpack('>I', t[ih + 8:ih + 12])[0]; bpp = {0: 4, 1: 8, 2: 8, 3: 16, 4: 16, 5: 16, 6: 32, 14: 4}[FMT[fmt]]
            bw, bh = {0: (8, 8), 1: (8, 4), 2: (8, 4), 14: (8, 8)}.get(FMT[fmt], (4, 4)); W = -(-(w >> k) // bw) * bw; H = -(-(h >> k) // bh) * bh; data += t[off:off + W * H * bpp // 8]
    with open(_path(name, '.tex'), 'wb') as f:
        f.write(struct.pack('>4sHHBBBB', b'LLTX', w, h, FMT[fmt], lv, 1 if wrap else 0, 0).ljust(32, b'\0')); f.write(data)
    print('%-34s %d x %d %s, %d levels, %d KB' % (name, w, h, fmt, lv, len(data) // 1024))

def material(name, rgb=(.8, .8, .8), rough=.8, metal=0, emit=0):
    """for previews and bakes; the part before ':' is what the game sees"""
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name); m.use_nodes = True; b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
    b.inputs['Emission Color'].default_value = (*rgb, 1); b.inputs['Emission Strength'].default_value = emit
    if not m.node_tree.nodes.get('vc'):
        a = m.node_tree.nodes.new('ShaderNodeVertexColor'); a.name = 'vc'; a.layer_name = 'Col'; m.node_tree.links.new(a.outputs['Color'], b.inputs['Base Color'])
    b.inputs['Base Color'].default_value = (*rgb, 1); return m

def paint(o, fn):
    """fn(centre of the face or corner position, normal) -> r, g, b (0..1, sRGB). Per corner."""
    me = o.data; a = me.color_attributes.get('Col') or me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER')
    for p in me.polygons:
        for l in p.loop_indices: a.data[l].color_srgb = (*fn(me.vertices[me.loops[l].vertex_index].co, p.normal), 1)

def bake_ao(objs, strength=.75, samples=32, distance=.5, also=()):
    """also: objects that throw occlusion but are not baked"""
    s = bpy.context.scene; s.render.engine = 'CYCLES'; s.cycles.samples = samples; s.cycles.device = 'CPU'
    if not s.world: s.world = bpy.data.worlds.new('w')
    s.world.light_settings.distance = distance; s.render.bake.target = 'VERTEX_COLORS'
    for o in objs:
        me = o.data; old = me.color_attributes.get('Col')
        base = np.ones(len(me.loops) * 4, 'f4')
        if old: old.data.foreach_get('color_srgb', base)
        t = me.color_attributes.new('AO', 'BYTE_COLOR', 'CORNER'); me.color_attributes.active_color = t
        bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
        if not me.materials: me.materials.append(material('plain'))
        bpy.ops.object.bake(type='AO')
        t = me.color_attributes['AO']; ao = np.zeros(len(me.loops) * 4, 'f4'); t.data.foreach_get('color', ao); k = 1 - strength * (1 - np.sqrt(np.clip(ao.reshape(-1, 4)[:, :1], 0, 1)))
        b = base.reshape(-1, 4); b[:, :3] *= k; me.color_attributes.remove(t)
        old = me.color_attributes.get('Col') or me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER'); old.data.foreach_set('color_srgb', b.reshape(-1)); me.color_attributes.active_color = old

def preview(objs, png, size=640, angle=(75, 25), samples=24, zoom=1.0):
    """renders the objects (all others hidden) with Cycles from the front left; angle: degrees down from above, degrees around"""
    from mathutils import Vector, Euler
    s = bpy.context.scene; hid = [(o, o.hide_render) for o in s.objects]
    for o in s.objects: o.hide_render = o not in objs and o.type == 'MESH'
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]; c = (Vector(map(min, zip(*pts))) + Vector(map(max, zip(*pts)))) / 2; r = max((p - c).length for p in pts)
    cd = bpy.data.cameras.new('pv'); cam = bpy.data.objects.new('pv', cd); s.collection.objects.link(cam); cam.rotation_euler = Euler((math.radians(angle[0]), 0, math.radians(angle[1]))); cam.location = c + cam.rotation_euler.to_matrix() @ Vector((0, 0, r * 3.6 / zoom)); cd.lens = 60; s.camera = cam
    ld = bpy.data.lights.new('pv', 'SUN'); ld.energy = 3.2; ld.angle = .15; li = bpy.data.objects.new('pvl', ld); s.collection.objects.link(li); li.rotation_euler = (math.radians(50), 0, math.radians(angle[1] - 40))
    w = s.world or bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; bg = w.node_tree.nodes.get('Background') or w.node_tree.nodes.new('ShaderNodeBackground'); bg.inputs[0].default_value = (.5, .55, .65, 1); bg.inputs[1].default_value = .7
    s.render.engine = 'CYCLES'; s.cycles.samples = samples; s.cycles.use_denoising = True; s.render.resolution_x = s.render.resolution_y = size; s.view_settings.view_transform = 'Standard'; s.render.film_transparent = False; s.render.filepath = os.path.abspath(png); bpy.ops.render.render(write_still=True)
    for o in (cam, li): bpy.data.objects.remove(o)
    for o, h in hid: o.hide_render = h
