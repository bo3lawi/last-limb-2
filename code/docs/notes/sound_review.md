# sound review: everything a fight can make heard

Made for "more realistic pain, less jokes". Nobody has listened to any of it: verdicts rest on the text of the lines, on length, loudness and variety, on what an audio tagging model hears (`snd_takes.py`, `snd_check.py --tag`), and on counts.

Times = how often in about 11 minutes of a fight the PC plays with itself through nine arenas (`tools/sim/loud.sh`); 0 means only that this tour never came by. Takes = versions and usual length. No version comes twice in a row.

## Effects

| sound | when | times | takes | verdict |
|---|---|---|---|---|
| whoosh | every swing of a normal weapon | 386 | 5, 0.3 s | keep; every one now a little brighter or duller |
| whoosh_big | great sword, axe, hammer; shoulder charge into nothing | 26 | 4, 0.5 s | keep |
| whoosh_fast | dagger, rapier, two knives | 51 | 4, 0.2 s | replaced: was a pitched copy of the sword |
| whoosh_fist | bare arm | 11 | 4, 0.3 s | new |
| slice | cut into flesh | 186 | 5, 0.4 s | keep, varied brightness |
| stab | point into flesh, spikes | 12 | 4, 0.3 s | keep |
| splat | strong hits, limbs on the ground | 354 | 4, 0.5 s | keep |
| sever | limb or head comes off | 69 | 5, 0.6 s | keep |
| spray | the same moment, blood | 82 | 3, 0.8 s | keep |
| pull | blade is drawn out | 6 | 3, 0.3 s | keep |
| crush | body cut in half, skull crushed | 22 | 3, 0.4 s | keep |
| bone | hit on bone, break | 119 | 4, 0.2 s | keep, varied |
| bones | skeleton struck or falls apart | 26 | 3, 0.8 s | keep |
| bonk | blunt on a head, flat of the blade | 17 | 3, 0.2 s | keep |
| punch | fist into flesh or cloth; under blunt weapons (lower), shield rim, broken guard | 45 | 4, 0.4 s | replaced: 4 takes of a fist |
| punch_face | fist on a bare head | 1 | 4, 0.3 s | new |
| punch_mail | fist on mail | 0 | 3, 0.3 s | new |
| punch_plate | fist on plate, helmet or a blade | 3 | 3, 0.3 s | new |
| kick | kick lands | 9 | 3, 0.5 s | keep |
| thud | heavy blow, flat hit | 415 | 4, 0.7 s | keep |
| block | blade on blade | 96 | 4, 0.3 s | keep, varied |
| clang | hard blade on blade, disarmed | 37 | 6, 0.6 s | keep |
| parry | parry | 41 | 3, 1.0 s | keep |
| scrape | blades slide | 67 | 3, 0.5 s | keep |
| plate | blow on plate | 22 | 4, 0.4 s | keep, varied |
| mail | blow on mail | 2 | 3, 0.4 s | keep, varied |
| helmet | blow on a helmet | 3 | 3, 0.6 s | keep |
| wood | shield, club, shaft | 71 | 4, 0.4 s | keep, varied |
| stone | wall | 57 | 3, 0.6 s | keep |
| armor_off | piece of armour falls | 20 | 3, 1.1 s | keep |
| shield_break | shield breaks | 3 | 4, 0.6 s | keep |
| fall | body hits the ground | 199 | 5, 0.8 s | keep, varied |
| head_drop | a head hits the ground | 73 | 3, 0.8 s | keep |
| drop | weapon or piece hits the ground | 207 | 4, 0.8 s | keep |
| land | after a jump, big feet | 28 | 3, 0.5 s | keep |
| cloth | grazes, getting up | 41 | 4, 0.5 s | keep |
| step_sand | every step | 489 | 6, 0.2 s | 4 takes became 6 |
| step_stone | every step | 1469 | 6, 0.2 s | 4 takes became 6 |
| step_wood | every step | 0 | 6, 0.2 s | 4 takes became 6 |
| step_grass | every step | 386 | 6, 0.2 s | 4 takes became 6 |
| step_snow | every step | 113 | 4, 0.2 s | keep |
| step_bone | steps of the crypt | 0 | 4, 0.2 s | keep |
| dash | dodge | 72 | 3, 0.5 s | keep |
| draw | blade drawn, heavy blow gathered | 8 | 3, 0.7 s | keep |
| pickup | weapon taken up | 4 | 3, 0.6 s | keep |
| throw | thrown weapon | 31 | 2, 0.4 s | keep |
| spin | thrown weapon in the air (loop) | 19 | 1, 1.0 s | keep |
| stick | thrown weapon sticks | 1 | 3, 0.4 s | keep |
| break | bottle, pot | 17 | 3, 0.8 s | keep |
| bow | shot | 14 | 3, 0.3 s | keep |
| arrow_fly | arrow passes close | 13 | 3, 0.3 s | keep |
| arrow_hit | arrow in flesh | 13 | 3, 0.4 s | keep |
| arrow_off | arrow struck away | 2 | 2, 0.3 s | keep |
| melon | fruit in the practice yard | 0 | 4, 0.4 s | keep |
| fire | torches, burning men (loop) | 1436 | 1, 2.6 s | keep |
| ignite | fire starts | 19 | 2, 0.7 s | keep |
| freeze | slowed by frost | 2 | 2, 0.9 s | keep |
| frost | frozen man bursts | 1 | 2, 0.8 s | keep |
| thunder | lightning | 0 | 2, 2.6 s | keep |
| poison | poisoned | 0 | 2, 0.8 s | keep |
| heal | healed | 0 | 2, 1.0 s | keep |
| bomb | bomb | 0 | 3, 1.6 s | keep |
| fuse | bomb about to burst (loop) | 0 | 1, 1.3 s | keep |
| spikes | floor spikes | 0 | 3, 0.7 s | keep |
| saw | blade trap | 0 | 3, 0.8 s | keep |
| gate | somebody enters | 21 | 3, 2.4 s | keep |
| chain | chains of the pit | 0 | 3, 0.6 s | keep |
| glint | WARNING that a blow comes | 201 | 2, 0.3 s | keep; the wounded grow quiet under it |
| boom | low thump of a kill | 116 | 2, 1.5 s | keep |
| drum | start and end of a fight | 35 | 4, 0.4 s | keep |
| horn | battle cry, wave | 18 | 2, 1.8 s | keep |
| cheer | stands: good blow | 71 | 3, 2.4 s | keep |
| cheer_big | stands: kill | 29 | 3, 4.0 s | keep |
| applause | stands: won | 6 | 3, 3.0 s | keep |
| gasp | stands: danger | 1 | 3, 1.8 s | keep |
| boo | stands: nothing happens | 2 | 1, 2.7 s | keep |
| laugh | stands: he begs, somebody fights with an arm | 0 | 3, 2.5 s | keep |
| chant | stands: high rank | 8 | 4, 3.8 s | keep |
| heart | player nearly dead | 0 | 1, 0.5 s | keep |
| slow_in | slow motion begins | 109 | 1, 0.9 s | keep |
| slow_out | slow motion ends | 95 | 1, 1.0 s | keep |
| combo | rank rises | 86 | 1, 0.2 s | keep |

