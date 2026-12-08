#ifndef GAME
#define GAME

#include <cmath>
#include <fstream>
#include <string>
#include <vector>
#include "physics.hpp"
#include "arena.hpp"
#include "FEHKeyboard.h"
#include "../simulator_libraries/FEHImages.h"

#define CAR_MASS 5000
#define BALL_MASS 2500

enum ScreenType {
	Main,
	Instructions,
	Credits,
	Stats,
	Game
};

class GameState {
public:
	ScreenType screen;
	int blue_goals;
	int orange_goals;
	bool clicked;

	// start on the main menu
	GameState(): screen(ScreenType::Main), blue_goals(0), orange_goals(0), clicked(false) {}
};

// a sprite frame plus its pixel size
// the size comes from the PNG header so the art can be centered
struct SpriteFrame {
	FEHImage image;
	int w;
	int h;

	SpriteFrame(): w(0), h(0) {}
};

// read width and height from a PNG header
// doc i follow was detailed here
// https://en.wikipedia.org/wiki/PNG
static inline void png_size(const std::string &path, int &w, int &h) {
	w = 0;
	h = 0;

	// we need to open this as std::ios::binary since otherwise it will assume its human readable code
	// and add a carraige return for windows (windows ruins everything yet again)
	std::ifstream file(path.c_str(), std::ios::binary);
	if (!file) {
		return;
	}

	// we only need 24 bytes (recall each char holds a byte)
	// pngs start with an 8-byte signature
	// the first chunk is actually the one we want
	// but it holds 8 bytes of length and name data
	// the next 8 bytes are what we want (4 for w 4 for h)
	// sums to 24 bytes
	unsigned char header[24];
	file.read((char *)header, 24);

	// bytes are stored big endian
	// four bytes of width
	// keep them unsigned since otherwise we'd be widly off
	// build the int as just a bunch of bits *then* cast it
	unsigned int ww =
		((unsigned int)header[16] << 24) |
		((unsigned int)header[17] << 16) |
		((unsigned int)header[18] << 8) |
		((unsigned int)header[19]);

	// four bytes of height
	unsigned int hh =
		((unsigned int)header[20] << 24) |
		((unsigned int)header[21] << 16) |
		((unsigned int)header[22] << 8) |
		((unsigned int)header[23]);

	// and heres that cast!
	w = (int)ww;
	h = (int)hh;
}

// load a numbered sprite sequence
// every frame shares the prefix and only the number changes
static inline std::vector<SpriteFrame> init_assets(std::string prepend, int n) {
	std::vector<SpriteFrame> out;
	for (int i = 0; i < n; i++) {
		SpriteFrame frame;

		std::string fp = prepend + std::to_string(i+1) + ".png";
		frame.image.Open(fp.c_str());
		png_size(fp, frame.w, frame.h);

		out.push_back(frame);
	}

	return out;
}

#define CAR_WIDTH 27
#define CAR_HEIGHT 12

// all speeds are px/s and accelerations are px/s^2

// ground drive
#define CAR_MOVE_SPEED 120.0f
#define CAR_MOVE_ACCEL 600.0f

// air roll
#define CAR_ROLL_SPEED 8.0f
#define CAR_ROLL_ACCEL 30.0f

// jump and boost are target speeds along their direction
#define CAR_JUMP_SPEED 90.0f
#define CAR_BOOST_SPEED 180.0f
#define CAR_BOOST_ACCEL 900.0f

// boost is a tank from 0 to 1
// hold to drain it, let go to refill
#define BOOST_DRAIN 0.35f
#define BOOST_REGEN 0.18f

// the meter art has six frames, 0 20 40 60 80 100 percent
#define METER_FRAME_COUNT 6

// how close a point must be to a surface to count as touching
#define CAR_TOUCH_TOL 1.0f

// spring damper that settles the car upright
#define CAR_ALIGN_ACCEL 40.0f
#define CAR_ALIGN_DAMP 8.0f
#define CAR_SNAP_ANGLE 1.05f // about 60 degrees

#define CAR_FRAME_COUNT 16
#define BALL_FRAME_COUNT 8

// turn a continuous angle into a discrete sprite frame
// art frames go counter clockwise so callers pass -rot
static inline int sprite_frame(float angle, int count) {
	const float tau = 6.283185307179586f;

	int i = (int)std::lround((angle / tau) * (float)count);
	i %= count;
	if (i < 0) i += count;

	return i;
}

