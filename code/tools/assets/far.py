#!/usr/bin/env python3
"""far.py [folder]: for every model that stands about in numbers (bodies, heads, armour, weapons ...) and for the arenas with a polished floor a coarser list of triangles, assets/out/far/<name>.
It uses the corners of the model itself (corners move onto a neighbour, the cheapest first, by the error of the planes around them), so it costs little memory.
The game draws it in shadows, in the polished floor and far away (mesh.cpp). Only Python's own modules; run it again after a model has changed.
Big endian: 'LLFR', u32 parts; per part u32 first, u32 count; then the u16 numbers of the corners."""
import glob, heapq, os, struct, sys

def coarse(P, C, tri, keep):
    """P: places, C: corner -> number of its place, tri: [part, a, b, c] in corners; keep: how many triangles shall stay"""
    n = len(P); Q = [[0.] * 10 for _ in P]; T = []; at = [set() for _ in P]
    def plane(a, b, c):
        a, b, c = P[a], P[b], P[c]; u = [b[i] - a[i] for i in range(3)]; v = [c[i] - a[i] for i in range(3)]
        m = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]); l = (m[0] ** 2 + m[1] ** 2 + m[2] ** 2) ** .5
        return (m[0] / l, m[1] / l, m[2] / l, l) if l > 1e-12 else None
    def add(k, m, d, w):
        q = Q[k]; e = (m[0], m[1], m[2], d); j = 0
        for x in range(4):
            for y in range(x, 4): q[j] += w * e[x] * e[y]; j += 1
    def err(q, p):
        x, y, z = p; return q[0] * x * x + 2 * q[1] * x * y + 2 * q[2] * x * z + 2 * q[3] * x + q[4] * y * y + 2 * q[5] * y * z + 2 * q[6] * y + q[7] * z * z + 2 * q[8] * z + q[9]
    edge = {}
    for t in tri:
        k = [C[x] for x in t[1:]]
        if len(set(k)) < 3: continue
        i = len(T); T.append(list(t)); m = plane(*k)
        for x in k: at[x].add(i)
        if m:
            for x in k: add(x, m, -sum(m[j] * P[x][j] for j in range(3)), m[3])
        for x, y in ((0, 1), (1, 2), (2, 0)): edge.setdefault((min(k[x], k[y]), max(k[x], k[y])), []).append((i, m))
    for (a, b), l in edge.items():       # an open border stays where it is: a plane that stands upright on it
        if len(l) != 1 or not l[0][1]: continue
        m = l[0][1]; e = [P[b][i] - P[a][i] for i in range(3)]; u = (e[1] * m[2] - e[2] * m[1], e[2] * m[0] - e[0] * m[2], e[0] * m[1] - e[1] * m[0]); s = (u[0] ** 2 + u[1] ** 2 + u[2] ** 2) ** .5
        if s < 1e-12: continue
        u = [x / s for x in u]; d = -sum(u[j] * P[a][j] for j in range(3))
        for x in (a, b): add(x, u, d, 4 * s * s)
    near = [set() for _ in P]
    for a, b in edge: near[a].add(b); near[b].add(a)
    age = [0] * n; heap = []
    def offer(a, b):
        q = [x + y for x, y in zip(Q[a], Q[b])]; l = sum((P[a][i] - P[b][i]) ** 2 for i in range(3))
        heapq.heappush(heap, (max(err(q, P[b]), 0) + 1e-7 * l, a, b, age[a], age[b]))
    for a, b in edge: offer(a, b); offer(b, a)
    left = len(T); alive = [True] * len(T)
    while left > keep and heap:
        _, a, b, x, y = heapq.heappop(heap)
        if age[a] != x or age[b] != y or age[a] < 0 or age[b] < 0: continue
        bad = False
        for i in at[a]:                  # nothing may turn over
            k = [C[c] for c in T[i][1:]]
            if b in k: continue
            m = plane(*k); w = plane(*[b if c == a else c for c in k])
            if not w or (m and m[0] * w[0] + m[1] * w[1] + m[2] * w[2] < .25): bad = True; break
        some = next((c for i in at[b] for c in T[i][1:] if C[c] == b), None)
        if bad or some is None: continue
        swap = {}                        # which corner at b goes on for a corner at a: the one in a triangle of both, best of the same part
        for i in at[a] & at[b]:
            t = T[i]; ca = next(c for c in t[1:] if C[c] == a); cb = next(c for c in t[1:] if C[c] == b); swap.setdefault((t[0], ca), cb); swap.setdefault(t[0], cb)
        for i in list(at[a]):
            t = T[i]
            if any(C[c] == b for c in t[1:]):
                alive[i] = False; left -= 1
                for c in t[1:]: at[C[c]].discard(i)
                continue
            for j in (1, 2, 3):
                if C[t[j]] == a: t[j] = swap.get((t[0], t[j]), swap.get(t[0], some))
            at[b].add(i)
        at[a].clear(); Q[b] = [x + y for x, y in zip(Q[a], Q[b])]; age[a] = -1; age[b] += 1
        for c in near[a]:
            if c != b and age[c] >= 0: near[c].discard(a); near[c].add(b); near[b].add(c)
        near[b].discard(a)
        for c in near[b]:
            if age[c] >= 0: offer(b, c); offer(c, b)
    return [t for i, t in enumerate(T) if alive[i]]

