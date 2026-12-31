#!/bin/sh
# tale.sh <games> [log]: plays the chapters of the story with a stand-in, see tale.cpp. SKILL=0..1, COOP=1, LEVEL=0..2, ONLY=<chapter>, MERCY=0..1
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/tale$ID} && { [ -n "$SIM_KEEP" ] || SIM_FLAGS="-DLL_AUTO=10 -DLL_SEED=1 -Wno-misleading-indentation" build $O tools/sim/tale.cpp source/story.cpp source/set.cpp source/tale.cpp source/boons.cpp source/road.cpp source/roadmap.cpp source/armoury.cpp source/profile.cpp source/things.cpp || exit 1; }
exec $O "$@"