// move v toward target by at most step
static inline float approach(float v, float target, float step) {
	if (v < target) {
		v += step;
		return v > target ? target : v;
	}

	v -= step;
	return v < target ? target : v;
}

// move the speed along dir toward target
static inline void approach_along(Vec2 &v, Vec2 dir, float target, float step) {
	float along = v.dot(dir);
	float next = approach(along, target, step);
	v += dir * (next - along);
}

// raise the speed along dir toward target
static inline void raise_along(Vec2 &v, Vec2 dir, float target, float step) {
	float along = v.dot(dir);
	if (along >= target) return;

	float dv = target - along;
	if (dv > step) dv = step;
	v += dir * dv;
}

// set the speed along dir to target if it is below
static inline void set_along(Vec2 &v, Vec2 dir, float target) {
	float along = v.dot(dir);
	if (along < target) v += dir * (target - along);
}

// draw a sprite centered on a world point
static inline void draw_centered(SpriteFrame &f, Vec2 pos) {
	f.image.Draw((int)std::lround(pos.x - f.w * 0.5f),
	             (int)std::lround(pos.y - f.h * 0.5f));
}

// boost art includes the car plus the flame
// these offsets put the embedded car back onto the car sprite
static const int CAR_BOOST_DX[CAR_FRAME_COUNT] = {
	12, 8, 6, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 7, 13
};

static const int CAR_BOOST_DY[CAR_FRAME_COUNT] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 8, 12, 12, 8, 6, 4
};

// which side a car plays for
enum Team {
	TEAM_BLUE,
	TEAM_ORANGE
};

// controls for one player for a single step
// the screen fills this in so the car never reads the keyboard itself
struct CarInput {
	bool left;
	bool right;
	bool jump;
	bool boost;

	CarInput(): left(false), right(false), jump(false), boost(false) {}
};

class Car: public Rect {
public:
	Team team;
	CarInput input;

	float boost_fuel;
	bool boosting;
	int jumps_left;

	// any wheel contact including the ball and other cars
	bool grounded;

	// wheel contact with the arena or a rect
	bool drive_grounded;

	// any perimeter contact with the arena or static rects
	bool surface_touching;

	bool jump_down;
	float jump_grace;
	int facing;             // +1 right -1 left

	// averaged normals for each contact type
	Vec2 contact_normal;    // wheel normal from any body
	Vec2 drive_normal;      // wheel normal from the arena and rects
	Vec2 surface_normal;    // perimeter normal from the arena and static rects

	// sprite sets loaded once at construction
	// flip sets are used when facing left so the roof stays up
	std::vector<SpriteFrame> frames;
	std::vector<SpriteFrame> boost_frames;
	std::vector<SpriteFrame> flip_frames;
	std::vector<SpriteFrame> boost_flip_frames;

	// the boost meter art, one frame per fifth of a tank
	std::vector<SpriteFrame> meter_frames;

	// build the rigid body and load the normal and mirrored sprite sets
	// spawn is the center of the car, rect wants the top left corner
	Car(State *s, Team team, Vec2 spawn, int facing):
		Rect(s, CAR_MASS, spawn.x - CAR_WIDTH * 0.5f, spawn.y - CAR_HEIGHT * 0.5f,
		     CAR_WIDTH, CAR_HEIGHT),
		team(team), boost_fuel(1.0f), boosting(false), jumps_left(2), grounded(false), drive_grounded(false),
		surface_touching(false), jump_down(false), jump_grace(0), facing(facing),
		contact_normal(0, -1), drive_normal(0, -1), surface_normal(0, -1)
	{
		if (team == TEAM_BLUE) {
			frames = init_assets("./assets/bluecar_", CAR_FRAME_COUNT);
			boost_frames = init_assets("./assets/blueboost_", CAR_FRAME_COUNT);
			flip_frames = init_assets("./assets/bluecar_f_", CAR_FRAME_COUNT);
			boost_flip_frames = init_assets("./assets/blueboost_f_", CAR_FRAME_COUNT);
			meter_frames = init_assets("./assets/bluemeter_", METER_FRAME_COUNT);
		} else {
			// orange only ships the left facing set, the right facing one is flopped
			frames = init_assets("./assets/orangecar_r_", CAR_FRAME_COUNT);
			boost_frames = init_assets("./assets/orangeboost_r_", CAR_FRAME_COUNT);
			flip_frames = init_assets("./assets/orangecar_", CAR_FRAME_COUNT);
			boost_flip_frames = init_assets("./assets/orangeboost_", CAR_FRAME_COUNT);
			meter_frames = init_assets("./assets/orangemeter_", METER_FRAME_COUNT);
		}
	}

