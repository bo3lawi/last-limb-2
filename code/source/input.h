#pragma once
#include "track.h"
#include "shield.h"
/* A push fades from memory while it lasts, which halves it; the gain makes up for that. JAB_AT: what counts as one, m/s. See tools/pushtest.cpp */
static const float PUSH_GAIN = 2.0f, JAB_AT = .9f;
/* A push of the hand turns the remote a little: up to EASY rad/s it counts in full, at HARD it is a swing and not a push (it was 3.5 for both, and most real pushes were lost).
 * fwd: acceleration forward in g without gravity, sp: how fast the remote turns */
static inline float pushOf(float fwd, float sp) {
	const float EASY = 4.5f, HARD = 9.f; if (fwd < .12f && fwd > -.12f) return 0;
	return fwd * (sp <= EASY ? 1 : sp >= HARD ? 0 : (HARD - sp) / (HARD - EASY));
}
struct Pad {
	bool conn, mp, nunchuk, searching, calibrated, pointer;
	u32 held, down;
	Q q;            /* how the remote is held at this moment: x right, y up, -z towards the TV */
	V3 w;           /* turning speed in the remote's own axes, rad/s */
	V3 acc;         /* g, remote axes */
	float thrust;   /* metres pushed forward, small */
	float nx, ny;   /* Nunchuk stick */
	Q shield;       /* Nunchuk tilt, compared with how it was held when A was pressed */
	float up, side; /* the same as a place for the shield: -1 low .. 1 over the head, -1 left .. 1 right */
	u8 nbtn;
	float stickSeen[4], tiltSeen[4], gSeen[2]; /* the furthest it went, for inputNote */
	float rateMp, rateNc, drift; /* packets per second, learned drift in deg/s */
	int battery;
	u8 idExt[6], idMp[6], idAct[6]; int calOk;
	/* internal */
	Track tr;
	u32 tail, lastMp, lastNc; u64 tPrev; float rateT, tv, reach;
	ShieldHand arm; int hadConn;
	bool known; float guided; /* degrees off after the guided calibration, 0 = not done */ u8 unit[10]; int savedAt; float saveT;
};
extern Pad pads[4];
void inputNote();       /* writes down what the Nunchuks sent, to look at on a PC */
void inputInit(const char *self);                 /* self: argv[0], for save.h */
void inputUpdate(float dt);
void inputRecentre(int i);
void inputRetry(int i);
void inputSave();       /* write down what was learned about the remotes */
void inputSaveNow(int i);
extern bool useBar;     /* let the sensor bar correct sideways drift */
/* raw recording of one remote during the guided calibration, for studying it on a PC */
void inputRecord(int i); void inputRecordMark(int step); void inputRecordEnd();
void inputRumble(int i, float seconds);
extern bool rumbleOn;   /* settings */
