"""The fighters' mouths: recorded shouts (CC0) for what hurts, ElevenLabs takes for words (snd_eleven.py), made sounds for the skeleton.
Screams, agony, choking and last breaths of everybody with lungs: snd_pain.py.
  /tmp/snd/v/bin/python tools/assets/snd_voice.py [men|others|king|man0 ...]"""
import sys
from snd_lib import *
from snd_eleven import word as spoken
from snd_new import more

_put = put
def put(name, fs, *a): _put(name, fs[:2] if name.endswith('_taunt') else fs, *a)      # taunts without words of their own are hardly used since tricks.cpp has recorded lines; they need room
RATE = 16000
WORDS = 22050                                # words keep their breath and their s; what is heard once in ten cut limbs (RARE) does with less
RARE = 16000
def rec(name, semi): return S(name, semi, -34)
def shout(x, push=1.0):
    """what a voice sounds like that is used across an arena"""
    x = hp(x, 80); x = eq(x, 1800, 3 * push, .8); x = eq(x, 3200, 3 * push, 1.2); x = drive(comp(x, -18, 3, .003, .07), 1.3 + push)
    return fade(x, .004, .04)
def stadium(x, wet=.07): return room(pad(x, .02), .4, wet, 3000, .02)
def shaky(x, hz=7.5, depth=.022):
    """a voice that trembles: the speed wavers"""
    n = len(x); at = np.arange(n) + np.cumsum(depth * np.sin(2 * np.pi * hz * np.arange(n) / SR) * wobble(n / SR, 3, .8)[:n]); return np.interp(at, np.arange(n), x)
def clear(x):
    """a take that is already acted: only made to stand out of the clash of steel"""
    return fade(comp(eq(hp(x, 70), 2800, 2.5, .8), -18, 2.5, .003, .08), .003, .03)
def cut(x, dur, tail=.25): x = x[:int(dur * SR)]; return fade(x, .003, min(tail, dur / 3))

def new(who, kind, through):
    """the takes of the second session, behind the ones there were"""
    return [lambda x=x: through(x) for x in more(who, kind)]

def laugh(voice_clip, n, semi, gap, fall=-.7):
    """ha ha ha out of a short grunt, each a little lower"""
    out = []
    for k in range(n):
        g = cut(pitch(voice_clip, semi + fall * k + rng.uniform(-.3, .3)), .15 - .008 * k, .07)
        out.append((g, -1.2 * k + (-2 if k == 0 else 0), k * gap * (1 + .05 * k)))
    return mix(*out)

# ---------------------------------------------------------------- four men, from deep to high
MEN = [-3.2, -1.0, .8, 2.8]                  # semitones for the recordings; what each says is in snd_eleven.py
ATT = ['con_human-attack-%d' % k for k in range(1, 6)] + ['con_human-rough-attack-%d' % k for k in range(1, 5)]
HURT = ['con_human-hurt-1', 'con_human-hurt-3', 'con_human-hurt-4', 'con_human-rough-hurt-1', 'con_human-rough-hurt-2', 'con_human-rough-hurt-3', 'con_human-hurt-2', 'con_human-rough-hurt-4']
DIE = ['con_human-death-1', 'con_human-death-2', 'con_human-death-3', 'con_human-rough-death-1', 'con_human-rough-death-2', 'con_human-rough-death-3']


def man(m):
    semi = MEN[m]; n = 'voice/man%d_' % m
    take = lambda name: stadium(clear(spoken('man%d' % m, name)))      # the words: ElevenLabs, one speaker for each man
    said = lambda x: stadium(clear(x))
    def p(kind, fs, loud, rate=RATE): put(n + kind, fs + (new('man%d' % m, kind, said) if kind != 'breath' else []), rate, loud)
    p('hit', [lambda k=k: shout(cut(rec(HURT[(m * 2 + k) % 8], semi + rng.uniform(-.5, .5)), .45, .12), .6) for k in range(3)], -16)
    p('effort', [lambda k=k: shout(cut(rec(ATT[(m * 2 + k) % 9], semi + rng.uniform(-.7, .7)), .3, .08), .5) for k in range(4)], -19)
    p('effort_big', [lambda k=k: stadium(shout(mix((cut(rec(ATT[(m + k * 3) % 5], semi - 1.5), .5, .15), 0), (cut(rec(DIE[0 if k else 3], semi + .5), .55, .25), -5, .03)), 1.2)) for k in range(2)], -15)
    p('death', [lambda k=k: stadium(shout(cut(rec(DIE[(m + k * 2) % 6], semi), 1.25, .4), .8), .12) for k in range(3)], -14)
    p('breath', [lambda k=k: fade(lp(rec(['con_breath-4', 'con_breath-2'][k], semi * .5), 5000)[:int(1.1 * SR)], .05, .3) for k in range(2)], -24)
    p('laugh', [lambda k=k: stadium(shout(laugh(rec(ATT[(m + k * 2) % 5], 0), 4 + k, semi + 1, .17 - .02 * k), .7)) for k in range(2)], -16)
    p('taunt', [lambda k=k: take('taunt%d' % k) for k in range(3)], -14, WORDS)
    for kind, loud in (('mercy', -14), ('please', -15), ('my_arm', -13), ('my_leg', -13), ('armless', -13)): p(kind, [lambda: take(kind)] if kind != 'armless' else [], loud, RARE if kind[:2] == 'my' else WORDS)

