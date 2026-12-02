#include "FEHLCD.h"
#include "FEHImages.h"
#include "LCDColors.h"
#include "util/button.hpp"

#include <iostream>

int main() {
	// keeps a global state
	State s;

	// init LCD
	LCD.SetBackgroundColor(BLACK);
	LCD.Clear();

	// fetch the main menu
    FEHImage main_menu;
    main_menu.Open("assets/main_menu.png");

	Button b(&s, 50, 50, 50, 50, RED);

    while(1) {
		// updates state every frame
		s.update();

		// draw the menu
    	main_menu.Draw(0,0);

		// EXAMPLE button code:
		// render it to see the outline of the hitbox
		b.render();

		// if its clicked
		if (b.clicked()) {
			// do something
			std::cout << "pressed!" << std::endl;
		}

		LCD.Update();
    }

	return 0;
}
