#include "FEHLCD.h"
#include "FEHImages.h"
#include "util/rect.hpp"
#include "util/button.hpp"

#include <iostream>

int main() {
	LCD.SetBackgroundColor(BLACK);
	LCD.Clear();

    FEHImage main_menu;
    main_menu.Open("assets/main_menu.png");
    main_menu.Draw(0,0);

	Button b(50, 50, 50, 50, RED);

    while(1) {
		if (b.clicked()) {
			std::cout << "pressed!" << std::endl;
		}

		b.render();
		LCD.Update();
    }

	return 0;
}
