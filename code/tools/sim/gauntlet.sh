#!/bin/sh
# gauntlet.sh <runs> [what]: plays whole runs of the gauntlet with a stand-in, see gauntlet.cpp. SKILL=0..1, COOP=1, PICK=<boon> WAIT=<s> HARD=0..2, UP=<level of all upgrades>, FROM=<wave>, MODE=<stand-in>
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/gauntlet$ID} && { [ -n "$SIM_KEEP" ] || SIM_FLAGS="-DLL_AUTO=10 -DLL_SEED=1" build $O tools/sim/gauntlet.cpp source/gauntlet.cpp source/boons.cpp source/profile.cpp || exit 1; }
exec $O "$@"
