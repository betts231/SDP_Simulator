#include "FEHLCD.h"
#include "FEHImages.h"
#include "LCDColors.h"
#include "util/boost.hpp"
#include "util/collision.hpp"
#include "util/physics.hpp"
#include "util/game.hpp"
#include "util/screen.hpp"
#include <vector>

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
		sm.debug();

		LCD.Update();
	}

	return 0;
}
