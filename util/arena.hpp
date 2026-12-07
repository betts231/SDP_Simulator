#ifndef ARENA
#define ARENA

#include "collision.hpp"

#include <cmath>
#include <vector>

// which goal the ball is in
enum GoalSide {
	GOAL_NONE,
	GOAL_LEFT,
	GOAL_RIGHT
};

// one contact against the static arena boundary
// normal points from the wall into the playfield
struct ArenaContact {
	bool hit;
	Vec2 normal;
	float penetration;
	Vec2 contact;

	ArenaContact(): hit(false), normal(0, -1), penetration(0), contact(0, 0) {}
};

// the box sdf derivation, kept for reference
// the polygon below is the same two ideas
// distance to the closest boundary, then a sign test for inside
//
// derivation of the sdf
// first consider 1d, a line -b to b and a point x
// define inside to be < 0 and outisde to be > 0. its boundary is at exactly 0
// distance to the boundary is simply |x| - b
// its a similar case for a square or rect in 2d
// but we have to be careful about the corners (by pythagorean thm)
// define: qx = |x| - bx, qy = |y| - by
// if qx < 0, were inside on the x axis.
// same reasoning for > 0, same reasoning for qy
// however we still care about the *distance* (thats what the d stands for!)
// four cases:
// qx > 0, qy > 0. d = sqrt(qx^2 + qy^2)
// qx > 0, qy < 0. d = qx
// qx < 0, qy > 0, d = qy
// notice that whenever an axis is negative, we do not care about its distance at all!
// these collapse into d = sqrt(max(qx, 0)^2 + max(qy, 0)^2)
// now what if qx < 0 and qy < 0?
// well the distance to the nearest face is simply either -qx or -qy
// d = min(-qx, -qy)
//   = -max(qx, qy)
// qx and qy are both < 0, d > 0
// but we want the signed distance to be negative! the s in sdf!
// take another negative!
//   = max(qx, qy)
// in practice we define both sides, since thats the convention for SDF
// but we only care about one value as an output, outside + inside gives us that
//
// rounded boxes come from a simple idea. shrink the box by r in each axis,
// and then put a circle at each point on that smaller box
// half.x - radius does that shrinking
// put the shape into its own frame. SDF thinks its at the origin
// the polygon version below keeps the corner circles as sampled arcs

// signed distance to a closed polygon
// negative inside zero on an edge positive outside
static inline float sd_polygon(Vec2 p, const std::vector<Vec2> &v) {
	int n = (int)v.size();

	// the closest edge gives the real distance, corners included
	// start from the first vertex and work around the loop
	Vec2 first = p - v[0];
	float best = first.len2();

	// the sign comes from a ray cast
	// shoot straight up and count how many edges it crosses
	// odd crossings means inside, and this still works for the goal notches
	float sign = 1.0f;

	// j trails i so the last edge wraps back to the first vertex
	// the goal edges sit in this same loop with the walls
	// the distance is piecewise, min over every edge
	// each edge owns the region where it is closest
	int j = n - 1;
	for (int i = 0; i < n; i++) {
		Vec2 a = v[i];
		Vec2 b = v[j];

		// edge vector and the offset from the edge start to p
		Vec2 e = b - a;
		Vec2 w = p - a;

		// project p onto the edge then clamp to the segment
		// t is the fraction along the edge of the closest point
		float ee = e.len2();
		float t = ee > 0 ? w.dot(e) / ee : 0;
		if (t < 0) t = 0;
		if (t > 1) t = 1;

		// closest point on this edge and its squared distance
		Vec2 closest = a + e * t;
		Vec2 diff = p - closest;
		if (diff.len2() < best) best = diff.len2();

		// does the edge cross the upward ray from p
		// c1 c2 keep the edge above p and c3 gives which side p is on
		bool c1 = p.y >= a.y;
		bool c2 = p.y < b.y;
		bool c3 = e.x * w.y > e.y * w.x;
		if ((c1 && c2 && c3) || (!c1 && !c2 && !c3)) {
			sign = -sign;
		}

		j = i;
	}

	return sign * std::sqrt(best);
}

// a rounded rectangle arena with a goal pocket cut into each side
class Arena {
public:
	// the playfield box
	Vec2 center;
	Vec2 half;
	float radius;

	// side goals
	// goal_y is the mouth centre and goal_half is half the mouth height
	// goal_deep is how far the net reaches past the wall
	float goal_y;
	float goal_half;
	float goal_deep;

