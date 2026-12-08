#ifndef SCREEN
#define SCREEN

#include "FEHImages.h"
#include "ui.hpp"
#include "game.hpp"
#include "persistance.hpp"

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define ARENA_FLOOR 42
#define ARENA_WALL 28
#define ARENA_CEIL 12
#define ARENA_CORNER 20

// goal mouth is the gap cut into each side wall
// goal_y is the mouth centre and goal_half is half its height
// goal_deep is how far the net reaches past the wall
#define ARENA_GOAL_Y 149
#define ARENA_GOAL_HALF 29
#define ARENA_GOAL_DEEP 28

// kickoff spots sit on the grass just outside each net
// blue defends the left one and orange the right one
// car spawns are centers, ball spawn is a center too
static const Vec2 BLUE_SPAWN(60, 192);
static const Vec2 ORANGE_SPAWN(260, 192);
static const Vec2 BALL_SPAWN(160, 183.5f);

// boost meters sit on the grass in the bottom corners
#define METER_MARGIN 8
#define METER_Y 214
#define METER_WIDTH 104

#define WIN_AMOUNT 10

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
				gs->clicked = true;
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
			cmenu_button(s, 24, 136, 128, 28, ScreenType::Instructions),
			cmenu_button(s, 92, 184, 128, 28, ScreenType::Credits),
			cmenu_button(s, 172, 134, 128, 28, ScreenType::Stats),
			// start drops straight into the match
			cmenu_button(s, 95, 88, 128, 28, ScreenType::Game),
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
protected:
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

class StatsScreen: public InfoScreen {

public:
	std::vector<std::pair<std::string, int>> data;
	StatsScreen(State *s, GameState *gs, float x, float y, float w, float h, std::string fp): InfoScreen(s, gs, x, y, w, h, fp) {}

	void update() {
		std::vector<std::pair<std::string, int>> data = read_data();

		bg.Draw(0, 0);
		back_button.update();

		LCD.SetFontColor(BLUE);
		LCD.WriteAt(data[0].second, 240, 90);

		LCD.SetFontColor(ORANGE);
		LCD.WriteAt(data[1].second, 240, 180);
	}
};

class MatchScreen: public Screen {
	FEHImage bg;
	Car blue;
	Car orange;
	Ball ball;
	Arena arena;
	std::vector<Body *> bodies;
	float goal_timer;
	float accumulator;
	std::vector<SpriteFrame> scores;
	FEHImage blue_win;
	FEHImage orange_win;

	// read both players once per step
	CarInput read_blue() {
		CarInput in;
		in.left = Keyboard.isPressed(KEY_A);
		in.right = Keyboard.isPressed(KEY_D);
		in.jump = Keyboard.isPressed(KEY_W);
		in.boost = Keyboard.isPressed(KEY_SHIFT);

		// init assets doesnt read one titled 0, do that here
		std::string fp = "assets/score_0.png";
		SpriteFrame buffer;
		buffer.image.Open(fp.c_str());
		png_size(fp, buffer.w, buffer.h);
		scores.push_back(buffer);

		// concat the two together
		std::vector<SpriteFrame> vbuffer = init_assets("assets/score_", 10);
		scores.insert(scores.end(), vbuffer.begin(), vbuffer.end());

		return in;
	}

	CarInput read_orange() {
		CarInput in;
		in.left = Keyboard.isPressed(KEY_LEFT);
		in.right = Keyboard.isPressed(KEY_RIGHT);
		in.jump = Keyboard.isPressed(KEY_UP);
		in.boost = Keyboard.isPressed(KEY_ALT);
		return in;
	}

	void body_update() {
		blue.input = read_blue();
		orange.input = read_orange();

		for (Body *body : bodies) body->update();

		// resolve collisions
		resolve_collisions(bodies);
		arena.resolve_rect(blue);
		arena.resolve_rect(orange);
		arena.resolve_ball(ball);

		blue.update_contacts(arena, bodies);
		orange.update_contacts(arena, bodies);
	}

