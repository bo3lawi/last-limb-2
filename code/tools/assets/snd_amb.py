"""The air of each arena (loops) and the single sounds that come out of it now and then.  /tmp/snd/v/bin/python tools/assets/snd_amb.py"""
from snd_lib import *
from snd_tts import say
from snd_eleven import crowd

RATE = 16000
def part(name, t0, dur, cross=.9):
    """a stretch of a long recording, ready to go round"""
    return make_loop(S(name, 0, -80)[int(t0 * SR):int((t0 + dur + cross) * SR)], cross)
def under(*layers):
    """loops of one length on top of each other; layers: (loop, decibels)"""
    n = min(len(x) for x, g in layers); return sum(x[:n] / np.abs(x).max() * db(g) for x, g in layers)
def windy(dur, f0, f1, q, cross=.9):
    """gusts: a band of noise that wanders"""
    d = dur + cross; t = np.arange(0, d, .7); pts = [(a, rng.uniform(f0, f1)) for a in t] + [(d, rng.uniform(f0, f1))]
    return make_loop(moving(pink(d), pts, q) * wobble(d, 1.3, .45), cross)
def bed(name, fn, loud, rate=RATE): put('amb/' + name, [fn], rate, loud, loop=True)

bed('crowd_small', lambda: under((lp(part('con_market-loop-1', 3, 6.5), 3200), 0), (lp(part('cro_cheer_loop', 1, 6.5), 900), -10)), -29)
def made(name, i=0, cross=.9): return make_loop(raw(name, i), cross)
bed('crowd_big', lambda: under((lp(made('crowd', 0), 4500), 0), (lp(made('crowd', 1), 3500), -3), (lp(part('cro_cheer_loop', 1, 8), 2600), -5), (lp(part('con_market-loop-1', 12, 8), 2500), -5), (lp(part('cro_cheer_loop', 3, 8), 500), -6)), -26)
bed('crowd_hot', lambda: under((made('crowd_hot', 0), 0), (made('crowd_hot', 1), -3), (part('cro_cheer_loop', 2.5, 6), -5), (hp(part('cro_surge', .5, 6), 300), -6)), -20)
bed('wind', lambda: under((part('con_wind-open-1', 4, 6.5), 0), (windy(6.5, 250, 700, 2.5), -7)), -27, 12000)
bed('crypt', lambda: under((made('crypt'), -4), (part('con_crypt-loop-1', 5, 7), 0), (make_loop(lp(brown(7.9), 120), .9), -8)), -29)
bed('forge', lambda: under((made('forge'), -3), (part('con_hearth-loop-1', 3, 6), 0), (make_loop(lp(brown(6.9), 220) * wobble(6.9, 3, .3), .9), -5)), -28)
bed('snow', lambda: under((windy(7, 380, 1100, 3.5), 0), (part('con_wind-high-1', 6, 7), -4)), -28, 12000)
bed('forest', lambda: under((part('con_wind-forest-1', 8, 7), 0), (make_loop(np.tile(pad(S('con_bird-day-3'), 3), 4)[:int(7.9 * SR)], .9), -16)), -30)
bed('hall', lambda: under((part('con_hearth-loop-1', 14, 6), -6), (make_loop(lp(brown(6.9), 150), .9), -3), (windy(6, 150, 400, 2.0), -12)), -31)
bed('camp', lambda: under((part('con_campfire-loop-1', 10, 7), 0), (part('con_night-loop-1', 5, 7), -8)), -28)

def far(x, hz=3500, secs=.5, wet=.2): return room(pad(x, .05), secs, wet, hz, .02)
def short(x): return fade(x[:int(1.4 * SR)], .003, .35)
def bits(name, fns, loud): put('amb/%s_bit' % name, [lambda f=f: short(f()) for f in fns], 12000, loud)
def shout_bit(text, voice, semi, speed=1.0): return far(pitch(say(text, voice, speed), semi), 3000, .8, .3)
def yell(name): return far(crowd(name), 3000, .8, .3)
bits('crowd_small', [lambda: shout_bit('Come on!', 'am_puck', 1), lambda: yell('get_him'), lambda: far(mix(*[(S('ken_chop'), -6 * k, .22 * k) for k in range(3)]), 2500), lambda: yell('hey')], -24)
bits('crowd_big', [lambda: yell('kill_him'), lambda: yell('more'), lambda: far(mix((say('Woo!', 'am_liam', .8), 0), (say('Yeah!', 'bm_daniel', .9), -4, .25))), lambda: yell('finish_it')], -24)
bits('crypt', [lambda: far(S('con_cave-drips-1')[:int(1.6 * SR)], 4000, 1.4, .5), lambda: far(S('hal_chains-rattling-2')[:int(1.5 * SR)], 2000, 1.4, .6), lambda: far(S('con_ghost-call-1')[:int(1.8 * SR)], 2500, 1.6, .6)], -25)
bits('forge', [lambda: far(mix(*[(S('con_anvil-%d' % (k + 1)), -2 * (k % 2), .42 * k) for k in range(3)]), 5000), lambda: far(S('con_bellows-1'), 3000),
    lambda: far(mix((S('con_anvil-4'), 0), (S('con_anvil-5'), -3, .5)), 5000)], -23)
bits('forest', [lambda: far(S('con_bird-day-1')[:int(1.5 * SR)], 6000), lambda: far(S('con_crow-1')[:int(1.5 * SR)], 4000), lambda: far(S('con_bird-day-5')[:int(1.5 * SR)], 6000), lambda: far(S('con_creak-tree-1')[:int(1.6 * SR)])], -25)
bits('hall', [lambda: far(S('con_door-heavy-1'), 1500, 1.4, .5), lambda: far(S('rubcre_cough_01'), 2500, 1.0, .5), lambda: far(S('rubrpg_chain_02'), 3000, 1.2, .5)], -26)
bits('camp', [lambda: far(S('hal_owl-hoot')[:int(1.8 * SR)], 3000, 1.0, .3), lambda: far(S('con_horse-whinny-1')[:int(1.8 * SR)], 3000), lambda: far(S('con_crackle-2'), 6000)], -25)
done()
