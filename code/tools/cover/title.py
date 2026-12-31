"""The name in the game's letters, gold, cut through once. python title.py out.png"""
import sys, random, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
random.seed(3); W, H = 2400, 900
f = ImageFont.truetype('fonts/data_PirataOne-Regular.ttf', 700); m = Image.new('L', (W, H), 0); d = ImageDraw.Draw(m); d.text((W / 2, 660), 'Last Limb', font=f, fill=255, anchor='ms')
grad = Image.new('RGB', (1, H)); [grad.putpixel((0, y), tuple(round(a + (b - a) * min(1, max(0, (y - 130) / 560))) for a, b in zip((255, 240, 176), (226, 128, 30)))) for y in range(H)]; grad = grad.resize((W, H))
def edge(dx, dy): return ImageChops.subtract(m, ImageChops.offset(m, dx, dy))
face = grad.copy(); face.paste((255, 252, 226), mask=edge(7, 9)); face.paste((150, 62, 20), mask=edge(-7, -9))
def build(mask, img):
    o = Image.new('RGBA', (W, H)); fat = mask.filter(ImageFilter.MaxFilter(25)); big = Image.new('L', (W, H))
    for k in range(0, 34, 3): big = ImageChops.lighter(big, ImageChops.offset(fat, k // 3, k))
    o.paste((44, 10, 20, 255), mask=big); o.paste(img, mask=mask); return o
# the cut runs through Limb only
GAP = 1225; line = lambda x: 500 - (x - GAP) * .16
up = Image.new('L', (W, H)); ImageDraw.Draw(up).polygon([(0, 0), (W, 0), (W, line(W)), (GAP, line(GAP)), (GAP, H), (0, H)], fill=255); lo = ImageChops.invert(up)
hi = build(ImageChops.multiply(m, up), face); low = build(ImageChops.multiply(m, lo), face)
o = Image.new('RGBA', (W, H)); o.alpha_composite(ImageChops.offset(low, 34, 20)); o.alpha_composite(hi)
# red along the wound, and drops that ran down from it
r = Image.new('RGBA', (W, H)); q = ImageDraw.Draw(r); px = m.load()
for x in range(GAP, W - 60, 4):
    y = line(x)
    if 0 < y < H and px[x, int(y)]:
        q.polygon([(x + 34, y + 14), (x + 48, y + 13), (x + 48, y + 32 + random.random() * 14), (x + 34, y + 32 + random.random() * 14)], fill=(196, 14, 26, 255))
        if random.random() < .10:
            l = random.uniform(40, 190); w = random.uniform(5, 11); q.polygon([(x + 41 - w, y + 26), (x + 41 + w, y + 26), (x + 41 + w * .7, y + l), (x + 41, y + l + w * 1.6), (x + 41 - w * .7, y + l)], fill=(196, 14, 26, 255))
r.putalpha(ImageChops.multiply(r.getchannel('A'), ImageChops.offset(ImageChops.multiply(m, lo), 34, 20).filter(ImageFilter.MaxFilter(3)))); o.alpha_composite(r)
o.crop(o.getbbox()).save(sys.argv[1])
