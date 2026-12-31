#!/bin/bash
# pic.sh <id> <mode> <frame[,frame...]> <seed> <out.png>, run from the project folder: plays with a fixed time step, stands still
# at each of these frames and takes a picture (several are joined). The same frame of two versions can be compared pixel by pixel.
HERE=$(cd $(dirname $0); pwd); . $HERE/env.sh $1; D=$RIG/pic; O=$(realpath -m $5); F=($(echo $3 | tr , ' ')); L=${F[-1]}
rm -rf $D/src/source; mkdir -p $D/src; tar cf - --exclude=build --exclude='*.dol' --exclude='*.elf' --exclude=.git . | tar xf - -C $D/src
sed -i 's/ticks_to_millisecs(now - last) > 70/true/' $D/src/source/people.cpp
W="$2 $3 $4 $XTRA"; O_=$(cat $D/flags 2>/dev/null)
if [ "$O_" != "$W" ]; then case "$O_$W" in *LL_PROF*) rm -rf $D/src/build;; *) for f in $(cd $D/src && grep -l LL_ source/*.cpp); do rm -f $D/src/build/$(basename $f .cpp).o; done;; esac; fi; echo "$W" > $D/flags      # other switches: what knows switches is built again
rm -f $D/src/lastlimb.dol; (cd $D/src && ./build.sh "EXTRA=-DLL_AUTO=$2 -DLL_SEED=$4 -DLL_FRAMES=$3 $XTRA" 2>&1 | grep -E "rror|not found"); [ -f $D/src/lastlimb.dol ] || { echo "BUILD FAILED"; exit 1; }
user $D/emu 0
[ -e /tmp/.X11-unix/X${DISPLAY#:} ] || { setsid Xvfb $DISPLAY -screen 0 1280x720x24 >/dev/null 2>&1 </dev/null & sleep 1; }
LD_LIBRARY_PATH=$LD_LIBRARY_PATH_RIG setsid $DOLPHIN -u $D/emu -p x11 -v Vulkan -e $D/src/lastlimb.dol >$D/out.txt 2>&1 </dev/null & P=$!
sleep 3; for w in $(xdotool search --name Dolphin); do xdotool windowmove $w 0 0 windowsize $w 1280 720; done; rm -f $D/shot*.png
for ((k = 1; k <= ${#F[@]}; k++)); do      # the emulator is stopped for the picture: on a busy machine nothing else is quick enough
	for i in $(seq 3000); do grep -aq "LL frozen $k" $D/emu/Logs/dolphin.log && break; kill -0 $P 2>/dev/null || break; sleep .05; done; sleep ${WAIT:-.1}; kill -STOP $P
	ffmpeg -loglevel error -y -f x11grab -draw_mouse 0 -video_size 1280x720 -i $DISPLAY.0+0,0 -frames:v 1 $D/shot$k.png; kill -CONT $P
done
[ ${#F[@]} = 1 ] && cp $D/shot1.png $O || montage $(for ((k = 1; k <= ${#F[@]}; k++)); do echo $D/shot$k.png; done) -tile ${TILE:-2x} -geometry ${GEO:-600x+4+4} $O
grep -a OSREPORT $D/emu/Logs/dolphin.log | cut -c56- | grep "round over\|LL time" | tail -4; kill -9 $P
