#!/bin/sh
# sim.sh <mode> <arguments of sim.cpp>: many duels natively, see rules.h for the modes (1 mind against mind, 2 shakes, 3 nothing, 4 two players, 5 pokes, 7 point out)
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/sim$ID} && { [ -n "$SIM_KEEP" ] || SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/sim.cpp || exit 1; }
exec $O "$@"
