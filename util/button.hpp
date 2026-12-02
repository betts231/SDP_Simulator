#ifndef BUTTON
#define BUTTON

#include "FEHLCD.h"
#include "rect.hpp"
#include "state.hpp"

class Button {
	Rect area;
	bool inputted;
	bool held;
	State *s;

public:
	Button(State *s, float x, float y, float w, float h, int color): area(x, y, w, h, color), s(s) {}
	Button(State *s, Rect bounds): area(bounds), s(s) {}

	inline bool clicked() {
		// checks if its in bounds
		return s->clicked && s->mx > area.x && s->my > area.y && s->mx < area.x + area.w && s->my < area.y + area.h;
	}

	inline void render() {
		area.render();
	}
};

#endif
