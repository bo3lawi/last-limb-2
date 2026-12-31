"""ui/logo: LAST LIMB II, letters of Pirata One as solid iron, cut through by a sword. 512 x 256 with alpha."""
import ui_models as um
from ui_models import *
FONT = os.path.join(ll.ROOT, 'fonts/data_PirataOne-Regular.ttf')

def word(s, size, y, depth=.16, bev=.022, space=1.02):
    c = bpy.data.curves.new(s, 'FONT'); c.body = s; c.font = bpy.data.fonts.load(FONT, check_existing=True); c.size = size; c.align_x = 'CENTER'; c.extrude = depth; c.bevel_depth = bev; c.bevel_resolution = 0; c.resolution_u = 3; c.space_character = space
    o = bpy.data.objects.new(s, c); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.update(); me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o); bm = bmesh.new(); bm.from_mesh(me); bpy.data.meshes.remove(me); bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-4); bm.transform(Matrix.Translation((0, y, 0))); return bm

def half(bm, p, n, inner):
    """what lies on the side n points to, closed with a raw face"""
    b = bm.copy(); r = bmesh.ops.bisect_plane(b, geom=b.verts[:] + b.edges[:] + b.faces[:], plane_co=p, plane_no=n, clear_inner=True); e = [x for x in r['geom_cut'] if isinstance(x, bmesh.types.BMEdge)]; f = bmesh.ops.triangle_fill(b, use_beauty=True, edges=e, normal=[-x for x in n])
    for q in f['geom']:
        if isinstance(q, bmesh.types.BMFace): q.material_index = 2
    return b

def mat(name, col, rough, metal, bump=.4, scale=9, worn=None, emit=0):
    m = bpy.data.materials.new(name); m.use_nodes = True; N = m.node_tree.nodes; L = m.node_tree.links; b = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); b.inputs['Metallic'].default_value = metal; b.inputs['Roughness'].default_value = rough
    t = N.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value = scale; t.inputs['Detail'].default_value = 5; g = N.new('ShaderNodeTexCoord'); L.new(g.outputs['Object'], t.inputs['Vector'])
    r = N.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position = .32; r.color_ramp.elements[1].position = .68; r.color_ramp.elements[0].color = (*[c * .55 for c in col], 1); r.color_ramp.elements[1].color = (*(worn or col), 1); L.new(t.outputs[0], r.inputs[0]); L.new(r.outputs[0], b.inputs['Base Color'])
    v = N.new('ShaderNodeTexVoronoi'); v.inputs['Scale'].default_value = scale * 1.1; L.new(g.outputs['Object'], v.inputs['Vector']); u = N.new('ShaderNodeBump'); u.inputs['Strength'].default_value = bump; u.inputs['Distance'].default_value = .03; L.new(v.outputs[0], u.inputs['Height']); L.new(u.outputs[0], b.inputs['Normal'])
    if emit: b.inputs['Emission Color'].default_value = (*col, 1); b.inputs['Emission Strength'].default_value = emit
    return m

def fade(name, y0, y1, low, high, rough=.45, metal=.25):
    """painted from low (at height y0) to high, with a little hammering"""
    m = mat(name, high, rough, metal, .22, 8); T = m.node_tree; N = T.nodes; b = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); g = N.new('ShaderNodeTexCoord'); x = N.new('ShaderNodeSeparateXYZ'); T.links.new(g.outputs['Object'], x.inputs[0]); r = N.new('ShaderNodeMapRange'); r.inputs[1].default_value = y0; r.inputs[2].default_value = y1; T.links.new(x.outputs[1], r.inputs[0])
    c = N.new('ShaderNodeValToRGB'); c.color_ramp.elements[0].color = (*low, 1); c.color_ramp.elements[1].color = (*high, 1); T.links.new(r.outputs[0], c.inputs[0]); old = b.inputs['Base Color'].links[0].from_socket; k = N.new('ShaderNodeMix'); k.data_type = 'RGBA'; k.blend_type = 'MULTIPLY'; k.inputs[0].default_value = .35; T.links.new(c.outputs[0], k.inputs[6]); T.links.new(old, k.inputs[7]); T.links.new(k.outputs[2], b.inputs['Base Color']); return m

