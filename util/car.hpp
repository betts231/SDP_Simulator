#ifndef CAR
#define CAR

#include "physics.hpp"

#include <iostream>

#define CAR_MASS 5000

// CAR USES HALF HEIGHT AND HALF WIDTH
class Car {
public:
	PState state;
	float w;
	float h;
	float r;

	Car(State *s, Vec2 c, float w, float h): 
		state(s, CAR_MASS, c, Vec2(0,0)),
		w(w/2), h(h/2), r(PI/4)
	{
		state.v.x = 50;
	}

	// thank you compiler optimizations :pray:
	static inline void draw_line(Vec2 a, Vec2 b) {
		LCD.DrawLine(a.x, a.y, b.x, b.y);
	}

	void show_hitbox() {
		// rotate all four verticies around center
		Vec2 c = state.s;
		Vec2 v[4] = {
			rotate(Vec2(c.x - w, c.y - h), c, -r), // top left
			rotate(Vec2(c.x + w, c.y - h), c, -r), // top right
			rotate(Vec2(c.x + w, c.y + h), c, -r), // bottom right
			rotate(Vec2(c.x - w, c.y + h), c, -r), // bottom left
		};

		draw_line(v[0], v[1]);
		draw_line(v[1], v[2]);
		draw_line(v[2], v[3]);
		draw_line(v[3], v[0]);
	}

	void update() {
		float a_drag = (0.5 * state.v.x * state.v.x * rho * C_d) / CAR_MASS;
		r += 0.05;
		Vec2 F(a_drag, g);
		state.kine(Vec2(a_drag, g));
	}
};

#endif
