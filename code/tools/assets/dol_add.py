#!/usr/bin/env python3
"""dol_add.py <program.dol> <file> <address> <new.dol>: puts a file into a program as one more data section, so that the loader
copies it to that address. (The linker keeps everything in one piece and would fill the 300 MB between MEM1 and MEM2 with zeros.)"""
import os, struct, sys

def main(dol, extra, at, dst):
    d = bytearray(open(dol, 'rb').read()); x = open(extra, 'rb').read(); at = int(at, 0)
    x += b'\0' * (-len(x) % 32); d += b'\0' * (-len(d) % 32)
    offs, sizes = struct.unpack('>18I', d[:72]), struct.unpack('>18I', d[144:216])
    free = [i for i in range(7, 18) if not offs[i] and not sizes[i]]          # 0 to 6 are code, 7 to 17 data
    if not free: sys.exit('dol_add: no data section is free')
    for base, v in ((0, len(d)), (72, at), (144, len(x))): struct.pack_into('>I', d, base + 4 * free[0], v)
    with open(dst + '.new', 'wb') as f: f.write(d + x)
    os.replace(dst + '.new', dst)

if __name__ == '__main__': main(*sys.argv[1:5])
