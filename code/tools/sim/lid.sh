#!/bin/sh
# lid.sh: what a shield held still stops, see lid.cpp
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=/tmp/lid$ID && SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/lid.cpp || exit 1
exec $O "$@"
