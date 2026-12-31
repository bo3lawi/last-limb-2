#!/bin/bash
# release.sh <folder with the two cover pictures> <out.zip>, run from the project folder after build.sh: the download for players
set -e
D=$(mktemp -d); T="$D/Last Limb 2"; mkdir -p "$T"
cp lastlimb.dol "$T/Last Limb 2.dol"; cp "$1/Last Limb 2.png" "$1/Last Limb 2.cover.png" "$T/"
sed 's/$/\r/' release/README.txt > "$T/README.txt"; sed 's/$/\r/' assets/CREDITS.md > "$T/CREDITS.txt"
cp -r wiiuse "$T/wiiuse-source"
O=$(realpath "$2"); rm -f "$O"; (cd "$D" && zip -qr -9 "$O" "Last Limb 2"); rm -r "$D"; ls -l "$O"
