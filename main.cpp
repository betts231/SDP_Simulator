#include "FEHLCD.h"
#include "FEHImages.h"
#include "FEHUtility.h"
#include "LCDColors.h"
#include "util/gobj.hpp"
#include "util/physics.hpp"
#include "util/button.hpp"

#include <string.h>

#include <iostream>

int main() {
	float x, y;
	int score1;

	// keeps a global state
	State s;

	// init LCD
	LCD.SetBackgroundColor(BLACK);
	LCD.Clear();

	// fetch the menus
    FEHImage main_menu, instructions_menu, credits_menu, stats_menu;
	//Fetch arena
	FEHImage arena;

	// fetch cars
	std::vector <FEHImage> bluecar;
	std::vector <FEHImage> orangecar;
	for(int i=0; i<16; i++){
		FEHImage bluecars;
		std::string str1 = "assets/bluecar_" + std::to_string(i+1) + ".png";
		bluecars.Open(str1.c_str());
		bluecar.push_back(bluecars);

		FEHImage orangecars;
		std::string str2 = "assets/orangecar_" + std::to_string(i+1) + ".png";
		orangecars.Open(str2.c_str());
		orangecar.push_back(orangecars);
	}
	// fetch ball
	std::vector <FEHImage> ball;
	for(int i=0; i<8; i++){
		FEHImage balls;
		std::string str = "assets/ball_" + std::to_string(i+1) + ".png";
		balls.Open(str.c_str());
		ball.push_back(balls);
	}

	// open menu files
    main_menu.Open("assets/main_menu.png");
	instructions_menu.Open("assets/instructions_menu.png");
	credits_menu.Open("assets/credit_menu.png");
	stats_menu.Open("assets/stats_menu.png");

	// open arena file
	arena.Open("assets/arena.png");

	// create buttons
	Button instructions(&s, 24, 136, 128, 28, RED);
	Button credits(&s, 92, 184, 128, 28, BLUE);
	Button stats(&s, 172, 134, 128, 28, GREEN);
	Button start(&s, 95, 88, 128, 28, PURPLE);

    while(1) {
		// updates the state
		s.update();

		// updates state every frame
		LCD.Clear();

		// draw main menu
		main_menu.Draw(0, 0);

		// if instructions clicked
		if (instructions.clicked()) {
			instructions_menu.Draw(0,0);
			while(LCD.Touch(&x, &y) == 0){}
		}

		// if credits clicked
		if (credits.clicked()) {
			credits_menu.Draw(0,0);
			while(LCD.Touch(&x, &y) == 0){}
		}

		// if stats clicked
		if (stats.clicked()) {
			stats_menu.Draw(0,0);
			while(LCD.Touch(&x, &y) == 0){}
		}

		/* CLICKS START */
		if (start.clicked()) {
			//draw arena
			arena.Draw(0,0);

			score1 = 0;
			
			while (score1 < 11) {

				// create player 1 vehicle
				Rect p1(61, 164, 27, 12, BLUE);
				// create player 2 vehicle
				Rect p2(256, 164, 27, 12, ORANGE);
				// create ball
				Ball b1(&s, 146, 89, 14.5);
	
				// draw vehicles on rectangles
				bluecar[0].Draw(61, 164);
				orangecar[0].Draw(259, 164);
				// draw ball on circle
				ball[0].Draw(146, 89);
				

				LCD.Update();
			}
		}

		// updates LCD
		LCD.Update();
    }

	return 0;
}
