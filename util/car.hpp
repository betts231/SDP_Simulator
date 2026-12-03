#ifndef CAR
#define CAR

#include "physics.hpp"

#include <iostream>

#define CAR_MASS 5000

class Car: public PState {
	float w, h;

public:
	Car(State *s, float x, float y, float w, float h): 
		w(w), h(h),
		PState(s, x, y, CAR_MASS, w) {}

	void render() {
		float x = s.x - w/2;
		float y = s.y - h/2;

		LCD.SetFontColor(RED);
		LCD.DrawRectangle(x, y, w, h);
		LCD.FillRectangle(x, y, w, h);
	}

	void update() {
		float a_drag = (0.5 * v.x * v.x * rho * C_d) / CAR_MASS;
		Vec2 F(a_drag, g);
		move(F);
	}
};

#endif
