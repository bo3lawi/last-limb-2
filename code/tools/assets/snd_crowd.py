"""The stands: roars (recorded crowds, CC0), and cheers, boos, laughter, applause and chants built from many single voices and hands.
  /tmp/snd/v/bin/python tools/assets/snd_crowd.py"""
from snd_lib import *
from snd_tts import say

RATE = 16000
def crowd_rec(name, t0, dur, att=.08, rel=.6):
    x = S(name, 0, -70)[int(t0 * SR):int((t0 + dur) * SR)]; return fade(x, att, rel)
def stands(x, secs=1.1, wet=.25): return room(pad(x, .1), secs, wet, 3500, .03)
def many(clips, count, spread, semis=2.5, level=8.0):
    """count voices, each one of the clips at its own pitch, loudness and moment"""
    out = []
    for k in range(count):
        c = pitch(clips[k % len(clips)], rng.uniform(-semis, semis))
        out.append((c, -rng.uniform(0, level), abs(rng.normal(0, spread))))
    return mix(*out)
MEN = ['am_onyx', 'am_michael', 'bm_fable', 'am_liam', 'am_puck', 'bm_daniel', 'am_eric', 'bm_lewis']
WOMEN = ['af_bella', 'bf_emma', 'af_nicole', 'bf_isabella']
def voices(text, n=12, speed=1.0): return [say(text, v, speed) for v in (MEN + WOMEN)[:n]]

def claps(dur, hands, i):
    """applause: every pair of hands claps in its own time (a few, in a ringing place: many turn into crackle)"""
    n = int(dur * SR); y = np.zeros(n + 3000); shape = np.interp(np.arange(n) / SR, [0, .3, dur * .6, dur], [.3, 1, .8, 0])
    for h in range(hands):
        f = rng.uniform(800, 2400); g = rng.uniform(.3, 1); t = rng.uniform(0, .4); per = rng.uniform(.22, .3)
        while t < dur - .05:
            m = int(rng.uniform(.006, .012) * SR); one = bp(rng.standard_normal(m) * np.exp(-np.arange(m) / (m / 4)), f * .6, f * 1.7)
            a = int(t * SR); y[a:a + m] += one * g * shape[a]; t += per * rng.uniform(.94, 1.06)
    return y

def cheer(i):
    t0, name = [(0.2, 'cro_roar_1'), (.3, 'cro_roar_3'), (.4, 'cro_roar_4')][i]
    return mix((fade(loudest(raw('cheer', i), 2.4, .3), .06, .9), 0), (stands(crowd_rec(name, t0, 2.2, .08, .9)), -5), (many(voices('Yeah!', 8, .8), 10, .12), -14))
put('cheer', [lambda i=i: cheer(i) for i in range(3)], RATE, -15)
def cheer_big(i):
    name = ['cro_goal_1', 'cro_goal_3', 'cro_goal_1'][i]
    return mix((fade(raw('cheer_big', i)[:int(4.2 * SR)], .05, 1.4), 0), (crowd_rec(name, .1, 4.0, .05, 1.4), -6), (crowd_rec(['cro_roar_2', 'cro_roar_1', 'cro_roar_4'][i], .5, 2.4, .2, 1.0), -9, .25))
put('cheer_big', [lambda i=i: cheer_big(i) for i in range(3)], RATE, -13)
def gasp(i):
    ooh = S('cro_ooh_1', 0, -70)[int(.45 * (i % 2) * SR):int((.45 * (i % 2) + 1.8) * SR)]
    return mix((E('gasp', i, 1.8, at=-20, lead=.05, rel=.6), 0), (fade(ooh, .05, .6), -5), (many([S('hal_gasp-2'), S('hal_gasp-3')], 8, .04, 3), -15))
put('gasp', [lambda i=i: gasp(i) for i in range(3)], RATE, -17)
put('applause', [lambda i=i: fade(raw('applause', i)[:int(3.2 * SR)], .08, 1.0) for i in range(3)], RATE, -19)
def boo():
    clips = []
    for v in voices('Boooo!', 12, .55):
        clips.append(pitch(v, -2))
    b = many(clips, 34, .22, 3, 9)
    return fade(mix((fade(raw('boo', 0)[:int(3.0 * SR)], .1, .8), 0), (stands(mix((lp(b, 2200), 0), (crowd_rec('cro_ooh_1', 2.0, 2.2, .3, .9), -12), (many(voices('Get off!', 4), 4, .6), -10, .3)))[:int(3.0 * SR)], -5)), .05, .5)
put('boo', [boo], RATE, -17)
def laughter(k):                             # a laughing audience, and a few big laughs on top of each other (more of them turn into a roar)
    x = S('hal_maniacal-laugh'); parts = [fade(x[int(a * SR):int((a + 1.6) * SR)], .02, .3) for a in (0, 1.6, 3.2, 4.6)]
    real = stands(many(parts, 8, .25, 4, 7))[:int(2.6 * SR)]
    words = many(voices('Ha ha ha ha!', 8, 1.0), 8, .2, 3, 7)
    return fade(mix((raw('laugh', k)[:int(2.6 * SR)], 0), (real, -7), (words, -12)), .02, .5)[:int(2.6 * SR)]
put('laugh', [lambda k=k: laughter(k) for k in range(3)], RATE, -18)
def chant():                                 # "Blood! Blood! Blood! Blood!" with stamping feet, no tune
    one = many([x[:int(.6 * SR)] for x in voices('Blood!', 12, .9)], 26, .045, 2.5, 7)
    stamp = lambda: mix((thump(110, 45, .25, .07), 0), (grains(.08, 500, .004, 200, 2500, .02), -8), (many([noise(.05) * np.exp(-t_(.05) / .012)], 8, .02), -10))
    return stands(mix(*[(one, 0, .1 + .72 * k) for k in range(5)], *[(stamp(), -5, .08 + .72 * k + d) for k in range(5) for d in (0, .36)]), .9, .2)
put('chant', [chant] + [lambda i=i: fade(raw('chant', i)[:int(3.8 * SR)], .05, .7) for i in range(3)], RATE, -18)
done()
