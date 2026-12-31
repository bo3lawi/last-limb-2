#!/bin/bash
# play.sh <id> <script.py> "<shots>" [log lines], run from the folder with lastlimb.dol
HERE=$(cd $(dirname $0); pwd); . $HERE/env.sh $1
user $RIG/emu ${SPEED:-1.0}   # SPEED=.5 with SLOW=2: game and hands at half speed, for a busy machine
[ -f $RIG/pid ] && kill -9 $(cat $RIG/pid) 2>/dev/null
[ -e /tmp/.X11-unix/X${DISPLAY#:} ] || { setsid Xvfb $DISPLAY -screen 0 1280x720x24 >/dev/null 2>&1 </dev/null & sleep 1; }
LD_LIBRARY_PATH=$LD_LIBRARY_PATH_RIG setsid $DOLPHIN -u $RIG/emu -p x11 -v Vulkan -e $PWD/lastlimb.dol >$RIG/out.txt 2>&1 </dev/null & echo $! > $RIG/pid
sleep 4; for w in $(xdotool search --name Dolphin); do xdotool windowmove $w 0 0 windowsize $w 1280 720; done; sleep .5
PYTHONPATH=$HERE timeout 110 python3 $2; sleep .5
grep -a OSREPORT $RIG/emu/Logs/dolphin.log | cut -c56- | grep -v "remote\|tuning" | tail -${4:-20}
grep -aic "exception\|invalid read\|panic" $RIG/emu/Logs/dolphin.log | sed 's/^/crash lines: /'; kill -0 $(cat $RIG/pid) 2>/dev/null && echo "still running"
kill -9 $(cat $RIG/pid) 2>/dev/null; rm -f $RIG/pid
I=""; n=0; L=""; for f in $3; do I="$I -i $RIG/$f.png"; c=$((n%2)); r=$((n/2)); x=0; [ $c = 1 ] && x=w0; y=0; for ((k=0;k<r;k++)); do [ $k = 0 ] && y=h0 || y=$y+h0; done; L="$L${L:+|}${x}_$y"; n=$((n+1)); done
[ $n -gt 1 ] && ffmpeg -loglevel error -y $I -filter_complex "xstack=inputs=$n:layout=$L,scale=1800:-1" $RIG/m.png || cp $RIG/$3.png $RIG/m.png
