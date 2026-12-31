"""Pain that is no joke: what a man screams when a limb comes off (scream), how he goes on (agony, sob), and what is left when hardly any blood is
(weak, last: the same for everybody, at the height of his voice). Takes in tools/assets/eleven/pain: v_<who> are acted by the voice that also speaks his
words (eleven_v4), the others are eleven_text_to_sound_v3. The cries lie where snd_takes.py found them.  /tmp/snd/v/bin/python tools/assets/snd_pain.py [who ...]"""
import sys
from snd_lib import *
import snd_lib
from snd_new import more

# who: kind: (take, begins, ends, semitones)
CRIES = {
    'man0': {'scream': [('v_man0_0', .04, 1.3, 0), ('deep_scream_0', .06, 1.95, 0)],
             'agony': [('deep_scream_0', 3.22, 4.95, 0), ('deep_scream_0', 6.42, 8.45, 0), ('v_man0_0', 5.36, 6.55, 0)],
             'sob': [('deep_groan_0', 1.4, 2.95, 0), ('deep_groan_0', 4.05, 5.55, 0)]},
    'man1': {'scream': [('v_man1_0', .04, 1.4, 0), ('man_scream_1', 8.85, 10.75, 0)],
             'agony': [('v_man1_0', 2.83, 4.05, 0), ('v_man1_0', 4.36, 5.6, 0), ('man_scream_1', .84, 2.75, 0)],
             'sob': [('man_groan_0', .42, 2.42, 0), ('v_man1_0', 8.32, 9.3, 0)]},
    'man2': {'scream': [('v_man2_0', .03, 1.3, 0), ('man_scream_0', .18, 2.05, 0)],
             'agony': [('v_man2_0', 2.93, 4.1, 0), ('v_man2_0', 5.74, 7.0, 0), ('man_scream_0', 8.6, 10.5, 0)],
             'sob': [('man_groan_1', 7.0, 8.75, 0), ('man_groan_0', 5.7, 7.0, 0)]},
    'man3': {'scream': [('v_man3_0', .03, 1.38, 0), ('young_scream_1', .1, 2.0, 0)],
             'agony': [('v_man3_0', 6.84, 8.0, 0), ('young_scream_1', 8.3, 10.2, 0), ('young_scream_0', .2, 2.1, 0)],
             'sob': [('young_groan_0', 5.3, 6.88, 0), ('young_groan_1', 9.57, 10.55, 0)]},
    'king': {'scream': [('v_king_0', .14, 1.36, 0), ('king_scream_0', .12, 2.1, 0)],
             'agony': [('king_scream_1', 3.75, 5.7, 0), ('v_king_0', 5.0, 7.5, -1), ('king_scream_1', .02, 1.9, 0)],
             'sob': [('king_groan_0', 1.6, 3.2, 0), ('king_groan_0', 3.0, 5.0, 0)]},
    'jester': {'scream': [('v_jester_0', .1, 1.42, 1), ('jester_scream_0', .22, 2.05, 0)],
               'agony': [('jester_scream_0', 3.62, 5.6, 0), ('jester_scream_0', 9.32, 11.2, 0), ('v_jester_0', 1.95, 4.05, 1)],
               'sob': [('jester_groan_1', 2.68, 4.55, 0), ('jester_groan_0', .16, 1.4, 0)]},
    'brute': {'scream': [('brute_scream_1', .2, 2.12, -2), ('v_brute_0', .13, 1.5, -5)],
              'agony': [('howl_0', .15, 2.2, -3), ('howl_2', 2.6, 4.7, -2), ('v_brute_0', 4.94, 6.1, -5)],
              'sob': [('brute_groan_1', .06, 1.66, -2), ('brute_groan_0', 2.9, 3.85, -2)]},
    'woman': {'scream': [('woman_scream_0', .16, 1.56, 0), ('woman_scream_1', .48, 1.92, 0)],
              'agony': [('woman_scream_1', 7.28, 9.0, 0), ('woman_scream_0', 2.7, 4.25, 0)],
              'sob': [('woman_groan_1', 7.23, 8.7, 0), ('woman_groan_0', .05, 1.15, 0)]},
    'any': {'weak': [('man_groan_0', 3.2, 4.55, 0), ('weak_0', 1.8, 3.05, 0), ('gaspair_1', .2, 1.5, 0), ('gaspair_2', 4.44, 5.8, 0), ('gaspair_2', 3.1, 4.27, 0)],
            'choke': [('gargle_3', .2, 1.7, -3), ('choke_1', .62, 1.98, 0), ('gargle_1', 0, 1.6, 0)],
            'last': [('sigh_2', .03, 2.2, 0), ('v_man1_0', 10.74, 11.55, 0), ('last_1', 0, 1.9, 0)]},
}
HOW = {'scream': (20000, -12), 'agony': (16000, -13.5), 'sob': (16000, -18), 'weak': (16000, -22), 'last': (16000, -20), 'choke': (16000, -17)}      # samples a second, how loud
_t = {}
def take(name):
    if name not in _t:
        p = os.path.join(ROOT, 'tools/assets/eleven/pain', name + '.mp3')
        _t[name] = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True, check=True).stdout, '<f4').astype(np.float64)
    return _t[name]
def cry(who, kind, name, a, b, semi):
    x = take(name)[int(a * SR):int(b * SR)]; return treat(who, kind, pitch(x / np.abs(x).max(), semi))
def treat(who, kind, x):
    d = len(x) / SR
    x = fade(hp(x, 70), .004, .35 if d > 1.7 else .12)                        # the long ones are cut in the middle of the cry: they die away
    if kind in ('scream', 'agony'): x = comp(eq(x, 2600, 2, .8), -18, 2.2, .003, .08)
    if who == 'brute': x = low(mix((x, 0), (pitch(x, -.4), -11, .012)), 180, 4)
    if kind in ('weak', 'last'): return comp(x, -20, 3)
    if kind == 'choke': return comp(lp(x, 3500), -18, 3)
    return room(pad(x, .03), .7 if who == 'king' else .4, {'king': .16, 'brute': .12}.get(who, .09), 2800, .02)
def pain(who):
    for kind, rows in CRIES[who].items():
        rate, loud = HOW[kind]; put('voice/%s_%s' % (who, kind), [lambda r=r: cry(who, kind, *r) for r in rows] + [lambda x=x: treat(who, kind, pitch(x, -1.5 if who == 'brute' else 0)) for x in (more(who, kind) if who != 'any' else [])], rate, loud)
if __name__ == '__main__':
    for who in sys.argv[1:] or CRIES: pain(who)
    done()
