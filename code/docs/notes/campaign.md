# campaign: menus, armoury, options, campaign, duel for two
## What there is
- Campaign: `road.cpp` all 32 fights and every word as data (table `road[]`: groups of encounter.h, boss, hardness, star time, aim, gold, loot, stories) · `campaign.cpp` one fight from the story to the reward (Mode `campaign`, plays `road[roadAt]`) · `roadmap.cpp` map, what is open, parchment (`Teller`), ending (`endingMenu`: crown, numbers). Region done = its last fight that is no side road. For one player, or two (Together, Campaign).
- What helps the player by difficulty: `start()` in campaign.cpp (blood, toughness, breath, states, the head goes last); how hard the enemies are: `hardness()`: table x difficulty x a little more for two.
- Duel for two: `duel.cpp`. Both choose at the same time (weapon, build, armour, left hand, face, colour), then arena, first to 1 2 3 5 7, dice for weapons, thickness of skin, throwing. Rules reach the fight through `duelRules` (fight.h). Kept in `profile.armoury.duel`, `profile.set.duel`. After the match a sheet, A once more, B other weapons. kit.cpp is gone.
- Armoury: minus dresses a friend (second player in everything played together). Every shelf says in words whose a thing is or what it takes; plus tries it out and comes back to the same shelf.
## Tests
- `tools/sim/road.sh 40` every fight 40 times with what a player wears by then (won, time, stars, what killed him with ONLY=n); `road.sh 4 career` whole campaigns with buying. SKILL, LEVEL=0..2, COOP=1. Aim at SKILL .5, normal: first five over 85%, later 60 to 95%, no `STUCK`.
- `tools/sim/save.sh` progress file: new, half-way, all won, older, broken, power cut; no dead end on the map; all loot exists.
- `tools/sim/nopics.h`: include it to run a whole mode on the PC. `XTRA=-DLL_WALK MODES=0 tools/host/run.sh`, then `WALK="w220 D A" /tmp/llhost<ID>/soak0 1 9000 calm talk`: a list of presses through all menus with sanitizers, no pictures. `-DLL_ROAD=n` n fights are won, `-DLL_QUICK=s` a fight is won after s seconds.
## For others
- `tools/sim/check.sh`, "falls: all lie still": depends on the seed (jitter of lying bodies). Fails at some seeds on v2 too, on this branch at the one the test uses. Physics, not touched.
- Two stand-ins with shields, bodies as in a duel for two, can fight for minutes. People do not, but whoever plays a tournament without people should know.
- Rig: Dolphin itself sometimes falls while a walk waits long (`w900` and more) without drawing: a core file shows the software Vulkan writing to address -1, an mmap that failed, most likely too many of them (vm.max_map_count). Not the game. Put an `s` in between. The first `s` after a long wait can be one flat colour: its shaders are not built yet; take two.
## For the other modes: how to get into the menus
- A menu is a function `bool xxxMenu(const Nav &nav, float dt)` (mode.h). main.cpp knows `gauntletMenu`, `challengeMenu`, `practiceMenu`, `leftHandMenu` by name: write one with this name and it is reached from the start screen, nothing else to do. They are weak: until they are linked in, a simple stand-in opens.
- `menuPad[0]`, `menuPad[1]` (-1: alone) say who opened it. `menuFresh()` is true in its first picture. Back: return false. More menus on top: `menuOpen(m, pad, pad2)`.
- Start a fight with `modeStart(mode, pad, pad2)`: it fades, empties the arena, dresses the players from the armoury (kit, look, clean mods), then calls your start(). Change kit and mods inside start(), not before. Load the arena there too (`modeArena`). Afterwards your menu is shown again.
- Background: `menuStage(dt)` (the arena and the player as he is dressed) or people of your own with stage.h. Writing: `menuShade`, `menuList`, ui.h.
- Gold: `goldAdd(n)`. Things won: `grantWeapon(W_..)` and so on in armoury.h; true when it was new.
- Settings: `profile.set`; blood, shaking, slow motion and rumble are already obeyed inside the rules. Difficulty is up to each mode.
