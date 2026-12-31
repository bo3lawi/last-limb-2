import sys
from PIL import Image, ImageDraw
rows = []; 
for l in open(sys.argv[1]):
    p = l.split()
    if p[0] == 'F': rows.append((float(p[1]), int(p[2]), []))
    elif p[0] == 'B': rows[-1][2].append((int(p[1]), [float(x) for x in p[2:]]))
S = 95; W = 200; H = 210; ys = sorted({r[0] for r in rows}); im = Image.new('RGB', (W * 9, H * len(ys) * 2), 'white'); d = ImageDraw.Draw(im)
for y, n, bs in rows:
    for view in (0, 1):
        ox = n * W + W // 2; oy = (ys.index(y) * 2 + view + 1) * H - 12; d.line((ox - 90, oy, ox + 90, oy), fill='#bbb')
        for b, c in bs:
            left = b in LEFT if (LEFT := (3, 5, 7, 9)) else 0
            col = '#888' if b == 20 else '#111' if b < 3 else '#d22' if left else '#26c'
            q = [(ox + (-c[k + 2] if view == 0 else c[k]) * S, oy - c[k + 1] * S) for k in (0, 3)]; d.line(q, fill=col, width=3 if b == 20 else 9 if b < 3 else 6)
im.save(sys.argv[2])
