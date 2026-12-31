"""Reads back what was written and checks it with numbers: level as heard, the step at the end or seam, silence before the start.
  snd_check.py [pattern] [--sheet out.png] [--tag]     --sheet: waveform and spectrum of each; --tag: what an audio tagging model hears"""
import sys, os, glob, fnmatch, struct
import numpy as np, soundfile as sf
from snd_lib import *

def read(path):
    b = open(path, 'rb').read(); rate, kind, flags, n = struct.unpack('>HBBI', b[4:12]); assert b[:4] == b'LLSN'
    if not kind: v = np.frombuffer(b[12:12 + 2 * n], '>i2').astype(float)
    else:
        pred, index = struct.unpack('>hB', b[12:15]); d = np.frombuffer(b[16:], np.uint8); nib = np.empty(len(d) * 2, np.uint8); nib[0::2] = d & 15; nib[1::2] = d >> 4
        v = np.zeros(n)
        for i in range(n):
            k = int(nib[i]); st = int(STEP[index]); x = st >> 3
            if k & 1: x += st >> 2
            if k & 2: x += st >> 1
            if k & 4: x += st
            pred = max(-32768, min(32767, pred - x if k & 8 else pred + x)); index = max(0, min(88, index + int(TURN[k & 7]))); v[i] = pred
    return v / 32768 * 10 ** (-(flags >> 1) / 40), rate, flags & 1, -(flags >> 1) / 2

if __name__ == '__main__':
    args = sys.argv[1:]; sheet = None; tag = '--tag' in args
    if '--sheet' in args: i = args.index('--sheet'); sheet = args[i + 1]; del args[i:i + 2]
    args = [a for a in args if a != '--tag']; pats = args or ['*']
    files = [f for f in sorted(glob.glob(OUT + '/**/*.snd', recursive=True)) if any(fnmatch.fnmatch(os.path.relpath(f, OUT)[:-4], p) for p in pats)]
    total = 0; bad = []; data = []
    for f in files:
        x, rate, loop, turned = read(f); total += os.path.getsize(f); name = os.path.relpath(f, OUT)[:-4]
        L = loudness(x, rate); pk = 20 * np.log10(np.abs(x).max() + 1e-9); own = db(turned)
        step = abs(x[0] - x[-1]) / own if loop else max(abs(x[0]), abs(x[-1])) / own
        usual = np.percentile(np.abs(np.diff(x)), 99.9) / own
        if step > (usual * 1.2 if loop else .03): bad.append('%s click %.3f' % (name, step))
        if abs(x.mean()) / own > .01: bad.append(name + ' dc')
        data.append((name, x, rate, L, pk))
    print('%d files, %d KB' % (len(files), total // 1024))
    groups = {}
    for name, x, rate, L, pk in data: groups.setdefault(name.rsplit('_', 1)[0], []).append((len(x) / rate, L, pk))
    print('  '.join('%s %d:%.1fs %.0f/%.0f' % (g, len(v), np.mean([a for a, b, c in v]), np.mean([b for a, b, c in v]), max(c for a, b, c in v)) for g, v in groups.items()))
    print('complaints:', bad or 'none')
    if sheet:
        import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
        cols = 6; rows = (len(data) + cols - 1) // cols
        fig, ax = plt.subplots(rows, cols, figsize=(cols * 2, rows * 1.2), dpi=100, squeeze=False)
        for a in ax.flat: a.axis('off')
        for a, (name, x, rate, L, pk) in zip(ax.flat, data):
            a.specgram(x + 1e-7 * np.random.randn(len(x)), NFFT=256, Fs=rate, noverlap=192, vmin=-110, vmax=-30, cmap='magma')
            a.plot(np.arange(len(x)) / rate, rate / 4 + x * rate / 4, 'c', lw=.3, alpha=.6); a.set_title('%s %.2fs' % (name, len(x) / rate), fontsize=6)
        plt.tight_layout(pad=.2); plt.savefig(sheet)
    if tag:
        import sherpa_onnx
        d = SRC + '/asr/sherpa-onnx-ced-base-audio-tagging-2024-04-19/'
        t = sherpa_onnx.AudioTagging(sherpa_onnx.AudioTaggingConfig(model=sherpa_onnx.AudioTaggingModelConfig(ced=d + 'model.int8.onnx', num_threads=2), labels=d + 'class_labels_indices.csv', top_k=3))
        seen = set()
        for name, x, rate, L, pk in data:
            y = x / (np.abs(x).max() + 1e-9) * .8
            y = np.r_[y] if len(y) > rate * 2 else np.r_[np.zeros(rate // 4), y, np.zeros(rate)]
            st = t.create_stream(); st.accept_waveform(rate, y.astype(np.float32)); r = t.compute(st)
            print('%-24s %s' % (name, ', '.join('%s %.2f' % (e.name, e.prob) for e in r)))
