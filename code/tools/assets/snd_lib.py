"""Shared by the snd_*.py scripts: loading the recordings (tools/assets/snd_fetch.sh), shaping and layering them, own synthesis,
and writing assets/out/snd/<name>_<n>.snd (format at the head of source/sound.cpp). Run with /tmp/snd/v/bin/python (numpy, scipy, numba).
Everything is mono float at 48 kHz until save(). What a script took from the recordings is noted in tools/assets/snd_used_<script>.txt,
which snd_credits.py turns into the credits."""
import os, sys, struct, atexit, glob, subprocess
import numpy as np, soundfile as sf
from scipy import signal, ndimage
from numba import njit

SR = 48000
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..'))
OUT = os.path.join(ROOT, 'assets/out/snd')
SRC = os.environ.get('LL_SND', '/tmp/snd')
USED = set(); MADE = {}
rng = np.random.default_rng(7)

def seed(n):
    """call before each sound, so that changing one does not change the others"""
    global rng; rng = np.random.default_rng(abs(hash_str(str(n))))
def hash_str(s):
    h = 2166136261
    for c in s.encode(): h = ((h ^ c) * 16777619) & 0xffffffff
    return h

# ---------------------------------------------------------------- recordings
def s(name):
    p = os.path.join(SRC, 'pool', name + '.wav')
    x, r = sf.read(p, dtype='float64'); assert r == SR and x.ndim == 1, p
    USED.add(name); pk = np.abs(x).max()
    return x / pk if pk > 0 else x
def trim(x, db_=-42, pre=.002):
    a = np.abs(x); t = a.max() * 10 ** (db_ / 20); i = np.nonzero(a > t)[0]
    if not len(i): return x
    return x[max(0, i[0] - int(pre * SR)):i[-1] + int(.01 * SR)]
def seg(x, t0, dur):
    y = x[int(t0 * SR):int((t0 + dur) * SR)].copy(); return fade(y, .003, min(.03, dur / 4))
def loudest(x, dur, lead=.02):
    """the stretch of dur seconds that begins just before the loudest moment"""
    e = ndimage.uniform_filter1d(x * x, int(.01 * SR)); i = max(0, int(np.argmax(e)) - int(lead * SR))
    return fade(x[i:i + int(dur * SR)].copy(), .003, min(.05, dur / 4))
def events(x, gap=.12, db_=-24, least=.05):
    """cuts a recording of several events into them"""
    e = np.sqrt(ndimage.uniform_filter1d(x * x, int(.01 * SR))); on = e > e.max() * 10 ** (db_ / 20); out = []; i = 0; n = len(x)
    idx = np.nonzero(on)[0]
    if not len(idx): return [x]
    cuts = np.nonzero(np.diff(idx) > gap * SR)[0]; starts = np.r_[idx[0], idx[cuts + 1]]; ends = np.r_[idx[cuts], idx[-1]]
    for a, b in zip(starts, ends):
        if b - a > least * SR: out.append(fade(x[max(0, a - int(.008 * SR)):min(n, b + int(.03 * SR))].copy(), .004, .025))
    return out or [x]

# ---------------------------------------------------------------- shaping
def db(d): return 10 ** (d / 20)
def fade(x, a=.002, r=.012):
    x = np.array(x, dtype='float64'); na = min(len(x), int(a * SR)); nr = min(len(x), int(r * SR))
    if na: x[:na] *= np.sin(np.linspace(0, np.pi / 2, na)) ** 2
    if nr: x[-nr:] *= np.cos(np.linspace(0, np.pi / 2, nr)) ** 2
    return x
def pad(x, secs): return np.r_[x, np.zeros(int(secs * SR))]
def speed(x, f):
    """plays it f times as fast: higher and shorter above 1"""
    if abs(f - 1) < 1e-4: return x
    n = int(len(x) / f); 
    if f > 1: x = lp(x, min(21000, 22000 / f), 4)
    return np.interp(np.arange(n) * f, np.arange(len(x)), x)
def pitch(x, semi): return speed(x, 2 ** (semi / 12))
def _sos(kind, hz, order): return signal.butter(order, np.clip(hz, 10, SR * .49), kind, fs=SR, output='sos')
def lp(x, hz, order=2): return signal.sosfilt(_sos('lowpass', hz, order), x)
def hp(x, hz, order=2): return signal.sosfilt(_sos('highpass', hz, order), x)
def bp(x, lo, hi, order=2): return lp(hp(x, lo, order), hi, order)
def _biquad(x, b, a): return signal.lfilter(np.array(b) / a[0], np.array(a) / a[0], x)
def eq(x, hz, gain, q=1.0):
    A = 10 ** (gain / 40); w = 2 * np.pi * hz / SR; al = np.sin(w) / (2 * q); c = np.cos(w)
    return _biquad(x, [1 + al * A, -2 * c, 1 - al * A], [1 + al / A, -2 * c, 1 - al / A])
