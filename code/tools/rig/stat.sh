#!/bin/bash
# stat.sh <id> <mode> <seconds> [seed], run from the project folder; XTRA="-DLL_PROF" adds more build switches
HERE=$(cd $(dirname $0); pwd); . $HERE/env.sh $1; S=${4:-1}; D=$RIG/s$2-$S
mkdir -p $D/src; tar cf - --exclude=build --exclude='*.dol' --exclude='*.elf' --exclude=.git . | tar xf - -C $D/src
rm -f $D/src/lastlimb.dol; (cd $D/src && ./build.sh "EXTRA=-DLL_AUTO=$2 -DLL_SEED=$S $XTRA" 2>&1 | grep -E "rror|not found"); [ -f $D/src/lastlimb.dol ] || { echo "BUILD FAILED"; exit 1; }
user $D/emu 0
timeout -s KILL $3 $DOLPHIN -u $D/emu -p headless -v Null -e $D/src/lastlimb.dol >/dev/null 2>&1 </dev/null
grep -a OSREPORT $D/emu/Logs/dolphin.log | cut -c56- > $D/log
echo "== mode $2 seed $S"; grep -a "round over\|LL time" $D/log; grep -aoE "(player|knight) (hits|is stopped)" $D/log | sort | uniq -c
