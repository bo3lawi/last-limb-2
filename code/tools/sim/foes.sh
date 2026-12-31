#!/bin/sh
# foes.sh types|boss|wave|group ...: see foes.cpp
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/foes$ID} && { [ -n "$SIM_KEEP" ] || SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/foes.cpp || exit 1; }
exec $O "$@"
