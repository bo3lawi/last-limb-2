# sourced: sets RIG, DISPLAY and the paths of this container's Dolphin and software Vulkan
export RIG=/tmp/rig$1 DISPLAY=:$((20 + $1))
pgrep -f "Xvfb $DISPLAY " >/dev/null || rm -f /tmp/.X11-unix/X${DISPLAY#:} /tmp/.X${DISPLAY#:}-lock   # left over from before the machine was restarted
M=/nix/store/x2mh4drhlh7wk3plcjj0b8ynsy3lphnj-mesa-25.2.6
export VK_ICD_FILENAMES=$M/share/vulkan/icd.d/lvp_icd.x86_64.json LD_LIBRARY_PATH_RIG=$M/lib LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2
DOLPHIN=/nix/store/87yyd6xh5qniqq4zf1s5v4rpdmgffgxi-dolphin-emu-2512/bin/dolphin-emu-nogui
user() { # user <folder> <speed>
	mkdir -p $1/Config $1/Logs $1/Pipes $1/Wii; [ -f $1/Config/Dolphin.ini ] || { cp $HERE/config/* $1/Config/; cp -r /tmp/emu/Wii/. $1/Wii/ 2>/dev/null; }
	cp $HERE/config/WiimoteNew.ini $1/Config/   # always the one from the repository
	sed -i "s/EmulationSpeed = .*/EmulationSpeed = $2/" $1/Config/Dolphin.ini
	for p in p1 p2; do [ -p $1/Pipes/$p ] || mkfifo $1/Pipes/$p; done; rm -f $1/Logs/dolphin.log
}
