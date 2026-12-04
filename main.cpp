#include "FEHLCD.h"
#include "FEHImages.h"
#include "FEHUtility.h"
#include "LCDColors.h"
#include "util/gobj.hpp"
#include "util/physics.hpp"
#include "util/button.hpp"

#include <iostream>

int main() {
	float x, y;
	// keeps a global state
	State s;

	// init LCD
	LCD.SetBackgroundColor(BLACK);
	LCD.Clear();

	// fetch the menus
    FEHImage main_menu, instructions_menu, credits_menu;

    main_menu.Open("assets/main_menu.png");
	instructions_menu.Open("assets/instructions_menu.png");
	credits_menu.Open("assets/credit_menu.png");

	// create buttons
	Button instructions(&s, 24, 136, 126, 30, RED);
	Button credits(&s, 92, 184, (220-92), (212-184), BLUE);

    while(1) {
		// updates the state
		s.update();

		// updates state every frame
		LCD.Clear();

		main_menu.Draw(0, 0);

		// if its clicked
		if (instructions.clicked()) {
			// do something
			instructions_menu.Draw(0,0);
			while(LCD.Touch(&x, &y) == 0){}
		}

		// if its clicked
		if (credits.clicked())
		{
			credits_menu.Draw(0,0);
			while(LCD.Touch(&x, &y) == 0){}
		}

		// updates LCD
		LCD.Update();
    }

	return 0;
}
