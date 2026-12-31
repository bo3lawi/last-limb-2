#!/bin/bash
# cover.sh <out.png> [width] [samples]: the cover from the game's own models. Needs python with bpy (pip install bpy) in $PY and Pillow.
cd $(dirname $0)/../..; O=$(mktemp -d); PY=${PY:-python3}
G=$(cat source/*.cpp source/*.h | grep -ohE "\bGX_[A-Za-z0-9_]+")
{ echo '#pragma once'; echo "$G" | sort -u | grep -E "[a-z]" | grep -vE "GX_(Begin|End|Position3f32|EndDispList)$" | sed 's/.*/#define &(...) 1/'
  echo "$G" | sort -u | grep -vE "[a-z]" | awk 'BEGIN{print "enum {"}{print "\t" $1 " = " NR ","}END{print "};"}'; } > $O/gx_auto.h
g++ -std=gnu++20 -O1 -w -Itools/host -I$O -Isource -include cstdlib tools/cover/scene.cpp source/people.cpp source/body.cpp source/weapons.cpp source/fx.cpp -o $O/scene && $O/scene $O/scene.txt
$PY tools/cover/title.py $O/title.png && $PY -W ignore tools/cover/render.py $O/scene.txt $O/title.png $1 ${2:-1600} ${3:-48}; rm -r $O
