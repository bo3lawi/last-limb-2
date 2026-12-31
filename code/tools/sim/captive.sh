#!/bin/bash
# captive.sh [rounds]: the experiment under Training, by script and with sanitizers: opened, every test step of captive.cpp, wild blades, put together, left, so many times.
# Fails on a crash, a broken number, or when it keeps more models or memory from round to round. The game does not need a Nunchuk for it: tools/host gives one to the first remote only when a word n is used.
# HAND="words": one round with these words instead, and what came of it (tools/sim/captive_hand.py writes slow lines).
cd $(dirname $0)/../..; N=${1:-10}; export ID=${ID:-cap}; O=/tmp/llhost$ID
XTRA="-DLL_WALK $XTRA" MODES=0 ONLY=1 tools/host/run.sh >/tmp/captive$ID.build 2>&1; [ -x $O/soak0 ] || { cat /tmp/captive$ID.build; exit 1; }
W="w200 D A w60 D D D D D A w40"; T=""; for i in 1 2 3 4 5 6 7 8 9 9 9 10 11 12 13 14 15 16; do T="$T e$i w12"; done
S="q60,20,0 w4 q-60,-10,0 w4 q40,-40,0 w6 q-20,30,90 w5 q10,-20,0 w8"; K="e22 w10 e23 w30 e24 w40 e27 w900 e25 w60 e22 $S e26 w500"      # the small knife: fingers, a slow line, a faint, and he bleeds to death
for ((i = ${FIRST:-0}; i < ${FIRST:-0} + N; i++)); do case $((i % 4)) in 0) M="$T w90 e17 w70";; 1) M="$S $S e2 $S $S n1,0 w40 n0,0 $S -";; 2) M="~ w700 ~ e17 w60";; 3) M="$K e17 w70 e22 $T w60";; esac; W="$W $([ $((i % 5)) = 0 ] || echo R w5) A w70 e0 $M w20 H w5 U A w60"; done      # R: the other man, every time but the fifth
[ ${#W} -lt 4090 ] || echo "too many words: ${#W}"
export ASAN_OPTIONS=detect_leaks=0; [ -n "$HAND" ] && W="w200 D A w60 D D D D D A w40 A w70 $HAND"
export WALK="$W w30"; $O/soak0 1 ${FRAMES:-$((N * 1000 + 1200))} calm talk > /tmp/captive$ID.log 2>&1; R=$?
[ -n "$HAND" ] && grep -a "LL captive" /tmp/captive$ID.log | tail -${LINES_:-60}; grep -aE "captive test 0:" /tmp/captive$ID.log | sed 's/.*test 0/round/'; tail -3 /tmp/captive$ID.log; grep -aE "ERROR|runtime error|nowhere|broken" /tmp/captive$ID.log | head; exit $R
