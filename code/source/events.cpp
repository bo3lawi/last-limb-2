#include "events.h"
#include "fight.h"
Event events[MAXEVENT]; u32 eventN;
void event(int type, int who, int whom, V3 at, float power, int n, V3 dir) {
	events[eventN++ % MAXEVENT] = {(u8)type, (s8)who, (s8)whom, (s16)n, power, at, dir, game.clock};
}
const Event *eventNext(u32 &seen) {
	if (eventN - seen > MAXEVENT) seen = eventN - MAXEVENT;
	return seen == eventN ? NULL : &events[seen++ % MAXEVENT];
}
