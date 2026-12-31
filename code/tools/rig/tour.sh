#!/bin/bash
# tour.sh <id> <views> <folder for pictures> [build switches], run from the project folder: pictures of a fight in all arenas (source/tour.cpp): look1 look2 fight1 fight2 shot replay won.
# views: 1 over the shoulder, 2 own eyes, 4 two halves, 7 all. -DLL_TOUR_FROM=n -DLL_TOUR_N=n: only these arenas. SKIP=1 takes the program built last time. Then: sheet <folder>
HERE=$(cd $(dirname $0); pwd); . $HERE/env.sh $1; D=$RIG/tour; mkdir -p $D/src $3; O=$(realpath $3); T="-DLL_TOUR=$(($2 | 8)) $4"
if [ -z "$SKIP" ]; then
	rm -rf $D/src/source; tar cf - --exclude=./build --exclude='*.dol' --exclude='*.elf' --exclude=.git --exclude=tools/cover . | tar xf - -C $D/src
	[ "$(cat $D/flags 2>/dev/null)" = "$T" ] || rm -f $D/src/build/{tour,main,world,gfx}.o; case "$(cat $D/flags 2>/dev/null)$T" in *PROF*) rm -f $D/src/build/*.o;; esac; echo "$T" > $D/flags
	rm -f $D/src/lastlimb.dol; (cd $D/src && JOBS=3 nice ./build.sh "EXTRA=$T" 2>&1 | grep -E "rror|not found"); [ -f $D/src/lastlimb.dol ] || { echo "BUILD FAILED"; exit 1; }
fi
[ -n "$BUILDONLY" ] && exit; user $D/emu 0
[ -e /tmp/.X11-unix/X${DISPLAY#:} ] || { setsid Xvfb $DISPLAY -screen 0 1280x720x24 >/dev/null 2>&1 </dev/null & sleep 1; }
LD_LIBRARY_PATH=$LD_LIBRARY_PATH_RIG setsid $DOLPHIN -u $D/emu -p x11 -v Vulkan -e $D/src/lastlimb.dol >$D/out.txt 2>&1 </dev/null & P=$!; trap 'kill -9 $P 2>/dev/null' EXIT TERM
L=$D/emu/Logs/dolphin.log; for q in 1 2 3; do sleep 1; for w in $(xdotool search --name Dolphin); do xdotool windowmove $w 0 0 windowsize $w 1280 720; done; done
n=0; e=$((SECONDS + ${LONG:-900})); while [ $SECONDS -lt $e ]; do
	s=$(grep -a "LL shot" $L 2>/dev/null | sed -n "$((n + 1))p" | sed 's/.*LL shot //' | tr -d '\r'); [ -z "$s" ] && { grep -aq "LL shows done" $L 2>/dev/null && break; kill -0 $P 2>/dev/null || break; sleep .04; continue; }
	sleep ${WAIT:-.12}; kill -STOP $P; ffmpeg -loglevel error -y -f x11grab -draw_mouse 0 -video_size 1280x720 -i $DISPLAY.0+0,0 -frames:v 1 $O/$s.jpg -q:v 3; kill -CONT $P; n=$((n + 1))
done
grep -a OSREPORT $L | cut -c56- | grep "LL time" | tail -${LINES_:-3}; grep -aic "exception\|invalid read\|panic" $L | sed 's/^/crash lines: /'; echo "$n pictures"