def bloody(m, p, n, wide=.20):
    """red along the cut, running down below it"""
    T = m.node_tree; N = T.nodes; L = T.links; b = next(q for q in N if q.type == 'BSDF_PRINCIPLED'); g = N.new('ShaderNodeTexCoord'); v = N.new('ShaderNodeVectorMath'); v.operation = 'DOT_PRODUCT'; v.inputs[1].default_value = n; L.new(g.outputs['Object'], v.inputs[0])
    mp = N.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value = (5.5, .55, 1); L.new(g.outputs['Object'], mp.inputs[0]); t = N.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value = 1; t.inputs['Detail'].default_value = 1; L.new(mp.outputs[0], t.inputs['Vector'])
    def op(o, a, c, d=0):
        k = N.new('ShaderNodeMath'); k.operation = o
        for i, x in enumerate((a, c)):
            if isinstance(x, (int, float)): k.inputs[i].default_value = x
            else: L.new(x, k.inputs[i])
        return k.outputs[0]
    h = op('SUBTRACT', v.outputs['Value'], p.dot(n)); down_ = op('MULTIPLY', h, -1); run = op('MULTIPLY', op('MAXIMUM', op('SUBTRACT', t.outputs[0], .40), 0), 3.4)
    lim = op('ADD', op('MULTIPLY', op('GREATER_THAN', down_, 0), run), .05); f = op('LESS_THAN', op('ABSOLUTE', h, 0), lim); old = b.inputs['Base Color'].links[0].from_socket; k = N.new('ShaderNodeMix'); k.data_type = 'RGBA'; L.new(f, k.inputs[0]); L.new(old, k.inputs[6]); k.inputs[7].default_value = (.40, .005, .005, 1); L.new(k.outputs[2], b.inputs['Base Color'])
    oldr = b.inputs['Roughness'].default_value; r = N.new('ShaderNodeMix'); L.new(f, r.inputs[0]); r.inputs[2].default_value = oldr; r.inputs[3].default_value = .42; L.new(r.outputs[0], b.inputs['Roughness'])