Not of a fight, unchanged: coin, coins, drink, drip, gate_shut, stamp, ui_back, ui_buy, ui_card, ui_denied, ui_move, ui_ok, ui_ready, ui_unlock.

## Voices

Sets: man0 to man3 (deep to high), king, jester, brute, skeleton, woman (cries of her own, words of the lightest man), any (the same for all mouths, higher or lower).

| cry or words | when | takes (man1 / king / jester / brute / skeleton) | verdict |
|---|---|---|---|
| hit | each blow taken, at most one in .35 s | 3, 0.4 s / 3, 1.0 s / 3, 0.3 s / 3, 0.6 s / 3, 0.3 s | keep: short grunts, no words |
| effort | about half of the swings of others, 1 in 3 strong ones of the player | 4, 0.3 s / 3, 0.3 s / 3, 0.2 s / 3, 0.5 s / 3, 0.3 s | keep |
| effort_big | heavy weapons, hidden attacks | 2, 0.8 s / 1, 1.2 s / 1, 0.2 s / 2, 0.5 s / 2, 0.7 s | keep |
| scream | limb off, bone broken, fire, spikes, pit | 2, 1.7 s / 2, 1.8 s / 2, 1.6 s / 2, 2.0 s / 2, 1.1 s | replaced (all with lungs): real cries of pain, and now 95 of 100 lost limbs instead of 45 |
| agony | again and again after a lost limb while more than half of his blood is left | 3, 1.5 s / 3, 2.4 s / 3, 2.0 s / 3, 2.2 s / - | new |
| sob | then, down to a quarter | 2, 1.5 s / 2, 2.1 s / 2, 1.6 s / 2, 1.4 s / - | new |
| weak | with the last blood | all: 5, 1.3 s | new, one set for all mouths, pitched |
| last | bled to death | all: 3, 1.6 s | new, one set |
| choke | impaled, poisoned, dying on spikes | all: 3, 1.6 s (skeleton 1, 0.5 s) | replaced, one set (the old ones measured like cartoon plops) |
| death | killed by a limb, a fall, a blast or anything else | 3, 1.3 s / 2, 2.0 s / 2, 0.8 s / 2, 1.4 s / 3, 1.2 s | keep |
| breath | player out of breath | 2, 1.0 s / - / - / 2, 1.1 s / - | keep |
| taunt | taunts, bubbles | 3, 1.5 s / 4, 1.9 s / 3, 1.6 s / 3, 1.3 s / 2, 1.0 s | rarer: about 6 of 10, and never by somebody in agony |
| laugh | taunts | 2, 1.0 s / 2, 1.8 s / 3, 1.7 s / 1, 1.2 s / 2, 0.8 s | rarer, the same |
| mercy | he gives himself up | 1, 1.6 s / 1, 2.4 s / 1, 2.1 s / 1, 1.0 s / - | keep |
| please | he begs or flees | 1, 1.1 s / 1, 1.5 s / 1, 1.5 s / 1, 1.5 s / - | keep |
| my_arm | arm off | 1, 1.2 s / 1, 1.8 s / 1, 1.4 s / 1, 1.9 s / - | rarer: 5 to 10 of 100 instead of about 80 |
| my_leg | leg off | 1, 1.0 s / 1, 1.7 s / 1, 1.4 s / 1, 1.9 s / - | rarer, the same |
| armless | last arm off | - / - / 1, 2.0 s / - / - | only the jester still jokes; the men and the brute lost it |

