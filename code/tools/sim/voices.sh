#!/bin/sh
# voices.sh [runs]: how many of the lines in a brawl are really spoken, see voices.cpp. LIST=1 all of them, THEME=0..6, SKILL=0..1
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/voices$ID} && SIM_FLAGS="-DLL_AUTO=10 -DLL_SEED=1" build $O tools/sim/voices.cpp source/brawl.cpp source/kin_ui.cpp || exit 1
exec $O "$@"
