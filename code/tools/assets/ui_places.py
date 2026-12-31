"""ui/places.tex: a small picture of every arena for doors, lists and maps, cut from pictures of the game itself.
First tools/rig/show.sh <id> 2 <folder> (views `menu` are used), then ui_places.py <folder>. One cell is 168 x 120, named as the arena."""
import sys, numpy as np
from PIL import Image, ImageFilter
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import ui_lib, ll
# name: middle of the cut (0..1), its height as a share of the picture
CUT = dict(pit=(.56, .5, .86), yard=(.36, .50, .92), forest=(.42, .5, .9), bridge=(.36, .46, .92), crypt=(.62, .46, .92), snow=(.60, .5, .94), colosseum=(.55, .5, .94), forge=(.56, .55, .9), throne=(.52, .5, .98))
W, H = 168, 120; A = np.zeros((368, 512, 3), 'f4'); rows = []
for i, (n, (cx, cy, k)) in enumerate(CUT.items()):
    p = Image.open('%s/%s_menu.png' % (sys.argv[1], n)).convert('RGB'); h = p.height * k; w = h * W / H; x = min(max(cx * p.width - w / 2, 0), p.width - w); y = min(max(cy * p.height - h / 2, 0), p.height - h)
    a = np.asarray(p.crop((int(x), int(y), int(x + w), int(y + h))).resize((W, H), Image.LANCZOS).filter(ImageFilter.UnsharpMask(1, 60, 2)), 'f4') / 255
    if n in ('forest', 'crypt', 'forge'): a = a ** .82      # a dark place still has to be seen on a small picture
    X, Y = i % 3 * 171, i // 3 * 123; A[Y:Y + H, X:X + W] = a; rows.append((n, X, Y, W, H))
ui_lib.save('places', A, 'CMPR')
with open(ll._path('ui/places', '.txt'), 'w') as f: f.write('# ui/places.tex: name x y w h in dots; pictures of the arenas (ui_places.py)\n' + ''.join('%s %d %d %d %d\n' % r for r in rows))