# ---------------------------------------------------------------- the brute: big chest, few words
def big(x, semi_low=-.5):
    y = mix((x, 0), (pitch(x, semi_low), -9, .011)); y = low(y, 220, 4); return stadium(drive(comp(y, -16, 3), 2.0), .12)
def brute():
    def said(x): x = pitch(x, -1.5); return stadium(low(comp(hp(mix((x, 0), (pitch(x, -.4), -11, .012)), 45), -18, 2.5), 180, 3), .12)
    def p(kind, fs, loud, rate=RATE): put('voice/brute_' + kind, fs + (new('brute', kind, said) if kind != 'breath' else []), rate, loud)
    p('hit', [lambda k=k: big(cut(rec(['con_troll-hurt-1', 'con_troll-hurt-2', 'con_human-rough-hurt-2'][k], [0, 0, -5][k]), .55, .2)) for k in range(3)], -14)
    p('effort', [lambda k=k: big(cut(rec('con_human-rough-attack-%d' % (k + 1), -5.5), .42, .12)) for k in range(3)], -16)
    p('effort_big', [lambda k=k: big(cut(rec(['con_troll-attack-1', 'con_troll-attack-2'][k], -1), .9, .3)) for k in range(2)], -12)
    p('death', [lambda k=k: big(cut(rec('con_troll-death-%d' % (k + 1), 0), 1.8, .6)) for k in range(2)], -12)
    p('breath', [lambda k=k: fade(lp(rec(['con_breath-4', 'con_breath-2'][k], -6), 2500)[:int(1.2 * SR)], .08, .4) for k in range(2)], -22)
    p('laugh', [lambda: big(laugh(rec('con_human-rough-attack-1', 0), 4, -6, .24))], -14)
    # a man as wide as a door: a little lower than the actor, with a chest under it
    def take(name): return said(spoken('brute', name))
    p('taunt', [lambda: big(cut(rec('con_troll-attack-3', -2), 1.1, .3)), lambda: take('taunt1'), lambda: take('taunt2')], -13, WORDS)
    p('armless', [], -14, RARE)
    for kind in ('mercy', 'please', 'my_arm', 'my_leg'): p(kind, [lambda: take(kind)], -14, RARE if kind[:2] == 'my' else WORDS)

# ---------------------------------------------------------------- the jester: high, quick, enjoys it
def jester():
    def p(kind, fs, loud, rate=RATE): put('voice/jester_' + kind, fs + new('jester', kind, lambda x: stadium(clear(x), .1)), rate, loud)
    p('hit', [lambda k=k: shout(cut(rec(HURT[k * 2], 5 + k * .5), .35, .1)) for k in range(3)], -16)
    p('effort', [lambda k=k: shout(cut(rec(ATT[k + 1], 5.5), .24, .07), .5) for k in range(3)], -19)
    p('effort_big', [lambda: shout(cut(rec(ATT[0], 4), .45, .15))], -16)
    p('death', [lambda k=k: stadium(shout(cut(rec(DIE[k], 5), 1.0, .3)), .12) for k in range(2)], -14)
    def giggle(t0, dur, semi): return stadium(shout(fade(rec('hal_maniacal-laugh', semi)[int(t0 * SR):int((t0 + dur) * SR)], .02, .18), .6), .16)
    p('laugh', [lambda: giggle(0, 1.5, 2.5), lambda: giggle(1.7, 1.3, 3.0), lambda: giggle(3.3, 1.7, 2.0)], -13)
    p('taunt', [lambda k=k: stadium(clear(spoken('jester', 'taunt%d' % k)), .1) for k in range(3)], -14, WORDS)
    for kind in ('mercy', 'please', 'my_arm', 'my_leg', 'armless'): p(kind, [lambda: stadium(clear(spoken('jester', kind)), .1)], -14, WORDS)   # he may joke: more often than others, see audio.cpp

