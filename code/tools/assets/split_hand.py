#!/usr/bin/env python3
"""split_hand.py: takes the hands off the forearms, so that the game can bend the wrists (wrist() in people.cpp, dress.cpp).
<set>/farm_l.mesh -> farm_l.mesh + hand_l.mesh, for all of body/ and armor/; run it once after chars_all.sh, then far.py. Only Python and numpy."""
import glob, os, struct, sys
import numpy as np
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../assets/out'); WRIST = .872
V = np.dtype([('p', '>f4', 3), ('r', 'V12')])
def read(f):
    d = open(f, 'rb').read(); nv, np_, ni, fl = struct.unpack('>HHII', d[4:16]); assert d[:4] == b'LLM2' and not fl & 1
    parts = [struct.unpack('>24sII', d[40 + 32 * k:72 + 32 * k]) for k in range(np_)]; o = 40 + 32 * np_
    return np.frombuffer(d, V, nv, o), np.frombuffer(d, '>u2', ni, o + 24 * nv).reshape(-1, 3), parts
def write(f, v, tris):
    """tris: [(material, triangles)]"""
    vs = []; idx = []; sub = []; base = ni = 0
    for m, t in tris:
        if not len(t): continue
        u, inv = np.unique(t.reshape(-1), return_inverse=True); vs.append(v[u]); idx.append(inv.reshape(-1) + base); sub.append((m, ni, t.size)); base += len(u); ni += t.size
    a = np.concatenate(vs).astype(V); lo = a['p'].min(0); hi = a['p'].max(0)
    with open(f, 'wb') as o:
        o.write(struct.pack('>4sHHII6f', b'LLM2', base, len(sub), ni, 0, *lo, *hi))
        for m, a0, c in sub: o.write(struct.pack('>24sII', m, a0, c))
        o.write(a.tobytes()); o.write(np.concatenate(idx).astype('>u2').tobytes())
    return ni // 3
def shells(v, t):
    """number of the connected piece of every triangle, corners at the same place count as one"""
    _, w = np.unique(np.round(v['p'].astype('f8'), 4), axis=0, return_inverse=True); w = w.reshape(-1); up = list(range(w.max() + 1))
    def top(i):
        while up[i] != i: up[i] = up[up[i]]; i = up[i]
        return i
    for a, b, c in w[t]: a, b, c = top(a), top(b), top(c); up[b] = a; up[top(c)] = a
    return np.array([top(i) for i in w[t[:, 0]]])
for f in sorted(glob.glob(OUT + '/body/*/farm_?.mesh') + glob.glob(OUT + '/armor/*/farm_?.mesh')):
    h = f.replace('farm_', 'hand_')
    if os.path.exists(h): continue
    v, t, parts = read(f); s = shells(v, t); hand = np.zeros(len(t), bool); note = []
    for k in np.unique(s):
        q = v['p'][t[s == k].reshape(-1)]; y0, y1 = q[:, 1].min(), q[:, 1].max(); is_ = (y0 + y1) / 2 < WRIST and y1 < .960; hand[s == k] = is_; note.append('%s%.3f..%.3f(%d)' % ('H' if is_ else '-', y0, y1, (s == k).sum()))
    if '-v' in sys.argv: print(os.path.relpath(f, OUT), ' '.join(note)); 
    if '-n' in sys.argv: continue
    A = []; B = []
    for m, a, c in parts: r = np.arange(a // 3, (a + c) // 3); A.append((m, t[r[~hand[r]]])); B.append((m, t[r[hand[r]]]))
    if not hand.any() or hand.all(): print('whole', f); continue
    print(os.path.relpath(f, OUT), write(f, v, A), write(h, v, B))
