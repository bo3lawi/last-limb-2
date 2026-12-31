#!/usr/bin/env python3
"""captive_hand.py yaw,pitch yaw,pitch[@speed] ... : words for walk.cpp that lead the point of the sword slowly from place to place (degrees, speed in degrees a second, 45 usual).
A word that does not begin with a number is passed on: w30, s, L_ ..."""
import sys, math
at = None; out = []
for a in sys.argv[1:]:
    if not (a[0].isdigit() or a[0] == '-') or a == '-': out.append(a); continue
    p, _, v = a.partition('@'); v = float(v or 45); y, x = map(float, p.split(',')[:2]); r = 0
    if at is None: out.append('q%g,%g,%g w12' % (y, x, r))
    else:
        d = math.hypot(y - at[0], x - at[1]); n = max(1, round(d / v * 60 / 4))
        for i in range(1, n + 1): out.append('q%.1f,%.1f,%g w3' % (at[0] + (y - at[0]) * i / n, at[1] + (x - at[1]) * i / n, r))
    at = (y, x)
print(' '.join(out))
