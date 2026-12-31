#!/bin/bash
# loud.sh [views] [frames] [more switches]: the whole game on the PC through all arenas with its sound. For each arena and bus: loudness (LUFS), range and true peak; how much the
# limiter takes away; how loud each sound comes out; how often the announcer says what. The tapes stay in /tmp/show/snd (stereo, 48000, buses 6 dB lower than they are in the mix).
cd $(dirname $0)/../..; mkdir -p /tmp/show/snd; rm -f /tmp/show/snd/*.raw; ID=loud$ID LIMIT=${LIMIT:-280} tools/sim/eyes.sh "${1:-1}" ${2:-40000} "-DLL_TOUR_SOUND $3" > /dev/null 2>&1; O=/tmp/llhosteyesloud$ID/log
printf "%-22s %7s %6s %6s\n" tape LUFS LRA peak; for f in /tmp/show/snd/*.raw; do ffmpeg -hide_banner -nostats -f s16le -ar 48000 -ac 2 -i $f -af ebur128=peak=true -f null - 2>&1 | awk -v n=$(basename $f .raw) '/Integrated/{s=1} s&&/ I:/{i=$2} s&&/LRA:/{l=$2} s&&/Peak:/{p=$2} END{k=n~/_all$/?0:6; printf "%-22s %7.1f %6.1f %6.1f\n", n, i+k, l, p+k}'; done
grep -a "LL limiter" $O | cut -d: -f2-; grep -a "LL level" $O | tail -${LEVELS:-110} | cut -d: -f2- | sort -k2 -u; grep -a "LL says" $O | awk '{print $NF}' | sort | uniq -c | sort -rn | head -40 | tr '\n' ' '; echo
