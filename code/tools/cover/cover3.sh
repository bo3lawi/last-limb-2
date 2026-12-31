#!/bin/bash
# cover3.sh <folder> [height] [samples]: the cover since 2026-12-25 and the two pictures Dolphin shows next to "Last Limb 2.dol" (the one before: cover2.sh). Needs python with bpy, numpy and Pillow in $PY.
cd $(dirname $0)/../..; PY=${PY:-/tmp/bl/v/bin/python}; O=$(realpath $1); H=${2:-2263}; N=${3:-40}; mkdir -p $O/w
[ -f $O/w/logo.png ] || LOGO_OUT=$O/w/logo.png $PY -W ignore tools/assets/ui_logo.py | tail -1
EMPTY=1 SIZE=$((H * 1000 / 1414))x$H $PY -W ignore tools/assets/arena_view.py bridge $O/w 0,1.0,-8,0,6.6,14,50 | tail -1
$PY -W ignore tools/cover/cover3.py $O/w $H $N | grep -iE "error|figure"
$PY tools/cover/compose3.py $O/w $O
