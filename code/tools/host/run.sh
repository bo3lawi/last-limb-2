#!/bin/bash
# run.sh [seeds] [frames]: builds the game for the PC with sanitizers and lets it play, see host.cpp. MODES="0 2 8": which LL_AUTO, 0 = made-up hands
cd $(dirname $0)/../..; O=/tmp/llhost${ID}; mkdir -p $O; S=${1:-4}; N=${2:-30000}; M=${MODES:-0 1 2 4 6 8}
G=$(cat source/*.cpp source/*.h | grep -ohE "\bGX_[A-Za-z0-9_]+")
put() { cmp -s - $1 < $1.new || cp $1.new $1; }     # leaves unchanged files alone, so that less is built again
{ echo '#pragma once'; echo "$G" | sort -u | grep -E "[a-z]" | grep -vE "GX_(Begin|End|Position3f32|EndDispList)$" | sed 's/.*/#define &(...) 1/'
  echo "$G" | sort -u | grep -vE "[a-z]" | awk 'BEGIN{print "enum {"}{print "\t" $1 " = " NR ","}END{print "};"}'; } > $O/gx_auto.h.new; put $O/gx_auto.h
{ echo '#pragma once'; echo 'extern const unsigned char font_bin[];'; } > $O/font_bin.h.new; put $O/font_bin.h
{ echo 'extern const unsigned char font_bin[] = {'; od -An -v -tu1 data/font.bin | sed 's,\([0-9]\) *\( \|$\),\1\,,g'; echo '};'; } > $O/font.cpp.new; put $O/font.cpp
python3 tools/assets/pak.py assets/out $O/assets.pak | tail -1
printf '.section .rodata\n.balign 32\n.global assets_pak\nassets_pak:\n.incbin "%s"\n' $O/assets.pak > $O/pak.s; g++ -c $O/pak.s -o $O/pak.o
F="-std=gnu++20 -g -O1 -fsanitize=address,undefined,float-divide-by-zero -fno-sanitize-recover=undefined -Itools/host -I$O -Isource -include cstdlib $XTRA"
[ -n "$FAST" ] && F="-std=gnu++20 -g -O2 -Itools/host -I$O -Isource -include cstdlib $XTRA"       # FAST=1: without sanitizers, much quicker (tools/sim/eyes.sh)
export ASAN_OPTIONS=detect_leaks=0   # the buffers made once at the start
# files that do not know LL_AUTO are built once
H=$(ls -t source/*.h tools/host/*.h $O/gx_auto.h tools/host/*/*.h | head -1); : > $O/list
for f in source/*.cpp $O/font.cpp tools/host/host.cpp; do b=$(basename $f .cpp); if grep -q "LL_AUTO" $f; then V=$M; else V=x; fi
	for a in $V; do o=$O/$b.$a.o; X="-DLL_AUTO=$a"; [ $a = 0 -o $a = x ] && X=; [ $b = main ] && X="$X -Dmain=gameMain"; if [ ! -f $o ] || [ $f -nt $o ] || [ $H -nt $o ]; then echo "$X -c $f -o $o"; fi; done; done > $O/list
xargs -a $O/list -d '\n' -P 3 -I{} sh -c "nice g++ $F {} 2>&1 | grep -E 'error|undefined ref'"
for a in $M; do L=; for f in source/*.cpp $O/font.cpp tools/host/host.cpp; do b=$(basename $f .cpp); [ -f $O/$b.$a.o ] && grep -q LL_AUTO $f && L="$L $O/$b.$a.o" || L="$L $O/$b.x.o"; done; g++ $F $L $O/pak.o -o $O/soak$a 2>&1 | grep -E "error|undefined ref"; done
[ -n "$ONLY" ] && exit
for a in $M; do for ((s = 1; s <= S; s++)); do echo $a $s; done; done | xargs -P 2 -n 2 sh -c 'r=$(timeout ${LIMIT:-50} '$O'/soak$0 $1 '$N' wild 2>&1 | tail -12); echo "mode $0 seed $1: $r"'