	void goals() {
		// goal check after collisions so the ball is at its final position
		if (goal_timer > 0.0f) {
			goal_timer -= s->dt / 1000.0f;

			if (goal_timer <= 0.0f) {
				ball.reset(BALL_SPAWN);
				blue.reset(BLUE_SPAWN, 1);
				orange.reset(ORANGE_SPAWN, -1);
			}
		} else {
			GoalSide side = arena.goal_side(ball);

			if (side == GOAL_LEFT) {
				gs->orange_goals++;
				inc_field("orange_goals");
				goal_timer = 1.0f;
			} else if (side == GOAL_RIGHT) {
				gs->blue_goals++;
				inc_field("blue_goals");
				goal_timer = 1.0f;
			}
		}
	}

	void reset() {
		ball.reset(BALL_SPAWN);
		blue.reset(BLUE_SPAWN, 1);
		orange.reset(ORANGE_SPAWN, -1);

		gs->blue_goals = 0;
		gs->orange_goals = 0;
		goal_timer = 0;
	}

public:
	MatchScreen(State *s, GameState *gs): Screen(s, gs),
		blue(s, TEAM_BLUE, BLUE_SPAWN, 1),
		orange(s, TEAM_ORANGE, ORANGE_SPAWN, -1),
		ball(s, BALL_SPAWN),
		arena(SCREEN_WIDTH / 2.0f,
			(ARENA_CEIL + SCREEN_HEIGHT - ARENA_FLOOR) / 2.0f,
			(SCREEN_WIDTH - 2 * ARENA_WALL) / 2.0f,
			(SCREEN_HEIGHT - ARENA_FLOOR - ARENA_CEIL) / 2.0f,
			ARENA_CORNER,
			ARENA_GOAL_Y,
			ARENA_GOAL_HALF,
			ARENA_GOAL_DEEP),
		goal_timer(0),
		accumulator(0)
	{
		blue_win.Open("assets/bluewin.png");
		orange_win.Open("assets/orangewin.png");

		bg.Open("./assets/arena.png");
		bodies.push_back(&blue);
		bodies.push_back(&orange);
		bodies.push_back(&ball);
	}

	void update() {
		// only update if the game isnt over
		bool playing = gs->blue_goals < WIN_AMOUNT & gs->orange_goals < WIN_AMOUNT;
		if (playing) {
			body_update();
			goals();
		}

		bg.Draw(0, 0);
		ball.render();
		blue.render();
		orange.render();

		blue.render_meter(METER_MARGIN, METER_Y);
		orange.render_meter(SCREEN_WIDTH - METER_MARGIN - METER_WIDTH, METER_Y);

		scores[gs->blue_goals].image.Draw(8, 8);
		scores[gs->orange_goals].image.Draw(SCREEN_WIDTH - 35 - 8, 8);

		// draws win screen
		if (!playing) {
			if (gs->blue_goals > gs->orange_goals) blue_win.Draw(0, 0);
			else orange_win.Draw(0, 0);

			if (Keyboard.isPressed(KEY_ESCAPE)) {
				// resets game for next playthrough
				reset();

				// main screen
				gs->screen = ScreenType::Main;
			}
		}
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
	StatsScreen stats;
	MatchScreen match;

	// switch on the current screen id
	// a missing screen just falls back to main
	Screen *current() {
		switch (gs->screen) {
			case ScreenType::Instructions: return &instructions;
			case ScreenType::Credits: return &credits;
			case ScreenType::Stats: return &stats;
			case ScreenType::Game: return &match;
			case ScreenType::Main: return &main_menu;
			default:
				gs->screen = ScreenType::Main;
				return &main_menu;
		}
	}

public:
	ScreenManager(State *s, GameState *gs): gs(gs),
		main_menu(s, gs),
		// also perhaps write the stats to a file
		instructions(s, gs, 258, 198, 40, 29, "./assets/instructions_menu.png"),
		credits(s, gs, 273, 10, 39, 35, "./assets/credit_menu.png"),
		stats(s, gs, 274, 8, 39, 43, "./assets/stats_menu.png"),
		match(s, gs)
	{}

	inline void render() {
		current()->update();
	}

	inline void debug() {
		current()->debug();
	}
};

#endif
