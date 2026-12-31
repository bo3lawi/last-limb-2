"""The spoken words made with ElevenLabs (eleven_v4, paid plan), cut into lines for snd_say.py, snd_voice.py and snd_amb.py:
word(who, name) for the fighters, announcer(name), crowd(name); samples at 48 kHz."""
import json, os, subprocess, numpy as np
from scipy import ndimage
from snd_lib import SR, trim
from snd_more import clip
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'eleven')
# the announcer and the shouts of the crowd: read again on the paid plan on 26 December (eleven/more, lines.json); the first, free readings are gone
ANNOUNCER = {
    'ann1': 'welcome fight begin round1 round2 round3 round4 round5 final_round wave1 wave2 wave3 wave4 wave5',
    'ann2': 'wave6 wave7 wave8 wave9 wave10 next_wave last_wave they_come decapitated head_off dismembered disarmed legless clean_cut',
    'ann3': 'cut_in_half impaled double_kill triple_kill massacre butcher flawless finish_him perfect_parry untouchable brutal crowd_loves crowd_more crowd_bored dead',
    'ann4': 'victory champion last_standing red_wins blue_wins white_wins draw headsman twins morcant jester bone_king mad_king enters enter',
    'ann5': 'new_weapon choose_weapon boon challenge_done challenge_failed record time_up get_up'}
CROWD = 'get_him hey kill_him more finish_it come_on boo'
READING = {'ann4': 1, 'crowd': 1}                 # each take was read twice: the first reading unless it is named here
# later takes: cuts.json says where each line lies (found with the recogniser, cut in the quietest place)
CUTS = json.load(open(os.path.join(HERE, 'cuts.json')))
# who speaks which take; two voices were tried for king (A Daniel, B Villain), jester (A Nib, B Callum) and brute (A Ancient Beast, B Bloodgrin)
CAST = {'man0': 'man0B1', 'man1': 'man1B1', 'man2': 'man2B1', 'man3': 'man3B1', 'king': 'king%s2' % os.environ.get('KING', 'A'),
        'jester': 'jester%s2' % os.environ.get('JESTER', 'B'), 'brute': 'brute%s2' % os.environ.get('BRUTE', 'A')}
_all = {}
def _cuts(x, at):
    """the times are only good to a tenth of a second: between two lines the cut goes to the middle of the quietest stretch near them"""
    e = ndimage.uniform_filter1d(np.abs(x), int(.02 * SR)); out = [0]
    for (a0, b0), (a1, b1) in zip(at, at[1:]):
        i = int((b0 - .35) * SR); w = e[i:int((a1 + .06) * SR)]; q = np.nonzero(w <= max(w.min() * 1.5, 1e-4))[0]
        run = max(np.split(q, np.nonzero(np.diff(q) > 1)[0] + 1), key=len); out.append(i + int(run[len(run) // 2]))
    return out + [len(x)]
def _samples(take):
    if take not in _all:
        p = subprocess.run(['ffmpeg', '-v', 'error', '-i', os.path.join(HERE, take + '.mp3'), '-f', 'f32le', '-ac', '1', '-ar', str(SR), '-'], capture_output=True, check=True)
        _all[take] = np.frombuffer(p.stdout, np.float32).astype('float64')
    return _all[take]
def word(who, name):
    """what a fighter says, from the take in CAST"""
    a, b = CUTS[CAST[who]][name]; x = _samples(CAST[who])[int(a * SR):int(b * SR)]; return trim(x / np.abs(x).max(), -34, .008)
def _read(take, names, name): return clip('%s_%d' % (take, READING.get(take, 0)), names.split().index(name))
def announcer(name): return next((_read(t, names, name) for t, names in ANNOUNCER.items() if name in names.split()), None)
def crowd(name): return _read('crowd', CROWD, name)
