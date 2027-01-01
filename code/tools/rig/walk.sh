#!/bin/bash
# walk.sh <id> "<words>" <out.png>, run from the project folder: walks through menus and fights by a list of presses (words: head of source/walk.cpp) and joins
# the pictures taken at every s. Example: walk.sh 25 "w90 s D A w40 s" /tmp/a.png. SAVE=1 keeps the progress of the last walk, else it begins anew.
# CARD=good|wrong|missing|none with XTRA=-DLL_CARD: as on a real Wii, sounds.pak on the card, too short, not there, no card; without -DLL_CARD: boot.dol in Dolphin.
# TIMES="2 1": also pictures after so many seconds, for what comes before the menus. -DLL_DIRT: memory is full of rubbish at the start, as on a real Wii.
# XTRA: more build switches. TILE=2 pictures in a row, SIZE=600 their width, LOG="LL gold" lines of the log to show, SHAPE=4x3.
HERE=$(cd $(dirname $0); pwd); . $HERE/env.sh $1; D=$RIG/walk; O=$(realpath -m $3); N=$(echo " $2 " | grep -o " s\b" | wc -l); F="-DLL_WALK $XTRA"; [ "$SHAPE" = 4x3 ] && F="$F -DLL_43"
mkdir -p $D/src; W=$(cat $D/flags 2>/dev/null)
# other switches: only what knows switches is built again
[ "$W" = "$F" ] || case "$W$F" in *LL_PROF*) rm -rf $D/src/build;; *) for f in $(grep -l LL_ source/*.cpp); do rm -f $D/src/build/$(basename $f .cpp).o; done;; esac; echo "$F" > $D/flags
rsync -a --delete --exclude=build --exclude='*.dol' --exclude='*.elf' --exclude=.git --exclude=data/assets.pak --exclude=data/sounds.pak ./ $D/src/ 2>/dev/null || { rm -rf $D/src/source $D/src/assets/out; tar cf - --exclude=build --exclude='*.dol' --exclude='*.elf' --exclude=.git --exclude=data/assets.pak --exclude=data/sounds.pak . | tar xf - -C $D/src; }
rm -f $D/src/lastlimb.dol; (cd $D/src && JOBS=2 nice ./build.sh "EXTRA=$F" 2>&1 | grep -E "rror|not found|undefined"); [ -f $D/src/lastlimb.dol ] || { echo "BUILD FAILED"; exit 1; }
user $D/emu 0; sed -i "s/InternalResolution = .*/InternalResolution = ${IR:-1}/" $D/emu/Config/GFX.ini; mkdir -p $D/emu/Wii/shared2; [ -n "$SAVE" ] || rm -f $D/emu/Wii/shared2/lastlimb3.dat; echo "$2" > $D/emu/Wii/shared2/walk.txt
[ -e /tmp/.X11-unix/X${DISPLAY#:} ] || { setsid Xvfb $DISPLAY -screen 0 1280x720x24 >/dev/null 2>&1 </dev/null & sleep 1; }
# as on a real Wii: the small program and a card made from the folder Load/WiiSDSync
DOL=$D/src/lastlimb.dol; SD=False; if [ -n "$CARD" ]; then
	DOL=$D/src/build/main.dol; S=$D/emu/Load/WiiSDSync/apps/last-limb-2; mkdir -p $S; [ "$CARD" = none ] || SD=True
	case $CARD in good) cp $D/src/data/sounds.pak $S/;; wrong) head -c 9000000 $D/src/data/sounds.pak > $S/sounds.pak;; *) [ -f $S/sounds.pak ] && mv $S/sounds.pak $D/sounds.aside;; esac
fi
grep -q WiiSDCardEnable $D/emu/Config/Dolphin.ini || sed -i 's/^\[Core\]/[Core]\nWiiSDCard = False\nWiiSDCardAllowWrites = True\nWiiSDCardEnableFolderSync = False/' $D/emu/Config/Dolphin.ini
sed -i "s/^WiiSDCard = .*/WiiSDCard = $SD/; s/^WiiSDCardEnableFolderSync = .*/WiiSDCardEnableFolderSync = $SD/" $D/emu/Config/Dolphin.ini
LD_LIBRARY_PATH=$LD_LIBRARY_PATH_RIG setsid nice $DOLPHIN -u $D/emu -p x11 -v Vulkan -e $DOL >$D/out.txt 2>&1 </dev/null & P=$!
sleep 3; for w in $(xdotool search --name Dolphin); do xdotool windowmove $w 0 0 windowsize $w 1280 720; done; rm -f $D/shot*.png; L=()
for t in $TIMES; do sleep $t; ffmpeg -loglevel error -y -f x11grab -draw_mouse 0 -video_size 1280x720 -i $DISPLAY.0+0,0 -frames:v 1 $D/shott$t.png; L+=($D/shott$t.png); done
for ((k = 1; k <= N; k++)); do
	for i in $(seq 1100); do grep -aq "LL frozen $k\b" $D/emu/Logs/dolphin.log 2>/dev/null && break; kill -0 $P 2>/dev/null || break 2; sleep .05; done; sleep ${WAIT:-.15}; kill -STOP $P
	ffmpeg -loglevel error -y -f x11grab -draw_mouse 0 -video_size 1280x720 -i $DISPLAY.0+0,0 -frames:v 1 $D/shot$k.png; kill -CONT $P; L+=($D/shot$k.png)
done
[ ${#L[@]} = 1 ] && convert ${L[0]} -resize ${SIZE:-1200}x $O || montage "${L[@]}" -tile ${TILE:-2}x -geometry ${SIZE:-600}x+2+2 $O
grep -a OSREPORT $D/emu/Logs/dolphin.log | cut -c56- | grep -E "${LOG:-LL progress}" | tail -${LINES_:-8}; grep -aic "exception\|invalid read\|panic" $D/emu/Logs/dolphin.log | sed 's/^/crash lines: /'; kill -9 $P 2>/dev/null
