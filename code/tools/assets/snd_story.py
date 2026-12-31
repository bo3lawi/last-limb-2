"""The dialogue of the story, spoken with ElevenLabs.  Texts and keys come from source/tale.cpp, the takes lie in tools/assets/eleven/story.
snd_story.py fetch answer.json ... : files the answers of ElevenLabs away, with the times of every word
snd_story.py                       : cuts them into assets/out/snd/story/<key>_0.snd (16 kHz) and says what is missing"""
import json, os, re, sys, urllib.request
from snd_lib import *
from snd_eleven import _cuts
HERE = os.path.dirname(os.path.abspath(__file__)); TAKES = os.path.join(HERE, 'eleven', 'story'); TABLE = os.path.join(TAKES, 'takes.json')
RATE = 16000
SHOUTS = 12000                               # the short calls of tricks.cpp, t...: 230 of them have to fit
SAY = re.compile(r'SAY\((\w+), "(\w+)", "((?:[^"\\]|\\.)*)"\)')
LINES = os.path.join(TAKES, 'lines.txt')      # key|speaker|how|text: what people call out in the fight, and the captive
def script(): return {**{re.sub(r'\W+', ' ', t).strip().lower(): (k, w) for w, k, t in SAY.findall(open(os.path.join(HERE, '../../source/tale.cpp')).read())}, **{re.sub(r'\W+', ' ', t).strip().lower(): (k, w) for k, w, _, t in (l.strip().split('|', 3) for l in open(LINES) if '|' in l)}}
def bare(s): return re.sub(r'\s+', ' ', re.sub(r'\[[^]]*\]', ' ', s)).strip()

def listen(path, rows):
    """long answers come without the times of the words: a recogniser finds the lines"""
    import difflib, subprocess, sherpa_onnx
    global _ear
    d = SRC + '/asr/sherpa-onnx-nemo-parakeet-tdt-0.6b-v2-int8/'
    if '_ear' not in globals(): _ear = sherpa_onnx.OfflineRecognizer.from_transducer(d + 'encoder.int8.onnx', d + 'decoder.int8.onnx', d + 'joiner.int8.onnx', d + 'tokens.txt', num_threads=3, model_type='nemo_transducer')
    p = subprocess.run(['ffmpeg', '-v', 'error', '-i', path, '-f', 'f32le', '-ac', '1', '-ar', '16000', '-'], capture_output=True, check=True); x = np.frombuffer(p.stdout, np.float32)
    s = _ear.create_stream(); s.accept_waveform(16000, x); _ear.decode_stream(s); r = s.result; heard = ''; when = []
    for tok, t in zip(r.tokens, r.timestamps):
        for c in re.sub(r'[^a-z0-9]', '', tok.lower()): heard += c; when.append(t)
    plain = [re.sub(r'[^a-z0-9]', '', q.lower()) for q in rows]; whole = ''.join(plain); place = {}
    for i, j, n in difflib.SequenceMatcher(None, whole, heard, False).get_matching_blocks():
        for k in range(n): place[i + k] = when[j + k]
    out = []; at = 0
    for q, text in zip(plain, rows):
        mine = [place[i] for i in range(at, at + len(q)) if i in place]; at += len(q); out.append([text, mine[0], mine[-1] + .25] if len(mine) > .4 * len(q) else [text, None, None]); 
        if len(mine) < .75 * len(q): print('badly heard:', text)
    for i, r in enumerate(out):                                          # no word at all, like a man without a jaw: what lies between his neighbours
        if r[1] is None: r[1] = out[i - 1][2] + .1 if i else 0; r[2] = (out[i + 1][1] if i + 1 < len(out) else len(x) / 16000) - .1
    return out

