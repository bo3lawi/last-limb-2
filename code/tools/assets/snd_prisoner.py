"""What the living captive (source/captive_soul.cpp) utters without words: two takes of screams and two of sobs and breath from ElevenLabs, eleven_v4, cut by their silences.
Writes assets/out/snd/story/x<kind><n>_0.snd. a yelp, b scream, c hoarse, t through the teeth, g gasp, s sobbing, w whimper, p panic, o groan, k waking, q quiet crying, d the last breath"""
import os, subprocess
from snd_lib import *
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'eleven', 'prisoner'); A, B, C, E = 'scream1', 'scream2', 'sob1', 'sob2'
CUTS = {'a': (-16, [(A, 1.05, 1.55), (A, 2.47, 3.0), (A, 3.53, 4.18), (B, .79, 1.28), (B, 2.34, 2.84), (B, 3.34, 3.95)]),
    'b': (-14, [(A, 6.79, 8.06), (A, 8.52, 10.57), (A, 11.08, 12.27), (A, 14.88, 16.81), (B, 6.65, 8.0), (B, 8.23, 9.92), (B, 10.37, 11.68), (B, 12.04, 13.38), (B, 16.1, 17.45), (B, 17.67, 19.2)]),
    'c': (-17, [(A, 18.44, 20.67), (B, 20.7, 22.53), (A, 17.29, 17.83)]), 't': (-17, [(A, 21.39, 22.86), (B, 23.35, 24.85), (B, 25.14, 26.5)]), 'g': (-18, [(A, 24.1, 24.41), (A, 23.45, 23.67), (B, 27.52, 27.81)]),
    's': (-20, [(C, 0, 4.36), (E, 0, 4.33)]), 'w': (-21, [(C, 5.37, 7.7), (E, 5.29, 7.5)]), 'p': (-20, [(C, 8.3, 13.2), (E, 8.52, 12.84)]), 'o': (-21, [(C, 14.71, 16.86), (E, 13.85, 15.63)]),
    'k': (-18, [(C, 17.72, 21.05), (E, 16.6, 19.12)]), 'q': (-24, [(C, 22.12, 25.71), (E, 20.11, 23.14)]), 'd': (-22, [(C, 26.72, 29.83), (E, 24.2, 27.97)])}
def take(f, a, b):
    p = subprocess.run(['ffmpeg', '-v', 'error', '-i', os.path.join(D, f + '.mp3'), '-f', 'f32le', '-ac', '1', '-ar', str(SR), '-'], capture_output=True, check=True); x = np.frombuffer(p.stdout, np.float32).astype('float64')
    return fade(trim(x[max(0, int((a - .03) * SR)):int((b + .06) * SR)], -40, .01), .006, .05)
total = 0
for k, (level, cuts) in CUTS.items():
    for n, c in enumerate(cuts): y = take(*c); total += len(y) / SR; seed(k + str(n)); put('story/x%s%d' % (k, n), [lambda y=y: comp(hp(y, 80), -18, 2.2)], 16000, level)
print('%.0f s' % total); done()
