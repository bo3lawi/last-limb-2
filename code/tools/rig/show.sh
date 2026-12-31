#!/bin/bash
# show.sh <id> <what> <folder for pictures> [build switches], run from the project folder: pictures of the engine alone, see source/show.cpp
# (1 people, 2 arenas, 3 a melee, 4 speed: prints LL time, 5 burning, frozen ... and blades). SKIP=1 takes the program built last time. ONLY=text only pictures with that in their name.
HERE=$(cd $(dirname $0); pwd); . $HERE/env.sh $1; D=$RIG/show; mkdir -p $D/src $3; O=$(realpath $3)
if [ -z "$SKIP" ]; then
	rm -rf $D/src/source; tar cf - --exclude=./build --exclude='*.dol' --exclude='*.elf' --exclude=.git --exclude=tools/cover . | tar xf - -C $D/src
	[ "$(cat $D/flags 2>/dev/null)" = "$2 $4" ] || rm -rf $D/src/build; echo "$2 $4" > $D/flags
	rm -f $D/src/lastlimb.dol; (cd $D/src && JOBS=3 nice ./build.sh "EXTRA=-DLL_SHOW=$2 -DLL_PROF $4" 2>&1 | grep -E "rror|not found"); [ -f $D/src/lastlimb.dol ] || { echo "BUILD FAILED"; exit 1; }
fi
user $D/emu ${SPEED:-1.0}
[ -e /tmp/.X11-unix/X${DISPLAY#:} ] || { setsid Xvfb $DISPLAY -screen 0 1280x720x24 >/dev/null 2>&1 </dev/null & sleep 1; }
LD_LIBRARY_PATH=$LD_LIBRARY_PATH_RIG setsid $DOLPHIN -u $D/emu -p x11 -v Vulkan -e $D/src/lastlimb.dol >$D/out.txt 2>&1 </dev/null & P=$!; trap 'kill -9 $P 2>/dev/null' EXIT TERM
L=$D/emu/Logs/dolphin.log; for q in 1 2 3; do sleep 1.4; for w in $(xdotool search --name Dolphin); do xdotool windowmove $w 0 0 windowsize $w 1280 720; done; done
n=0; for i in $(seq ${LONG:-1500}); do
	s=$(grep -a "LL shot" $L 2>/dev/null | sed -n "$((n + 1))p" | sed 's/.*LL shot //' | tr -d '\r'); [ -z "$s" ] && { grep -aq "LL shows done" $L 2>/dev/null && break; kill -0 $P 2>/dev/null || break; sleep .04; continue; }
	sleep ${WAIT:-.05}; kill -STOP $P; [[ "$s" == *"$ONLY"* ]] && ffmpeg -loglevel error -y -f x11grab -draw_mouse 0 -video_size 1280x720 -i $DISPLAY.0+0,0 -frames:v 1 $O/$s.png; kill -CONT $P; n=$((n + 1))
done
grep -a OSREPORT $L | cut -c56- | grep "LL" | grep -v "shot\|remote" | tail -${LINES_:-14}; grep -aic "exception\|invalid read\|panic" $L | sed 's/^/crash lines: /'; kill -9 $P; echo "$n pictures"
