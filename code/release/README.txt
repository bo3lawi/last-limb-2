LAST LIMB 2
A homebrew sword fighting game for the Wii, made for Wii Remotes with MotionPlus.
Your hand is the sword: the blade in the game follows the remote.

WARNING: lots of cartoon blood, and limbs come off. You can turn the blood down
or off under Options, Blood. Limbs come off either way.


WHAT YOU NEED

- Dolphin (https://dolphin-emu.org) on a computer that runs it well.
- One real Wii Remote with MotionPlus. That is a Wii Remote Plus (MotionPlus is
  built in), or an older Wii Remote with the MotionPlus adapter plugged in.
  Many third-party remotes with MotionPlus work too.
- A Nunchuk is optional but nice: it moves your shield and your feet.
- A second remote with MotionPlus for two players.
- A sensor bar is optional. The game works without one.

Tested so far: only in Dolphin on Windows, with third-party MotionPlus remotes.
Original Nintendo remotes should work but have not been tried. The game has never
been run on a real Wii. If you try either one, please tell me what happened.
On a real Wii the game saves only to the SD card or USB stick, in the folder it was
started from. It never writes to the Wii's internal memory (NAND). With no card in,
it says so and saves nothing.


HOW TO START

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


IF THE SWORD POINTS THE WRONG WAY

- Point the remote at the screen and press A. The sword is straight again.
- Still off? Go to Options, Remotes, and press Plus to calibrate.
- The game says there is no MotionPlus? Press 2 on the same page to search again.
- That page also shows a picture of your remote. It should turn like your hand.
- Playing without a sensor bar? Turn it off there with Minus.


CONTROLS WITH NUNCHUK

  Swing the remote            Strike. Push it forward to stab
  Weapon across his blow      Block
  Hold it back, then strike   Heavy blow
  Tilt the Nunchuk            Move the shield
  Z                           Left hand: shield bash, second blade, knives
  B                           Pick up what lies at your feet
  Hold B and swing            Throw your weapon
  Hold B and press Z          Throw your shield. B picks it up again
  Stick                       Walk. All the way forward: run
  C and stick to side/back    Quick step
  C alone or with forward     Kick
  D-pad left and right        Next enemy
  D-pad up                    Fury, when the fury bar is full
  A                           Straighten the sword (point at the screen first)
  Plus                        Camera: behind you or through your eyes
  1                           Pause


CONTROLS WITHOUT NUNCHUK

  Swing, block, heavy blow    The same
  2                           Left hand: bash, second blade, knives, left punch
  B                           Pick up what lies at your feet
  Hold B and swing            Throw your weapon
  D-pad                       Walk. Hold up to run
  D-pad left/right/down x2    Quick step
  D-pad up x2                 Kick
  Minus                       Next enemy
  Weapon over your head + 2   Fury, when the fury bar is full
  A, Plus, 1                  The same

You can look these up in the game too: pause with 1, then press Minus.


GOOD TO KNOW

- Modes: Story, Arena (Gauntlet and Brawl), Duel, Together (two players),
  Challenges, Training.
  The Armoury is where you choose your gear.
- Press 1 in a menu to read what is special about a thing and how to use it.
- Shields: a small one parries and is quick, a round one is best to throw, a large
  one covers a lot but slows you down. Two-handed weapons go without a shield.
- Options has difficulty, sword hand, hints, slow motion, rumble and a FPS counter.
- The game saves by itself. In Dolphin: in the user folder under Wii/shared2, in
  files that start with "lastlimb". Copy them to keep your progress.
- Pause and then 2 saves a photo to the folder llphoto beside those files. If they are
  black in Dolphin,
  turn off "Skip EFB Access from CPU" under Graphics, Hacks.
- There is no music. That is on purpose.


CREDITS

This game is 100% vibecoded. The code, the models, the menus and the trailer were
made with Claude (Anthropic) from a person's ideas, playing and complaining.

Recorded sounds: by many kind people, mostly public domain. All names and links are in CREDITS.txt.
Fonts: Pirata One and Alegreya Sans SC (SIL Open Font License).
Built with devkitPPC and libogc (devkitPro).

The part that reads the remotes is a changed copy of wiiuse from libogc. Its
source and its licence are in the folder "wiiuse-source".

This is a fan-made homebrew game. It is not made, licensed or supported by
Nintendo or by the Dolphin team.
