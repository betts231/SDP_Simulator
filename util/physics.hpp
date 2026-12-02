#ifndef PHYSICS
#define PHYSICS

#include "state.hpp"

// not 9.81. we only got like 240 pixels
#define g 2

class Vec2 {
public:
	float x;
	float y;

	Vec2(float x, float y): x(x), y(y) {}
};

class PState {
	Vec2 s;
	Vec2 v;
	Vec2 a;
	State *state;

public:
	PState(float x, float y): s(x, y), v(0, 0), a(0, 0) {}
	void update() {
		double t = state->dt;

		// 2d kinematics
		// ds = vt + 0.5at^2
		s.x = v.x * t + 0.5 * a.x * t * t;
		s.y = v.y * t + 0.5 * a.y * t * t;
	}
};

#endif
