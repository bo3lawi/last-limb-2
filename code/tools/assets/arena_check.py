"""Checks the exported arenas: sizes, names, places of fighters, and scenery that stands in the way without a block line.
/tmp/bl/v/bin/python tools/assets/arena_check.py [names]"""
import sys, os, glob, math
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ll
from arena_kit import readmesh, findmesh, findtex
def load(n):
    d = {}
    for l in open(os.path.join(ll.OUT, 'arena/%s.txt' % n)):
        w = l.split()
        if w and w[0][0] != '#': d.setdefault(w[0], []).append(w[1:])
    return d
def inside(d, x, z, m=0.):
    r = np.zeros(np.shape(x), bool)
    for b in d['bound']:
        v = [float(q) for q in b[1:]]; r |= (np.hypot(x - v[0], z - v[1]) < v[2] - m) if b[0] == 'circle' else ((x > v[0] + m) & (x < v[2] - m) & (z > v[1] + m) & (z < v[3] - m))
    return r
def main():
    mats = {l.split()[0] for f in (ll.OUT, '/home/user/wt/props/assets/out') for l in open(os.path.join(f, 'materials.txt')) if l.strip() and l[0] != '#'}; tex = {l.split()[0]: l.split()[1] for l in open(os.path.join(ll.OUT, 'materials.txt')) if l.strip() and l[0] != '#'}
    for n in sys.argv[1:] or [os.path.basename(p)[:-4] for p in sorted(glob.glob(os.path.join(ll.OUT, 'arena/*.txt')))]:
        d = load(n); bad = []; tris = 0; size = 0; used = set(); near = []
        files = ['arena/%s' % n] + [m[0] for m in d['mesh'] if m[0] != 'arena/%s' % n] + [s[0] for s in d.get('sky', [])]
        for m in files:
            p = os.path.join(ll.OUT, m + '.mesh'); size += os.path.getsize(p); parts, _ = readmesh(p)
            for mm, P, N, C, T, _ in parts:
                tris += len(P); used.add(mm.split('.')[0])
                if not m.startswith('sky') and 'mist' not in mm and 'shaft' not in mm and 'puff' not in mm and mm != 'a_leaf': near.append(P)
                if not np.isfinite(P).all(): bad.append('not finite: ' + m)
        for l in d.get('lightmap', []): size += os.path.getsize(os.path.join(ll.OUT, l[0] + '.tex'))
        t = sum(os.path.getsize(findtex(tex[m])) for m in used if tex.get(m, '-') != '-' and findtex(tex[m])); bad += ['no material ' + m for m in used - mats]; bad += ['no prop ' + p[0] for p in d.get('prop', []) if not findmesh(p[0])]; pt = sum(sum(len(q[1]) for q in readmesh(findmesh(p[0]))[0]) for p in d.get('prop', []) if findmesh(p[0]))
        B = [[float(q) for q in b] for b in d.get('block', [])] + [[float(p[1]), float(p[3]), .75] for p in d.get('prop', [])]; blocked = lambda x, z, m: any(math.hypot(x - b[0], z - b[1]) < b[2] + m for b in B); hz = [[h[0]] + [float(q) for q in h[1:]] for h in d.get('hazard', [])]
        for s in d.get('spawn', []):
            x, z = float(s[1]), float(s[2])
            if not inside(d, x, z, .3): bad.append('outside: spawn ' + ' '.join(s))
            if blocked(x, z, .25): bad.append('in a block: spawn ' + ' '.join(s))
            for h in hz:
                if h[0] in ('fire', 'pit') and abs(x - h[1]) < h[3] / 2 + .4 and abs(z - h[2]) < h[4] / 2 + .4: bad.append('in a hazard: spawn ' + ' '.join(s))
        for k in ('title', 'sun', 'above', 'below', 'fog', 'bound', 'sound', 'view', 'gate', 'wall'):
            if k not in d: bad.append('no line ' + k)
        P = np.concatenate(near); c = P.mean(1); lo, hi = P[..., 1].min(1), P[..., 1].max(1); w = inside(d, c[:, 0], c[:, 2], .25) & (hi > .30) & (lo < 1.7); c = c[w]
        for b in B: c = c[np.hypot(c[:, 0] - b[0], c[:, 2] - b[1]) > b[2] + .15]
        spots = {}
        for x, y, z in c: spots.setdefault((round(x), round(z)), []).append(y)
        print('%-10s %5d triangles %5d KB (textures %4d KB, props %5d triangles) %s' % (n, tris, size // 1024, t // 1024, pt, ' | '.join(v[0] for v in d.get('view', []))))
        if spots: print('   in the way:', ' '.join('(%d,%d)x%d' % (*k, len(v)) for k, v in sorted(spots.items(), key=lambda q: -len(q[1]))[:14]))
        for b in bad: print('   !!', b)
main()
