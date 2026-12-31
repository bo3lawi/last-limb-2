#!/bin/sh
# stab.sh [pushes]: how much good a stab does, see stab.cpp
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=/tmp/stab$ID && SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/stab.cpp || exit 1
exec $O "$@"
