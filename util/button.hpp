#include "FEHLCD.h"
#include "rect.hpp"

class Button {
	Rect area;

public:
	Button(float x, float y, float w, float h, int color): area(x, y, w, h, color) {}
	Button(Rect bounds): area(bounds) {}

	bool clicked() {
		// TODO: this is actually very bad and slow if i do this for all rects
		float mx, my;
		bool pressed = LCD.Touch(&mx, &my);

		// checks if its in bounds
		return pressed && mx > area.x && my > area.y && mx < area.x + area.w && my < area.y + area.h;
	}

	inline void render() {
		area.render();
	}
};
