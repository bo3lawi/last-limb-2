# sourced: RULES, the files of the fight that a program without pictures needs; build <out> <main.cpp> [more files and switches]
RULES="source/fight.cpp source/stand.cpp source/hurt.cpp source/clash.cpp source/solid.cpp source/move.cpp source/moves.cpp source/punch.cpp source/finisher.cpp source/style.cpp source/kin.cpp source/kin_words.cpp source/fury.cpp source/status.cpp source/mind.cpp source/heart.cpp source/alive.cpp source/cleaner.cpp source/fire.cpp source/foes.cpp source/tricks.cpp source/encounter.cpp source/bosses.cpp source/items.cpp source/place.cpp source/fx.cpp source/events.cpp source/body.cpp source/people.cpp source/weapons.cpp tools/sim/stub/sound.cpp"
build() { # only when something changed; objects are kept beside the program
	O=$1; M=$2; shift 2; mkdir -p $O.d; new=
	for f in $M $RULES "$@"; do case $f in *.cpp) ;; *) continue;; esac
		o=$O.d/$(echo $f | tr / _).o; if [ ! -f $o ] || [ -n "$(find $f source/*.h tools/sim -name '*.*' -newer $o 2>/dev/null | grep -E "$f|\.h$" | head -1)" ]; then echo "$f $o"; new=1; fi
	done > $O.d/list
	if [ -s $O.d/list ] || [ ! -x $O ]; then
		xargs -r -P 3 -L 1 sh -c 'g++ -O2 -march=native -ffast-math -std=gnu++20 -Wall -Wno-misleading-indentation -Wno-unused-function '"$SIM_FLAGS"' -Itools/sim/stub -Isource -c $0 -o $1' < $O.d/list || return 1
		OBJ=; for f in $M $RULES "$@"; do case $f in *.cpp) OBJ="$OBJ $O.d/$(echo $f | tr / _).o";; esac; done; g++ $OBJ -o $O || return 1
	fi
}
