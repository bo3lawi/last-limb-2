#pragma once
#include "vec.h"
/* Turns raw gyro and accelerometer samples into the angle of the remote.
 * No console calls in here, so the same code can be measured on a PC (tools/tracktest.cpp).
 * Axes: x right, y up, -z out of the front of the remote. */
struct CalSample { float h; V3 g; u8 fast; }; /* one raw gyro reading and how long it counts */
struct Reading { double at; V3 g, a; bool f[3], clip, gyro; };
struct Track {
	Q q; V3 w;               /* angle, and turning speed in the remote's own axes (rad/s), up to the last finished bunch */
	Q nowQ; V3 nowW; double nowT; /* the same including reports of the bunch still coming in */
	V3 bias, off;            /* learned zero points: gyro (rad/s), accelerometer (g) */
	float gain[6];           /* learned gyro scale: x y z in the slow range, then in the fast range */
	float mat[9];            /* from the guided calibration: scale and crosstalk of the gyro */
	float ratio[3];          /* and the fast range relative to the slow one */
	bool still, calibrated;
	int learned;             /* number of movements the scale was learned from */
	V3 restMean; int rests;  /* gyro average of the last time it lay still, and how often it did */
	CalSample *rec; int recN, recMax; /* filled for the guided calibration */
	float per, burst;        /* average time between reports; typical longest wait */
	V3 accL;
	int misfit;
	float P[6][6], Po[3];    /* how unsure gain and off still are */

	void init();
	void doubt(bool all);               /* forget the learned scale, or just loosen it a little */
	/* arrival time (s), gyro (rad/s) with range flags, accelerometer (g); gyro may be null */
	void sample(double arrival, const V3 *gyro, const bool *fast, bool clipped, V3 acc);
	void bar(float yaw, float dt);      /* heading seen by the camera */
	void copyRemote();                  /* starting values for a copy without stored calibration */
	void calibrated3(const float m[9], const float r[3]); /* use the result of the guided calibration */
	void turn(float yaw);               /* recentre */
	Q ahead(double now, float lead) const; /* best guess of the angle at a moment just after the last sample */
private:
	enum { NP = 40 };
	Reading wait[NP]; int nWait; /* the bunch that is coming in */
	bool begun; double ta, t0;   /* newest arrival; end of the last finished bunch */
	V3 wPrev, lo, hi, sum; float sig, calmT, paceT, paceN; int calmN;
	float J[3][6]; Q qs; float segT, segA; bool seg, segBar;
	V3 accS; float restT, barYaw, barAge;

	V3 correct(V3 raw, const bool *fast) const;
	void finish();
	void preview();
	void step(float h, const Reading &r);
	bool scalar(const float *h, float y, float r);
	void calm(V3 raw, V3 acc, float h);
	void restCheck(V3 acc, float h);
	void startSegment();
};
