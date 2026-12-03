#ifndef PHYSICS
#define PHYSICS

#include "state.hpp"
#include <cmath>
#include <iostream>

// accelerate 50 pixels a second
#define PI 3.1415
#define g 50
#define rho 1.255
#define C_d 4

class Vec2 {
public:
	float x;
	float y;

	Vec2(float x, float y): x(x), y(y) {}
};

// rotates some point p around some center axle c by some rotation r rads
static inline Vec2 rotate(Vec2 p, Vec2 c, float r) {
	float x = std::cos(r) * (p.x - c.x) - std::sin(r) * (p.y - c.y) + c.x;
	float y = std::sin(r) * (p.x - c.x) + std::cos(r) * (p.y - c.y) + c.y;
	return Vec2(x, y);
}

class PState {
public:
	State *state;
	float m;
	Vec2 s;
	Vec2 v;

	PState(State *state, float m, Vec2 s, Vec2 v):
		state(state), m(m), s(s), v(v) {}

	void kine(Vec2 a) {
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
