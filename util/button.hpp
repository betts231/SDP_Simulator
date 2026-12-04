// button wrapper, wrapping rect

#ifndef BUTTON
#define BUTTON

/* USAGE:
 * State s;
 * Button b(&s, 50, 50, 50, 50, RED);
 *
 * // OR
 * State s;
 * UIRect r(50, 50, 50, 50, black);
 * Button b(&s, r);
 */

/* check for a click:
 * b.render(); // just to view it
 * if (b.clicked()) {
 * 		// do something!
 * }
 */

#include "rect.hpp"
#include "state.hpp"

class Button {
	State *s;
	UIRect area;

public:
	Button(State *s, float x, float y, float w, float h, int color): s(s), area(x, y, w, h, color) {}
	Button(State *s, UIRect bounds): s(s), area(bounds) {}

	inline bool clicked() {
		// checks if its in bounds
		return s->clicked && s->mx > area.x && s->my > area.y && s->mx < area.x + area.w && s->my < area.y + area.h;
	}

	// wraps the rect renderer
	inline void render() {
		area.render();
	}
};

#endif
