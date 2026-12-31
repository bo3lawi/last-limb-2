#!/bin/sh
# challenge.sh [number, -1 all] [games of each] [skill] [2 players], see challenge.cpp
cd "$(dirname "$0")/../.."; SIM_FLAGS=-DLL_TRIAL; . tools/sim/rules.sh; O=/tmp/challenge$ID
build $O tools/sim/challenge.cpp source/challenge.cpp source/things.cpp source/trials*.cpp source/trialbot.cpp || exit 1
$O "$@"
