"""What is in a take? Splits it into its single cries and measures each: place, length, loudness, height of the voice, clipping, and what an audio tagging model hears.
  snd_takes.py a.mp3 b.mp3 ... [--gap .16] [--words]     --words: also what a speech recogniser understands (a scream should have none)"""
import sys, os, subprocess
import numpy as np
from scipy import ndimage
SR = 48000; SRC = os.environ.get('LL_SND', '/tmp/snd')
def load(p): return np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True, check=True).stdout, '<f4').astype(np.float64)
def parts(x, gap=.16, db=-30, least=.12):
    """(begin, end) in seconds of everything that is not silence"""
    e = np.sqrt(ndimage.uniform_filter1d(x * x, int(.02 * SR))); on = np.nonzero(e > np.percentile(e, 99.5) * 10 ** (db / 20))[0]
    if not len(on): return []
    c = np.nonzero(np.diff(on) > gap * SR)[0]; a = np.r_[on[0], on[c + 1]]; b = np.r_[on[c], on[-1]]
    return [(i / SR, j / SR) for i, j in zip(a, b) if j - i > least * SR]
def height(x):
    """the middle and the highest pitch of the voice, Hz, and how much of it is voiced"""
    w = int(.04 * SR); f = []
    for i in range(0, len(x) - w, w // 2):
        s = x[i:i + w] * np.hanning(w)
        if np.sqrt((s * s).mean()) < np.abs(x).max() * .02: continue
        r = np.fft.irfft(np.abs(np.fft.rfft(s, 2 * w)) ** 2)[:w]; lo, hi = SR // 1000, SR // 65; k = lo + int(np.argmax(r[lo:hi])); f.append((SR / k, r[k] / (r[0] + 1e-12)))
    v = [a for a, b in f if b > .45]; return (np.median(v), np.percentile(v, 90), len(v) / len(f)) if v else (0, 0, 0)
_t = None
def tag(x, top=3):
    global _t; import sherpa_onnx
    if _t is None:
        d = SRC + '/asr/sherpa-onnx-ced-base-audio-tagging-2024-04-19/'
        _t = sherpa_onnx.AudioTagging(sherpa_onnx.AudioTaggingConfig(model=sherpa_onnx.AudioTaggingModelConfig(ced=d + 'model.int8.onnx', num_threads=2), labels=d + 'class_labels_indices.csv', top_k=top))
    from scipy import signal
    y = signal.resample_poly(x, 1, 3); y = np.r_[np.zeros(4000), y / (np.abs(y).max() + 1e-9) * .8, np.zeros(16000 if len(y) < 32000 else 4000)]
    s = _t.create_stream(); s.accept_waveform(16000, y.astype(np.float32)); return [(e.name, e.prob) for e in _t.compute(s)]
if __name__ == '__main__':
    a = sys.argv[1:]; words = '--words' in a; gap = .16
    if '--gap' in a: i = a.index('--gap'); gap = float(a[i + 1]); del a[i:i + 2]
    a = [q for q in a if q != '--words']; rec = None
    for p in a:
        x = load(p); print('== %s  %.2f s, peak %.2f, clipped %d, floor %.0f dB' % (os.path.basename(p), len(x) / SR, np.abs(x).max(), int((np.abs(x) > .999).sum()), 20 * np.log10(np.percentile(np.sqrt(ndimage.uniform_filter1d(x * x, 960)), 5) + 1e-9)))
        print('   all: ' + ', '.join('%s %.2f' % q for q in tag(x, 3)))
        for b, e in parts(x, gap):
            y = x[int(b * SR):int(e * SR)]; h = height(y); print('   %5.2f-%5.2f %4.2fs %4.0f dB  f0 %3.0f/%3.0f v%.1f  %s' % (b, e, e - b, 20 * np.log10(np.sqrt((y * y).mean()) + 1e-9), *h, ', '.join('%s %.2f' % q for q in tag(y))))
        if words:
            import sherpa_onnx
            if rec is None:
                d = SRC + '/asr/sherpa-onnx-nemo-parakeet-tdt-0.6b-v2-int8/'; rec = sherpa_onnx.OfflineRecognizer.from_transducer(d + 'encoder.int8.onnx', d + 'decoder.int8.onnx', d + 'joiner.int8.onnx', d + 'tokens.txt', num_threads=2, model_type='nemo_transducer')
            s = rec.create_stream(); s.accept_waveform(SR, x.astype(np.float32)); rec.decode_stream(s); print('   words: "%s"' % s.result.text)
