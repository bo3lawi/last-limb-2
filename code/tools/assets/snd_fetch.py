"""Files the answers of ElevenLabs away: each take of the second session (25 December) as <who>_words / <who>_cries / say_a / say_b in tools/assets/eleven/more,
with the place of every line in lines.json, from the word times that come with the answer.  snd_fetch.py answer.json ..."""
import json, os, re, sys, urllib.request
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'eleven', 'more')
WHO = {'Viking Bjorn': 'man0', 'Harry': 'man1', 'George': 'man2', 'Josh': 'man3', 'Daniel': 'king', 'Callum': 'jester', 'Ancient Beast': 'brute', 'Lola': 'woman', 'Silas': 'say'}

def lines(words, prompt):
    """[(line without its tags, begin, end)]: the words of the answer in the order of the prompt"""
    out = []; at = 0; words = [w for w in words if w.get('type') == 'word']
    for row in [r for r in prompt.split('\n') if r.strip()]:
        n = len(row.split()); mine = words[at:at + n]; at += n; inside = False; spoken = []
        for w in mine:
            t = w['text']
            if t.startswith('['): inside = True
            if not inside: spoken.append(w)
            if t.endswith(']'): inside = False
        out.append((re.sub(r'\[[^]]*\]\s*', '', row).strip(), spoken[0]['start'], spoken[-1]['end']))
    return out

def main(paths):
    os.makedirs(OUT, exist_ok=True); table = os.path.join(OUT, 'lines.json'); have = json.load(open(table)) if os.path.exists(table) else {}
    for p in paths:
        for m in json.load(open(p)).get('media', []):
            who = next((v for k, v in WHO.items() if m['voice']['name'].startswith(k)), None); text = m['prompt']
            if not who: print('who is', m['voice']['name']); continue
            name = ('say_a' if 'Heads will roll' in text else 'say_b') if who == 'say' else who + ('_cries' if '[long pause]' in text else '_words')
            old = [k for k in have if k.rstrip('0123456789') == name]
            if any(have[k]['id'] == m['generation_id'] for k in old): continue
            name += str(len(old)); urllib.request.urlretrieve(m['url'], os.path.join(OUT, name + '.mp3'))
            have[name] = {'id': m['generation_id'], 'secs': m['duration_secs'], 'lines': lines(m['words'], text)}; print(name, m['duration_secs'], len(have[name]['lines']))
    json.dump(have, open(table, 'w'), indent=0)
main(sys.argv[1:])