	// put the car back at a spawn point
	void reset(Vec2 pos, int face) {
		state.s = pos;
		state.v = Vec2(0, 0);
		state.rot = 0;
		state.omega = 0;

		boost_fuel = 1.0f;
		boosting = false;
		jumps_left = 2;
		grounded = false;
		drive_grounded = false;
		surface_touching = false;
		jump_down = false;
		jump_grace = 0;
		facing = face;

		contact_normal = Vec2(0, -1);
		drive_normal = Vec2(0, -1);
		surface_normal = Vec2(0, -1);
	}

	// closest feature normal from a body to a point
	// a proximity probe not a full collision test
	static bool point_normal(Body &body, Vec2 p, float tol, Vec2 &normal) {
		if (body.shape == SHAPE_RECT) {
			Rect &r = static_cast<Rect &>(body);
			Vec2 ax = rotate_dir(Vec2(1, 0), r.state.rot);
			Vec2 ay = rotate_dir(Vec2(0, 1), r.state.rot);
			Vec2 d = p - r.state.s;

			// move the point into the rect frame with two dot products
			float lx = d.dot(ax);
			float ly = d.dot(ay);

			if (std::fabs(lx) > r.hw + tol || std::fabs(ly) > r.hh + tol) {
				return false;
			}

			// distance to each pair of faces
			float dx = r.hw - std::fabs(lx);
			float dy = r.hh - std::fabs(ly);

			// smaller one wins and its sign points out
			if (dx < dy) {
				float sign = lx >= 0 ? 1.0f : -1.0f;
				normal = ax * sign;
			} else {
				float sign = ly >= 0 ? 1.0f : -1.0f;
				normal = ay * sign;
			}

			return true;
		}

		if (body.shape == SHAPE_CIRCLE) {
			Circle &c = static_cast<Circle &>(body);
			Vec2 d = p - c.state.s;
			float rr = c.r + tol;

			if (d.len2() > rr * rr) {
				return false;
			}

			// normal is the offset from the center
			if (d.len2() > 1e-6f) {
				normal = d.normalized();
			} else {
				normal = Vec2(0, -1);
			}

			return true;
		}

		return false;
	}

	// derive the contact flags and averaged normals for this step
	// wheels drive the car while the body perimeter keeps it upright
	void update_contacts(Arena &arena, const std::vector<Body *> &bodies) {
		Vec2 ax = rotate_dir(Vec2(1, 0), state.rot);
		Vec2 ay = rotate_dir(Vec2(0, 1), state.rot);

		// wheels run along the bottom edge not just at 0.8 hw
		// on a rounded edge the car rests on a corner so the old two points missed it
		const int wheel_count = 5;
		float wheel_lx[wheel_count] = { -hw, -hw * 0.8f, 0.0f, hw * 0.8f, hw };

		// car up is -ay so the wheels sit on the ay side
		Vec2 ay_hh = ay * hh;

		// grba count and total for averaging, due to working on delta t its better to take an average
		int contact_hits = 0;
		int drive_hits = 0;
		Vec2 contact_sum(0, 0);
		Vec2 drive_sum(0, 0);

		for (int i = 0; i < wheel_count; i++) {
			Vec2 p = state.s + ax * wheel_lx[i];
			p += ay_hh;

			// SDF close to zero means the wheel is near the wall
			float sd = arena.sd(p);
			if (sd > -CAR_TOUCH_TOL) {
				Vec2 n = arena.inward_normal(p);
				contact_sum += n;
				contact_hits++;

				if (!arena.is_goal_wall(p, n)) {
					drive_sum += n;
					drive_hits++;
				}
			}

			for (Body *body : bodies) {
				if (body == this) continue;

				Vec2 n(0, 0);

				if (point_normal(*body, p, CAR_TOUCH_TOL, n)) {
					contact_sum += n;
					contact_hits++;

					// only rects count as a drive surface
					// a circle like the ball gives contact but not drive
					if (body->shape == SHAPE_RECT) {
						drive_sum += n;
						drive_hits++;
					}

					break;
				}
			}
		}

		// any wheel hit means grounded
		grounded = (contact_hits > 0);

		// a rect or arena wheel hit means drive
		drive_grounded = (drive_hits > 0);

		if (contact_hits > 0) {
			Vec2 n = contact_sum.normalized();
			if (n.len2() == 0) n = Vec2(0, -1);
			contact_normal = n;
		}

		if (drive_hits > 0) {
			Vec2 n = drive_sum.normalized();
			if (n.len2() == 0) n = Vec2(0, -1);
			drive_normal = n;
		}

		// all perimeter contacts against arena and static rects
		// these are only used to settle the car upright not to drive
		int surface_hits = 0;
		Vec2 surface_sum(0, 0);

		auto test_surface = [&](Vec2 p) {
			float sd = arena.sd(p);
			if (sd > -CAR_TOUCH_TOL) {
				Vec2 n = arena.inward_normal(p);

				// dont clamp to the wall, it was annoying
				if (arena.is_goal_wall(p, n)) return;

				surface_sum += n;
				surface_hits++;
				return;
			}

			for (Body *body : bodies) {
				if (body == this) continue;

				// only static rects count as a settling surface
				if (body->shape != SHAPE_RECT) continue;
				if (body->state.m > 0) continue;

				Vec2 n(0, 0);

				if (point_normal(*body, p, CAR_TOUCH_TOL, n)) {
					surface_sum += n;
					surface_hits++;
					return;
				}
			}
		};

		// sample the four corners and the four edge midpoints
		Vec2 ax_hw = ax * hw;
		Vec2 c = state.s;

		test_surface(c + ax_hw + ay_hh);
		test_surface(c - ax_hw + ay_hh);
		test_surface(c + ax_hw - ay_hh);
		test_surface(c - ax_hw - ay_hh);
		test_surface(c + ay_hh);
		test_surface(c - ay_hh);
		test_surface(c + ax_hw);
		test_surface(c - ax_hw);

		surface_touching = (surface_hits > 0);

		if (surface_hits > 0) {
			Vec2 n = surface_sum.normalized();
			if (n.len2() == 0) n = Vec2(0, -1);
			surface_normal = n;
		}
	}

