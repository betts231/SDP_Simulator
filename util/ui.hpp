// reactive button
#ifndef UI
#define UI

#include "FEHLCD.h"
#include "state.hpp"
#include <functional>

class RButton {
	State *s;
	float x;
	float y;
	float w;
	float h;
	int color;
	std::function<void()> action;

public:
	RButton(State *s, float x, float y, float w, float h, std::function<void()> action):
		s(s), x(x), y(y), w(w), h(h), color(RED), action(action) {}

	void update() {
		bool clicked = s->clicked && s->mx > x && s->my > y && s->mx < x + w && s->my < y + h;
		if (clicked) action();
	}

	void render() {
		LCD.SetFontColor(color);
		LCD.DrawRectangle(x, y, w, h);
		LCD.FillRectangle(x, y, w, h);
	}
};

#endif
