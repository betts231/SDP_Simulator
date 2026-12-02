#include "FEHLCD.h"
#include "FEHImages.h"
#include "util/rect.hpp"

int main() {
	LCD.SetBackgroundColor(BLACK);
	LCD.Clear();

	// Rect r = Rect(50, 50, 100, 100, RED);

    FEHImage main_menu;
    main_menu.Open("assets//main_menu.png");
    main_menu.Draw(0,0);

    while(1) {
		// remove old frame
		LCD.Clear();

		// r.render();
		// r.x++;

		// update new frame
		LCD.Update();
    }

	return 0;
}
