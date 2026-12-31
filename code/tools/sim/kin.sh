#!/bin/sh
# kin.sh words | kin.sh page | kin.sh <runs>: names, facts and lines that fit; how often a death counts, and that fights last as long as without. See kin.cpp
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/kin$ID} && { [ -n "$SIM_KEEP" ] || SIM_FLAGS="-DLL_AUTO=10 -DLL_SEED=1" build $O tools/sim/kin.cpp source/brawl.cpp source/kin_ui.cpp || exit 1; }
exec $O "$@"
