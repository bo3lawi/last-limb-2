#!/bin/bash
# frames.sh <id> "<what> f<frame>,<frame>...[;<what> f...]" <out.png>, run from the project folder: the made up player of trialbot.cpp plays challenge <what> (0, 0two ...), one after the other,
# only these pictures are drawn and taken (60 a second; the countdown ends at about 200), joined into one sheet. XTRA=-DLL_43: 4:3 (remove /tmp/rig<id>/trial/build when it changes)
HERE=$(cd $(dirname $0); pwd); . $HERE/env.sh $1; D=$RIG/trial; mkdir -p $D; N=$(echo "$2" | sed 's/[^;]*f//g; s/[;,]/ /g' | wc -w); O=$(realpath -m $3)
rm -rf $D/source; tar cf - --exclude=./build --exclude='*.dol' --exclude=.git . | tar xf - -C $D
[ "$(cat $D/flags 2>/dev/null)" = "$XTRA" ] || rm -rf $D/build; echo "$XTRA" > $D/flags
rm -f $D/lastlimb.dol; (cd $D && JOBS=${JOBS:-2} nice ./build.sh "EXTRA=-DLL_TRIAL $XTRA" 2>&1 | grep -E " error |error:|not found"); [ -f $D/lastlimb.dol ] || { echo "BUILD FAILED"; exit 1; }
user $RIG/emu 0; mkdir -p $RIG/emu/Wii/shared2; printf "%s" "$2" > $RIG/emu/Wii/shared2/lltrial
[ -e /tmp/.X11-unix/X${DISPLAY#:} ] || { setsid Xvfb $DISPLAY -screen 0 1280x720x24 >/dev/null 2>&1 </dev/null & sleep 1; }
LD_LIBRARY_PATH=$LD_LIBRARY_PATH_RIG setsid nice $DOLPHIN -u $RIG/emu -p x11 -v Vulkan -e $D/lastlimb.dol >$RIG/out.txt 2>&1 </dev/null & P=$!
sleep 4; for w in $(xdotool search --name Dolphin); do xdotool windowmove $w 0 0 windowsize $w 1280 720; done; rm -f $RIG/f*.png; L=
for ((k = 1; k <= N; k++)); do
	for i in $(seq ${LONG:-8000}); do grep -aq "LL frozen $k" $RIG/emu/Logs/dolphin.log 2>/dev/null && break; kill -0 $P 2>/dev/null || break; sleep .05; done; sleep ${WAIT:-.2}; kill -STOP $P
	ffmpeg -loglevel error -y -f x11grab -draw_mouse 0 -video_size 1280x720 -i $DISPLAY.0+0,0 -frames:v 1 $RIG/f$k.png; kill -CONT $P; L="$L $RIG/f$k.png"
done
montage $L -tile ${COLS:-2}x -geometry $((1200 / ${COLS:-2} - 6))x+3+3 $O; grep -a OSREPORT $RIG/emu/Logs/dolphin.log | cut -c56- | grep -i "challenge\|panic\|exception\|missing" | tail -4; kill -9 $P 2>/dev/null; wait $P 2>/dev/null
