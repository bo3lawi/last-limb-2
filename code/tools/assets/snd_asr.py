"""Lets an open recogniser (NVIDIA Parakeet through sherpa-onnx) listen to the spoken files.  snd_asr.py say/* voice/*_mercy_*"""
import sys, glob, fnmatch, os, re, difflib
import numpy as np
from snd_lib import *
from snd_check import read
import sherpa_onnx

def hear(patterns):
    d = SRC + '/asr/sherpa-onnx-nemo-parakeet-tdt-0.6b-v2-int8/'
    r = sherpa_onnx.OfflineRecognizer.from_transducer(d + 'encoder.int8.onnx', d + 'decoder.int8.onnx', d + 'joiner.int8.onnx', d + 'tokens.txt', num_threads=2, model_type='nemo_transducer')
    for f in sorted(glob.glob(OUT + '/**/*.snd', recursive=True)):
        name = os.path.relpath(f, OUT)[:-4]
        if not any(fnmatch.fnmatch(name, p) for p in patterns): continue
        x, rate, loop, _ = read(f); y = np.r_[np.zeros(rate // 2), x / np.abs(x).max() * .7, np.zeros(rate // 2)]
        st = r.create_stream(); st.accept_waveform(rate, y.astype(np.float32)); r.decode_stream(st); yield name, st.result.text

if __name__ == '__main__':
    words = lambda s: re.sub('[^a-z ]', '', s.lower().replace('1', 'one').replace('2', 'two').replace('3', 'three').replace('4', 'four').replace('5', 'five')).split()
    want = {}
    import snd_say; want.update({'say/%s_0' % k: v for k, v in snd_say.LINES.items()})
    good = n = 0; out = []
    for name, got in hear(sys.argv[1:] or ['say/*']):
        if name in want:
            score = difflib.SequenceMatcher(None, ' '.join(words(want[name])), ' '.join(words(got))).ratio(); n += 1; good += score > .85
            if score <= .85: out.append('%s: "%s" heard "%s"' % (name, want[name], got))
        else: out.append('%s: "%s"' % (name, got))
    if n: print('%d of %d lines heard as written' % (good, n))
    print('\n'.join(out))