def one(src, dst, share):
    d = open(src, 'rb').read(); nv, np = struct.unpack('>HH', d[4:8]); ni, flags = struct.unpack('>II', d[8:16]); st = 28 if flags & 1 else 24; q = 40
    part = [struct.unpack('>II', d[q + 32 * k + 24:q + 32 * k + 32]) for k in range(np)]; q += 32 * np
    seen = {}; P = []; C = []
    for i in range(nv):
        p = struct.unpack('>3f', d[q + i * st:q + i * st + 12]); k = tuple(round(x * 20000) for x in p)
        if k not in seen: seen[k] = len(P); P.append(p)
        C.append(seen[k])
    idx = struct.unpack('>%dH' % ni, d[q + nv * st:q + nv * st + ni * 2]); tri = [(k, *idx[i:i + 3]) for k, (f, c) in enumerate(part) for i in range(f, f + c, 3)]
    out = coarse(P, C, tri, int(len(tri) * share)); head = b''; body = []
    for k in range(np): l = [c for t in out if t[0] == k for c in t[1:]]; head += struct.pack('>II', len(body), len(l)); body += l
    os.makedirs(os.path.dirname(dst), exist_ok=True); open(dst, 'wb').write(b'LLFR' + struct.pack('>I', np) + head + struct.pack('>%dH' % len(body), *body))
    return len(tri), len(out)

if __name__ == '__main__':
    from multiprocessing import Pool
    o = (sys.argv[1] if len(sys.argv) > 1 else 'assets/out') + '/'; jobs = []
    for kind in ('body', 'head', 'armor', 'helm', 'hair', 'beard', 'weapon', 'shield'):
        jobs += [(f, .40) for f in glob.glob(o + kind + '/**/*.mesh', recursive=True) if struct.unpack('>I', open(f, 'rb').read(12)[8:])[0] >= 180]
    ribs = {'body/skeleton/chest.mesh': .68, 'body/skeleton/pelvis.mesh': .5}      # thin bones: with fewer they vanish
    jobs = [(f, ribs.get(f[len(o):], s)) for f, s in jobs]
    jobs += [(f.replace('_floor', ''), .45) for f in glob.glob(o + 'arena/*_floor.mesh') if not os.path.basename(f).startswith('w')]
    with Pool(3) as p: r = p.starmap(one, [(f, o + 'far/' + f[len(o):], s) for f, s in jobs])
    print('%d models, %d triangles, far away %d' % (len(r), sum(a for a, _ in r), sum(b for _, b in r)))
