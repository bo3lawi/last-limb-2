#pragma once
/* What the picture makes of the events of a fight (events.h): flashes, extra particles, burning and frozen people, blur and grey for the finish.
 * Only looks: nothing in here changes the fight. */
void reactStep(float dt);                       /* once a picture, before the scene is collected; dt in the time of the fight */
void reactPost(int side, bool dead, float blood);   /* before the side's picture is drawn: puts its wishes into postFx */
