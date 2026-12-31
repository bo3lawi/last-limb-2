#!/bin/sh
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=${SIM_OUT:-/tmp/simtutor$ID} && build $O tools/sim/tutor.cpp source/tutor.cpp source/school.cpp && exec $O "$@"
