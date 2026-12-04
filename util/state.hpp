// a global state to not have to repeat stuff like IO
// not intended to be read necessarily, more so intended to be passed to classes like button

#ifndef STATE
#define STATE

#include <FEHLCD.h>
#include <FEHUtility.h>

#include <iostream>

class State {
private:
	long ti_;

public:
	// mouse x and y
	float mx;
	float my;
	
	// down (pressed down) and clicked (down and then released)
	bool mouseDown;
	bool clicked;

	// time elapsed between the prevoius frame and the current, tf-ti
	// measured in ms
	float dt;

	State() {
		mx = 0;
		my = 0;
		mouseDown = false;
		clicked = false;

		ti_ = 0;
		dt = 0;
	}

	void update() {
		// gets the x and y, gets if its down
		// current down, compare to mouseDown (previus state)
		bool cdown = LCD.Touch(&mx, &my);

		// if already down and now no longer down, its a click
		clicked = mouseDown && !cdown;

		// update
		mouseDown = cdown;

		// time stuff
		long tf = TimeNowMSec();
		dt = tf - ti_;
		ti_ = tf;
	}
};

#endif
