"""Prints what a Nunchuk sent, from Wii/shared2/lastlimb.nun, which the game writes on every pause. python readnun.py file"""
import struct, sys
d = open(sys.argv[1], 'rb').read(); assert d[:4] == b'LLN1'
pad, frames, mp, nc = struct.unpack('>4I', d[4:20]); h = lambda a, n: d[a:a + n].hex()
print('remote', pad + 1, 'extension reports', frames, 'motion', mp, 'nunchuk', nc)
print('names: extension', h(20, 6), 'motion plus', h(26, 6), 'together', h(32, 6), ' stored calibration', h(38, 16), ' motion plus on', d[54], ' tries', d[55])
f = struct.unpack('>12f', d[56:104]); print('stick x %.2f..%.2f y %.2f..%.2f' % f[:4], ' tilt up %.2f..%.2f side %.2f..%.2f rad' % f[4:8], ' weight at rest %.2f most %.2f g' % f[8:10], ' per second: motion %.0f nunchuk %.0f' % f[10:12])
for name, a, n in (('first', 104, min(frames, 256)), ('last', 104 + 2048, max(0, min(frames - 256, 256)))):
    print(name); [print(' ', d[a + i * 8:a + i * 8 + 6].hex(' '), 'motion' if d[a + i * 8 + 5] & 2 else 'nunchuk', d[a + i * 8 + 6], 'ms') for i in range(0, n if len(sys.argv) > 2 else min(n, 6))]