def _shelf(x, hz, gain, high):
    A = 10 ** (gain / 40); w = 2 * np.pi * hz / SR; c = np.cos(w); al = np.sin(w) / np.sqrt(2); r = 2 * np.sqrt(A) * al; k = -1 if high else 1
    b = [A * ((A + 1) - k * (A - 1) * c + r), k * 2 * A * ((A - 1) - k * (A + 1) * c), A * ((A + 1) - k * (A - 1) * c - r)]
    a = [(A + 1) + k * (A - 1) * c + r, -k * 2 * ((A - 1) + k * (A + 1) * c), (A + 1) + k * (A - 1) * c - r]
    return _biquad(x, b, a)
def low(x, hz, gain): return _shelf(x, hz, gain, False)
def high(x, hz, gain): return _shelf(x, hz, gain, True)
def drive(x, amount):
    p = np.abs(x).max() or 1; return np.tanh(x / p * amount) / np.tanh(amount) * p
def comp(x, thr=-18, ratio=3, att=.004, rel=.08):
    e = np.abs(x) / (np.abs(x).max() or 1); g = _follow(e, np.exp(-1 / (att * SR)), np.exp(-1 / (rel * SR)))
    over = np.maximum(20 * np.log10(g + 1e-9) - thr, 0); return x * 10 ** (-over * (1 - 1 / ratio) / 20)
@njit(cache=False)
def _follow(e, a, r):
    out = np.empty_like(e); v = 0.0
    for i in range(len(e)):
        k = a if e[i] > v else r; v = k * v + (1 - k) * e[i]; out[i] = v
    return out
def env(x, points):
    """points: (seconds, loudness) in a row, straight lines between"""
    t, v = zip(*points); return x * np.interp(np.arange(len(x)) / SR, t, v)
def mix(*layers):
    """layers: (samples, decibels, at seconds); each is taken with its peak at that many dB"""
    ls = [(np.asarray(l[0]), l[1] if len(l) > 1 else 0, l[2] if len(l) > 2 else 0) for l in layers]
    n = max(int(at * SR) + len(x) for x, g, at in ls); out = np.zeros(n)
    for x, g, at in ls:
        i = int(at * SR); out[i:i + len(x)] += x / (np.abs(x).max() or 1) * db(g)
    return out
def room(x, secs=.5, wet=.15, dull=4000, pre=.008):
    n = int(secs * SR); ir = rng.standard_normal(n) * np.exp(-6.9 * np.arange(n) / n); ir = lp(ir, dull); ir[:int(pre * SR)] = 0
    ir /= np.sqrt(np.sum(ir * ir))
    w = signal.fftconvolve(x, ir); y = w * wet; y[:len(x)] += x; return y

# ---------------------------------------------------------------- own sounds
def t_(dur): return np.arange(int(dur * SR)) / SR
def noise(dur): return rng.standard_normal(int(dur * SR)) * .3
def pink(dur):
    n = int(dur * SR); f = np.fft.rfft(rng.standard_normal(n)); k = np.maximum(np.arange(len(f)), 20); y = np.fft.irfft(f / np.sqrt(k), n); return y / (np.abs(y).max() or 1)
def brown(dur):
    y = hp(np.cumsum(rng.standard_normal(int(dur * SR))), 20); return y / (np.abs(y).max() or 1)
def decay(x, tau, att=.001):
    t = np.arange(len(x)) / SR; return x * np.exp(-t / tau) * np.clip(t / att, 0, 1)
def sweep(f0, f1, dur, tau=None):
    """a sine that slides from f0 to f1 (quickly at first when tau is given)"""
    t = t_(dur); f = f1 + (f0 - f1) * np.exp(-t / tau) if tau else f0 * (f1 / f0) ** (t / dur)
    return np.sin(2 * np.pi * np.cumsum(f) / SR)
def thump(f0=130, f1=42, dur=.35, tau=.09): return fade(decay(sweep(f0, f1, dur, tau / 2), tau, .002), .001, .05)
def modes(dur, parts, att=.0005, jitter=.003):
    """struck metal or wood: (hz, loudness, seconds to fall to a third)"""
    t = t_(dur); y = np.zeros_like(t)
    for f, a, tau in parts:
        f *= 1 + rng.uniform(-jitter, jitter)
        if f < SR * .45: y += a * np.sin(2 * np.pi * f * t + rng.uniform(0, 6.3)) * np.exp(-t / tau)
    return y * np.clip(t / att, 0, 1)
