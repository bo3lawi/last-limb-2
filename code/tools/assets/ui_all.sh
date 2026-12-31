#!/bin/sh
# makes all interface pictures (assets/out/ui) and the check screens; about three minutes. Needs the pictures of props_tex.py in /tmp/shots/props/src and the finished models.
cd "$(dirname "$0")/../.." && P=${PY:-/tmp/bl/v/bin/python}
[ -f /tmp/shots/props/src/t_metal.png ] || $P tools/assets/props_tex.py || exit 1
for s in icons medals frames cards buttons signs map models logo check; do echo "== $s"; $P tools/assets/ui_$s.py 2>&1 | grep "^ui/\|Error\|error"; done