def fetch(paths):
    os.makedirs(TAKES, exist_ok=True); have = json.load(open(TABLE)) if os.path.exists(TABLE) else {}
    for p in paths:
        for m in json.load(open(p)).get('media', []):
            name = m['generation_id']
            if name in have: continue
            urllib.request.urlretrieve(m['url'], os.path.join(TAKES, name + '.mp3'))
            if not m.get('words'): have[name] = {'voice': m['voice']['name'], 'secs': m['duration_secs'], 'lines': listen(os.path.join(TAKES, name + '.mp3'), [bare(r) for r in m['prompt'].split('\n') if r.strip()])}; print(m['voice']['name'], len(have[name]['lines']), 'lines by ear'); continue
            words = [w for w in m['words'] if w.get('type') == 'word']; at = 0; rows = []
            for row in [r for r in m['prompt'].split('\n') if r.strip()]:
                n = len(row.split()); mine = words[at:at + n]; at += n; inside = False; said = []
                for w in mine:
                    if w['text'].startswith('['): inside = True
                    if not inside: said.append(w)
                    if w['text'].endswith(']'): inside = False
                rows.append([bare(row), said[0]['start'], said[-1]['end']])
            have[name] = {'voice': m['voice']['name'], 'secs': m['duration_secs'], 'lines': rows}; print(m['voice']['name'], len(rows), 'lines', at, len(words), 'words')
    json.dump(have, open(TABLE, 'w'), indent=0)

def shape(who, x):
    """where he stands: the narrator close to the ear, the dead in their church, Morcant inside his helmet, the twins two at once"""
    x = hp(x, 70)
    if who == 'NOBODY_': return comp(low(x, 170, 3), -20, 3)
    if who == 'BONEKING_': return room(comp(pitch(x, -1), -20, 3), 1.1, .22, 3000, .03)
    if who == 'MORCANT_': return room(eq(eq(x, 420, 5, 1.4), 1500, 3, 1.2), .16, .3, 4500, .004)
    if who == 'TWINS_': return mix((x, 0), (pitch(x, 1.4), -4, .05))
    if who == 'KNIGHT': return room(comp(eq(x, 300, 2, 1.2), -20, 2.5), .5, .12, 4000, .01)
    if who == 'BONES': return room(comp(pitch(x, -1), -20, 3), .5, .16, 3000, .02)
    if who == 'BRUTE': return comp(low(x, 150, 4), -20, 3)
    if who == 'COUNT_': return room(x, .5, .12, 6000, .012)
    if who == 'KING_': return room(x, 1.0, .14, 4500, .03)
    return comp(x, -20, 2.5)

def main():
    book = script(); have = json.load(open(TABLE)); done_ = {}
    for name, t in have.items():
        import subprocess
        p = subprocess.run(['ffmpeg', '-v', 'error', '-i', os.path.join(TAKES, name + '.mp3'), '-f', 'f32le', '-ac', '1', '-ar', str(SR), '-'], capture_output=True, check=True); x = np.frombuffer(p.stdout, np.float32).astype('float64')
        cut = _cuts(x, [(a, b) for _, a, b in t['lines']])
        for (text, a, b), i, j in zip(t['lines'], cut, cut[1:]):
            k = re.sub(r'\W+', ' ', text).strip().lower()
            if k not in book: print('not in the script:', text); continue
            key, who = book[k]; y = trim(x[i:j] / np.abs(x[i:j]).max(), -36, .01); seed(key); put('story/' + key, [lambda y=y, who=who: shape(who, y)], SHOUTS if key[0] == 't' else RATE, -15 if key[0] == 't' else -17); done_[key] = (len(y) / SR, len(text))
    for key, (secs, n) in sorted(done_.items()):
        if not .035 < secs / n < .125: print('odd length:', key, '%.1f s for %d letters' % (secs, n))
    print('missing:', ' '.join(sorted(k for k, _ in book.values() if k not in done_)) or 'none', '| %.0f s in all' % sum(s for s, _ in done_.values())); done()
if __name__ == '__main__': fetch(sys.argv[2:]) if sys.argv[1:2] == ['fetch'] else main()