	// one controller step
	// drive and align first so boost and jump use fresh axes
	void update() {
		// dt in seconds
		float dt = state.state->dt / 1000.0f;

		// grace stops a jump from instantly refilling after takeoff
		if (jump_grace > 0) {
			jump_grace -= dt;
		}

		// a wheel touching a surface refills both jumps
		if (grounded && jump_grace <= 0) {
			jumps_left = 2;
		}

		// the screen fills this in before the step
		float axis = 0.0f;
		if (input.left) axis -= 1.0f;
		if (input.right) axis += 1.0f;

		// only turn around while driving on a surface
		if (axis != 0 && drive_grounded) {
			facing = axis > 0 ? 1 : -1;
		}

		Vec2 ax = rotate_dir(Vec2(1, 0), state.rot);
		Vec2 ay = rotate_dir(Vec2(0, 1), state.rot);
		Vec2 up(-ay.x, -ay.y);

		// drive along the surface tangent
		// this for stuff like walls. its hard to tell which way left and right should be otherwise
		if (drive_grounded) {
			Vec2 tangent = drive_normal.perp();

			// only the tangential speed is clawed toward the target
			approach_along(state.v, tangent, axis * CAR_MOVE_SPEED, CAR_MOVE_ACCEL * dt);
		}

		// settle toward the surface normal
		bool snapped = false;

		if (drive_grounded || surface_touching) {
			Vec2 n = drive_grounded ? drive_normal : surface_normal;

			// err is the signed angle from car up to the normal
			float cross = up.cross(n);
			float dot = up.dot(n);
			float err = std::atan2(cross, dot);

			// large tilt snaps because torquing a sideways or upside down car feels terrible
			if (std::fabs(err) > CAR_SNAP_ANGLE) {
				state.rot = std::atan2(n.x, -n.y);
				state.omega = 0.0f;
				snapped = true;
			} else {
				// small tilt uses a spring damper
				// stiffness align accel damping align damp
				float alpha = CAR_ALIGN_ACCEL * err - CAR_ALIGN_DAMP * state.omega;
				state.omega += alpha * dt;
			}
		} else if (!grounded) {
			// air roll toward the input spin
			state.omega = approach(state.omega, axis * CAR_ROLL_SPEED, CAR_ROLL_ACCEL * dt);
		}

		// the snap rewrote rot so rebuild the axes
		if (snapped) {
			ax = rotate_dir(Vec2(1, 0), state.rot);
			ay = rotate_dir(Vec2(0, 1), state.rot);
			up = Vec2(-ay.x, -ay.y);
		}

		// boost along the car nose
		Vec2 nose = ax * facing;

		bool wants_boost = input.boost && boost_fuel > 0.0f;

		if (wants_boost) {
			// stop at the boost speed
			raise_along(state.v, nose, CAR_BOOST_SPEED, CAR_BOOST_ACCEL * dt);

			// holding it at max speed still costs fuel
			boost_fuel -= BOOST_DRAIN * dt;
			if (boost_fuel < 0.0f) boost_fuel = 0.0f;
			boosting = true;
		} else {
			boosting = false;

			// passive refill, but only once the key is let go
			// otherwise holding an empty tank pulses on and off
			if (!input.boost) {
				boost_fuel += BOOST_REGEN * dt;
				if (boost_fuel > 1.0f) boost_fuel = 1.0f;
			}
		}

		// jump only on the frame the key goes down
		bool jump_pressed = input.jump && !jump_down;
		jump_down = input.jump;

		if (jump_pressed && jumps_left > 0) {
			// jump off whatever surface is reachable
			Vec2 jump_dir = drive_grounded
				? drive_normal
				: (grounded ? contact_normal : (surface_touching ? surface_normal : up));

			// set the speed along the jump direction rather than adding blindly
			set_along(state.v, jump_dir, CAR_JUMP_SPEED);

			jumps_left--;
			grounded = false;
			drive_grounded = false;
			surface_touching = false;
			jump_grace = 0.15f;
		}

		// gravity plus semi implicit euler lives in body update
		Body::update();
	}

