#!/bin/sh
# heart.sh [runs]: people who are afraid, see heart.cpp. SKILL=0..1, MERCY=0..1 how many of those who kneel the stand-in spares, THEME=0..6, TOLD=1 the log of the game
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/heart$ID} && SIM_FLAGS="-DLL_AUTO=10 -DLL_SEED=1" build $O tools/sim/heart.cpp || exit 1
exec $O "$@"
