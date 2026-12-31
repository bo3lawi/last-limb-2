#!/bin/sh
# rival.sh <kind> <duels> <skill>: see rival.cpp
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=/tmp/rival$ID && SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/rival.cpp source/rival.cpp || exit 1
exec $O "$@"