# ---------------------------------------------------------------- the king: old, deep, offended
def king():
    hall = lambda x: room(pad(x, .05), .9, .2, 2800, .035)
    def p(kind, fs, loud, rate=RATE): put('voice/king_' + kind, fs + new('king', kind, lambda x: hall(clear(low(x, 170, 3)))), rate, loud)
    p('hit', [lambda k=k: hall(shout(cut(rec(HURT[k + 3], -4), .5, .15), .6)) for k in range(3)], -16)
    p('effort', [lambda k=k: shout(cut(rec(ATT[k + 5], -3), .32, .1), .5) for k in range(3)], -18)
    p('effort_big', [lambda: hall(shout(cut(rec(DIE[0], -4), .65, .25)))], -15)
    p('death', [lambda k=k: hall(shout(cut(rec(DIE[3 + k], -4.5), 1.6, .5))) for k in range(2)], -13)
    p('laugh', [lambda k=k: hall(laugh(rec(ATT[5 + k], 0), 5, -4.5, .23)) for k in range(2)], -15)
    p('taunt', [lambda k=k: hall(clear(low(spoken('king', 'taunt%d' % k), 170, 3))) for k in range(4)], -13, WORDS)
    for kind in ('mercy', 'please', 'my_arm', 'my_leg'): p(kind, [lambda: hall(clear(spoken('king', kind)))], -14, RARE if kind[:2] == 'my' else WORDS)

# ---------------------------------------------------------------- the woman: a voice of her own (Lola)
def woman():
    for kind, loud, rate in (('hit', -16, RATE), ('effort', -19, RATE), ('effort_big', -15, RATE), ('death', -14, RATE), ('laugh', -16, RATE), ('taunt', -14, WORDS), ('mercy', -14, WORDS),
                             ('please', -15, WORDS), ('my_arm', -13, RARE), ('my_leg', -13, RARE), ('armless', -13, RARE)):
        put('voice/woman_' + kind, new('woman', kind, lambda x: stadium(clear(x))), rate, loud)

# ---------------------------------------------------------------- the skeleton: no lungs, only bone and a hollow wind
def rattle(dur, rate=26, f0=600, f1=1500):
    n = max(3, int(rate * dur))
    return mix(*[(modes(.06, [(f, 1, .012), (f * 2.4, .45, .007)]) + bp(noise(.06), 1800, 6000) * np.exp(-t_(.06) / .003), rng.uniform(-9, 0) - 7 * k / n, k * dur / n + rng.uniform(0, .5 * dur / n))
                 for k, f in ((k, rng.uniform(f0, f1)) for k in range(n))])
def hollow(x):
    d = int(.0042 * SR); y = x.copy()
    for k in range(d, len(y)): y[k] += .62 * y[k - d]
    return bp(y, 250, 4500)
def wind(dur, a, b, c): d = dur; return hollow(moving(noise(d), [(0, a), (d * .35, b), (d, c)], 4)) * np.interp(t_(d), [0, d * .15, d * .6, d], [0, 1, .7, 0])
def skeleton():
    def p(kind, fs, loud): put('voice/skeleton_' + kind, fs, RATE, loud)
    p('hit', [lambda k=k: mix((rattle(.16, 40 + 6 * k), 0), (wind(.28, 700, 1400 + 200 * k, 500), -6)) for k in range(3)], -17)
    p('effort', [lambda k=k: mix((rattle(.1, 40), -5), (wind(.26, 500, 1100 + 150 * k, 700), 0)) for k in range(3)], -20)
    p('effort_big', [lambda k=k: stadium(mix((rattle(.3, 30), -5), (wind(.6, 400, 1500, 600), 0), (hollow(rec('rubcre2_monster_%02d' % (k + 8), 3))[:int(.6 * SR)], -8))) for k in range(2)], -16)
    p('death', [lambda k=k: stadium(mix((rattle(1.0, 22, 350, 1100), 0), (wind(1.2, 1500, 900, 220), -4), (thump(130, 70, .15, .04), -8, .55 + .1 * k)), .15) for k in range(3)], -15)
    p('scream', [lambda k=k: stadium(mix((hollow(pitch(rec('rubcre_scream_0%d' % (k + 1), -3), 0))[:int(1.0 * SR)], 0), (rattle(.8, 24), -7)), .18) for k in range(2)], -14)
    p('choke', [lambda: mix((rattle(.5, 30), 0), (wind(.5, 900, 500, 300), -5))], -18)
    def clack(n, gap): return mix(*[(mix((modes(.07, [(760 - 25 * k, 1, .016), (1720 - 40 * k, .6, .01)]), 0), (wind(.1, 900, 1300, 700), -9)), -1.2 * k, k * gap) for k in range(n)])
    p('laugh', [lambda k=k: stadium(clack(6 + 2 * k, .1 - .012 * k), .15) for k in range(2)], -16)
    p('taunt', [lambda: stadium(mix((clack(3, .13), 0), (wind(.9, 500, 1600, 400), -4, .3)), .15), lambda: stadium(mix((rattle(.6, 20), -3), (clack(4, .09), 0, .25)), .15)], -16)

if __name__ == '__main__':
    what = sys.argv[1] if len(sys.argv) > 1 else 'all'
    for m in range(4):
        if what in ('men', 'all', 'man%d' % m): man(m)
    for f in (brute, jester, king, woman, skeleton):
        if what in ('others', 'all', f.__name__): f()
    done()
