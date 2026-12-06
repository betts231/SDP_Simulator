#include "FEHLCD.h"
#include "FEHImages.h"
#include "LCDColors.h"
#include "util/collision.hpp"
#include "util/physics.hpp"

#include <iostream>
#include <vector>

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define CAR_MASS 5000
#define BALL_MASS 2500

int main() {
	// keeps a global state
	State s;

	// init LCD
	LCD.SetBackgroundColor(BLACK);
	LCD.Clear();

	// Car is just a Rect, Ball is just a Circle
	Circle b(&s, BALL_MASS, 100, 30, 10);
	Rect c(&s, CAR_MASS, 20, 50, 40, 20);

	const float floor_thickness = 40;
	Rect floor(&s, 0, 0, SCREEN_HEIGHT - floor_thickness, SCREEN_WIDTH - 2, floor_thickness - 2);

	// quick demo!!
	c.state.omega = 10;
	c.state.v.x = 40;

	// pointers so the Rect/Circle shape data isn't sliced away
	std::vector<Body *> bodies;
	bodies.push_back(&c);
	bodies.push_back(&b);
	bodies.push_back(&floor);

    while(1) {
		// UPDATING

		// updates the state
		s.update();

		// integrate everything, then resolve every pair
		for (Body *body : bodies) {
			body->update();
		}
		resolve_collisions(bodies);

		// RENDERING

		// updates state every frame
		LCD.Clear();

		for (Body *body : bodies) {
			body->show_hitbox();
		}

		// updates LCD
		LCD.Update();
    }

	return 0;
}
