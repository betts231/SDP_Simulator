#include "FEHLCD.h"
#include "FEHImages.h"
#include "LCDColors.h"
#include "util/rect.hpp"
#include "util/button.hpp"

#include <iostream>

int main() {
	State s;

	LCD.SetBackgroundColor(BLACK);
	LCD.Clear();

    FEHImage main_menu;
    main_menu.Open("assets/main_menu.png");

	Button b(&s, 50, 50, 50, 50, RED);

    while(1) {
		s.update();
    	main_menu.Draw(0,0);
		b.render();

		if (b.clicked()) {
			std::cout << "pressed!" << std::endl;
		}

		LCD.Update();
    }

	return 0;
}
