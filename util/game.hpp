#ifndef GAME
#define GAME

#include <string>
#include <vector>
#include "physics.hpp"
#include "../simulator_libraries/FEHImages.h"

#define CAR_MASS 5000
#define BALL_MASS 2500

enum ScreenType {
	Main,
	Instructions,
	Credits,
	Stats,
	Training,
	Game
};

class GameState {
public:
	ScreenType screen;

	GameState(): screen(ScreenType::Main) {}
};

// many rotations follow the same format
// read them all into a vecotr
static inline std::vector<FEHImage> init_assets(std::string prepend, int n) {
	std::vector<FEHImage> out;
	for (int i = 0; i < n; i++) {
		FEHImage buffer;

		std::string fp = prepend + std::to_string(i+1) + ".png";
		buffer.Open(fp.c_str());

		out.push_back(buffer);
	}

	return out;
}

#define CAR_WIDTH 40
#define CAR_HEIGHT 20

// TODO: eventually turn this into server code when you write UDP
class Car: public Rect {
public:
	GameState *gs;
	float boost;

	Car(State *s, GameState *gs): Rect(s, CAR_MASS, 120, 120, CAR_WIDTH, CAR_HEIGHT), gs(gs), boost(0) {}
};

class Ball: public Circle {
public:
	Ball(State *s): Circle(s, BALL_MASS, 120, 60, 40) {}
};

// static inline void init_game() {
// 	// fetch assets
// 	std::vector<FEHImage> bluecars = init_assets("assets/bluecar_", 16);
// 	std::vector<FEHImage> orangecars = init_assets("assets/orangecar_", 16); 
// 	std::vector<FEHImage> ball = init_assets("assets/Ball_", 8);
// 	// TODO: orange meter also exists, but you should only see your own
// 	std::vector<FEHImage> meter = init_assets("assets/bluemeter_", 6);
//
// 	// init LCD
// 	LCD.SetBackgroundColor(BLACK);
// 	LCD.Clear();
// }

#endif
