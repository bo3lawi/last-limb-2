#!/bin/bash
# makes all people, hair, helmets and armour anew, two scripts at a time (about four minutes); logs in /tmp/chars_cache
cd "$(dirname "$0")"; PY=${PY:-/tmp/bl/v/bin/python}; L=/tmp/chars_cache; mkdir -p $L
run() { n=$1; shift; nice $PY "$@" > $L/$n.log 2>&1 && echo "ok   $n" || echo "FAIL $n, see $L/$n.log"; }
run tex chars_tex.py
run body chars_body.py & run head chars_head.py; wait          # armour and hair need body/man and the heads
run head2 chars_head2.py & run hair chars_hair.py; wait
run helm1 chars_helm.py greathelm bascinet nasal kettle barbute sallet horned & run helm2 chars_helm.py crown jester hood executioner laurel pumpkin bucket turnip; wait
run armor chars_armor.py & run armor2 chars_armor2.py; wait
run beast chars_beast.py; run mats chars_tex.py mats
