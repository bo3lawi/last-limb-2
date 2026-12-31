# sound: hand-over

## What there is
- `source/sound.h` (whole interface), `source/sound.cpp` (own mixer straight into the audio DMA: distance and left/right for one or two
  listeners, priorities on 22+6 voices, no direct repeats, slow motion, echo per arena, limiter, announcer queue, loops).
- 543 files in `assets/out/snd`, 4.85 MB (packed by the engine's pak): every effect of `enum Snd`, all announcer lines, voices of four men,
  brute, jester, king and skeleton, stands, nine arena loops with single sounds now and then. Credits in `assets/CREDITS.md`.
- Scripts `tools/assets/snd_*.py` (run with `/tmp/snd/v/bin/python`, not Blender's). Fresh machine: `tools/assets/snd_fetch.sh` first.
  They are repeatable (same bytes). `snd_voice.py` takes 3 minutes (`men` or `others` for half), `snd_say.py` 100 s, the rest about a minute.
  After a change of recordings run `snd_credits.py`.

## How it was checked
- `tools/soundtest.cpp` (head of the file says how to build): every effect, line and voice sounds, 12 at once never reaches full scale,
  stale lines drop, pause, loops, left/right, distance, no orphan files. Writes a 61 s made-up fight (`/tmp/shots/sound/demo.wav`).
- `snd_check.py` (levels, clicks, `--sheet`, `--tag` audio tagging), `snd_asr.py` (a recogniser heard 64 to 66 of 66 announcer lines).
- Dolphin (LL_AUTO=1, DumpAudio): 514 sounds loaded in .4 s, mixer about 100 of 5000 us (worst 211), one late block at start, no crash.
- Nobody has listened to it with ears. Speaker of the remote (`playRemote`) never tried, off by default.

## What others must do
Only the old `play()`, `crowdLevel()` and `ears()` are called so far. Still to be called:
- arenas: `ambience(<sound line of the arena>)` when an arena is shown, `ambience("")` to leave; it also sets echo and step sound.
- core/menu: `playAt`/`loopAt` with places, `voice()` with one pitch and number per fighter (and throat), `announce()` from the events,
  `soundSlow()`, `soundPause()`, `soundStop()`, the U_* menu sounds, `soundSet` in the options.
- never `assetDrop` anything beginning with `snd/`: the mixer plays straight from that memory.

## Weak
- Words of announcer and fighters are ElevenLabs takes (`snd_eleven.py`: which take belongs to whom, CAST; second voices for king, jester and brute with KING=B, JESTER=A, BRUTE=B), 32 kHz.
  Screams, hits and grunts are recordings.
- Crowd boo, laughter and applause are built from single voices and hands, and sound thinner than the recorded roars.

## ElevenLabs sound effects (2026-12-25)
- 147 takes in tools/assets/eleven/fx/<name>_<n>.mp3 (eleven_text_to_sound_v3). snd_lib: E(name, i, seconds) = a blow cut so that layers strike together, raw(name, i) = the take as it came. They lead, the older recordings lie 4 to 8 dB below.
- No instruments any more: S_HORN is a battle cry, S_DRUM a garrison stamping once; parry, glint, combo, unlock and heal have no made tones.
- S_MELON is new (fruit cut in the air). Chosen with a tagging model and measurements; nobody listened yet.

## Pain and fists (2026-12-25)
- `docs/notes/sound_review.md`: every sound and line, how often, verdict. How agony runs is there too; code: `agony()`, `maim()`, `hush()` in `audio.cpp`, `voiceBusy/voiceStop` and the ducking (`moans`) in `sound.cpp`.
- `snd_pain.py [who ...]` makes scream, agony, sob (each person) and weak, last, choke (set `any`) from tools/assets/eleven/pain; `snd_takes.py` finds and measures the cries in a take. Set `woman` has only cries, her words come from the lightest man.
- Fists: S_WHOOSH_FIST, S_PUNCH (flesh, cloth), S_PUNCH_FACE, S_PUNCH_MAIL, S_PUNCH_PLATE. `audio.cpp` picks them by itself from E_SWING (n = W_FIST), E_HIT (n = HEAD: face), E_DENT, E_BLOCK, E_SHIELD when the weapon of the attacker is W_FIST.
- Blows, steps and swings are a little brighter or duller each time (`bright`), which costs no memory.

## Second session of voices (tools/assets/eleven/more)
- snd_fetch.py loads takes, snd_more.py cuts and checks lines, snd_new.py says which line belongs to which sound; snd_voice.py, snd_pain.py and snd_say.py put them behind the old ones.
- Running a snd_*.py for only one person overwrites its snd_used_*.txt: take that file back from git afterwards.
- pick() in sound.cpp keeps up to four versions back; words about a lost limb come at most every 9 seconds from anybody.
- The sounds are a pack of their own in MEM2 (dol_add.py): room 14 MB, 11.5 used.
