Test rig for the cloud container: runs the game in Dolphin without a real remote. Several rigs can run at once, each has its own id.

- `stat.sh <id> <mode> <seconds> [seed]` builds a copy with `-DLL_AUTO=<mode>` and plays without a picture as fast as it can; prints the rounds and hits. Modes: see stand.cpp (8 brawl alone, 9 brawl for two, 10 brawl played by a stand-in for a person; 1 computer plays both, 2 player only shakes, 3 player does nothing, 4 two-player rules, 5 player only pokes, 6 an average player climbs the career ladder; `grep "LL career" /tmp/rig<id>/s6-<seed>/log`). `-DLL_WEAPON=n` and `-DLL_BUILD=n` choose what the player has: `XTRA="-DLL_WEAPON=3" stat.sh ...`.
- `../sim/sim.sh <mode> <fights> [weapon] [build] [armour] [weapon of blue]` runs the same rules natively on the PC, hundreds of fights in seconds: use it for balance, and stat.sh to confirm.
- `../sim/waves.sh <mode> <runs> [weapon] [foe]` the same for the brawl (`SKILL=.6`, `COOP=1`), `../sim/check.sh` tries every rule and button once, `../sim/tutor.sh` plays the tutorial. All of them take `ID=<id>` to keep apart what several workers build.
- `play.sh <id> <script.py> "<shot names>" [log lines]` runs `lastlimb.dol` of the current folder with a scripted remote (or two), takes the shots and joins them into /tmp/rig<id>/m.png.
- `../sim/road.sh <games>` every fight of the campaign, `../sim/road.sh 3 career` whole campaigns, `../sim/save.sh` the progress file.
- `drive.py`: `run(script, 'p1')` moves an emulated remote: ('to',yaw,pitch,roll,secs) ('wait',s) ('btn',A|B|START|Z|X|Y) = A, B, +, -, 1, 2 ('push',secs,m/s2) = a thrust ('hold',name,1|0) ('shot',name). D_UP/D_DOWN/D_LEFT/D_RIGHT = Nunchuk stick. `Button L` = HOME. Examples: duel.py (two players), menus.py (all menus), career.py (a career fight and its bill). On a busy machine hold a button for .2 s, or a slow frame misses it.
- `pic.sh <id> <mode> <frame[,frame...]> <seed> <out.png>` plays with a fixed time step, stops at these frames and takes pictures (joined); `compare -metric AE a.png b.png null:` counts the pixels that differ between two versions.
- `brawl.py` for play.sh: the brawl from the menu with every move (`Button R` = C, `Button Y` = Z and 2).
- `mash.py` for play.sh: two remotes at random for a minute, `SEED=n` picks how. `XTRA="-DLL_PROF" stat.sh ...` adds build switches.
- To unplug a Nunchuk while running, set `Extension = `Button L`` in the rig's WiimoteNew.ini and hold or release L.
- Test flags: `-DLL_RUNG=n` a new career starts at rung n (0 to 12) with 500 gold, `-DLL_EASY` career opponents fall over.
- `tour.sh <id> <views> <folder>` pictures of a fight in all arenas; `../sim/eyes.sh` and `../sim/loud.sh` check cameras, writing and loudness of the same on the PC (docs/notes/show.md).
