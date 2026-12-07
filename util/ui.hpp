// button wrapper, wrapping rect

#ifndef UI 
#define UI 

#include "FEHLCD.h"
#include "state.hpp"
#include <functional>

class UIBase {
	virtual void render() = 0;
};

/* USAGE:
 * UIRect r(50, 50, 50, 50, BLACK); // creates rect object named "r"
 * r.render(); // draws to screen
 * std::cout << r.x << r.y << r.w << r.h; // all of these are accessible! do not edit them.
 */

class UIRect: UIBase {
public:
	float x;
	float y;
	float w;
	float h;
	int color;

	// inits it off of inputs
	UIRect(float x, float y, float w, float h, int color) {
		this->x = x;
		this->y = y;
		this->w = w;
		this->h = h;
		this->color = color;
	}

	// draw the darn thing
	void render() {
		LCD.SetFontColor(color);
		LCD.DrawRectangle(x, y, w, h);
		LCD.FillRectangle(x, y, w, h);
	}
};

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


class Button: UIBase {
protected:
	State *s;
	UIRect area;

public:
	Button(State *s, float x, float y, float w, float h): s(s), area(x, y, w, h, RED) {}

	inline bool clicked() {
		// checks if its in bounds
		return s->clicked && s->mx > area.x && s->my > area.y && s->mx < area.x + area.w && s->my < area.y + area.h;
	}

	// wraps the rect renderer
	inline void render() {
		area.render();
	}
};

// adds a callback function
// Reactive Button
class RButton: public Button {
	std::function<void()> action;

public:
	RButton(State *s, float x, float y, float w, float h, std::function<void()> action): Button(s, x, y, w, h), action(action) {}

	void update() {
		bool clicked = s->clicked && s->mx > area.x && s->my > area.y && s->mx < area.x + area.w && s->my < area.y + area.h;
		if (clicked) {
			action();
		} 
	}

	void render() {
		area.render();
	}
};


#endif
