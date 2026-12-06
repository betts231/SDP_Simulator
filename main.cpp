#include "FEHLCD.h"
#include "FEHImages.h"
#include "LCDColors.h"
#include "util/boost.hpp"
#include "util/collision.hpp"
#include "util/physics.hpp"
#include "util/game.hpp"
#include "util/screen.hpp"
#include <vector>

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define CAR_MASS 5000
#define BALL_MASS 2500

int main() {
	// tracks global state
	// gs is game related things (screen to show, etc)
	// misc is in s (time, mouse data, etc)
	State s;
	GameState gs;


	// init_game();
	ScreenManager sm(&s, &gs);

	while (1) {
		s.update();

		sm.render();

		LCD.Update();
	}
	
	// create buttons

		//   while(1) {
		// // UPDATING
		//
		// // updates the state
		// s.update();
		//
		// // update everything, then resolve every pair
		// for (Body *body : bodies) {
		// 	body->update();
		// }
		// resolve_collisions(bodies);
		//
		// // RENDERING
		//
		// // updates state every frame
		// LCD.Clear();
		//
		// // draw main menu
		// main_menu.Draw(0, 0);
		//
		// // if instructions clicked
		// if (instructions.clicked()) {
		// 	instructions_menu.Draw(0,0);
		// 	while(LCD.Touch(&x, &y) == 0){}
		// }
		//
		// // if credits clicked
		// if (credits.clicked()) {
		// 	credits_menu.Draw(0,0);
		// 	while(LCD.Touch(&x, &y) == 0){}
		// }
		//
		// // if stats clicked
		// if (stats.clicked()) {
		// 	stats_menu.Draw(0,0);
		// 	while(LCD.Touch(&x, &y) == 0){}
		// }
		//
		// /* CLICKS START */
		// if (start.clicked()) {
		// 	//draw arena
		// 	arena.Draw(0,0);
		//
		// 	// set scores to 0
		// 	score1 = 0; score2 = 0;
		// 	// set boost to 0
		// 	boost1 = 0; boost2 = 0;
		//
		// 	// set positions to default/starting position
		// 	p1x = 74; p1y = 177.5; p2x = 219; p2y = 177.5; b1x = 160.5; b1y = 103.5;
		// 	// set boost position
		// 	boostx1 = 46; boosty1 = 212; boostx2 = 170; boosty2 = 212;
		// 	// set width, height, radius to default
		// 	w = 27; h = 11; r = 14.5;
		//
		// 	// // draw vehicles on rectangles
		// 	// player1[0].Draw(p1x-(w/2.0), p1y-(h/2.0));
		// 	// player2[0].Draw(p2x-(w/2.0), p2y-(h/2.0));
		// 	//
		// 	// // draw ball on circle
		// 	// ball[0].Draw(b1x-r, b1y-r);
		// 	//
		// 	// // draw initial boost meters
		// 	// meter1[0].Draw(boostx1, boosty1);
		// 	// meter2[0].Draw(boostx2, boosty2);
		//
		// 	// start boost timer
		// 	t1 = 0;
		// 	t2 = 0;
		// 	LCD.Update();
		//
		// 	// while (score1 < 11 && score2 < 11) {
		// 	// 	updateboost1(boostx1, boosty1, &t1, meter1);
		// 	// 	updateboost2(boostx2, boosty2, &t2, meter2);
		// 	//
		// 	// 	// p1.update1(player1);
		// 	// 	// p2.update2(player2);
		// 	// 	//
		// 	// 	// b1.update();
		// 	// 	// b1.show_hitbox();
		// 	//
		// 	// 	LCD.Update();
		// 	// }
		//
		// 	// updates LCD
		// 	LCD.Update();
		// }

	return 0;
}
