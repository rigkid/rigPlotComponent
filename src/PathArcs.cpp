#include "PathArcs.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include "PathEllipticArc.h"

namespace rigkit {
namespace plot {
namespace {

constexpr float kPi = 3.14159265358979323846f;
/// Splits per cubic before giving up and laying down a chord.
constexpr int kMaxSubdivDepth = 8;

glm::vec2 bezierEval(glm::vec2 p0, glm::vec2 c1, glm::vec2 c2, glm::vec2 p1, float t) {
	const float mt = 1.f - t;
	return p0 * (mt * mt * mt) + c1 * (3.f * mt * mt * t) + c2 * (3.f * mt * t * t) +
		   p1 * (t * t * t);
}

glm::vec2 bezierDeriv(glm::vec2 p0, glm::vec2 c1, glm::vec2 c2, glm::vec2 p1, float t) {
	const float mt = 1.f - t;
	return (c1 - p0) * (3.f * mt * mt) + (c2 - c1) * (6.f * mt * t) + (p1 - c2) * (3.f * t * t);
}

/**
 * @brief Unit travel direction leaving p0.
 * @details B'(0) vanishes when the first control point sits on the anchor,
 * which authoring tools emit freely, so fall back through the remaining hull
 * points rather than guessing an axis.
 */
glm::vec2 cubicStartTangent(glm::vec2 p0, glm::vec2 c1, glm::vec2 c2, glm::vec2 p1) {
	for (const glm::vec2 d : {c1 - p0, c2 - p0, p1 - p0}) {
		const float len = glm::length(d);
		if (len > 1e-8f) {
			return d / len;
		}
	}
	return {1.f, 0.f};
}

/** @brief Unit travel direction arriving at p1; same hull fallback as the start. */
glm::vec2 cubicEndTangent(glm::vec2 p0, glm::vec2 c1, glm::vec2 c2, glm::vec2 p1) {
	for (const glm::vec2 d : {p1 - c2, p1 - c1, p1 - p0}) {
		const float len = glm::length(d);
		if (len > 1e-8f) {
			return d / len;
		}
	}
	return {1.f, 0.f};
}

/** @brief Intersection of p0 + s*d0 and p1 + u*d1; false when parallel. */
bool lineIntersect(glm::vec2 p0, glm::vec2 d0, glm::vec2 p1, glm::vec2 d1, glm::vec2& out) {
	const float denom = d0.x * d1.y - d0.y * d1.x;
	if (std::abs(denom) < 1e-10f) {
		return false;
	}
	const float s = ((p1.x - p0.x) * d1.y - (p1.y - p0.y) * d1.x) / denom;
	out = p0 + d0 * s;
	return true;
}

/**
 * @brief Centre of the one circle tangent to @p tangent at @p anchor that also
 * passes through @p other.
 * @details Where the normal at the anchor meets the perpendicular bisector of
 * the chord. Parallel means the chord lies along the tangent - a straight run.
 */
bool circleCenter(glm::vec2 anchor, glm::vec2 tangent, glm::vec2 other, glm::vec2& center) {
	const glm::vec2 chord = other - anchor;
	if (glm::length(chord) < 1e-10f) {
		return false;
	}
	const glm::vec2 normal(-tangent.y, tangent.x);
	const glm::vec2 bisector(-chord.y, chord.x);
	return lineIntersect(anchor, normal, (anchor + other) * 0.5f, bisector, center);
}

struct ArcCircle {
	glm::vec2 center{0.f, 0.f};
	float radius = 0.f;
	bool clockwise = false;
	bool ok = false;
};

/**
 * @brief Circle through @p anchor with travel direction @p tangent there, also
 * through @p other.
 * @details Rejects fits a controller would refuse: non-finite centres, radii so
 * large the start and end radii disagree in float, and anything flatter than
 * kMaxArcRadiusMm. Rejected fits become straight runs, which are always legal.
 */
ArcCircle fitCircle(glm::vec2 anchor, glm::vec2 tangent, glm::vec2 other) {
	ArcCircle circle;
	glm::vec2 center{0.f, 0.f};
	if (!circleCenter(anchor, tangent, other, center)) {
		return circle;
	}
	if (!std::isfinite(center.x) || !std::isfinite(center.y)) {
		return circle;
	}
	const float rAnchor = glm::length(anchor - center);
	const float rOther = glm::length(other - center);
	if (rAnchor > kMaxArcRadiusMm) {
		return circle;
	}
	// A controller re-derives the radius from both ends and refuses the move
	// when they disagree. GRBL's ceiling is 0.5 mm however large the arc, so
	// stay under that as well as inside a proportional band.
	if (std::abs(rAnchor - rOther) > std::min(0.4f, std::max(1e-4f, rAnchor * 1e-4f))) {
		return circle;
	}
	const glm::vec2 radial = anchor - center;
	circle.center = center;
	circle.radius = rAnchor;
	circle.clockwise = (radial.x * tangent.y - radial.y * tangent.x) < 0.f;
	circle.ok = true;
	return circle;
}

PathArc makeLine(glm::vec2 a, glm::vec2 b) {
	PathArc arc;
	arc.start = a;
	arc.end = b;
	return arc;
}

PathArc makeArc(glm::vec2 start, glm::vec2 end, const ArcCircle& circle) {
	PathArc arc = makeLine(start, end);
	if (circle.ok) {
		arc.center = circle.center;
		arc.radius = circle.radius;
		arc.clockwise = circle.clockwise;
	}
	return arc;
}

struct BiArcFit {
	PathArc arc1;
	PathArc arc2;
	bool valid = false;
};

/**
 * @brief Two arcs from p0 to p1 honouring both end tangents.
 * @details The join sits at the incenter of the triangle (p0, p1, V), V being
 * where the two tangent lines cross. That point is the classic biarc choice: it
 * gives both arcs a shared tangent there, so the pair has no corner. Tangents
 * that are near parallel push V to infinity, so fall back to the chord midpoint.
 */
BiArcFit fitBiArc(glm::vec2 p0, glm::vec2 t0, glm::vec2 p1, glm::vec2 t1) {
	BiArcFit fit;

	glm::vec2 v{0.f, 0.f};
	const bool haveV = lineIntersect(p0, t0, p1, t1, v);
	const bool useMidpoint =
		!haveV || !std::isfinite(v.x) || !std::isfinite(v.y) || glm::length(v - p0) > 1e5f;

	glm::vec2 join;
	if (useMidpoint) {
		join = (p0 + p1) * 0.5f;
	} else {
		const float toP1 = glm::length(p1 - v);
		const float toP0 = glm::length(p0 - v);
		const float chord = glm::length(p0 - p1);
		const float perimeter = toP1 + toP0 + chord;
		if (perimeter < 1e-10f) {
			return fit;
		}
		join = (p0 * toP1 + p1 * toP0 + v * chord) / perimeter;
	}

	fit.arc1 = makeArc(p0, join, fitCircle(p0, t0, join));
	// The second circle is anchored at p1, where the tangent is known. Travel
	// sense is constant around a circle, so the sense measured at p1 is also
	// the sense for the join -> p1 traversal.
	fit.arc2 = makeArc(join, p1, fitCircle(p1, t1, join));
	fit.valid = true;
	return fit;
}

/**
 * @brief Widest radial gap between the Bezier on [ta, tb] and a circle.
 * @details Extrema of |B(t) - C| sit where (B(t) - C) . B'(t) is zero, a
 * degree-5 polynomial. Scan for sign changes, bisect each bracket, and take the
 * worst of those plus the endpoints.
 */
float hausdorffToCircle(glm::vec2 p0, glm::vec2 c1, glm::vec2 c2, glm::vec2 p1, float ta, float tb,
						glm::vec2 center, float radius) {
	const auto errorAt = [&](float t) {
		return std::abs(glm::length(bezierEval(p0, c1, c2, p1, t) - center) - radius);
	};
	const auto radialDot = [&](float t) {
		return glm::dot(bezierEval(p0, c1, c2, p1, t) - center, bezierDeriv(p0, c1, c2, p1, t));
	};

	constexpr int kCoarseSamples = 32;
	float worst = std::max(errorAt(ta), errorAt(tb));
	float prevT = ta;
	float prevDot = radialDot(ta);

	for (int i = 1; i <= kCoarseSamples; ++i) {
		const float t = ta + (tb - ta) * static_cast<float>(i) / static_cast<float>(kCoarseSamples);
		const float dot = radialDot(t);
		worst = std::max(worst, errorAt(t));
		if (prevDot * dot < 0.f) {
			float lo = prevT;
			float hi = t;
			for (int k = 0; k < 16; ++k) {
				const float mid = (lo + hi) * 0.5f;
				if (radialDot(mid) * prevDot < 0.f) {
					hi = mid;
				} else {
					lo = mid;
				}
			}
			worst = std::max(worst, errorAt((lo + hi) * 0.5f));
		}
		prevDot = dot;
		prevT = t;
	}
	return worst;
}

/** @brief Widest gap between the Bezier on [ta, tb] and a straight run a -> b. */
float distanceToSegment(glm::vec2 p0, glm::vec2 c1, glm::vec2 c2, glm::vec2 p1, float ta, float tb,
						glm::vec2 a, glm::vec2 b) {
	const glm::vec2 seg = b - a;
	const float segLen = glm::length(seg);
	float worst = 0.f;
	for (int i = 0; i <= 8; ++i) {
		const float t = ta + (tb - ta) * static_cast<float>(i) / 8.f;
		const glm::vec2 p = bezierEval(p0, c1, c2, p1, t);
		if (segLen < 1e-8f) {
			worst = std::max(worst, glm::length(p - a));
			continue;
		}
		const glm::vec2 dir = seg / segLen;
		const float proj = std::clamp(glm::dot(p - a, dir), 0.f, segLen);
		worst = std::max(worst, glm::length(p - (a + dir * proj)));
	}
	return worst;
}

/**
 * @brief Deviation of a biarc pair from the curve it replaces.
 * @details Each arc is charged with half the parameter range. The join rarely
 * lands exactly at t = 0.5, but subdivision keeps the pieces short enough that
 * the mismatch stays well under the tolerance being tested.
 */
float biArcError(glm::vec2 p0, glm::vec2 c1, glm::vec2 c2, glm::vec2 p1, const BiArcFit& fit) {
	const auto errorOf = [&](const PathArc& arc, float ta, float tb) {
		return arc.isLine() ? distanceToSegment(p0, c1, c2, p1, ta, tb, arc.start, arc.end)
							: hausdorffToCircle(p0, c1, c2, p1, ta, tb, arc.center, arc.radius);
	};
	return std::max(errorOf(fit.arc1, 0.f, 0.5f), errorOf(fit.arc2, 0.5f, 1.f));
}

void subdivideBiArc(glm::vec2 p0, glm::vec2 c1, glm::vec2 c2, glm::vec2 p1, float tol, int depth,
					std::vector<PathArc>& out) {
	if (glm::length(p1 - p0) < 1e-3f) {
		return;
	}
	if (depth <= 0) {
		out.push_back(makeLine(p0, p1));
		return;
	}

	const BiArcFit fit =
		fitBiArc(p0, cubicStartTangent(p0, c1, c2, p1), p1, cubicEndTangent(p0, c1, c2, p1));
	if (!fit.valid) {
		out.push_back(makeLine(p0, p1));
		return;
	}
	if (biArcError(p0, c1, c2, p1, fit) <= tol) {
		out.push_back(fit.arc1);
		out.push_back(fit.arc2);
		return;
	}

	const glm::vec2 m01 = (p0 + c1) * 0.5f;
	const glm::vec2 m12 = (c1 + c2) * 0.5f;
	const glm::vec2 m23 = (c2 + p1) * 0.5f;
	const glm::vec2 m012 = (m01 + m12) * 0.5f;
	const glm::vec2 m123 = (m12 + m23) * 0.5f;
	const glm::vec2 mid = (m012 + m123) * 0.5f;
	subdivideBiArc(p0, m01, m012, mid, tol, depth - 1, out);
	subdivideBiArc(mid, m123, m23, p1, tol, depth - 1, out);
}

} // namespace

float arcSweep(const PathArc& arc) {
	if (arc.isLine()) {
		return 0.f;
	}
	const glm::vec2 r0 = arc.start - arc.center;
	const glm::vec2 r1 = arc.end - arc.center;
	float delta = std::atan2(r1.y, r1.x) - std::atan2(r0.y, r0.x);
	if (!std::isfinite(delta)) {
		return 0.f;
	}
	if (arc.clockwise) {
		if (delta > 0.f) {
			delta -= 2.f * kPi;
		}
		return -delta;
	}
	if (delta < 0.f) {
		delta += 2.f * kPi;
	}
	return delta;
}

float arcLength(const PathArc& arc) {
	if (arc.isLine()) {
		return glm::length(arc.end - arc.start);
	}
	return arc.radius * arcSweep(arc);
}

float arcsLength(const std::vector<PathArc>& arcs) {
	float total = 0.f;
	for (const auto& arc : arcs) {
		total += arcLength(arc);
	}
	return total;
}

std::vector<PathArc> cubicToBiArcs(glm::vec2 p0, glm::vec2 c1, glm::vec2 c2, glm::vec2 p1,
								   float tolMm, int maxDepth) {
	std::vector<PathArc> out;
	subdivideBiArc(p0, c1, c2, p1, tolMm > 0.f ? tolMm : 0.05f, std::max(0, maxDepth), out);
	return out;
}

std::vector<PathArc> pathToArcs(const ecs::CPath& path, float tolMm) {
	const float tol = tolMm > 0.f ? tolMm : 0.05f;

	std::vector<std::vector<PathArc>> contours;
	std::vector<PathArc> run;
	glm::vec2 cur{0.f, 0.f};
	glm::vec2 start{0.f, 0.f};
	bool hasStart = false;

	const auto lineTo = [&](glm::vec2 to) {
		if (glm::length(to - cur) > 1e-6f) {
			run.push_back(makeLine(cur, to));
		}
		cur = to;
	};
	const auto flush = [&] {
		if (!run.empty()) {
			contours.push_back(std::move(run));
		}
		run.clear();
		hasStart = false;
	};

	for (const auto& cmd : path.commands) {
		using Cmd = ecs::CPath::Cmd;
		switch (cmd.type) {
		case Cmd::MoveTo:
			flush();
			cur = cmd.p;
			start = cur;
			hasStart = true;
			break;
		case Cmd::LineTo:
			lineTo(cmd.p);
			break;
		case Cmd::CubicTo:
			subdivideBiArc(cur, cmd.c1, cmd.c2, cmd.p, tol, kMaxSubdivDepth, run);
			cur = cmd.p;
			break;
		case Cmd::QuadTo: {
			// Raise to cubic; the fitter only speaks cubics.
			const glm::vec2 c1 = cur + (cmd.c1 - cur) * (2.f / 3.f);
			const glm::vec2 c2 = cmd.p + (cmd.c1 - cmd.p) * (2.f / 3.f);
			subdivideBiArc(cur, c1, c2, cmd.p, tol, kMaxSubdivDepth, run);
			cur = cmd.p;
			break;
		}
		case Cmd::ArcTo: {
			ecs::CPath cubics;
			path::appendCubics(path::fromCommand(cur, cmd), cubics);
			glm::vec2 a0 = cur;
			for (const auto& cubic : cubics.commands) {
				if (cubic.type == Cmd::CubicTo) {
					subdivideBiArc(a0, cubic.c1, cubic.c2, cubic.p, tol, kMaxSubdivDepth, run);
					a0 = cubic.p;
				} else if (cubic.type == Cmd::LineTo) {
					lineTo(cubic.p);
					a0 = cubic.p;
				}
			}
			cur = cmd.p;
			break;
		}
		case Cmd::Close:
			if (hasStart && glm::length(cur - start) > 1e-5f) {
				lineTo(start);
			}
			flush();
			break;
		}
	}
	flush();

	// flattenPath concatenates contours, so the hop between them is a real
	// straight run in the output. Match that traversal exactly.
	std::vector<PathArc> out;
	for (auto& contour : contours) {
		if (!out.empty() && glm::length(contour.front().start - out.back().end) > 1e-6f) {
			out.push_back(makeLine(out.back().end, contour.front().start));
		}
		out.insert(out.end(), std::make_move_iterator(contour.begin()),
				   std::make_move_iterator(contour.end()));
	}
	return out;
}

std::vector<glm::vec2> arcsToPolyline(const std::vector<PathArc>& arcs, float tolMm) {
	std::vector<glm::vec2> out;
	if (arcs.empty()) {
		return out;
	}
	const float tol = tolMm > 0.f ? tolMm : 0.05f;
	out.push_back(arcs.front().start);

	for (const auto& arc : arcs) {
		if (arc.isLine()) {
			out.push_back(arc.end);
			continue;
		}
		// One chord of angle a has sagitta r(1 - cos(a/2)); invert for the
		// widest step that still meets the tolerance.
		const float sweep = arcSweep(arc);
		const float maxStep = 2.f * std::acos(std::clamp(1.f - tol / arc.radius, -1.f, 1.f));
		int steps = 1;
		if (maxStep > 1e-6f) {
			steps = static_cast<int>(std::ceil(sweep / maxStep));
		}
		steps = std::clamp(steps, 1, 256);

		const float a0 = std::atan2(arc.start.y - arc.center.y, arc.start.x - arc.center.x);
		const float dir = arc.clockwise ? -1.f : 1.f;
		for (int i = 1; i < steps; ++i) {
			const float a = a0 + dir * sweep * static_cast<float>(i) / static_cast<float>(steps);
			out.push_back(arc.center + glm::vec2(std::cos(a), std::sin(a)) * arc.radius);
		}
		out.push_back(arc.end);
	}
	return out;
}

} // namespace plot
} // namespace rigkit
