#!/bin/sh
# cut.sh [seeds] [cuts]: tests cutting with made up solids, then with every model in assets/out that is a closed solid of a body, weapon or thing
cd "$(dirname "$0")/../.."; O=/tmp/meshcut$ID
g++ -std=gnu++20 -g -O2 -fsanitize=address,undefined -Itools/sim/stub -Isource tools/mesh/cut.cpp source/meshcut.cpp -o $O || exit 1
for s in $(seq ${1:-4}); do $O $s ${2:-3000} || exit 1; done
F=$(find assets/out/body assets/out/head assets/out/hair assets/out/beard assets/out/helm assets/out/armor assets/out/weapon assets/out/shield assets/out/item assets/out/fruit -name '*.mesh' 2>/dev/null)
[ -z "$F" ] || $O 1 ${2:-3000} $F
