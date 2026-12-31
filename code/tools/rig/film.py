#!/usr/bin/env python3
"""film.py <id> <scenes, comma> <out.png> [weapon]: plays scenes of source/film.cpp in Dolphin and joins 7 pictures of each into a row."""
import os, re, subprocess, sys
rid, scenes, out = sys.argv[1:4]; weapon = sys.argv[4] if len(sys.argv) > 4 else None
src = open('source/finisher.cpp').read(); types = re.findall(r'\{"[^"]+", ([\d.]+)f, ([\d.]+)f,', src)
frames = []
for n, k in enumerate(int(x) for x in scenes.split(',')):
    if k < 17:
        dur, hit = map(float, types[k]); at = [40 + int(60 * t) for t in (hit * .45, hit - .06, hit + .035, hit + .14, (hit + dur) / 2 + .06, dur - .05, dur + .35)]
    else: at = [40, 44, 48, 54, 62, 74, 100]
    frames += [n * 140 + a for a in sorted(set(at))]
env = dict(os.environ, TILE='7x', GEO='%s+2+2' % os.environ.get('SIZE', '232x'), XTRA='-DLL_HOLD=10 -DLL_FILM=%s%s %s' % (scenes, ' -DLL_FILM_WEAPON=' + weapon if weapon else '', os.environ.get('XTRA', '')))
subprocess.run(['tools/rig/pic.sh', rid, '8', ','.join(map(str, frames)), '3', out], env=env)
