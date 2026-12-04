#ifndef COLLISION
#define COLLISION

/* USAGE:
 * // a Body is anything that can collide (rect or circle, movable or static)
 * std::vector<Body *> bodies = { &car, &ball };
 * resolve_collisions(bodies);
 *
 * // or resolve one pair by hand
 * Manifold m;
 * if (collide(car, ball, m)) resolve(car, ball, m);
 */

#include "physics.hpp"

#include <vector>

// fraction of normal velocity kept after a bounce
#define RESTITUTION 0.4f

// below this approach speed (px/s) collisions stop bouncing, so stuff settles
#define REST_THRESHOLD 10.0f

#define CAR_MASS 5000
#define BALL_MASS 2500

struct Manifold {
	bool hit;

	// unit normal pointing from body A towards body B
	Vec2 normal;

	// how deep the shapes overlap along the normal
	float penetration;

	// approximate world-space point where the bodies touch
	Vec2 contact;

	Manifold(): hit(false), normal(0, 0), penetration(0), contact(0, 0) {}
};

// clamps v into [lo, hi]
static inline float clampf(float v, float lo, float hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

// inverse mass used by the impulse solver.
// mass 0 (or less) is immovable, so it gets inverse mass 0.
static inline float inv_mass(const Body &b) {
	return b.state.m > 0 ? 1.0f / b.state.m : 0.0f;
}

// the Rect's local x axis (1, 0), rotated into world space by state.rot
static inline Vec2 rect_axis_x(Rect &r) {
	return rotate_dir(Vec2(1, 0), r.state.rot);
}

// the Rect's local y axis (0, 1), rotated into world space by state.rot
static inline Vec2 rect_axis_y(Rect &r) {
	return rotate_dir(Vec2(0, 1), r.state.rot);
}

// furthest corner of Rect r in direction dir.
// used to place the contact point between two boxes.
// when the direction is parallel to a face, use the middle of that face instead
// of an arbitrary corner so the contact point doesn't add fake torque.
static inline Vec2 support(Rect &r, Vec2 dir) {
	Vec2 p = r.state.s;
	Vec2 ax = rect_axis_x(r);
	Vec2 ay = rect_axis_y(r);

	float dx = ax.dot(dir);
	float dy = ay.dot(dir);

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

// half-width of Rect r's shadow when projected onto unit axis.
// SAT compares this against the distance between centers.
static inline float project_radius(Rect &r, Vec2 axis) {
	Vec2 ax = rect_axis_x(r);
	Vec2 ay = rect_axis_y(r);

	float ax_dot = ax.dot(axis);
	float ay_dot = ay.dot(axis);

	return r.hw * std::fabs(ax_dot) + r.hh * std::fabs(ay_dot);
}

// circle vs circle
static inline bool collide_circle_circle(Circle &a, Circle &b, Manifold &m) {
	Vec2 d = b.state.s - a.state.s;
	float rsum = a.r + b.r;

	if (d.len2() >= rsum * rsum) {
		return false;
	}

	float dist = d.len();

	m.hit = true;
	if (dist > 1e-6f) {
		Vec2 n = d / dist;
		m.normal = n;
	} else {
		Vec2 n(1, 0);
		m.normal = n;
	}
	m.penetration = rsum - dist;

	// halfway through the overlapping region
	Vec2 offset = m.normal * (a.r - m.penetration / 2.0f);
	Vec2 contact = a.state.s + offset;
	m.contact = contact;

	return true;
}

// oriented rectangle vs oriented rectangle (SAT, 4 axes in 2D)
static inline bool collide_rect_rect(Rect &a, Rect &b, Manifold &m) {
	Vec2 axes[4] = {
		rect_axis_x(a), rect_axis_y(a),
		rect_axis_x(b), rect_axis_y(b)
	};
	Vec2 d = b.state.s - a.state.s;

	float best_overlap = 1e30f;
	Vec2 best_axis(0, 0);

	for (int i = 0; i < 4; i++) {
		Vec2 axis = axes[i];
		float dist = d.dot(axis);

		// keep the axis pointing from A to B
		if (dist < 0) {
			Vec2 flipped = -axis;
			axis = flipped;
			dist = -dist;
		}

		float overlap = project_radius(a, axis) + project_radius(b, axis) - dist;
		if (overlap <= 0) {
			return false;
		}

		if (overlap < best_overlap) {
			best_overlap = overlap;
			best_axis = axis;
		}
	}

	m.hit = true;
	m.normal = best_axis;
	m.penetration = best_overlap;

	// midpoint between the two furthest points along the normal
	Vec2 pa = support(a, best_axis);
	Vec2 back = -best_axis;
	Vec2 pb = support(b, back);
	Vec2 sum = pa + pb;
	Vec2 mid = sum / 2.0f;
	m.contact = mid;

	return true;
}

// rectangle vs circle. normal points from the rectangle towards the circle.
static inline bool collide_rect_circle(Rect &rect, Circle &circle, Manifold &m) {
	Vec2 ax = rect_axis_x(rect);
	Vec2 ay = rect_axis_y(rect);

	Vec2 d = circle.state.s - rect.state.s;
	float lx = d.dot(ax);
	float ly = d.dot(ay);

	float cx = clampf(lx, -rect.hw, rect.hw);
	float cy = clampf(ly, -rect.hh, rect.hh);

	Vec2 ax_cx = ax * cx;
	Vec2 ay_cy = ay * cy;
	Vec2 closest = rect.state.s + ax_cx;
	closest += ay_cy;

	Vec2 delta = circle.state.s - closest;

	bool inside = lx > -rect.hw && lx < rect.hw && ly > -rect.hh && ly < rect.hh;

	if (!inside) {
		if (delta.len2() >= circle.r * circle.r) {
			return false;
		}

		float dist = delta.len();

		m.hit = true;
		if (dist > 1e-6f) {
			Vec2 n = delta / dist;
			m.normal = n;
		} else {
			// center sits exactly on the surface: fall back to the direction
			// from the rectangle's center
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

	// circle center is inside the rectangle: push out through the nearest face
	float dx = rect.hw - std::fabs(lx);
	float dy = rect.hh - std::fabs(ly);

	m.hit = true;

	if (dx < dy) {
		float sign = lx >= 0 ? 1.0f : -1.0f;

		Vec2 n = ax * sign;
		m.normal = n;
		m.penetration = circle.r + dx;

		Vec2 face = ax * (rect.hw * sign);
		Vec2 side = ay * ly;
		Vec2 contact = rect.state.s + face;
		contact += side;
		m.contact = contact;
	} else {
		float sign = ly >= 0 ? 1.0f : -1.0f;

		Vec2 n = ay * sign;
		m.normal = n;
		m.penetration = circle.r + dy;

		Vec2 side = ax * lx;
		Vec2 face = ay * (rect.hh * sign);
		Vec2 contact = rect.state.s + side;
		contact += face;
		m.contact = contact;
	}

	return true;
}

// dispatch to the right test. normal always points from A to B.
// Body has a virtual destructor, so the runtime shape is available here.
static inline bool collide(Body &a, Body &b, Manifold &m) {
	m = Manifold();

	Rect *ar = dynamic_cast<Rect *>(&a);
	Rect *br = dynamic_cast<Rect *>(&b);
	Circle *ac = dynamic_cast<Circle *>(&a);
	Circle *bc = dynamic_cast<Circle *>(&b);

	if (ar && br) {
		return collide_rect_rect(*ar, *br, m);
	}

	if (ac && bc) {
		return collide_circle_circle(*ac, *bc, m);
	}

	if (ar && bc) {
		return collide_rect_circle(*ar, *bc, m);
	}

	if (ac && br) {
		// a is the circle, b is the rectangle: test swapped, then flip the normal
		bool hit = collide_rect_circle(*br, *ac, m);
		if (hit) {
			Vec2 flipped = -m.normal;
			m.normal = flipped;
		}
		return hit;
	}

	return false;
}

// velocity of the point on body b at world position `point`.
// v_point = v_center + omega x r, where r is the offset from the center.
static inline Vec2 point_velocity(Body &b, Vec2 point) {
	Vec2 r = point - b.state.s;
	Vec2 spin(-b.state.omega * r.y, b.state.omega * r.x);
	Vec2 result = b.state.v + spin;
	return result;
}

// apply a normal-only impulse. no positional correction.
static inline void resolve(Body &a, Body &b, Manifold &m) {
	if (!m.hit) {
		return;
	}

	Vec2 n = m.normal;

	Vec2 ra = m.contact - a.state.s;
	Vec2 rb = m.contact - b.state.s;

	Vec2 va = point_velocity(a, m.contact);
	Vec2 vb = point_velocity(b, m.contact);
	Vec2 rv = vb - va;

	float vel_along_normal = rv.dot(n);

	// already separating
	if (vel_along_normal > 0) {
		return;
	}

	// kill the bounce below the threshold so resting contacts settle
	float e = (-vel_along_normal < REST_THRESHOLD) ? 0.0f : RESTITUTION;

	float ra_cross_n = ra.cross(n);
	float rb_cross_n = rb.cross(n);

	float inv_m_a = inv_mass(a);
	float inv_m_b = inv_mass(b);

	float inv_mass_sum =
		inv_m_a + inv_m_b +
		a.state.inv_I * ra_cross_n * ra_cross_n +
		b.state.inv_I * rb_cross_n * rb_cross_n;

	if (inv_mass_sum <= 0) {
		return;
	}

	float j = -(1.0f + e) * vel_along_normal / inv_mass_sum;
	Vec2 impulse = n * j;

	Vec2 dva = impulse * inv_m_a;
	Vec2 dvb = impulse * inv_m_b;

	a.state.v -= dva;
	b.state.v += dvb;

	a.state.omega -= a.state.inv_I * ra.cross(impulse);
	b.state.omega += b.state.inv_I * rb.cross(impulse);
}

// test and resolve every unique pair in a list of bodies.
// pointers are required here: a std::vector<Body> would slice off Rect/Circle
// and lose the shape information the dispatcher needs.
// TODO: you can optimize this by using a quad tree or even just a grid, turning O(n^2) into smth way smaller
// omit for now. implement if speed becomes an issue
static inline void resolve_collisions(const std::vector<Body *> &bodies) {
	for (size_t i = 0; i < bodies.size(); i++) {
		for (size_t j = i + 1; j < bodies.size(); j++) {
			Manifold m;
			if (collide(*bodies[i], *bodies[j], m)) {
				resolve(*bodies[i], *bodies[j], m);
			}
		}
	}
}

#endif