How agony runs (`agony()` in audio.cpp): scream; then a cry whenever the last one is over and .25 to 1.35 s (strong), .6 to 2.3 s (weaker), 1 to 3.4 s (last blood) have gone. Which one follows from the blood that is left since the wound and from the time. Three wounded at most, the nearest; each a little quieter and rarer when there are more. A broken bone hurts for 6 s, the player and the named bosses for 7. Skeletons, ghouls, stone and the walking dead have no lungs. It ends within 15 ms on death, on a lost head, at the end of the fight and in the menu; the pause holds it. While an attack is announced (glint) it sinks to 30 %, while the announcer speaks to 60 %.

## Words in the bubbles (tricks.cpp)

| moment | before | now |
|---|---|---|
| limb lost or broken | 75 of 100, jokes ("Put it back!", "I have a spare!", "I shall write a letter!") | about 10 of 100, jesters 40; "Help me!", "No! No! No!", "Surgeon!", "Not my arm!" |
| hurt | 10 of 100 of hard hits, some jokes ("Not the face!", "My good tunic!") | same rate; "Argh!", "Damn you!", "I am bleeding!" |
| friend dies | jokes in the village ("He owed me a pig!") | village shocked; robbers, gladiators and court stay cold |
| taunt | 80 of 100 taunts | 56 of 100 |
| anything else with a limb off | as if nothing had happened | silent, except begging, fleeing, jesters and the dead |
| come, turn, back, flee, beg, win, throw, pick up | jokes of their kind | keep: nobody is in pain |

## Announcer

Voice, lines and queue unchanged. Lines for deeds come at most every 5 s and the same one not within 35 s: keep.

## Weak

- `whoosh_fast` is still heard as "scratch" by the tagger, `punch_0` partly as a drum machine; both may be fine for ears.
- Brute agony is a man pitched down 2 to 5 half tones.
- Fists use the same mail and plate layers in all three versions of each.
