#!/bin/sh
# after.sh: a duel after an open fight, see after.cpp
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=/tmp/after$ID && SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/after.cpp || exit 1
exec $O "$@"
