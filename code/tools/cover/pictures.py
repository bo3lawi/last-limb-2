"""The three pictures of a finished cover: pictures.py <cover 1600x2263> <logo.png> <out folder> [where the banner's strip lies, 0 to 1] [its brightness]. Writes "Last Limb 2 cover.png" and the two Dolphin shows next to the .dol: "Last Limb 2.cover.png" (320x448) and "Last Limb 2.png" (192x64, the banner in the list)."""
import sys, os
from PIL import Image, ImageFilter
cover, logo, out = sys.argv[1:4]; at, light = (float(x) for x in (sys.argv[4:] + ['.55', '.62'][len(sys.argv) - 4:])[:2]); P = Image.open(cover).convert('RGB'); W, H = P.size; os.makedirs(out, exist_ok=True)
sharp = lambda p: p.filter(ImageFilter.UnsharpMask(1, 60, 1)); P.save(out + '/Last Limb 2 cover.png'); sharp(P.resize((320, 448), Image.LANCZOS)).save(out + '/Last Limb 2.cover.png')
bw, bh = 768, 256; t = int(H * at) - W * bh // bw // 2; n = P.crop((0, t, W, t + W * bh // bw)).resize((bw, bh), Image.LANCZOS).filter(ImageFilter.GaussianBlur(1)).point(lambda v: int(v * light)).convert('RGBA')
L = Image.open(logo).convert('RGBA'); L = L.crop(L.getbbox()); q = min(bw * .94 / L.width, bh * .92 / L.height); l = L.resize((int(L.width * q), int(L.height * q)), Image.LANCZOS); n.alpha_composite(l, ((bw - l.width) // 2, (bh - l.height) // 2)); sharp(n.convert('RGB').resize((192, 64), Image.LANCZOS)).save(out + '/Last Limb 2.png')
