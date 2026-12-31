"""Matcaps mc/*: what a surface makes of the light, looked up by the direction its normal has on the screen.
They multiply the lit colour (0.5 = unchanged, 1 = twice as bright); materials with `shiny` also add them as light. Contact sheet /tmp/shots/engine/mc.png."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import ll
N = 128; q, p = np.mgrid[0:N, 0:N]; X = ((p + .5) / N * 2 - 1) / .97; Y = -((q + .5) / N * 2 - 1) / .97; r = np.hypot(X, Y); k = np.minimum(1, .999 / np.maximum(r, 1e-6)); X = X * k; Y = Y * k; Z = np.sqrt(np.clip(1 - X * X - Y * Y, 0, 1))
sheet = []
def smooth(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def spot(x, y, tight): l = np.array([x, y, 0.]); l[2] = np.sqrt(max(0, 1 - x * x - y * y)); return np.clip(X * l[0] + Y * l[1] + Z * l[2], 0, 1) ** tight
def rgb(*c): return np.array(c, 'f8')
def mix(a, b, t): return a * (1 - t[..., None]) + b * t[..., None]
def put(name, a):
    a = np.clip(a, 0, 1); ll.texture('mc/' + name, np.concatenate([a, np.ones((N, N, 1))], -1), 'RGBA8', mips=False, wrap=False); sheet.append((a * 255).astype('u1'))
G = np.ones((N, N, 3)); fres = (1 - Z) ** 2.6
# the mirror direction of the eye's ray: up in the picture is sky, below is ground
RY = 2 * Z * Y; RX = 2 * Z * X
def metal(dark, ground, low, high, sky, hot, band=.035, lift=0, sharp=1.7):
    """ground below, a dark line at the horizon, bright just above it, sky darker again towards the top; a window of light at the upper left"""
    a = mix(G * ground, G * low, smooth(-1, -.25, RY)); a = mix(a, G * dark, smooth(-.22, -.02 - band, RY)); a = mix(a, G * high, smooth(band - .06, band + .20, RY)); a = mix(a, G * sky, smooth(.35, .98, RY))
    a = a + G * hot * (1.0 * spot(-.42, .52, 38 * sharp) + .22 * spot(-.42, .52, 7) + .30 * spot(.62, .15, 24 * sharp))[..., None]; return a + G * high * (fres * .45)[..., None] + lift
put('steel', metal(rgb(.10, .10, .14), rgb(.25, .22, .21), rgb(.31, .28, .27), rgb(.66, .65, .66), rgb(.28, .32, .42), rgb(.80, .77, .70)))
put('darksteel', metal(rgb(.08, .075, .10), rgb(.19, .16, .17), rgb(.23, .21, .22), rgb(.54, .52, .58), rgb(.23, .26, .36), rgb(.62, .58, .55)))
put('gold', metal(rgb(.22, .10, .04), rgb(.42, .25, .13), rgb(.52, .33, .16), rgb(.90, .74, .40), rgb(.55, .41, .22), rgb(.66, .60, .42)))
put('bronze', metal(rgb(.20, .11, .07), rgb(.40, .26, .18), rgb(.50, .34, .24), rgb(.86, .66, .46), rgb(.50, .42, .36), rgb(.50, .42, .30)))
put('leather', G * rgb(.47, .45, .45) * (1 - .35 * fres)[..., None] + G * rgb(.42, .37, .32) * (spot(-.40, .50, 9) * .62 + .16 * spot(.5, .2, 12))[..., None])
put('cloth', G * rgb(.485, .48, .49) + G * rgb(.13, .13, .16) * (fres * 1.0)[..., None] + G * .06 * (Y * .5)[..., None])
put('skin', mix(G * rgb(.52, .505, .50), G * rgb(.56, .38, .34), smooth(.35, .95, 1 - Z)) + G * rgb(.26, .23, .20) * (spot(-.35, .55, 14) * .55 + .28 * spot(-.2, .3, 3))[..., None])
put('flesh', G * rgb(.44, .36, .36) + G * rgb(.80, .70, .68) * (spot(-.35, .5, 46) + .6 * spot(.45, .1, 60) + .22 * spot(-.2, .4, 6))[..., None])
put('bone', G * rgb(.50, .49, .47) * (1 - .22 * fres)[..., None] + G * rgb(.24, .22, .18) * (spot(-.38, .5, 10) * .6)[..., None])
put('wood', G * rgb(.49, .48, .47) * (1 - .15 * fres)[..., None] + G * rgb(.18, .16, .13) * (spot(-.4, .5, 8) * .5)[..., None])
# hair shines in a band across the strands
t = Y - .32 - .10 * X * X; put('hair', G * rgb(.44, .43, .43) + G * rgb(.46, .42, .36) * (np.exp(-(t / .13) ** 2) * (.6 + .4 * np.sin(X * 23) * .5) + .30 * np.exp(-((Y + .38) / .16) ** 2))[..., None] + G * .10 * fres[..., None])
put('eye', G * rgb(.36, .36, .38) * (1 - .5 * smooth(.2, .9, Y))[..., None] + G * (1.0 * (spot(-.34, .42, 90) > .35))[..., None] + G * .25 * spot(.4, -.3, 20)[..., None])
from PIL import Image
s = Image.new('RGB', (6 * 140, 280)); [s.paste(Image.fromarray(a).resize((134, 134)), (i % 6 * 140, i // 6 * 140)) for i, a in enumerate(sheet)]; os.makedirs('/tmp/shots/engine', exist_ok=True); s.save('/tmp/shots/engine/mc.png')
