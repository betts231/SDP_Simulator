#ifndef ARENA
#define ARENA

#include "physics.hpp"
#include "collision.hpp"

#include <cmath>

// one contact against the static arena boundary
// normal points from the wall into the playfield
struct ArenaContact {
	bool hit;
	Vec2 normal;
	float penetration;
	Vec2 contact;

	ArenaContact(): hit(false), normal(0, -1), penetration(0), contact(0, 0) {}
};

// a rounded rectangle boundary built from a 2d SDF
class Arena {
public:
	Vec2 center;
	Vec2 half;
	float radius;

	Arena(float cx, float cy, float hx, float hy, float r):
		center(cx, cy), half(hx, hy), radius(r) {}

	// signed distance negative inside zero on the wall positive outside
	float sd(Vec2 p) {
		// abs folds the rect into one quadrant
		// q is the offset from the inner rect after the radius shrinks it
		float qx = std::fabs(p.x - center.x) - (half.x - radius);
		float qy = std::fabs(p.y - center.y) - (half.y - radius);

		// outside is the distance to the corner arc
		float ox = qx > 0 ? qx : 0;
		float oy = qy > 0 ? qy : 0;
		float outside = std::sqrt(ox * ox + oy * oy);

		// inside is the larger negative q and stays negative
		float qmax = qx > qy ? qx : qy;
		float inside = qmax < 0 ? qmax : 0;

		// subtracting radius puts the wall on the arc
		return outside + inside - radius;
	}

	Vec2 gradient(Vec2 p) {
		// central finite difference with a small step e
		const float e = 0.05f;

		Vec2 px(p.x + e, p.y);
		Vec2 mx(p.x - e, p.y);
		Vec2 py(p.x, p.y + e);
		Vec2 my(p.x, p.y - e);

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

		Vec2 n(-grad.x, -grad.y);
		return n;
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

				float d = sd(p);
				if (d > deepest) deepest = d;
			}
		}

		if (deepest <= 0.0f) {
			return false;
		}

		// average every sample near the deepest into one normal and one point
		Vec2 normal_sum(0, 0);
		Vec2 point_sum(0, 0);
		int count = 0;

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

		if (count == 0) {
			return false;
		}

		Vec2 n = normal_sum.normalized();
		if (n.len2() == 0) n = Vec2(0, -1);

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
};

#endif
