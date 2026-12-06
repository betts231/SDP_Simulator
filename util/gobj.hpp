#ifndef CAR
#define CAR

#include "physics.hpp"
#include "drawimage.hpp"

#include <iostream>

#define CAR_MASS 5000
#define BALL_MASS 2500

// CAR USES HALF HEIGHT AND HALF WIDTH
class Car {
public:
	PState state;
	float w;
	float h;
	float rot;

	Car(State *s, float x, float y, float w, float h): 
		state(s, CAR_MASS, Vec2(x, y), Vec2(0,0)),
		w(w/2), h(h/2), rot(0)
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
			rotate(Vec2(c.x - w, c.y - h), c, -rot), // top left
			rotate(Vec2(c.x + w, c.y - h), c, -rot), // top right
			rotate(Vec2(c.x + w, c.y + h), c, -rot), // bottom right
			rotate(Vec2(c.x - w, c.y + h), c, -rot), // bottom left
		};

		draw_line(v[0], v[1]);
		draw_line(v[1], v[2]);
		draw_line(v[2], v[3]);
		draw_line(v[3], v[0]);
	}

	// show_hitbox minus draw_line
	void compute_vertex(float *x1, float *y1, float *x2, float *y2) {
		// rotate top left vertex around center
		Vec2 c = state.s;
		Vec2 v[2] = {
			rotate(Vec2(c.x - w, c.y - h), c, -rot), // top left
			rotate(Vec2(c.x + w, c.y - h), c, -rot), // top right
		};
		*x1 = v[0].x; *y1 = v[0].y;
		*x2 = v[1].x; *y2 = v[1].y;
	}

	// update() temp revision
	void update1(std::vector <FEHImage> p1) {
		float x1, y1, x2, y2;
		int i;

		rot += 0.05;
		state.kine(Vec2(0, g));

		compute_vertex(&x1, &y1, &x2, &y2);

		drawimagecar1(x1, y1, x2, y2, p1);
	}
	// update() temp revision
	void update2(std::vector <FEHImage> p1) {
		float x1, y1, x2, y2;
		int i;

		rot += 0.05;
		state.kine(Vec2(0, g));

		compute_vertex(&x1, &y1, &x2, &y2);

		drawimagecar2(x1, y1, x2, y2, p1);
	}

	void update() {
		// float a_drag = (0.5 * state.v.x * state.v.x * rho * C_d) / CAR_MASS;
		rot += 0.05;
		state.kine(Vec2(0, g));
	}
};

class Ball {
public:
	PState state;
	float r;
	float rot;

	Ball(State *s, float x, float y, float r): 
		state(s, CAR_MASS, Vec2(x, y), Vec2(0,0)),
		r(r), rot(0)
	{
		state.v.x = 50;
	}

	inline void show_hitbox() {
		LCD.DrawCircle(state.s.x, state.s.y, r);
	}

	/* WORK ON THIS
	void compute_vertex(){

	}

	void updateb() {

	}*/


	void update() {
		// float a_drag = (0.5 * state.v.x * state.v.x * rho * C_d) / BALL_MASS;
		state.kine(Vec2(0, g));
	}
};

#endif
