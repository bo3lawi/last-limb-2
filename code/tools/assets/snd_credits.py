"""Writes the sound block of assets/CREDITS.md from the lists the other snd_*.py scripts leave (snd_used_*.txt).  Needs the downloads in /tmp/snd."""
import os, re, glob, json
from snd_lib import ROOT, SRC

used = set()
for f in glob.glob(ROOT + '/tools/assets/snd_used_*.txt'): used |= set(open(f).read().split())

def conquest():
    """pool name -> freesound or Still North entries, from the repository's own record"""
    js = open(SRC + '/src/conquest/client/js/audio/recorded.js').read()
    files = {m[0]: re.findall(r'"([^"]+)"', m[1]) for m in re.findall(r'file: "([a-z0-9-]+)\.[0-9a-f]{8}\.mp3", from: \[([^\]]*)\]', js)}
    sources = {m[0]: m[1:] for m in re.findall(r'"([^"]+)": \{ title: "((?:[^"\\]|\\.)*)", by: "([^"]*)", page: "([^"]*)", licence: "([^"]*)"', js)}
    return files, sources
def table(path):
    rows = {}
    for line in open(path):
        c = [x.strip() for x in line.split('|')]
        if len(c) > 5 and c[5].startswith('[link]'):
            rows[re.sub('[^a-z0-9]+', '-', c[1].lower()).strip('-')] = (c[1], c[3], c[4], c[5][7:-1])
    return rows

files, sources = conquest()
con, keys = sorted(n[4:] for n in used if n.startswith('con_')), set()
for n in con:
    assert n in files, n
    keys |= set(files[n])
hal = table(SRC + '/src/halloween-soundboard/CREDITS.md')
out = ['## Sounds', '',
    'All files in assets/out/snd are made by tools/assets/snd_*.py: the recordings below, cut, layered and reshaped, together with our own synthesis.',
    'What has no entry here (low thumps, air, sparks and much more) is synthesised.', '',
    '### Speech', '',
    '- Announcer, the words of all fighters, the story and four shouts of the crowd: made with ElevenLabs on the paid plan (https://elevenlabs.io, model eleven_v4); voices Silas',
    '  (announcer), Viking Bjorn, Harry, George, Josh (four men), Daniel (king), Callum (jester), Ancient Beast (brute), Lola (woman) and more in the story. Takes in tools/assets/eleven,',
    '  eleven/more and eleven/story.',
    '- Sound effects made with ElevenLabs (paid plan, model eleven_text_to_sound_v3), layered with the recordings below: blades, armour, wounds, falls, crowds, bombs, gates and more;',
    '  takes in tools/assets/eleven/fx.',
    '- Screams, agony, sobbing and last breaths: ElevenLabs as well (paid plan; eleven_v4 with the voices named above, and eleven_text_to_sound_v3); takes in tools/assets/eleven/pain.',
    '- Some shouts of the crowd: Kokoro-82M by hexgrad (Apache 2.0), https://huggingface.co/hexgrad/Kokoro-82M, run with kokoro-onnx (MIT).', '',
'### CC0 (public domain)', '',
    '- Ben Jaszczak and Brian Nelson (Still North Media), Medieval Sound Effects: sword, axe and spear swings and clashes, draws, arrows passing;',
    '  taken from https://github.com/blkpanfa/sidekick-sounds and https://github.com/hoffspot/conquest.',
    '- https://github.com/lavenderdotpet/CC0-Public-Domain-Sounds: sound packs by rubberduck (mud, water, creatures, metal, wood, breaking, bangs, spells),',
    '  Kenney (kenney.nl: impacts, footsteps, cloth, books, metal), and the knife, swish and toolbox micro packs found there.']
out += ['- Crowds, Freesound recordings released CC0, through https://github.com/joepio/godot-crowd-sound (clips %s):' % ', '.join(sorted(n[4:] for n in used if n.startswith('cro_'))),
    '  itmightgetloud (829453, 829455, 829456), Sandermotions (494362), D.jones (528799), zedkah (133833), felix.blume (612131).']
out += ['- Freesound recordings released CC0, through https://github.com/hoffspot/conquest (client/sounds):']
for k in sorted(keys):
    if k in sources:
        title, by, page, licence = sources[k]; assert licence.startswith('CC0') or 'ublic' in licence, (k, licence)
        out.append('  - %s by %s, %s (%s)' % (title, by, page, licence))
by_licence = {}
for n in sorted(x[4:] for x in used if x.startswith('hal_')):
    title, by, licence, url = hal[n]; assert licence.startswith('CC0') or licence.startswith('CC BY') and 'NC' not in licence and 'SA' not in licence, (n, licence)
    by_licence.setdefault('CC0' if licence.startswith('CC0') else licence, []).append('- "%s" by %s, %s (through https://github.com/mayerwin/halloween-soundboard; trimmed, pitched, layered)' % (title, by, url.replace(' ', '%20')))
out += by_licence.pop('CC0', [])
for licence, rows in by_licence.items(): out += ['', '### %s (attribution required)' % licence, ''] + rows
p = ROOT + '/assets/CREDITS.md'
old = open(p).read() if os.path.exists(p) else '# Credits\n'
old = re.split(r'\n## Sounds\n', old)
tail = old[1].split('\n## ', 1) if len(old) > 1 else []
open(p, 'w').write(old[0].rstrip('\n') + '\n\n' + '\n'.join(out) + '\n' + ('\n## ' + tail[1] if len(tail) > 1 else ''))
print(len(used), 'recordings,', len(keys), 'sources of conquest')
