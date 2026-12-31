#!/usr/bin/env python3
"""pak.py <folder> <pack> [snd|rest]: collects all files of assets/out into one pack for the program (only Python's own modules).
snd: the sounds, as they are and each at a multiple of 32, since they are played from where they lie, and the long levels of the story (arena/w*, sky/w*), deflated; rest: all others.
Big endian: 'LLPK', u32 count, u32 bytes of names; entries sorted by name: u32 name, u32 data (both from the start), u32 packed, u32 raw size;
the names, each ended by 0; then the data, raw deflate, or stored when packed == raw. Every entry begins at a multiple of 4."""
import os, struct, sys, zlib

def main(src, dst, what=''):
    files = {}
    for d, _, names in os.walk(src):
        for n in names:
            if n.endswith(('.mesh', '.tex', '.snd', '.txt')): p = os.path.join(d, n); r = os.path.relpath(p, src).replace(os.sep, '/'); files.update({r: p} if what in ('', 'snd' if r.startswith(('snd/', 'arena/w', 'sky/w')) else 'rest') else {})
    order = sorted(files, key=lambda s: s.encode())
    names = b''; at = []
    for n in order: at.append(len(names)); names += n.encode() + b'\0'
    names += b'\0' * (-len(names) % 4)
    names += b'\0' * (-(12 + 16 * len(order) + len(names)) % 32); base = 12 + 16 * len(order) + len(names); index = b''; data = []; pos = base; raw = 0; kinds = {}
    for n, a in zip(order, at):
        r = open(files[n], 'rb').read(); c = zlib.compressobj(9, zlib.DEFLATED, -15, 9); z = c.compress(r) + c.flush()
        if len(z) >= len(r) or n.startswith('snd/'): z = r
        index += struct.pack('>4I', 12 + 16 * len(order) + a, pos, len(z), len(r))
        z += b'\0' * (-len(z) % (32 if what == 'snd' else 4)); data.append(z); pos += len(z); raw += len(r)
        k = n.split('/')[0] if '/' in n else n; kinds[k] = kinds.get(k, 0) + len(z)
    if what == 'snd' and pos + 32 > 26 << 20: sys.exit('sounds and levels are bigger than their 26 MB, see SND_AT in the Makefile')
    os.makedirs(os.path.dirname(os.path.abspath(dst)), exist_ok=True)
    with open(dst + '.new', 'wb') as f: f.write(struct.pack('>4sII', b'LLPK', len(order), len(names)) + index + names + b''.join(data) + b'\0' * 32)
    os.replace(dst + '.new', dst)
    print('%s: %d files, %d KB packed, %d KB raw (%s)' % (dst, len(order), pos // 1024, raw // 1024, ', '.join('%s %d' % (k, v // 1024) for k, v in sorted(kinds.items(), key=lambda x: -x[1])[:12])))

if __name__ == '__main__': main(*sys.argv[1:4])