	// the closed boundary as a loop of points
	// the goals are notches in the loop so the ball sees them as empty space
	std::vector<Vec2> outline;

	Arena(float cx, float cy, float hx, float hy, float r,
	      float gy, float gh, float gd):
		center(cx, cy), half(hx, hy), radius(r),
		goal_y(gy), goal_half(gh), goal_deep(gd) {
		build_outline();
	}

	// signed distance negative inside zero on the wall positive outside
	float sd(Vec2 p) {
		return sd_polygon(p, outline);
	}

	// a ball center past the goal post by tol is a goal
	// the walls stop the center everywhere else, so no y check is needed
	GoalSide goal_side(const Circle &c) {
		float left = center.x - half.x;
		float right = center.x + half.x;
		const float tol = 4.0f;

		if (c.state.s.x < left - tol) return GOAL_LEFT;
		if (c.state.s.x > right + tol) return GOAL_RIGHT;

		return GOAL_NONE;
	}

	// returns true if p is a contact sample on a vertical goal side wall
	// just an arbitrary decision, but i thought landing on wall in goal was annoying asf
	bool is_goal_wall(Vec2 p, Vec2 n) {
		// left and right are the x positions of the playfield side walls
		float left = center.x - half.x;
		float right = center.x + half.x;

		// goal top and goal bottom values
		float gy0 = goal_y - goal_half;
		float gy1 = goal_y + goal_half;

		// a wall normal is more horizontal than vertical
		// |n.x| > |n.y| means the normal is within 45 degrees of the x axis
		// a roof or floor normal is vertical, so |n.y| >= |n.x| and is ignored
		if (std::fabs(n.x) <= std::fabs(n.y)) {
			return false;
		}

		// p is a point on the car, not the wall itself
		// so it can sit up to a few pixels outside the boundary
		// tol expands every interval by that much
		// this is really just like a buffer or like a margin of error
		const float tol = 4.0f;

		// the pocket y span is [gy0, gy1]
		if (p.y >= gy0 - tol && p.y <= gy1 + tol) {
			// left goal back wall
			// the left pocket x span is [left - goal_deep, left]
			// any wall-like contact in that expanded box is a goal wall
			if (p.x <= left + tol && p.x >= left - goal_deep - tol) {
				return true;
			}

			// right goal back wall
			if (p.x >= right - tol && p.x <= right + goal_deep + tol) {
				return true;
			}
		}

		return false;
	}

	// build the closed boundary once
	// corners are sampled arcs so the grass curve is followed
	void build_outline() {
		outline.clear();

		float left = center.x - half.x;
		float right = center.x + half.x;
		float top = center.y - half.y;
		float bottom = center.y + half.y;

		float gy0 = goal_y - goal_half;
		float gy1 = goal_y + goal_half;

		// skip points that land on the previous one
		auto add = [&](Vec2 p) {
			if (!outline.empty()) {
				Vec2 last = outline.back();
				Vec2 diff = p - last;
				if (diff.len2() < 1e-6f) return;
			}
			outline.push_back(p);
		};

		// a corner is a circle so sample it into short segments
		auto add_arc = [&](Vec2 c, float a0, float a1) {
			const int segments = 8;

			for (int i = 0; i <= segments; i++) {
				float t = a0 + (a1 - a0) * (float)i / (float)segments;
				Vec2 p(c.x + radius * std::cos(t), c.y + radius * std::sin(t));
				add(p);
			}
		};

		const float pi = 3.141592653589f;

		// walk the boundary from the left goal mouth
		// the goal is built as points in the loop
		// mouth top -> net back top -> net back bottom -> mouth bottom
		// the wall between the two mouth points is left out, that is the opening
		add(Vec2(left, gy0));
		add(Vec2(left - goal_deep, gy0));
		add(Vec2(left - goal_deep, gy1));
		add(Vec2(left, gy1));

		// bottom left arc then the grass line
		add_arc(Vec2(left + radius, bottom - radius), pi, pi / 2.0f);

		// bottom right arc
		add_arc(Vec2(right - radius, bottom - radius), pi / 2.0f, 0.0f);

		// right goal pocket
		add(Vec2(right + goal_deep, gy1));
		add(Vec2(right + goal_deep, gy0));
		add(Vec2(right, gy0));

		// right wall then the top right arc
		add(Vec2(right, top + radius));
		add_arc(Vec2(right - radius, top + radius), 0.0f, -pi / 2.0f);

		// top wall
		add(Vec2(left + radius, top));

		// top left arc then back down the left wall
		add_arc(Vec2(left + radius, top + radius), -pi / 2.0f, -pi);
	}

