"""Kokoro (Apache 2.0) for snd_say.py and snd_voice.py: text to samples at 48 kHz, kept in /tmp/snd/tts so that a second run is quick."""
import os, numpy as np, soundfile as sf
from scipy import signal
from snd_lib import SRC, SR, hash_str, trim
_k = None
def say(text, voice, speed=1.0):
    global _k
    d = os.path.join(SRC, 'tts'); os.makedirs(d, exist_ok=True); p = os.path.join(d, '%08x.wav' % hash_str('%s|%s|%.3f' % (text, voice, speed)))
    if not os.path.exists(p):
        if _k is None:
            import kokoro_onnx
            _k = kokoro_onnx.Kokoro(SRC + '/kok/kokoro.onnx', SRC + '/kok/voices.bin')
        x, r = _k.create(text, voice=voice, speed=speed, lang='en-gb' if voice[0] == 'b' else 'en-us'); sf.write(p, x, r, subtype='FLOAT')
    x, r = sf.read(p)
    if r != SR: x = signal.resample_poly(x, SR // r, 1)
    return trim(x / (np.abs(x).max() or 1), -40, .004)
