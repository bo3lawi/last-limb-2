#!/bin/sh
# check.sh [t]: every rule once, see check.cpp; t: with the log of the game
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=/tmp/check$ID && SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/check.cpp || exit 1
exec $O "$@"
