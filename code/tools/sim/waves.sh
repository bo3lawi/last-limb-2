#!/bin/sh
# waves.sh <mode> <runs> [weapon] [foe] [t]: see waves.cpp
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/waves$ID} && { [ -n "$SIM_KEEP" ] || SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/waves.cpp source/brawl.cpp || exit 1; }
exec $O "$@"
