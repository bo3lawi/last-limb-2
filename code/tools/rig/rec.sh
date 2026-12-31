#!/bin/bash
# rec.sh <id> "<words>" <out folder>, run from the project folder: films for a trailer. Walks as walk.sh does (words: head of source/walk.cpp), Dolphin itself writes every
# picture that is drawn between ! and ! (tools/rig/reccut.py cuts them out, with the sound). TRIAL="0 f900" instead of words: a challenge played by trialbot.cpp.
# IR = size of the picture (3: 1080 lines), XTRA = build switches, LIMIT = seconds of real time, SKIP=1 takes the program built last time.
HERE=$(cd $(dirname $0); pwd); . $HERE/env.sh $1; D=$RIG/rec; O=$(realpath -m $3); mkdir -p $D/src $O; F="-DLL_REC -DLL_WALK $XTRA"; [ -n "$TRIAL" ] && F="-DLL_REC -DLL_TRIAL $XTRA"
if [ -z "$SKIP" ]; then
	W=$(cat $D/flags 2>/dev/null); [ "$W" = "$F" ] || for f in $(grep -l LL_ source/*.cpp); do rm -f $D/src/build/$(basename $f .cpp).o; done; echo "$F" > $D/flags
	rm -rf $D/src/source; tar cf - --exclude=./build --exclude='*.dol' --exclude='*.elf' --exclude=.git --exclude=data/sounds.pak --exclude=tools/cover --exclude=tools/assets/eleven . | tar xf - -C $D/src
	# the crowd's shouts of the free ElevenLabs plan may not be sold: films do without them (and without the announcer, see announce())
	(cd $D/src/assets/out/snd/amb && for n in 1 3; do cp crowd_small_bit_0.snd crowd_small_bit_$n.snd; done; for n in 0 1 3; do cp crowd_big_bit_2.snd crowd_big_bit_$n.snd; done; touch crowd_*.snd)
	rm -f $D/src/lastlimb.dol; (cd $D/src && JOBS=${JOBS:-2} nice ./build.sh "EXTRA=$F" 2>&1 | grep -E "rror|not found|undefined"); [ -f $D/src/lastlimb.dol ] || { echo "BUILD FAILED"; exit 1; }
fi
[ -n "$BUILDONLY" ] && exit; rm -rf $D/emu/Dump; user $D/emu 0
python3 - $D/emu/Config ${IR:-3} ${ANISO:-2} <<'P'
import configparser, sys
def put(f, d):
	c = configparser.ConfigParser(strict=False); c.optionxform = str; c.read(f)
	for s, k, v in d:
		if not c.has_section(s): c.add_section(s)
		c.set(s, k, v)
	c.write(open(f, 'w'))
put(sys.argv[1] + '/Dolphin.ini', [('Movie', 'DumpFrames', 'True'), ('Movie', 'DumpFramesSilent', 'True'), ('DSP', 'DumpAudio', 'True'), ('DSP', 'DumpAudioSilent', 'True')])
put(sys.argv[1] + '/GFX.ini', [('Settings', 'InternalResolution', sys.argv[2]), ('Settings', 'DumpFormat', 'mkv'), ('Settings', 'DumpEncoder', ''), ('Settings', 'UseLossless', 'True'), ('Settings', 'FrameDumpsResolutionType', '1'), ('Settings', 'AspectRatio', '1'), ('Enhancements', 'MaxAnisotropy', sys.argv[3])])
put(sys.argv[1] + '/Logger.ini', [('Logs', 'FRAMEDUMP', 'True')])
P
mkdir -p $D/emu/Wii/shared2; rm -f $D/emu/Wii/shared2/lastlimb3.dat; echo "$2" > $D/emu/Wii/shared2/walk.txt; [ -n "$TRIAL" ] && printf "%s" "$TRIAL" > $D/emu/Wii/shared2/lltrial
[ -e /tmp/.X11-unix/X${DISPLAY#:} ] || { setsid Xvfb $DISPLAY -screen 0 1280x720x24 >/dev/null 2>&1 </dev/null & sleep 1; }
LD_LIBRARY_PATH=$LD_LIBRARY_PATH_RIG LP_NUM_THREADS=${THREADS:-4} setsid nice $DOLPHIN -u $D/emu -p x11 -v Vulkan -e $D/src/lastlimb.dol >$D/out.txt 2>&1 </dev/null & P=$!; trap 'kill -9 $P 2>/dev/null' EXIT TERM
e=$((SECONDS + ${LIMIT:-600})); while [ $SECONDS -lt $e ] && kill -0 $P 2>/dev/null; do sleep .5; grep -aq "LL walk over\|LL pictures done" $D/emu/Logs/dolphin.log && break; done
kill -TERM $P; for i in $(seq 40); do kill -0 $P 2>/dev/null || break; sleep .25; done; kill -9 $P 2>/dev/null
grep -a "OSREPORT" $D/emu/Logs/dolphin.log | cut -c56- | grep "LL rec\|LL walk\|LL story\|LL arena\|${LOG:-LL rec}" > $O/log.txt; tail -${LINES_:-6} $O/log.txt; rm -f $O/raw*; for f in $(find $D/emu/Dump -type f); do mv $f $O/raw_$(basename $f); done; ls -la $O | tail -n +4
