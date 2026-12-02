// a global state to not have to repeat stuff like IO
// not intended to be read necessarily, more so intended to be passed to classes like button

#ifndef STATE
#define STATE

#include <FEHLCD.h>

class State {
public:
	// mouse x and y
	float mx;
	float my;
	
	// down (pressed down) and clicked (down and then released)
	bool mouseDown;
	bool clicked;

	State() {
		mouseDown = false;
		clicked = false;
	}

	void update() {
		// gets the x and y, gets if its down
		// current down, compare to mouseDown (previus state)
		bool cdown = LCD.Touch(&mx, &my);

		// if already down and now no longer down, its a click
		clicked = mouseDown && !cdown;

		// update
		mouseDown = cdown;
	}
};

#endif
