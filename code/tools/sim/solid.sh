#!/bin/sh
# solid.sh [v]: paths of a hand into things that are solid, for every kind of weapon, see solid.cpp. v: every number
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=/tmp/solid$ID && SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/solid.cpp || exit 1
exec $O "$@"
