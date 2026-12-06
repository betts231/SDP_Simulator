#include "FEHLCD.h"
#include "FEHImages.h"
#include "FEHUtility.h"
#include "LCDColors.h"
#include "util/boost.hpp"
#include "util/gobj.hpp"
#include "util/physics.hpp"
#include "util/button.hpp"
#include "util/drawimage.hpp"

#include <string.h>

#include <iostream>

int main() {
	// x, y for LCD.Touch() return
	float x, y;
	// player 1 x, player 1 y, player 2x, etc.
	float p1x, p1y, p2x, p2y, b1x, b1y;
	// player width, height, ball radius
	float w, h, r;
	// boost position
	float boostx1, boosty1, boostx2, boosty2;
	// p1 & p2 scores
	int score1, score2;
	// p1 & p2 boosts
	int boost1, boost2;
	// current time
	float t1, t2;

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
	std::vector <FEHImage> player1;
	std::vector <FEHImage> player2;
	for(int i=0; i<16; i++){
		FEHImage bluecars;
		std::string str1 = "assets/bluecar_" + std::to_string(i+1) + ".png";
		bluecars.Open(str1.c_str());
		player1.push_back(bluecars);

		FEHImage orangecars;
		std::string str2 = "assets/orangecar_" + std::to_string(i+1) + ".png";
		orangecars.Open(str2.c_str());
		player2.push_back(orangecars);
	}
	// fetch ball
	std::vector <FEHImage> ball;
	for(int i=0; i<8; i++){
		FEHImage balls;
		std::string str = "assets/ball_" + std::to_string(i+1) + ".png";
		balls.Open(str.c_str());
		ball.push_back(balls);
	}
	// fetch boost meters
	std::vector <FEHImage> meter1;
	std::vector <FEHImage> meter2;
	for (int i=0; i<6; i++) {
		FEHImage meter1s;
		std::string str1 = "assets/bluemeter_" + std::to_string(i+1) + ".png";
		meter1s.Open(str1.c_str());
		meter1.push_back(meter1s);

		FEHImage meter2s;
		std::string str2 = "assets/orangemeter_" + std::to_string(i+1) + ".png";
		meter2s.Open(str2.c_str());
		meter2.push_back(meter2s);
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

			// set scores to 0
			score1 = 0; score2 = 0;
			// set boost to 0
			boost1 = 0; boost2 = 0;

			// set positions to default/starting position
			p1x = 74; p1y = 177.5; p2x = 219; p2y = 177.5; b1x = 160.5; b1y = 103.5;
			// set boost position
			boostx1 = 46; boosty1 = 212; boostx2 = 170; boosty2 = 212;
			// set width, height, radius to default
			w = 27; h = 11; r = 14.5;

			// create player 1 vehicle
			Car p1(&s, p1x, p1y, w, h);
			// create player 2 vehicle
			Car p2(&s, p2x, p2y, w, h);
			// create ball
			Ball b1(&s, b1x, b1y, r);
	
			// draw vehicles on rectangles
			player1[0].Draw(p1x-(w/2.0), p1y-(h/2.0));
			player2[0].Draw(p2x-(w/2.0), p2y-(h/2.0));

			// draw ball on circle
			ball[0].Draw(b1x-r, b1y-r);

			// draw initial boost meters
			meter1[0].Draw(boostx1, boosty1);
			meter2[0].Draw(boostx2, boosty2);

			// start boost timer
			t1 = 0;
			t2 = 0;
printf("%f", t1);
			LCD.Update();

			while (score1 < 11 && score2 < 11) {
				updateboost1(boostx1, boosty1, &t1, meter1);
				updateboost2(boostx2, boosty2, &t2, meter2);

				p1.update1(player1);
				p2.update2(player2);

				b1.update();
				b1.show_hitbox();
				
				LCD.Update();
			}
		}

		// updates LCD
		LCD.Update();
    }

	return 0;
}
