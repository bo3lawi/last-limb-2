#!/bin/bash
# trial.sh <id> <what> "<script and its arguments>" "<shots>" [log lines], run from the project folder: builds a copy that begins at once with a challenge or a lesson
# (what: see LL_TRIAL in main.cpp: 0 .. 9, "0two", m, p, t0) and plays it with a script. SPEED, SLOW as in play.sh. XTRA=-DLL_43: a 4:3 picture (after another XTRA remove /tmp/rig<id>/trial/build)
HERE=$(cd $(dirname $0); pwd); . $HERE/env.sh $1; D=$RIG/trial; mkdir -p $D
rsync -a --delete --exclude=build --exclude='*.dol' --exclude='*.elf' --exclude=.git --exclude=data/assets.pak --exclude=data/sounds.pak ./ $D/ 2>/dev/null || { rm -rf $D/source; tar cf - --exclude=./build --exclude='*.dol' --exclude=.git . | tar xf - -C $D; }
(cd $D && JOBS=${JOBS:-2} nice ./build.sh "EXTRA=-DLL_TRIAL $XTRA" 2>&1 | grep -E " error |error:|not found"); [ -f $D/lastlimb.dol ] || { echo "BUILD FAILED"; exit 1; }
user $RIG/emu; mkdir -p $RIG/emu/Wii/shared2; printf "%s" "$2" > $RIG/emu/Wii/shared2/lltrial
cd $D && $HERE/play.sh $1 "$3" "$4" ${5:-12}