def grains(dur, rate, glen, lo, hi, tau=None):
    """many tiny bursts: gravel, splinters, crackle"""
    n = int(dur * SR); y = np.zeros(n + int(glen * SR) + 1)
    for _ in range(int(rate * dur)):
        at = rng.uniform(0, dur); 
        if tau: at = min(dur - .001, rng.exponential(tau))
        m = int(glen * SR * rng.uniform(.4, 1.6)); g = rng.standard_normal(m) * np.exp(-np.arange(m) / (m / 4)) * rng.uniform(.15, 1)
        i = int(at * SR); g = g[:len(y) - i]; y[i:i + len(g)] += g
    return bp(y, lo, hi)
def wobble(dur, hz, depth):
    """a slow random curve around 1"""
    n = int(dur * hz) + 4; return 1 + depth * np.interp(np.arange(int(round(dur * SR))) / SR * hz, np.arange(n), rng.uniform(-1, 1, n))

@njit(cache=False)
def _svf(x, f, q):
    out = np.empty_like(x); lo = 0.0; ba = 0.0
    for i in range(len(x)):
        g = f[i]; hi = x[i] - lo - ba / q; ba += g * hi; lo += g * ba; out[i] = ba / q
    return out
def moving(x, points, q=2.0):
    """a band that moves over x; points: (seconds, hz)"""
    t, v = zip(*points); hz = np.interp(np.arange(len(x)) / SR, t, v)
    return _svf(np.asarray(x, np.float64), 2 * np.sin(np.pi * np.minimum(hz, 7000) / SR), float(q))
def swish(dur, f0, f1, f2, at=.45, q=1.6, sharp=2.0):
    """air cut by something: a band of noise that rises to f1 and falls again, loudest at at*dur"""
    x = moving(noise(dur), [(0, f0), (dur * at, f1), (dur, f2)], q); t = t_(dur)[:len(x)] / dur
    e = np.where(t < at, (t / at) ** sharp, np.maximum(0, 1 - (t - at) / (1 - at)) ** (sharp * .8))
    return x * e
def S(name, semi=0, db_=-42): return pitch(trim(s(name), db_), semi)

# ---------------------------------------------------------------- takes made with ElevenLabs (tools/assets/eleven/fx/<name>_<n>.mp3)
_takes = {}
def takes(name): return len(glob.glob(os.path.join(ROOT, 'tools/assets/eleven/fx', name + '_[0-9].mp3')))
def raw(name, i=0):
    """take i of name as it came, at 48 kHz"""
    p = os.path.join(ROOT, 'tools/assets/eleven/fx', '%s_%d.mp3' % (name, i % takes(name)))
    if p not in _takes: _takes[p] = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True, check=True).stdout, '<f4').astype(np.float64)
    return _takes[p]
def E(name, i=0, dur=None, semi=0, at=-14, lead=.006, rel=.12):
    """a blow: begins lead seconds before the sound first comes within at dB of its top, so that layers strike together"""
    x = raw(name, i); e = np.sqrt(ndimage.uniform_filter1d(x * x, int(.004 * SR))); k = int(np.nonzero(e > e.max() * db(at))[0][0])
    x = pitch(trim(x[max(0, k - int(lead * SR)):], -44), semi); x = x[:int(dur * SR)] if dur else x
    return fade(x, .001, min(rel, len(x) / SR / 3))

# ---------------------------------------------------------------- writing
STEP = np.array([7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408,
    449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
    12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767], dtype=np.int64)
