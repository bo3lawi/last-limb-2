"""The second session with ElevenLabs (tools/assets/eleven/more, fetched by snd_fetch.py): cuts each line out of its take, and checks it.
clip('man0_words0', 3) gives line 3 at 48 kHz.  snd_more.py [take ...]: what a speech recogniser and an audio tagger hear in every piece"""
import json, os, subprocess, sys, difflib, re
import numpy as np
from scipy import ndimage
SR = 48000; HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'eleven', 'more'); LINES = json.load(open(os.path.join(HERE, 'lines.json')))
_all = {}
def whole(take):
    if take not in _all:
        p = subprocess.run(['ffmpeg', '-v', 'error', '-i', os.path.join(HERE, take + '.mp3'), '-f', 'f32le', '-ac', '1', '-ar', str(SR), '-'], capture_output=True, check=True); _all[take] = np.frombuffer(p.stdout, np.float32).astype('float64')
    return _all[take]
def clip(take, k):
    """from the quietest place between this line and the one before to the quietest place before the next one, then trimmed"""
    x = whole(take); at = LINES[take]['lines']; e = ndimage.uniform_filter1d(np.abs(x), int(.03 * SR))
    def between(a, b):
        i, j = int(max(a - .08, 0) * SR), int(max(b, a + .05) * SR); w = e[i:max(j, i + 1)]; q = np.nonzero(w <= max(w.min() * 1.6, 2e-4))[0]; run = max(np.split(q, np.nonzero(np.diff(q) > 1)[0] + 1), key=len); return i + int(run[len(run) // 2])
    a = 0 if k == 0 else between(at[k - 1][2], at[k][1] + .02); b = len(x) if k + 1 == len(at) else between(at[k][2], at[k + 1][1] + .02)
    y = x[a:b]; m = ndimage.uniform_filter1d(np.abs(y), int(.01 * SR)); on = np.nonzero(m > m.max() * .018)[0]; return y[max(0, on[0] - int(.012 * SR)):on[-1] + int(.05 * SR)] / np.abs(y).max()

if __name__ == '__main__':
    import warnings; warnings.filterwarnings('ignore'); from scipy import signal; import sherpa_onnx
    D = os.environ.get('LL_SND', '/tmp/snd') + '/asr/'; d = D + 'sherpa-onnx-nemo-parakeet-tdt-0.6b-v2-int8/'; c = D + 'sherpa-onnx-ced-base-audio-tagging-2024-04-19/'
    rec = sherpa_onnx.OfflineRecognizer.from_transducer(d + 'encoder.int8.onnx', d + 'decoder.int8.onnx', d + 'joiner.int8.onnx', d + 'tokens.txt', num_threads=1, model_type='nemo_transducer')
    tags = sherpa_onnx.AudioTagging(sherpa_onnx.AudioTaggingConfig(model=sherpa_onnx.AudioTaggingModelConfig(ced=c + 'model.int8.onnx', num_threads=1), labels=c + 'class_labels_indices.csv', top_k=3))
    word = lambda s: re.sub('[^a-z ]', '', s.lower())
    for take in sys.argv[1:] or LINES:
        for k, (text, a, b) in enumerate(LINES[take]['lines']):
            x = clip(take, k); y = signal.resample_poly(x, 1, 3)[:9 * 16000]; f = np.abs(np.fft.rfft(x * np.hanning(len(x)))); hz = np.fft.rfftfreq(len(x), 1 / SR)
            z = np.r_[np.zeros(4000), y * .8, np.zeros(16000 if len(y) < 32000 else 4000)].astype(np.float32); s = tags.create_stream(); s.accept_waveform(16000, z); t = tags.compute(s)
            s = rec.create_stream(); s.accept_waveform(16000, z); rec.decode_stream(s); got = s.result.text; like = difflib.SequenceMatcher(None, word(text), word(got)).ratio()
            print('%-14s %2d %4.2fs %3.0f dB %s %-34s | %-34s | %s' % (take, k, len(x) / SR, 20 * np.log10(np.sqrt((x * x).mean())), '  ' if like > .8 or 'cries' in take else '??', text[:34], got[:34], ', '.join('%s %.2f' % (e.name, e.prob) for e in t)))
