#!/bin/sh
# look.sh <scenes, 0,3,5-9> <out.png>: poses, blows and falls of the plain bodies, one row for each scene (look.cpp); without scenes: their names
cd "$(dirname "$0")/../.." && . tools/sim/rules.sh && O=/tmp/look$ID && SIM_FLAGS="-DLL_AUTO=1 -DLL_SEED=1" build $O tools/sim/look.cpp || exit 1
[ -z "$1" ] && exec $O
$O "$1" $O.ppm && convert $O.ppm -resize '1200x>' "$2" && rm -f $O.ppm
