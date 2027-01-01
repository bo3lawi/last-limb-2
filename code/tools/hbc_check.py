#!/usr/bin/env python3
"""hbc_check.py <boot.dol>: would the Homebrew Channel take this program? The same rules as in its source (config.h, appentry.c, loader_reloc.c of fail0verflow/hbc)."""
import struct, sys
LO, HI = 0x80003400, 0x81330000 - 1 - 1024
d = open(sys.argv[1], 'rb').read(); h = struct.unpack('>57I', d[:228]); bad = []
if len(d) > HI - LO: bad.append('file is too big')
for i in range(18):
    at, to, n = h[i], h[18 + i], h[36 + i]
    if not n: continue
    if at + n > len(d): bad.append('section %d is cut off' % i)
    if to < LO or to + n > HI: bad.append('section %d lies at %08x to %08x' % (i, to, to + n))
if h[54] + h[55] > HI: bad.append('bss ends at %08x' % (h[54] + h[55]))
if not LO <= h[56] < HI: bad.append('entry %08x' % h[56])
print('%d of %d bytes, memory up to %08x of %08x: %s' % (len(d), HI - LO, h[54] + h[55], HI, ', '.join(bad) or 'good')); sys.exit(bool(bad))
