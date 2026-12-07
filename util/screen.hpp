#ifndef SCREEN
#define SCREEN

#include "FEHImages.h"
#include "ui.hpp"
#include "game.hpp"

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define TRAIN_FLOOR 42
#define TRAIN_WALL 28
#define TRAIN_CEIL 12
#define TRAIN_CORNER 20

// goal mouth is the gap cut into each side wall
// goal_y is the mouth centre and goal_half is half its height
// goal_deep is how far the net reaches past the wall
#define TRAIN_GOAL_Y 149
#define TRAIN_GOAL_HALF 29
#define TRAIN_GOAL_DEEP 28

// abstract class for all screens
class Screen {
protected:
	State *s;
	GameState *gs;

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
			// TODO: i think main menu should change. training and multiplayer. make a new screen for multiplayer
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
	Arena arena;
	std::vector<Body *> bodies;
	float goal_timer;
	float accumulator;

	void fixed_update() {
		for (Body *body : bodies) body->update();

		for (int i = 0; i < 4; i++) {
			resolve_collisions(bodies);
			arena.resolve_rect(car);
			arena.resolve_ball(ball);
		}

		car.update_contacts(arena, bodies);

		// goal check after collisions so the ball is at its final position
		if (goal_timer > 0.0f) {
			goal_timer -= s->dt / 1000.0f;

			if (goal_timer <= 0.0f) {
				ball.reset(Vec2(120, 60));
				car.reset(Vec2(133.5f, 126.0f));
			}
		} else {
			GoalSide side = arena.goal_side(ball);

			if (side == GOAL_LEFT) {
				gs->orange_goals++;
				goal_timer = 1.0f;
			} else if (side == GOAL_RIGHT) {
				gs->blue_goals++;
				goal_timer = 1.0f;
			}
		}
	}

public:
	TrainingScreen(State *s, GameState *gs): Screen(s, gs), car(s, gs), ball(s),
		arena(SCREEN_WIDTH / 2.0f,
			(TRAIN_CEIL + SCREEN_HEIGHT - TRAIN_FLOOR) / 2.0f,
			(SCREEN_WIDTH - 2 * TRAIN_WALL) / 2.0f,
			(SCREEN_HEIGHT - TRAIN_FLOOR - TRAIN_CEIL) / 2.0f,
			TRAIN_CORNER,
			TRAIN_GOAL_Y,
			TRAIN_GOAL_HALF,
			TRAIN_GOAL_DEEP),
		goal_timer(0),
		accumulator(0)
	{
		bg.Open("./assets/arena.png");
		bodies.push_back(&car);
		bodies.push_back(&ball);
	}

	void update() {
		float frame = s->dt / 1000.0f;
		if (frame > 0.1f) frame = 0.1f;

		accumulator += frame;

		const float step = 1.0f / 60.0f;
		float old_dt = s->dt;
		s->dt = step * 1000.0f;

		int steps = 0;
		while (accumulator >= step && steps < 5) {
			fixed_update();
			accumulator -= step;
			steps++;
		}

		if (steps == 5) {
			accumulator = 0.0f;
		}

		s->dt = old_dt;

		bg.Draw(0, 0);
		ball.render();
		car.render();

		LCD.SetFontColor(WHITE);
		LCD.WriteAt(gs->blue_goals, 8, 8);
		LCD.WriteAt(gs->orange_goals, SCREEN_WIDTH - 20, 8);
	}

	void debug() {
		// hold h to show hitboxes
		if (!Keyboard.isPressed(KEY_H)) {
			return;
		}

		arena.show_hitbox();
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

	// switch on the current screen id
	// a missing screen just falls back to main
	Screen *current() {
		switch (gs->screen) {
			case ScreenType::Instructions: return &instructions;
			case ScreenType::Credits: return &credits;
			case ScreenType::Stats: return &stats;
			case ScreenType::Training: return &training;
			case ScreenType::Main: return &main_menu;
			default:
				gs->screen = ScreenType::Main;
				return &main_menu;
		}
	}

public:
	ScreenManager(State *s, GameState *gs): gs(gs),
		main_menu(s, gs),
		// TODO: put these buttons in the right spot
		// also perhaps tell ethan that uhm player 1 and player 2 arent real concepts since multiplayer
		// also perhaps write the stats to a file
		instructions(s, gs, 258, 198, 40, 29, "./assets/instructions_menu.png"),
		credits(s, gs, 273, 10, 39, 35, "./assets/credit_menu.png"),
		stats(s, gs, 274, 8, 39, 43, "./assets/stats_menu.png"),
		training(s, gs)
	{}

	inline void render() {
		current()->update();
	}

	inline void debug() {
		current()->debug();
	}
};

#endif
