#!/bin/sh
# Fetches the free recordings the snd_*.py scripts cut their sounds from (all CC0 or CC-BY, see assets/CREDITS.md) and the speech model,
# into /tmp/snd (or $LL_SND): src/ the repositories, pool/ one mono 48 kHz WAV per recording, kok/ Kokoro. Then:
#   python3 -m venv /tmp/snd/v && /tmp/snd/v/bin/pip install numpy scipy soundfile numba kokoro-onnx
set -e
D=${LL_SND:-/tmp/snd}; mkdir -p "$D/src" "$D/pool" "$D/kok"; cd "$D/src"
get() { [ -d "$2" ] || git clone -q --depth 1 "https://github.com/$1" "$2"; }
get hoffspot/conquest conquest                        # Apache 2.0; client/sounds: CC0 recordings, sources in client/js/audio/recorded.js
get lavenderdotpet/CC0-Public-Domain-Sounds CC0-Public-Domain-Sounds    # CC0
get blkpanfa/sidekick-sounds sidekick-sounds          # CC0 (Still North Media swords and bows)
get joepio/godot-crowd-sound godot-crowd-sound        # crowd samples: CC0 recordings from freesound
get mayerwin/halloween-soundboard halloween-soundboard   # a licence per sound (CREDITS.md): only CC0 and CC BY ones are used
K=https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0
[ -f "$D/kok/kokoro.onnx" ] || curl -sLo "$D/kok/kokoro.onnx" $K/kokoro-v1.0.onnx      # Apache 2.0
[ -f "$D/kok/voices.bin" ] || curl -sLo "$D/kok/voices.bin" $K/voices-v1.0.bin
conv() { [ -f "$D/pool/$2.wav" ] || ffmpeg -nostdin -loglevel error -y -i "$1" -ac 1 -ar 48000 -c:a pcm_f32le "$D/pool/$2.wav" || echo "not converted: $1"; }
for f in conquest/client/sounds/*.mp3; do n=${f##*/}; conv "$f" "con_${n%.*.mp3}"; done
for f in sidekick-sounds/sword/*/*.flac; do n=${f##*/}; conv "$f" "sn_${n%.flac}"; done
for f in godot-crowd-sound/addons/crowd_sound/samples/*.ogg; do n=${f##*/}; conv "$f" "cro_${n%.ogg}"; done
for f in halloween-soundboard/src/sounds/*/*/*.mp3; do [ -f "$f" ] && { n=${f##*/}; conv "$f" "hal_${n%.mp3}"; }; done
cc0() { d="CC0-Public-Domain-Sounds/$1"; p=$2; for f in "$d"/*.ogg "$d"/*.wav "$d"/Audio/*.ogg; do [ -f "$f" ] && { n=${f##*/}; conv "$f" "${p}_$(echo "${n%.*}" | tr ' ' '-')"; }; done; true; }
cc0 100-CC0-SFX rub1; cc0 100-CC0-wood-metal-SFX rubwm; cc0 100-cc0-sfx-2 rub2; cc0 25-CC0-bang-sfx rubbang; cc0 25-CC0-mud-sfx rubmud; cc0 30-cc0-sfx-loops rubloop
cc0 40-cc0-water-splash-slime-sfx rubwet; cc0 75-cc0-breaking-falling-hit-sfx rubfall; cc0 80-CC0-RPG-SFX rubrpg; cc0 80-CC0-creature-SFX rubcre; cc0 80-CC0-creature-sfx-2 rubcre2
cc0 kenney_impactsounds ken; cc0 kenney_interfacesounds ken; cc0 kenney_rpgaudio ken
cc0 "Micro Pack - Organic Wooshes" bbw; cc0 "Micro Pack - Kitchen Knives" bbk; cc0 "bb - Toolbox Rummaging (Sept 2021)" bbt; cc0 beast_or_animal beast; cc0 metal_interactions metal
ls "$D/pool" | wc -l