TURN = np.array([-1, -1, -1, -1, 2, 4, 6, 8], dtype=np.int64)
@njit(cache=False)
def _adpcm(x, pred, index, step, turn):
    """the best of the sixteen for each sample, looking one sample ahead"""
    out = np.zeros(len(x), np.uint8); err = 0.0; n = len(x)
    for i in range(n):
        best = 0; be = 1e30; bv = 0; bi = 0
        for b in range(16):
            st = step[index]; d = st >> 3
            if b & 1: d += st >> 2
            if b & 2: d += st >> 1
            if b & 4: d += st
            v = pred - d if b & 8 else pred + d
            v = min(32767, max(-32768, v)); k = min(88, max(0, index + turn[b & 7]))
            e = float(x[i] - v) ** 2
            if i + 1 < n and e < be:
                st2 = step[k]; need = x[i + 1] - v; m = min(7, max(0, int(abs(need) * 4 // st2))); d2 = ((2 * m + 1) * st2) >> 3
                e += float(abs(need) - d2) ** 2 * .5
            if e < be: be = e; best = b; bv = v; bi = k
        out[i] = best; pred = bv; index = bi; err += float(x[i] - pred) ** 2
    return out, err
def loudness(x, rate):
    """the loudest 50 ms, rms, in dB below full"""
    w = min(len(x), int(.05 * rate)); e = ndimage.uniform_filter1d(x * x, w, mode='constant')
    return 10 * np.log10(e.max() + 1e-12)
def limit(x, rate, ceil=.89):
    a = np.abs(x); g = np.minimum(1, ceil / np.maximum(a, 1e-9)); w = int(.004 * rate) | 1
    g = ndimage.minimum_filter1d(g, w * 2 + 1); g = ndimage.uniform_filter1d(g, w)
    return x * g
def make_loop(x, cross=.5):
    """the end of the stretch is laid over its beginning, so that it goes round without a seam"""
    n = int(cross * SR); y = x[:-n].copy(); a = np.linspace(0, np.pi / 2, n); y[:n] = y[:n] * np.sin(a) + x[-n:] * np.cos(a); return y

def save(name, k, x, rate=32000, loud=-16.0, loop=False):
    """loud: how loud it is heard, the loudest 50 ms in dB below full. The file itself is stored at full swing."""
    x = np.asarray(x, dtype='float64')
    if not loop: x = fade(trim(x, -48, .001), .0008, min(.04, len(x) / SR / 5))
    if rate != SR:
        from math import gcd
        g = gcd(rate, SR)
        if loop: m = 4096; x = signal.resample_poly(np.r_[x[-m:], x, x[:m]], rate // g, SR // g)[m * rate // SR:][:len(x) * rate // SR]
        else: x = signal.resample_poly(x, rate // g, SR // g)
    if loop: sos = signal.butter(2, 30, 'highpass', fs=rate, output='sos'); x = signal.sosfilt(sos, np.r_[x, x])[len(x):]
    else: sos = signal.butter(2, 28, 'highpass', fs=rate, output='sos'); x = fade(signal.sosfilt(sos, x), .0008, .008)
    x = x / np.abs(x).max() * .89
    at = loudness(x, rate) - loud
    for _ in range(3):
        if at >= -.25: break
        x = limit(x * db(-at), rate); at = loudness(x, rate) - loud
    at = min(63, max(0, at)); v = np.round(x * 32767).astype(np.int64)
    if not loop: v = np.r_[v, np.zeros(24, np.int64)]
    start = int(v[-1]) if loop else 0
    first = int(np.abs(np.diff(np.r_[start, v[:64]])).max()); guess = int(np.searchsorted(STEP, max(7, first // 2)))
    tries = [_adpcm(v, start, i, STEP, TURN) + (i,) for i in sorted({max(0, min(88 if loop else 56, guess + d)) for d in (-12, -6, 0, 6)})]
    nib, err, idx = min(tries, key=lambda t: t[1])
    n = len(v); nb = np.r_[nib, np.zeros(n & 1, np.uint8)]; data = (nb[0::2] | (nb[1::2] << 4)).astype(np.uint8).tobytes()
    head = b'LLSN' + struct.pack('>HBBIhBB', rate, 1, (int(round(at * 2)) << 1) | int(loop), n, start, idx, 0)
    p = os.path.join(OUT, '%s_%d.snd' % (name, k)); os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, 'wb').write(head + data)
    snr = 10 * np.log10(np.sum(v.astype(float) ** 2) / (err + 1) + 1e-12)
    MADE[name, k] = (n / rate, len(head) + len(data), snr)

ONLY = os.environ.get('ONLY', '').split()          # ONLY="wood cloth": makes only these again
def put(name, variants, rate=32000, loud=-16.0, loop=False):
    """variants: functions, one for each version of the sound; old files of the name are removed first"""
    if ONLY and name not in ONLY: return
    for f in glob.glob(os.path.join(OUT, name + '_[0-9].snd')): os.remove(f)
    for k, f in enumerate(variants):
        seed('%s %d' % (name, k)); save(name, k, f(), rate, loud, loop)

def done():
    who = os.path.splitext(os.path.basename(sys.argv[0]))[0]
    if who.startswith('snd_'):
        used = os.path.join(ROOT, 'tools/assets/snd_used_%s.txt' % who[4:])
        if ONLY and os.path.exists(used): USED.update(open(used).read().split('\n')); USED.discard('')
        open(used, 'w').write(''.join(n + '\n' for n in sorted(USED)))
        if MADE:
            v = MADE.values(); worst = min(MADE, key=lambda k: MADE[k][2])
            print('%s: %d files, %.0f s, %d KB; poorest packing %s_%d %.0f dB' % (who, len(MADE), sum(a[0] for a in v), sum(a[1] for a in v) // 1024, worst[0], worst[1], MADE[worst][2]))