def main():
    s = bpy.context.scene
    face = fade('face', -.5, 1.15, (.50, .11, .015), (1.0, .74, .36)); side = mat('side', (.075, .004, .004), .6, 0, .4, 6, (.13, .006, .006)); raw = mat('raw', (1.0, .34, .06), .5, 0, 0, 5, (1, .50, .14), .9)
    gold = fade('gold', -1.6, -.95, (.60, .28, .05), (1.0, .72, .28), .35, .6); edge = mat('edge', (.95, .80, .52), .35, .6, .15, 8, (1, .92, .72)); redd = fade('redd', -1.62, -.85, (.22, .006, .006), (.78, .05, .03))
    A = 7.5; d = Vector((cos(math.radians(A)), sin(math.radians(A)), 0)); n = Vector((-d.y, d.x, 0)); p = Vector((0, .40, 0)); obs = []; bloody(face, p, n)
    for txt, size, y, sp in (('LAST LIMB', 2.42, -.40, .97),):
        bm = word(txt, size, y, space=sp)
        for f in bm.faces: f.material_index = 0 if abs(f.normal.z) > .95 else 3 if abs(f.normal.z) > .3 else 1
        for sgn, mv, ro in ((1, d * -.07 + n * .13, .7), (-1, d * .07 - n * .13, -.7)):
            h = half(bm, p, n * sgn, None); me = bpy.data.meshes.new('h'); h.to_mesh(me); o = bpy.data.objects.new('h', me); s.collection.objects.link(o)
            for m in (face, side, raw, edge): me.materials.append(m)
            o.matrix_world = Matrix.Translation(mv) @ Matrix.Rotation(math.radians(ro), 4, 'Z'); obs.append(o)
    bm = word('II', 1.25, -1.72, .14, .02, 1.02)
    for f in bm.faces: f.material_index = 0 if abs(f.normal.z) > .95 else 2 if abs(f.normal.z) > .3 else 1
    me = bpy.data.meshes.new('ii'); bm.to_mesh(me); o = bpy.data.objects.new('ii', me); s.collection.objects.link(o); me.materials.append(redd); me.materials.append(side); me.materials.append(edge); obs.append(o)
    # wings of iron beside the number
    for sx in (1, -1):
        w = plate([(sx * x, y) for x, y in ((.50, -1.24), (.72, -1.12), (.98, -1.20), (2.1, -1.19), (2.75, -1.10), (2.1, -1.29), (1.35, -1.34), (1.10, -1.50), (.86, -1.38), (.58, -1.44))][::sx], -.06, .08, 'p_iron', (.4, .4, .45)).bevel(.022); me = bpy.data.meshes.new('w'); w.bm.to_mesh(me); o = bpy.data.objects.new('w', me); s.collection.objects.link(o); me.materials.append(gold); obs.append(o)
            # the sword lies in the gap, its point to the right
    sw = load('weapon/longsword'); L = [v.co.y for v in sw.data.vertices]; k = 7.15 / (max(L) - min(L)); mid = (max(L) + min(L)) / 2
    sw.matrix_world = Matrix.Translation(p + d * .02 + Vector((0, 0, .02))) @ Matrix.Rotation(math.radians(A - 90), 4, 'Z') @ Matrix.Diagonal((k * .62, k, k * .9, 1)) @ Matrix.Rotation(math.radians(90), 4, 'Y') @ Matrix.Translation((0, -mid, 0)); obs.append(sw)
    for o in s.objects: o.hide_render = o.type == 'MESH' and o not in obs
    cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); s.collection.objects.link(cam); s.camera = cam; cd.lens = 85; cam.location = (0, -2.35, 17.3); cam.rotation_euler = (math.radians(7.6), 0, 0); cd.sensor_width = 36
    def area(loc, size, en, col):
        l = bpy.data.lights.new('a', 'AREA'); l.size = size; l.energy = en; l.color = col; o = bpy.data.objects.new('a', l); s.collection.objects.link(o); o.location = loc; o.rotation_euler = (Vector((0, 0, 0)) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    area((-5, 6, 6), 3, 760, (1, .84, .64)); area((6, -4, 4), 4, 170, (.50, .66, 1)); area((0, 7, 1.5), 6, 330, (1, .75, .5)); area((0, 0, 14), 9, 210, (1, .95, .9))
    wd = bpy.data.worlds.new('w'); s.world = wd; wd.use_nodes = True; bg = wd.node_tree.nodes.get('Background') or wd.node_tree.nodes.new('ShaderNodeBackground'); bg.inputs[0].default_value = (.26, .28, .36, 1); bg.inputs[1].default_value = .55
    s.render.engine = 'CYCLES'; s.cycles.samples = 24; s.cycles.max_bounces = 3; s.cycles.use_denoising = True; s.render.threads_mode = 'FIXED'; s.render.threads = 3; s.render.resolution_x, s.render.resolution_y = 1536, 768; s.view_settings.view_transform = 'Standard'; s.render.film_transparent = True; s.render.image_settings.color_mode = 'RGBA'; s.render.filepath = U.SRC + '/ui_logo_raw.png'; bpy.ops.render.render(write_still=True)
    a = np.asarray(U.Image.open(U.SRC + '/ui_logo_raw.png').convert('RGBA'), 'f4') / 255; k = 3; m = a[..., 3]; D = U.dist(m, 24) / k; sh = U.shadow(m, 0, 4 * k, 4 * k); o = U.over(U.empty(1536, 768), (.02, .01, .015), sh * .75); o = U.over(o, (.045, .03, .035), np.clip((2.6 - D) * k * .6 + .5, 0, 1) * .97)
    c = np.clip(a[..., :3] * 1.10, 0, 1); o = U.over(o, c, m)
    if os.environ.get('LOGO_OUT'): U.Image.fromarray((np.clip(o, 0, 1) * 255).astype('u1')).save(os.environ['LOGO_OUT']); return      # large, for the cover
    o = U.down(o, k); U.save('logo', o, 'RGB5A3'); U.png('ui_logo.png', U.view(o, (.30, .32, .36), 2))
if __name__ == '__main__': main()
