#ifndef COLLISION
#define COLLISION

/* usage:
 * std::vector<Body *> bodies = { &car, &ball };
 * resolve_collisions(bodies);
 *
 * // or one pair by hand
 * Manifold m;
 * if (collide(car, ball, m)) resolve(car, ball, m);
 */

#include "physics.hpp"

#include <vector>

// bounciness (1 = perfect bounce, 0 = dead)
#define RESTITUTION 0.4f

// below this speed, dont bounce so things can settle
#define REST_THRESHOLD 10.0f

// coeff of friction; higher = grippier, lower = slippier
#define FRICTION 0.5f

// how much overlap to ignore, and how much of the rest to fix each frame
#define POSITION_SLOP 0.1f
#define POSITION_PERCENT 0.8f

struct Manifold {
	bool hit;

	// points from a to b
	Vec2 normal;

	// how deep they overlap
	float penetration;

	// where they touch
	Vec2 contact;

	Manifold(): hit(false), normal(0, 0), penetration(0), contact(0, 0) {}
};

// keeps v between lo and hi
static inline float clampf(float v, float lo, float hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

// 1/m, or 0 if it cant move
static inline float inv_mass(const Body &b) {
	return b.state.m > 0 ? 1.0f / b.state.m : 0.0f;
}

// rect's local x axis in world space
static inline Vec2 rect_axis_x(Rect &r) {
	return rotate_dir(Vec2(1, 0), r.state.rot);
}

// rect's local y axis in world space
static inline Vec2 rect_axis_y(Rect &r) {
	return rotate_dir(Vec2(0, 1), r.state.rot);
}

// SAT only gives you collision and penetration, we need *where* it collided
static inline Vec2 support(Rect &r, Vec2 dir) {
	Vec2 p = r.state.s;

	// rect's axes in world space
	Vec2 ax = rect_axis_x(r);
	Vec2 ay = rect_axis_y(r);

	// how much dir points along each axis
	float dx = ax.dot(dir);
	float dy = ay.dot(dir);

	// skip axes dir is basically parallel to
	if (std::fabs(dx) > 1e-6f) {
		Vec2 off = ax * (dx > 0 ? r.hw : -r.hw);
		p += off;
	}

	if (std::fabs(dy) > 1e-6f) {
		Vec2 off = ay * (dy > 0 ? r.hh : -r.hh);
		p += off;
	}

	return p;
}

// half-width of the rect's shadow on axis
// projects some r onto some axis, used for SAT
static inline float project_radius(Rect &r, Vec2 axis) {
	Vec2 ax = rect_axis_x(r);
	Vec2 ay = rect_axis_y(r);

	float ax_dot = ax.dot(axis);
	float ay_dot = ay.dot(axis);

	return r.hw * std::fabs(ax_dot) + r.hh * std::fabs(ay_dot);
}

static inline bool collide_circle_circle(Circle &a, Circle &b, Manifold &m) {
	Vec2 d = b.state.s - a.state.s;
	float rsum = a.r + b.r;
	float dist2 = d.len2();

	// circle v cirlce is simple, just a distance check
	if (dist2 >= rsum * rsum) {
		return false;
	}

	float dist = std::sqrt(dist2);

	// update manifold for resolver
	m.hit = true;
	m.normal = dist > 1e-6f ? d / dist : Vec2(1, 0);
	m.penetration = rsum - dist;
	m.contact = a.state.s + m.normal * (a.r - m.penetration / 2.0f);

	return true;
}

static inline bool collide_rect_rect(Rect &a, Rect &b, Manifold &m) {
	Vec2 axes[4] = {
		rect_axis_x(a), rect_axis_y(a),
		rect_axis_x(b), rect_axis_y(b)
	};
	Vec2 d = b.state.s - a.state.s;

	float best_overlap = 1e30f;
	Vec2 best_axis(0, 0);

	// four axes
	for (int i = 0; i < 4; i++) {
		Vec2 axis = axes[i];
		float dist = d.dot(axis);

		// make the axis point from a to b
		if (dist < 0) {
			Vec2 flipped = -axis;
			axis = flipped;
			dist = -dist;
		}

		float overlap = project_radius(a, axis) + project_radius(b, axis) - dist;

		// by SAT, if any axis has no overlap, it is not colliding
		if (overlap <= 0) {
			return false;
		}

		if (overlap < best_overlap) {
			best_overlap = overlap;
			best_axis = axis;
		}
	}

	// update manifold for the resolver
	m.hit = true;
	m.normal = best_axis;
	m.penetration = best_overlap;

	// use the smaller shapes contact point
	Vec2 tangent = best_axis.perp();
	float a_tangent = project_radius(a, tangent);
	float b_tangent = project_radius(b, tangent);

	if (a_tangent <= b_tangent) {
		m.contact = support(a, best_axis);
	} else {
		Vec2 back = -best_axis;
		m.contact = support(b, back);
	}

	return true;
}

// rect vs circle. normal points from rect to circle
static inline bool collide_rect_circle(Rect &rect, Circle &circle, Manifold &m) {
	Vec2 ax = rect_axis_x(rect);
	Vec2 ay = rect_axis_y(rect);

	// two frames, move circle into rect's local space
	Vec2 d = circle.state.s - rect.state.s;
	float lx = d.dot(ax);
	float ly = d.dot(ay);

	// clamp to the box to get the closest point on the rect
	float cx = clampf(lx, -rect.hw, rect.hw);
	float cy = clampf(ly, -rect.hh, rect.hh);

	// back to world space
	Vec2 ax_cx = ax * cx;
	Vec2 ay_cy = ay * cy;
	Vec2 closest = rect.state.s + ax_cx;
	closest += ay_cy;

	// from the closest point on the rect to the circle center
	Vec2 delta = circle.state.s - closest;

	// center inside rect can happen, clamp and direction would fail. do bounds check
	bool inside = lx > -rect.hw && lx < rect.hw && ly > -rect.hh && ly < rect.hh;

	if (!inside) {
		// outside: distance check
		if (delta.len2() >= circle.r * circle.r) {
			return false;
		}

		float dist = delta.len();

		m.hit = true;
		if (dist > 1e-6f) {
			// normal points from the rect toward the circle
			Vec2 n = delta / dist;
			m.normal = n;
		} else {
			// center is right on the surface, just use the rect center direction
			Vec2 n = d.normalized();
			if (n.len2() == 0) {
				Vec2 fallback(1, 0);
				n = fallback;
			}
			m.normal = n;
		}

		m.penetration = circle.r - dist;
		m.contact = closest;

		return true;
	}

	// circle center is inside: push out the nearest face
	float dx = rect.hw - std::fabs(lx);
	float dy = rect.hh - std::fabs(ly);

	m.hit = true;

	// we need to find the closest face
	// first ask are we closer to a y axis or an x axis
	if (dx < dy) {
		// cloesr to left or right?
		float sign = lx >= 0 ? 1.0f : -1.0f;

		// closest x face
		Vec2 n = ax * sign;
		m.normal = n;

		m.penetration = circle.r + dx;

		// contact point on that face
		Vec2 face = ax * (rect.hw * sign);
		Vec2 side = ay * ly;
		Vec2 contact = rect.state.s + face;
		contact += side;
		m.contact = contact;
	} else {
		// closer to top or bottom?
		float sign = ly >= 0 ? 1.0f : -1.0f;

		// closest y face
		Vec2 n = ay * sign;
		m.normal = n;

		// penetration is radius + distance to the face
		m.penetration = circle.r + dy;

		// contact point on that face
		Vec2 side = ax * lx;
		Vec2 face = ay * (rect.hh * sign);
		Vec2 contact = rect.state.s + side;
		contact += face;
		m.contact = contact;
	}

	return true;
}

// dispatch, four cases:
// rect v rect
// rect v circle
// circle v rect (same thing, ust swap the args)
// circle v circle
static inline bool collide(Body &a, Body &b, Manifold &m) {
	m = Manifold();

	// dispatch on the shape tag
	if (a.shape == SHAPE_RECT && b.shape == SHAPE_RECT) {
		return collide_rect_rect(static_cast<Rect &>(a), static_cast<Rect &>(b), m);
	}

	if (a.shape == SHAPE_CIRCLE && b.shape == SHAPE_CIRCLE) {
		return collide_circle_circle(static_cast<Circle &>(a), static_cast<Circle &>(b), m);
	}

	if (a.shape == SHAPE_RECT && b.shape == SHAPE_CIRCLE) {
		return collide_rect_circle(static_cast<Rect &>(a), static_cast<Circle &>(b), m);
	}

	if (a.shape == SHAPE_CIRCLE && b.shape == SHAPE_RECT) {
		// a is the circle, b is the rect: test swapped, then flip the normal
		// the normal must point from a to b, so swap means invert it
		bool hit = collide_rect_circle(static_cast<Rect &>(b), static_cast<Circle &>(a), m);
		if (hit) {
			m.normal = -m.normal;
		}
		return hit;
	}

	return false;
}

// bounce/slide them, then push apart
static inline void resolve(Body &a, Body &b, Manifold &m) {
	// nothing to resolve
	if (!m.hit) {
		return;
	}

	Vec2 n = m.normal;

	float inv_m_a = inv_mass(a);
	float inv_m_b = inv_mass(b);
	float inv_sum = inv_m_a + inv_m_b;

	// relative velocity b minus a
	Vec2 rv = b.state.v - a.state.v;
	float vel_along_normal = rv.dot(n);

	// only resolve if approaching
	if (vel_along_normal <= 0) {
		// restoring speed, clamp to zero if too low
		float e = (-vel_along_normal < REST_THRESHOLD) ? 0.0f : RESTITUTION;

		if (inv_sum > 0) {
			// normal impulse
			float j = -(1.0f + e) * vel_along_normal / inv_sum;

			a.state.v -= n * (j * inv_m_a);
			b.state.v += n * (j * inv_m_b);

			// tangent friction capped by the normal impulse
			Vec2 t = n.perp();
			float vt = (b.state.v - a.state.v).dot(t);
			float jt = -vt / inv_sum;

			// coloumb limit
			float max_friction = FRICTION * j;

			// clamp to max_friction
			if (jt < -max_friction) jt = -max_friction;
			if (jt > max_friction) jt = max_friction;

			a.state.v -= t * (jt * inv_m_a);
			b.state.v += t * (jt * inv_m_b);
		}
	}

	// velocity alone doesnt remove existing overlap. gravity keeps pushing in
	// every frame, so push them apart positionally too.
	float inv_linear_sum = inv_m_a + inv_m_b;

	if (inv_linear_sum > 0) {
		// slop stops jitter. percent is how much of the overlap to remove.
		float depth = m.penetration - POSITION_SLOP;

		if (depth > 0) {
			// push out part of the way each frame
			Vec2 correction = n * (depth * POSITION_PERCENT / inv_linear_sum);

			// split by inverse mass
			// light bodies move more, heavy bodies barely move
			Vec2 ca = correction * inv_m_a;
			Vec2 cb = correction * inv_m_b;

			a.state.s -= ca;
			b.state.s += cb;
		}
	}
}

// check every pair once
// TODO: quad tree or grid would make this less o(n^2). not needed yet.
static inline void resolve_collisions(const std::vector<Body *> &bodies) {
	for (int i = 0; i < bodies.size(); i++) {
		// don't check the object against itself! j = i + 1
		for (int j = i + 1; j < bodies.size(); j++) {
			Manifold m;
			if (collide(*bodies[i], *bodies[j], m)) {
				resolve(*bodies[i], *bodies[j], m);
			}
		}
	}
}

#endif
