#!/bin/sh
# save.sh: the progress file: new, half-way, everything won, older, broken; and that the map has no dead end. See save.cpp
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=/tmp/save$ID && SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1 -Wno-misleading-indentation -Wno-unused" build $O tools/sim/save.cpp source/campaign.cpp source/road.cpp source/roadmap.cpp source/armoury.cpp source/profile.cpp || exit 1
exec $O "$@"
