#ifndef SCREEN
#define SCREEN

#include "FEHImages.h"
#include "ui.hpp"
#include "game.hpp"
#include "physics.hpp"
#include "collision.hpp"
#include <unordered_map>

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

// abstract class for all screens
class Screen {
	State *s;
	GameState *gs;

protected:
	void change_screen(ScreenType screen) {
		gs->screen = screen;
	}

	// create menu button
	inline RButton cmenu_button(State *s, float x, float y, float w, float h, ScreenType sc) {
		RButton out(s, x, y, w, h, [this, sc](void) -> void {
			this->change_screen(sc);
		});

		return out;
	}

public:
	Screen(State *s, GameState *gs): s(s), gs(gs) {}
	virtual ~Screen() {}

	virtual void update() = 0;
	virtual void debug() {}
};


// the main menu
class MainMenu: public Screen {
	FEHImage bg;
	std::vector<RButton> buttons;

public:
	MainMenu(State *s, GameState *gs): Screen(s, gs) {
		// load asset
		bg.Open("./assets/main_menu.png");

		// creates 4 buttons one the menu
		buttons = {
			// TODO: I think main menu should change. Training and multiplayer. make a new screen for multiplayer
			cmenu_button(s, 24, 136, 128, 28, ScreenType::Instructions),
			cmenu_button(s, 92, 184, 128, 28, ScreenType::Credits),
			cmenu_button(s, 172, 134, 128, 28, ScreenType::Stats),
			cmenu_button(s, 95, 88, 128, 28, ScreenType::Training),
		};
	}

	// draw bg, check for button presses
	inline void update() {
		bg.Draw(0, 0);
		for (RButton &rb : buttons) rb.update();
	}

	// shows hitbox of buttons
	inline void debug() {
		for (RButton &b : buttons) b.render();
	}
};

class InfoScreen: public Screen {
	FEHImage bg;
	RButton back_button;

public:
	InfoScreen(State *s, GameState *gs, float x, float y, float w, float h, std::string fp): 
		Screen(s, gs), back_button(s, x, y, w, h, [this](void) -> void {
			this->change_screen(ScreenType::Main);
		}) 
	{
		bg.Open(fp.c_str());
	}

	inline void update() {
		bg.Draw(0, 0);
		back_button.update();
	}

	inline void debug() {
		back_button.render();
	}
};

class TrainingScreen: public Screen {
	FEHImage bg;
	Car car;
	Ball ball;
	std::vector<Rect> arena;
	// we do unfortunately need two vectors and push arena into bodies
	// bodies is an abstract class, it MUST be behind a ptr
	// so to make collisions work, we add everything in arena into body as well
	std::vector<Body *> bodies;

public:
	TrainingScreen(State *s, GameState *gs): Screen(s, gs), car(s, gs), ball(s) {
		bg.Open("./assets/arena.png");
		bodies.push_back(&car);
		bodies.push_back(&ball);

		int fthick = 40;
		int wthick = 10;
		int cthick = wthick;

		Rect floor(s, 0, 0, SCREEN_HEIGHT - fthick, SCREEN_WIDTH, fthick);
		Rect lwall(s, 0, 0, 0, wthick, SCREEN_HEIGHT);
		Rect rwall(s, 0, SCREEN_WIDTH - wthick, 0, wthick, SCREEN_HEIGHT);
		Rect ceiling(s, 0, 0, 0, SCREEN_WIDTH, cthick);

		arena = { floor, lwall, rwall, ceiling };
		for (Rect &r : arena) bodies.push_back(&r);
	}

	void update() {
		bg.Draw(0, 0);

		for (Body *body : bodies) body->update();
		resolve_collisions(bodies);
	}

	void debug() {
		for (Body *body : bodies) body->show_hitbox();
	}
};

class ScreenManager {
	GameState *gs;

	MainMenu main_menu;
	InfoScreen instructions;
	InfoScreen credits;
	InfoScreen stats;
	TrainingScreen training;

	std::unordered_map<ScreenType, Screen *> screens;

	Screen *current() {
		// use find since it won't have weird implicit behaviour or fail
		// lets us check if something is uninitialized!
		auto it = screens.find(gs->screen);

		// missing screen just fall back to main.
		if (it == screens.end()) {
			gs->screen = ScreenType::Main;
			return &main_menu;
		}

		return it->second;
	}

public:
	ScreenManager(State *s, GameState *gs): gs(gs),
		main_menu(s, gs),
		// TODO: put these buttons in the right spot
		// also perhaps tell ethan that uhm player 1 and player 2 arent real concepts since multiplayer
		// also perhaps write the stats to a file
		instructions(s, gs, 0, 0, 240, 50, "./assets/instructions_menu.png"),
		credits(s, gs, 0, 0, 50, 50, "./assets/credit_menu.png"),
		stats(s, gs, 0, 0, 50, 50, "./assets/stats_menu.png"),
		training(s, gs)
	{
		screens.emplace(ScreenType::Main, &main_menu);
		screens.emplace(ScreenType::Instructions, &instructions);
		screens.emplace(ScreenType::Credits, &credits);
		screens.emplace(ScreenType::Stats, &stats);
		screens.emplace(ScreenType::Training, &training);
	}

	inline void render() {
		current()->update();
	}

	inline void debug() {
		current()->debug();
	}
};

#endif
