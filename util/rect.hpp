// a helper for rectangles
#ifndef RECT
#define RECT

/* USAGE:
 * Rect r(50, 50, 50, 50, BLACK); // creates rect object named "r"
 * Rect.render(); // draws to screen
 * std::cout << r.x << r.y << r.w << r.h; // all of these are accessible! do not edit them.
 */

#include <FEHLCD.h>
#include "physics.hpp"

class Rect {
public:
	float x;
	float y;
	float w;
	float h;
	int color;

	// inits it off of inputs
	Rect(float x, float y, float w, float h, int color) {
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


#endif
