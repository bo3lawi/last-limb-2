#!/bin/sh
# gait.sh out.png: see gait.cpp
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=/tmp/gait$ID && SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/gait.cpp || exit 1
$O > $O.txt && python3 tools/sim/gait.py $O.txt "$1"
