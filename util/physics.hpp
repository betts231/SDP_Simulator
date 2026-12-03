#ifndef PHYSICS
#define PHYSICS

#include "state.hpp"
#include <iostream>

// accelerate 50 pixels a second
#define g 50
#define rho 1.255
#define C_d 4

class Vec2 {
public:
	float x;
	float y;

	Vec2(float x, float y): x(x), y(y) {}
};

class PState {
public:
	// mass, pos, velo, accel
	float m;
	Vec2 s;
	Vec2 v;
	State *state;

	// inertia
	float inertia;

	PState(State *s, float x, float y, float m, float l): 
		m(m),
		s(x, y),
		v(100, 0)
	{
		state = s;

		// approx as rod spinning around center
		inertia = 1.0 / 12 * m * l;
	};

	void move(Vec2 a) {
		// t is in ms, convert to s
		double t = (state->dt) / 1000;

		// update s by first eq. of motion
		s.x += t * (v.x + a.x * t);
		s.y += t * (v.y + a.y * t);

		// update v by second eq. of motion
		v.x += a.x * t;
		v.y += a.y * t;
	}
};

#endif
