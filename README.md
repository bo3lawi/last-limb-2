

https://github.com/user-attachments/assets/7ef7ffbc-320d-454f-9f2e-58de3f628824

# Last Limb 2

<img src="cover.jpg" width="280" align="right" alt="Cover: an arm holding up a sword in front of a pale sun">

A homebrew sword fighting game for the Wii, made for Wii Remotes with MotionPlus. Your hand is the sword: the blade in the game follows the remote.

**[Download for Dolphin (zip, 35 MB)](https://github.com/bo3lawi/last-limb-2/raw/main/Last-Limb-2.zip)** (version 27)

**[Download for a real Wii (zip, 35 MB)](https://github.com/bo3lawi/last-limb-2/raw/main/Last-Limb-2-Wii.zip)** (version 27, untested, see below)


**Blood warning:** lots of cartoon blood, and limbs come off. You can turn the blood down or off in the options. Limbs come off either way.

**The real Wii version is a test.** Nobody has run it on a console yet. Versions up to 24 were too big for the Homebrew Channel. This one fits, and it was checked in Dolphin by making the game believe it runs on a real Wii. If you try it, please tell me how far it gets. How to start it is [below](#on-a-real-wii-test-version).

This game is 100% vibecoded with Claude.

Is it safe? The game is a `.dol` file. That is a Wii program, not a Windows program. SHA-256 of the zips:
- `Last-Limb-2.zip`: `563d98ea5af3d3cb9d409ec64d42e810d1403788dd0bcbd4fca8956f1ee39ce7`
- `Last-Limb-2-Wii.zip`: `c6fd03dd34b26384afb602c9274b1efa58b1a38fd2240890397904fa8e5ff633`

## What you need

- Dolphin (https://dolphin-emu.org) on a computer that runs it well, or a Wii for the test version.
- One real Wii Remote with MotionPlus. That is a Wii Remote Plus (MotionPlus is
  built in), or an older Wii Remote with the MotionPlus adapter plugged in.
  The third-party MotionPlus remotes I tried work too.
- A Nunchuk is optional but nice: it moves your shield and your feet.
- A second remote with MotionPlus for two players.
- A sensor bar is optional. The game works without one.

Tested so far: only in Dolphin on Windows, with third-party MotionPlus remotes.
Original Nintendo remotes should work but have not been tried. If you try one,
please tell me what happened.

## How to start in Dolphin

1. Unzip everything. Keep the .dol and the two .png files together in one folder.
2. In Dolphin, open Controllers and connect your remote in one of two ways:
   a) Choose "Emulate the Wii's Bluetooth adapter", set Wii Remote 1 to
      "Real Wii Remote", turn on Continuous Scanning and press 1 and 2 together
      on the remote (or the red sync button).
   b) If you have a spare Bluetooth adapter set up for it, choose "Passthrough a
      Bluetooth adapter". This is how the game was tested.
3. In Dolphin, use File, Open and pick "Last Limb 2.dol". You can also add the
   folder under Options, Configuration, Paths to see the game in your list.
4. When the game asks for it, lay the remote on a table and don't touch it for a
   few seconds. That is how it learns what "still" feels like.
5. Play the tutorial first. It is under Training.

Put the wrist strap on and make some room. You will swing for real.

## On a real Wii (test version)

1. You need the Homebrew Channel, an SD card or USB stick, and a Wii Remote with MotionPlus.
2. Unzip `Last-Limb-2-Wii.zip` and copy the folder `apps` onto the card. `boot.dol` and `sounds.pak` have to stay together in `apps/last-limb-2`.
3. Start Last Limb 2 in the Homebrew Channel. It loads for a few seconds first.

It saves only into its own folder on the card and is built to write nothing to the Wii's internal memory (NAND). In Dolphin it saves in your user folder, under `Wii/shared2`.

## If the sword points the wrong way

- Point the remote at the screen and press A. The sword is straight again.
- Still off? Go to Options, Remotes, and press Plus to calibrate.
- The game says there is no MotionPlus? Press 2 on the same page to search again.
- That page also shows a picture of your remote. It should turn like your hand.
- Playing without a sensor bar? Turn it off there with Minus.

## Controls with Nunchuk

| Do this | What happens |
|---|---|
| Swing the remote | Strike. Push it forward to stab |
| Weapon across his blow | Block |
| Hold it back, then strike | Heavy blow |
| Tilt the Nunchuk | Move the shield |
| Z | Left hand: shield bash, second blade, knives |
| B | Pick up what lies at your feet |
| Hold B and swing | Throw your weapon |
| Hold B and press Z | Throw your shield. B picks it up again |
| Stick | Walk. All the way forward: run |
| C and stick to side/back | Quick step |
| C alone or with forward | Kick |
| D-pad left and right | Next enemy |
| D-pad up | Fury, when the fury bar is full |
| A | Straighten the sword (point at the screen first) |
| Plus | Camera: behind you or through your eyes |
| 1 | Pause |

## Controls without Nunchuk

| Do this | What happens |
|---|---|
| Swing, block, heavy blow | The same |
| 2 | Left hand: bash, second blade, knives, left punch |
| B | Pick up what lies at your feet |
| Hold B and swing | Throw your weapon |
| D-pad | Walk. Hold up to run |
| D-pad left/right/down x2 | Quick step |
| D-pad up x2 | Kick |
| Minus | Next enemy |
| Weapon over your head + 2 | Fury, when the fury bar is full |
| A, Plus, 1 | The same |

You can look these up in the game too: pause with 1, then press Minus.

## Source code

The game is open source: the code is in the folder [code](code), with a page on how to build it. It is under the GNU General Public License, version 3 ([LICENSE](LICENSE)). The voices and some of the sound effects are AI generated and not covered by it.

## Credits

Recorded sounds: by many kind people, mostly public domain. All names and links are in `CREDITS.txt` in the zip. Fonts: Pirata One and Alegreya Sans SC (SIL Open Font License). Built with devkitPPC and libogc (devkitPro).

The part that reads the remotes is a changed copy of wiiuse from libogc. Its source and its licence are in the zip, in the folder `wiiuse-source`.

This is a fan-made homebrew game. It is not made, licensed or supported by Nintendo or by the Dolphin team.
