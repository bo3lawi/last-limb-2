"""Shows what a remote really sent during the guided calibration: python3 tools/readrec.py lastlimb.rec"""
import struct, sys
d = open(sys.argv[1], 'rb').read()
n = struct.unpack('>I', d[4:8])[0]
R = [struct.unpack('>I6hBBH', d[64 + i * 20:84 + i * 20]) for i in range(n)]
print(d[:4], n, 'reports, calibration', d[8:40].hex(), 'unit', d[40:50].hex())
g = sorted(((b[0] - a[0]) & 0xffffffff) / 1000 for a, b in zip(R, R[1:]))
T = ((R[-1][0] - R[0][0]) & 0xffffffff) / 1e6
print('%.1f s, %.1f reports/s, gaps in ms:' % (T, n / T), ' '.join('%d%%=%.1f' % (p, g[min(len(g) - 1, len(g) * p // 100)]) for p in (1, 10, 25, 50, 75, 90, 95, 99, 100)))
for s in sorted({r[8] for r in R}):
    q = [r for r in R if r[8] == s]
    print('step', s, len(q), 'peak deg/s', [round(max(abs(r[1 + k]) for r in q) / 17.4533) for k in range(3)], 'fast', sum(r[7] >> 1 & 7 != 0 for r in q), 'clipped', sum(r[7] >> 4 & 1 for r in q))