	// its helpful to know how fast were approaching something, dsdf/dx
	Vec2 gradient(Vec2 p) {
		// central finite difference with a small step e
		const float e = 0.05f;

		// estimate it by just taking a delta x and delta y
		// the gradient is defined as a vector of partials!
		// hold one axis constant and vary the other
		Vec2 px(p.x + e, p.y);
		Vec2 mx(p.x - e, p.y);
		Vec2 py(p.x, p.y + e);
		Vec2 my(p.x, p.y - e);

		// deltas
		float dx = sd(px) - sd(mx);
		float dy = sd(py) - sd(my);

		// gradient of an SDF points toward increasing distance
		Vec2 grad(dx, dy);
		return grad.normalized();
	}

	// SDF grows outward so -grad points into the playfield
	Vec2 inward_normal(Vec2 p) {
		Vec2 grad = gradient(p);

		// fallback to down if the gradient vanishes
		if (grad.len2() == 0) {
			Vec2 fallback(0, -1);
			return fallback;
		}

		return -grad;
	}

	// exact circle vs rounded boundary
	bool ball_contact(Circle &c, ArenaContact &out) {
		float d = sd(c.state.s);

		// a circle touches when its center is closer than r to the wall
		// sd is negative inside so this is sd > -r
		if (d <= -c.r) {
			return false;
		}

		Vec2 n = inward_normal(c.state.s);

		out.hit = true;
		out.normal = n;

		// penetration is r plus the signed sd
		out.penetration = c.r + d;

		// contact sits on the circle toward the wall
		Vec2 off = n * (-c.r);
		out.contact = c.state.s + off;

		return true;
	}

	// rectangle perimeter vs rounded boundary
	bool rect_contact(Rect &r, ArenaContact &out) {
		Vec2 ax = rotate_dir(Vec2(1, 0), r.state.rot);
		Vec2 ay = rotate_dir(Vec2(0, 1), r.state.rot);

		const int samples = 9;

		// deepest sample gives the penetration
		float deepest = -1e30f;

		// walk points along the four edges in local space
		// then rotate each one back into world space
		// finds the deepest out of them. this is roughly our contact point!
		for (int edge = 0; edge < 4; edge++) {
			for (int i = 0; i < samples; i++) {
				float t = (float)i / (samples - 1);
				
				// local axis
				float lx = -r.hw + 2.0f * r.hw * t;
				float ly = -r.hh + 2.0f * r.hh * t;

				// ax is in world space
				// |ax| = 1, lx * ax some distance lx along that ax, sampling!
				Vec2 ax_lx = ax * lx;
				Vec2 ay_ly = ay * ly;
				Vec2 ax_hw = ax * r.hw;
				Vec2 ay_hh = ay * r.hh;

				// samples depending on the right edge
				Vec2 p(0, 0);
				if (edge == 0) { // bottom
					p = r.state.s + ax_lx;
					p += ay_hh;
				} else if (edge == 1) { // top
					p = r.state.s + ax_lx;
					p -= ay_hh;
				} else if (edge == 2) { // left
					p = r.state.s - ax_hw;
					p += ay_ly;
				} else { // right
					p = r.state.s + ax_hw;
					p += ay_ly;
				}

				// plugs into sdf, saves deepest
				float d = sd(p);
				if (d > deepest) deepest = d;
			}
		}

		// no point touched!
		if (deepest <= 0.0f) {
			return false;
		}

		// average every sample near the deepest into one normal and one point
		Vec2 normal_sum(0, 0);
		Vec2 point_sum(0, 0);
		int count = 0;

		// rewalk, but now knowing deepest record the ones close there
		for (int edge = 0; edge < 4; edge++) {
			for (int i = 0; i < samples; i++) {
				float t = (float)i / (samples - 1);
				float lx = -r.hw + 2.0f * r.hw * t;
				float ly = -r.hh + 2.0f * r.hh * t;

				Vec2 ax_lx = ax * lx;
				Vec2 ay_ly = ay * ly;
				Vec2 ax_hw = ax * r.hw;
				Vec2 ay_hh = ay * r.hh;

				Vec2 p(0, 0);

				if (edge == 0) {
					p = r.state.s + ax_lx;
					p += ay_hh;
				} else if (edge == 1) {
					p = r.state.s + ax_lx;
					p -= ay_hh;
				} else if (edge == 2) {
					p = r.state.s - ax_hw;
					p += ay_ly;
				} else {
					p = r.state.s + ax_hw;
					p += ay_ly;
				}

				float d = sd(p);

				// keep samples within half a pixel of the deepest one
				if (d > deepest - 0.5f) {
					Vec2 n = inward_normal(p);
					normal_sum += n;
					point_sum += p;
					count++;
				}
			}
		}

		// again, no collision
		if (count == 0) {
			return false;
		}

		// sum the normals
		Vec2 n = normal_sum.normalized();
		if (n.len2() == 0) n = Vec2(0, -1);

		// average the contact points for a single one
		Vec2 p = point_sum / (float)count;

		out.hit = true;
		out.normal = n;
		out.penetration = deepest;
		out.contact = p;

		return true;
	}

