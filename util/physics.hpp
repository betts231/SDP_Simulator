#ifndef PHYSICS
#define PHYSICS

#include "state.hpp"
#include "LCDColors.h"
#include <cmath>
#include <iostream>

// accelerate 50 pixels a second
#define PI 3.14159265f
#define g 50
#define rho 1.255
#define C_d 4

class Vec2 {
public:
	float x;
	float y;

	Vec2(float x, float y): x(x), y(y) {}

	Vec2 operator+(const Vec2 &o) { return Vec2(x + o.x, y + o.y); }
	Vec2 operator-(const Vec2 &o) { return Vec2(x - o.x, y - o.y); }
	Vec2 operator-() { return Vec2(-x, -y); }
	Vec2 operator*(float k) { return Vec2(x * k, y * k); }
	Vec2 operator/(float k) { return Vec2(x / k, y / k); }

	Vec2 &operator+=(Vec2 &o) { x += o.x; y += o.y; return *this; }
	Vec2 &operator-=(Vec2 &o) { x -= o.x; y -= o.y; return *this; }
	Vec2 &operator*=(float k) { x *= k; y *= k; return *this; }

	float dot(Vec2 &o) { return x * o.x + y * o.y; }
	float cross(Vec2 &o) { return x * o.y - y * o.x; }

	float len2() { return x * x + y * y; }
	float len() { return std::sqrt(len2()); }

	Vec2 normalized() {
		float l = len();
		return l > 0 ? Vec2(x / l, y / l) : Vec2(0, 0);
	}

	// 90 degrees counter-clockwise
	Vec2 perp() { return Vec2(-y, x); }
};

inline Vec2 operator*(float k, Vec2 &v) { return v * k; }

// rotates a direction vector v by r radians.
// directions have no position, so there is no center/translation here.
static inline Vec2 rotate_dir(Vec2 v, float r) {
	float c = std::cos(r);
	float s = std::sin(r);
	return Vec2(c * v.x - s * v.y, s * v.x + c * v.y);
}

// rotates point p around center c by r radians
static inline Vec2 rotate(Vec2 p, Vec2 c, float r) {
	return rotate_dir(p - c, r) + c;
}

class PState {
public:
	State *state;

	// mass (0 or less means immovable)
	float m;

	Vec2 s;
	Vec2 v;

	// orientation (rads) and angular velocity (rads/s)
	float rot;
	float omega;

	// moment of inertia and its inverse
	float I;
	float inv_I;

	PState(State *state, float m, Vec2 s, Vec2 v):
		state(state), m(m), s(s), v(v),
		rot(0), omega(0), I(0), inv_I(0) {}

	void set_inertia(float inertia) {
		I = inertia;
		inv_I = inertia > 0 ? 1.0f / inertia : 0.0f;
	}

	void kine(Vec2 a) {
		// t is in ms, convert to s
		double t = (state->dt) / 1000;

		// update s by first eq. of motion
		s.x += t * (v.x + a.x * t);
		s.y += t * (v.y + a.y * t);

		// update v by second eq. of motion
		v.x += a.x * t;
		v.y += a.y * t;

		// rotate by angular velocity
		rot += omega * t;
	}
};

class Body {
public: 
	PState state;

	Body(State *s, float mass, float x, float y): state(s, mass, Vec2(x, y), Vec2(0, 0)) {}

	// virtual so the collision dispatcher can tell the shapes apart at runtime
	virtual ~Body() {}

	// shared rigid-body integration. immovable bodies (mass <= 0) don't move.
	virtual void update() {
		if (state.m > 0) {
			state.kine(Vec2(0, g));
		}
	}

	// each shape draws itself
	virtual void show_hitbox() = 0;
};

// a rectangle is a car, a wall, the floor... whichever role it's given
class Rect: public Body {
public:
	// half width extents
	float hw;
	float hh;

	Rect(State *s, float m, float x, float y, float w, float h): Body(s, m, x + w/2, y + h/2), hw(w/2), hh(h/2) {
		state.set_inertia(state.m * (hw * hw + hh * hh) / 3.0f);
	}

	void show_hitbox() {
		Vec2 c = state.s;
		Vec2 ax = rotate_dir(Vec2(1, 0), state.rot);
		Vec2 ay = rotate_dir(Vec2(0, 1), state.rot);

		Vec2 v[4] = {
			c - ax * hw - ay * hh, // top left
			c + ax * hw - ay * hh, // top right
			c + ax * hw + ay * hh, // bottom right
			c - ax * hw + ay * hh, // bottom left
		};

		LCD.SetFontColor(RED);
		LCD.DrawLine(v[0].x, v[0].y, v[1].x, v[1].y);
		LCD.DrawLine(v[1].x, v[1].y, v[2].x, v[2].y);
		LCD.DrawLine(v[2].x, v[2].y, v[3].x, v[3].y);
		LCD.DrawLine(v[3].x, v[3].y, v[0].x, v[0].y);
	}
};

// a circle is a ball, a rounded corner, a post...
class Circle: public Body {
public:
	float r;

	Circle(State *s, float m, float x, float y, float r): Body(s, m, x, y), r(r) {
		state.set_inertia(0.5f * state.m * r * r);
	}

	void show_hitbox() {
		LCD.SetFontColor(RED);
		LCD.DrawCircle(state.s.x, state.s.y, r);
	}
};

#endif