	// draw the car at its physics angle
	// mirrored art handles facing left and boost art replaces the car
	void render() {
		if (frames.empty()) {
			return;
		}

		bool back = (facing < 0 && !flip_frames.empty());

		// normal art goes counter clockwise so the angle is -rot
		// flipped art is the same car mirrored so the angle is +rot
		int idx = back
			? sprite_frame(state.rot, CAR_FRAME_COUNT)
			: sprite_frame(-state.rot, CAR_FRAME_COUNT);

		std::vector<SpriteFrame> &set = back ? flip_frames : frames;
		SpriteFrame &car = set[idx];

		bool show_flame = boosting;
		std::vector<SpriteFrame> &boost_set = back ? boost_flip_frames : boost_frames;

		if (show_flame && !boost_set.empty()) {
			// boost art includes the car plus the flame
			SpriteFrame &flame = boost_set[idx];

			int dx = CAR_BOOST_DX[idx];
			int dy = CAR_BOOST_DY[idx];

			// a mirror swaps which side the flame sits on
			if (back) {
				dx = flame.w - car.w - dx;
			}

			float x = state.s.x - car.w * 0.5f - dx;
			float y = state.s.y - car.h * 0.5f - dy;
			flame.image.Draw((int)std::lround(x), (int)std::lround(y));
		} else {
			draw_centered(car, state.s);
		}
	}

	// draw the boost meter on the hud
	// the art goes 0 20 40 60 80 100 percent
	void render_meter(int x, int y) {
		if (meter_frames.empty()) {
			return;
		}

		int idx = (int)std::lround(boost_fuel * (METER_FRAME_COUNT - 1));
		if (idx < 0) idx = 0;
		if (idx > METER_FRAME_COUNT - 1) idx = METER_FRAME_COUNT - 1;

		meter_frames[idx].image.Draw(x, y);
	}
};

// the ball is just a circle with a spinning texture
class Ball: public Circle {
public:
	std::vector<SpriteFrame> frames;

	// keep the hitbox the same size as the art
	Ball(State *s, Vec2 spawn): Circle(s, BALL_MASS, spawn.x, spawn.y, 14.5f) {
		frames = init_assets("./assets/Ball_", BALL_FRAME_COUNT);
	}

	// put the ball back at a spawn point
	void reset(Vec2 pos) {
		state.s = pos;
		state.v = Vec2(0, 0);
		state.rot = 0;
		state.omega = 0;
	}

	// draw the ball texture at its current spin
	void render() {
		if (frames.empty()) {
			return;
		}

		// ball texture also goes counter clockwise with the frame index
		int idx = sprite_frame(-state.rot, BALL_FRAME_COUNT);
		SpriteFrame &img = frames[idx];

		draw_centered(img, state.s);
	}
};

#endif
