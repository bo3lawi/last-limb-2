"""Which pieces of the second session (tools/assets/eleven/more) belong to which sound: more(who, kind) gives them at 48 kHz, ready to be put
behind the ones there were. Words are taken whole; cries are cut to their first burst, long groaning into pieces of about two seconds.
Left out: a hit of man3 that is nearly silent, laughs where a battle cry was wanted, and the king's call for his guards, which nobody understood."""
import numpy as np
from scipy import ndimage
from snd_more import clip, LINES, SR

MAN = dict(taunt=[0, 1, 2, 3, 4], mercy=[5, 6], please=[7, 8], my_arm=[9, 10], my_leg=[11, 12], armless=[13])
WORDS = dict(man0=MAN, man1=MAN, man2=MAN, man3=MAN,
    king=dict(taunt=[0, 1, 2, 3], mercy=[4, 5], please=[6], my_arm=[7, 8], my_leg=[10]),
    jester=dict(taunt=[0, 1, 2, 3], mercy=[4, 5], please=[6], my_arm=[7, 8], my_leg=[9, 10], armless=[11]),
    brute=dict(taunt=[0, 1, 2, 3], mercy=[4, 5], please=[6], my_arm=[7, 8], my_leg=[9, 10], armless=[11]),
    woman=dict(taunt=[0, 1, 2, 3], mercy=[4, 5], please=[6], my_arm=[7, 8], my_leg=[9, 10], armless=[11]))
READING = {('man1', 10): 1}                      # the men were read twice; the first reading unless it is named here
CRIES = dict(scream=[0, 1, 2], agony=[3, 4], sob=[5, 6], death=[7], hit=[8, 9, 10, 11], effort=[12, 13], effort_big=[14], laugh=[15])
SKIP = {('man3', 8), ('man2', 14), ('brute', 14)}
LONG = dict(scream=2.6, death=2.2, hit=.6, effort=.45, effort_big=1.1, laugh=2.2)
SAY = dict(decapitated=[('a', 0), ('a', 2)], head_off=[('a', 1), ('a', 0)], dismembered=[('a', 3), ('a', 4), ('a', 5), ('a', 6)], legless=[('a', 7), ('a', 8)],
    clean_cut=[('a', 9), ('a', 10)], cut_in_half=[('a', 11), ('a', 12)], impaled=[('a', 13), ('a', 14)], double_kill=[('a', 15)], triple_kill=[('a', 16)], massacre=[('a', 17)],
    butcher=[('a', 18)], brutal=[('a', 19), ('b', 7), ('b', 8)], fight=[('b', 0)], begin=[('b', 1)], finish_him=[('b', 2), ('b', 3)], perfect_parry=[('b', 4), ('b', 5)],
    untouchable=[('b', 6)], crowd_loves=[('b', 9)], crowd_more=[('b', 10)], crowd_bored=[('b', 11)], they_come=[('b', 12), ('b', 13)], next_wave=[('b', 14)], last_wave=[('b', 15)],
    dead=[('b', 16)], victory=[('b', 17)], get_up=[('b', 18)], flawless=[('b', 19)])

def _level(x, s=.03): return ndimage.uniform_filter1d(np.abs(x), int(s * SR))
def _end(x, tail): n = min(int(tail * SR), len(x)); y = x.copy(); y[-n:] *= np.cos(np.linspace(0, np.pi / 2, n)) ** 2; return y
def first(x, most):
    """the first burst: up to where it has fallen silent, and no longer than most"""
    e = _level(x); top = int(np.argmax(e[:int(most * SR)])); low = np.nonzero(e[top:] < e[top] * .06)[0]
    n = min(int(most * SR), len(x), top + int(low[0]) + int(.03 * SR) if len(low) else len(x)); return _end(x[:n], min(.3, n / SR / 3))
def pieces(x):
    """long groaning, cut where it is quietest; at most two pieces"""
    if len(x) < 2.4 * SR: return [_end(x, .15)]
    e = _level(x, .05); a = int(1.1 * SR); cut = a + int(np.argmin(e[a:int(2.3 * SR)])); rest = x[cut:]; on = np.nonzero(_level(rest) > np.abs(rest).max() * .05)[0]; rest = rest[on[0]:]
    out = [_end(x[:cut], .15)]
    if len(rest) > .9 * SR:
        n = len(rest) if len(rest) < 2.3 * SR else a + int(np.argmin(_level(rest, .05)[a:int(2.3 * SR)])); out.append(_end(rest[:n], .15))
    return out
def more(who, kind):
    if kind in WORDS[who]:
        out = []
        for k in WORDS[who][kind]: out.append(clip('%s_words%d' % (who, READING.get((who, k), 0)), k))
        return out
    out = []
    for k in CRIES[kind] + ([16] if who == 'jester' and kind == 'laugh' else []):
        if (who, k) in SKIP: continue
        x = clip(who + '_cries0', k); out += pieces(x) if kind in ('agony', 'sob') else [_end(x[:int(LONG[kind] * SR)], .2)] if kind in ('scream', 'death', 'laugh') else [first(x, LONG[kind])]
    return [x / np.abs(x).max() for x in out]
def says(name): return [clip('say_%s0' % t, k) for t, k in SAY.get(name, [])]

if __name__ == '__main__':
    for who in WORDS: print(who, ', '.join('%s %s' % (kind, ' '.join('%.1f' % (len(x) / SR) for x in more(who, kind))) for kind in list(WORDS[who]) + list(CRIES)))