	// resolve one body against the static boundary
	void resolve(Body &b, const ArenaContact &c, float restitution, bool friction_torque) {
		if (!c.hit) {
			return;
		}

		Vec2 n = c.normal;
		Vec2 contact = c.contact;

		// lever arm the r in r x f
		Vec2 ra = contact - b.state.s;

		// contact point velocity including spin
		Vec2 v = point_velocity(b, contact);

		float vn = v.dot(n);
		float inv_m = inv_mass(b);
		float inv_I = b.state.inv_I;

		// effective inverse mass along n is 1/m + (r x n)^2 / I
		float ra_cross_n = ra.cross(n);
		float inv_sum = inv_m + inv_I * ra_cross_n * ra_cross_n;

		// vn negative means approaching
		if (vn <= 0 && inv_sum > 0) {
			// low speed impacts get e = 0 so they settle
			float e = (-vn < REST_THRESHOLD) ? 0.0f : restitution;

			// j = -(1 + e) vn / effective mass
			float j = -(1.0f + e) * vn / inv_sum;
			Vec2 impulse = n * j;

			Vec2 dv = impulse * inv_m;
			b.state.v += dv;
			b.state.omega += inv_I * ra.cross(impulse);

			// friction recompute contact velocity because the normal impulse added spin
			Vec2 v2 = point_velocity(b, contact);
			float vn2 = v2.dot(n);
			Vec2 tangent = v2 - n * vn2;
			float tlen = tangent.len();

			if (tlen > 1e-6f) {
				Vec2 t = tangent / tlen;
				float rct = ra.cross(t);
				float inv_sum_t = inv_m + inv_I * rct * rct;

				if (inv_sum_t > 0) {
					float jt = -v2.dot(t) / inv_sum_t;

					// coulomb limit friction <= mu times the normal impulse
					float max_friction = FRICTION * j;

					if (jt < -max_friction) jt = -max_friction;
					if (jt > max_friction) jt = max_friction;

					Vec2 fimp = t * jt;
					Vec2 df = fimp * inv_m;
					b.state.v += df;

					if (friction_torque) {
						b.state.omega += inv_I * ra.cross(fimp);
					}
				}
			}
		}

		// overlap left over from gravity gets removed positionally
		float depth = c.penetration - POSITION_SLOP;

		if (depth > 0) {
			// slop is allowed overlap percent is how much of the rest to remove
			Vec2 corr = n * (depth * POSITION_PERCENT);
			b.state.s += corr;
		}
	}

	bool resolve_ball(Circle &c) {
		ArenaContact ac;

		if (!ball_contact(c, ac)) {
			return false;
		}

		// ball keeps its bounce and friction spins it
		resolve(c, ac, RESTITUTION, true);
		return true;
	}

	bool resolve_rect(Rect &r) {
		ArenaContact ac;

		if (!rect_contact(r, ac)) {
			return false;
		}

		// car is a rect so no restitution and no friction torque
		resolve(r, ac, 0.0f, false);
		return true;
	}

	// debug outline of the playfield and goal pockets
	void show_hitbox() {
		LCD.SetFontColor(RED);

		// the outline is already a closed loop so just join the dots
		for (int i = 0; i < (int)outline.size(); i++) {
			Vec2 a = outline[i];
			Vec2 b = outline[(i + 1) % outline.size()];

			LCD.DrawLine((int)std::lround(a.x), (int)std::lround(a.y),
			             (int)std::lround(b.x), (int)std::lround(b.y));
		}
	}
};

#endif
