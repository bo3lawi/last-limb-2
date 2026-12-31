#!/bin/sh
# road.sh <games> [each|career|log]: plays the fights of the campaign with a stand-in, see road.cpp. SKILL=0..1, COOP=1, LEVEL=0..2, ONLY=<fight>, WEAPON=<W_...>
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/road$ID} && { [ -n "$SIM_KEEP" ] || SIM_FLAGS="-DLL_AUTO=10 -DLL_SEED=1 -Wno-misleading-indentation" build $O tools/sim/road.cpp source/campaign.cpp source/road.cpp source/roadmap.cpp source/armoury.cpp source/profile.cpp || exit 1; }
ONLY=${ONLY:--1} exec $O "$@"
