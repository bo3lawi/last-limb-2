#pragma once
/* Pictures a second and how fast the game runs, for the option "Speed". The clock of the console says nothing about it: when Dolphin cannot keep up, that clock slows down as well.
 * Dolphin tells the true time through /dev/dolphin; on a real console its own clock is the true one. */
/* Once a picture: when the machine cannot keep up for more than a second, less is drawn until the next arena: first people vanish from polished floors, then the reflection goes and old bodies fade sooner */
void speedStep(u32 pictures, const char *arena); int speedEase();
void speedDraw(u32 pictures, bool wide);        /* once a picture, after everything else. pictures: how many times the television was refreshed so far */
