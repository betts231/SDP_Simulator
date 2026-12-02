#ifndef RECT
#define RECT

#include <FEHLCD.h>

class Rect {
public:
	float x;
	float y;
	float w;
	float h;
	int color;

	Rect(float x, float y, float w, float h, int color) {
		this->x = x;
		this->y = y;
		this->w = w;
		this->h = h;
		this->color = color;
	}

	void render() {
		LCD.SetFontColor(color);
		LCD.DrawRectangle(x, y, w, h);
		LCD.FillRectangle(x, y, w, h);
	}
};

#endif
