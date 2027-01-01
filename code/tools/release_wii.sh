#!/bin/bash
# release_wii.sh <version> <out.zip>, run from the project folder after build.sh: the folder for the SD card of a real Wii.
# lastlimb.dol brings the sounds along at an address the Homebrew Channel refuses; there it is the small program and sounds.pak beside it
set -e
python3 tools/hbc_check.py build/main.dol
D=$(mktemp -d); T="$D/apps/last-limb-2"; mkdir -p "$T"
cp build/main.dol "$T/boot.dol"; cp data/sounds.pak release/wii/icon.png "$T/"
sed "s/VERSION/$1/; s/DATE/$(date +%Y%m%d000000)/" release/wii/meta.xml > "$T/meta.xml"; python3 -c "import sys, xml.dom.minidom as m; m.parse(sys.argv[1])" "$T/meta.xml"
sed 's/$/\r/' release/wii/README.txt > "$D/README.txt"; sed 's/$/\r/' assets/CREDITS.md > "$D/CREDITS.txt"; cp -r wiiuse "$D/wiiuse-source"
O=$(realpath "$2"); [ -e "$O" ] && mv "$O" "$O.old"; (cd "$D" && zip -qr -9 "$O" apps README.txt CREDITS.txt wiiuse-source); ls -l "$O"
