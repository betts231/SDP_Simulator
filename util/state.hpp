#include <FEHLCD.h>

class State {
public:
	float mx;
	float my;
	bool mouseDown;
	bool clicked;

	State() {
		mouseDown = false;
		clicked = false;
	}

	void update() {
		bool cdown = LCD.Touch(&mx, &my);

		clicked = mouseDown && !cdown;
		mouseDown = cdown;
	}
};
