#include "FEHLCD.h"
#include "FEHImages.h"
#include "FEHUtility.h"
#include "LCDColors.h"
#include "util/car.hpp"

#include <iostream>

int main() {
	// keeps a global state
	State s;

	// init LCD
	LCD.SetBackgroundColor(BLACK);
	LCD.Clear();

	Car c(&s, 20, 50, 20, 10);

    while(1) {
		// updates the state
		s.update();

		// updates state every frame
		LCD.Clear();

		c.update();
		c.render();

		// updates LCD
		LCD.Update();
    }

	return 0;
}
