#!/bin/bash
# cover2.sh <folder> [height] [samples]: the cover and the two pictures Dolphin shows next to "Last Limb 2.dol". Needs python with bpy, numpy and Pillow in $PY.
cd $(dirname $0)/../..; PY=${PY:-/tmp/bl/v/bin/python}; O=$(realpath $1); H=${2:-2263}; N=${3:-64}; mkdir -p $O/w
[ -f $O/w/colosseum_cam.png ] && [ -z "$BACK" ] || EMPTY=1 SIZE=$((H * 1000 / 1414))x$H $PY -W ignore tools/assets/arena_view.py colosseum $O/w 0,.62,5.4,.10,1.74,0,36.5 | tail -1
$PY -W ignore tools/cover/cover2.py $O/w/colosseum_cam.png x $O/w/c $H $N | grep -iE "error|figure"
[ -f $O/w/logo.png ] || LOGO_OUT=$O/w/logo.png $PY -W ignore tools/assets/ui_logo.py | tail -1
$PY tools/cover/compose2.py $O/w $O
