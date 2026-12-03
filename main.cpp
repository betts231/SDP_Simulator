#include "FEHLCD.h"
#include "FEHImages.h"
#include "FEHUtility.h"
#include "LCDColors.h"
#include "util/gobj.hpp"
#include "util/physics.hpp"

#include <iostream>

int main() {
	// keeps a global state
	State s;

	// init LCD
	LCD.SetBackgroundColor(BLACK);
	LCD.Clear();

	Car c(&s, 20, 20, 40, 20);
	Ball b(&s, 60, 50, 10);

    while(1) {
		// updates the state
		s.update();

		// updates state every frame
		LCD.Clear();

		c.update();
		c.show_hitbox();

		b.update();
		b.show_hitbox();

		// updates LCD
		LCD.Update();
    }

	return 0;
}
