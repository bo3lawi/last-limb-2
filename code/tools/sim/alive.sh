#!/bin/sh
# alive.sh: the arena that answers, see alive.cpp: each thing once by hand
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/alive$ID} && SIM_FLAGS="-DLL_AUTO=10 -DLL_SEED=1" build $O tools/sim/alive.cpp || exit 1
exec $O "$@"
