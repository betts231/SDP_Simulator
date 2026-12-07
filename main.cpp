#include "FEHLCD.h"
#include "util/game.hpp"
#include "util/screen.hpp"

int main() {
	// tracks global state
	// gs is game related things (screen to show, etc)
	// misc is in s (time, mouse data, etc)
	State s;
	GameState gs;

	ScreenManager sm(&s, &gs);

	while (1) {
		s.update();

		sm.render();
		// sm.debug();

		LCD.Update();
	}

	return 0;
}
