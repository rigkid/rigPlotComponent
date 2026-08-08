#pragma once

#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <vector>
#include "CToolSettings.h"

namespace rigkit {
namespace plot {

/**
 * @file ToolLeadMotion.h
 * @brief Geometry and feed math for smooth lead in / lead out tool motion.
 * @details Pure math over CToolSettings: no G-code, no rendering. rigGCode uses
 * it to emit the moves and rigPlotter uses it to build the 3D preview, so both
 * describe exactly the same motion.
 */

inline bool leadInEnabled(const ecs::CToolSettings& tool) {
	return tool.smoothLeads && tool.leadInMm > 1e-4f;
}

inline bool leadOutEnabled(const ecs::CToolSettings& tool) {
	return tool.smoothLeads && tool.leadOutMm > 1e-4f;
}

/** @brief Half-cosine ease: 0 at t=0, 1 at t=1, zero derivative at both ends. */
inline float sineEase01(float t) {
	t = std::clamp(t, 0.f, 1.f);
	constexpr float kPi = 3.14159265358979323846f;
	return 0.5f - 0.5f * std::cos(t * kPi);
}

/**
 * @brief Power curve used for the tangential lead: t^p.
 * @details With p >= 2 the derivative is zero at t = 0, so the curve is tangent
 * to the paper at touchdown — the tool lands moving along the stroke.
 */
inline float leadCurve01(float t, float p) {
	t = std::clamp(t, 0.f, 1.f);
	return std::pow(t, std::max(1.f, p));
}

inline glm::vec2 unitOrFallback(glm::vec2 d) {
	const float len = glm::length(d);
	if (len < 1e-6f) {
		return {1.f, 0.f};
	}
	return d / len;
}

// ── Feeds ────────────────────────────────────────────────────────────────────

/**
 * @brief Programmed draw feed (mm/min) with optional sine ease at both ends.
 * @param distFromStart Arc-length along the tool-down path (mm).
 * @param distFromEnd Remaining arc-length to the stroke end (mm).
 * @param strokeLenMm Total stroke length — shrinks the windows on short strokes.
 */
inline float easedDrawFeed(const ecs::CToolSettings& tool, float distFromStart, float distFromEnd,
						   float strokeLenMm) {
	const float drawF = std::max(1.f, tool.drawSpeed);
	if (!tool.feedEasing) {
		return drawF;
	}

	float inMm = std::max(0.f, tool.easeInMm);
	float outMm = std::max(0.f, tool.easeOutMm);
	const float minFrac = std::clamp(tool.easeMinFeedFrac, 0.05f, 1.f);

	if (strokeLenMm > 1e-4f && inMm + outMm > strokeLenMm) {
		const float s = strokeLenMm / (inMm + outMm);
		inMm *= s;
		outMm *= s;
	}

	float blend = 1.f;
	if (inMm > 1e-4f && distFromStart < inMm) {
		blend = std::min(blend, sineEase01(distFromStart / inMm));
	}
	if (outMm > 1e-4f && distFromEnd < outMm) {
		blend = std::min(blend, sineEase01(distFromEnd / outMm));
	}
	return drawF * (minFrac + (1.f - minFrac) * blend);
}

/** @brief Same windows as easedDrawFeed, but relative to travelSpeed. */
inline float easedTravelFeed(const ecs::CToolSettings& tool, float distFromStart, float distFromEnd,
							 float travelLenMm) {
	const float cruise = std::max(1.f, tool.travelSpeed);
	if (!tool.feedEasing) {
		return cruise;
	}

	float inMm = std::max(0.f, tool.easeInMm);
	float outMm = std::max(0.f, tool.easeOutMm);
	const float minFrac = std::clamp(tool.easeMinFeedFrac, 0.05f, 1.f);

	if (travelLenMm > 1e-4f && inMm + outMm > travelLenMm) {
		const float s = travelLenMm / (inMm + outMm);
		inMm *= s;
		outMm *= s;
	}

	float blend = 1.f;
	if (inMm > 1e-4f && distFromStart < inMm) {
		blend = std::min(blend, sineEase01(distFromStart / inMm));
	}
	if (outMm > 1e-4f && distFromEnd < outMm) {
		blend = std::min(blend, sineEase01(distFromEnd / outMm));
	}
	return cruise * (minFrac + (1.f - minFrac) * blend);
}

inline int easedDrawFeedInt(const ecs::CToolSettings& tool, float distFromStart, float distFromEnd,
							float strokeLenMm) {
	return std::max(
		1, static_cast<int>(std::lround(easedDrawFeed(tool, distFromStart, distFromEnd, strokeLenMm))));
}

inline int easedTravelFeedInt(const ecs::CToolSettings& tool, float distFromStart,
							  float distFromEnd, float travelLenMm) {
	return std::max(1, static_cast<int>(std::lround(
						   easedTravelFeed(tool, distFromStart, distFromEnd, travelLenMm))));
}

// ── Heights ──────────────────────────────────────────────────────────────────

/** @brief Effective hover height above tool-down (mm), clamped to the up travel. */
inline float leadHoverHeightMm(const ecs::CToolSettings& tool) {
	return std::min(std::max(0.f, tool.leadHeightMm), std::abs(tool.toolUpZ - tool.toolDownZ));
}

/**
 * @brief Absolute hover Z, leadHeightMm above @p baseZ toward the tool-up side.
 * @details Where the delicate part of the landing begins; toolUpZ itself only
 * clears obstacles and the paint reservoir.
 */
inline float leadHoverZ(const ecs::CToolSettings& tool, float baseZ, float scale = 1.f) {
	const float dirUp = (tool.toolUpZ >= baseZ) ? 1.f : -1.f;
	const float h = std::min(std::max(0.f, tool.leadHeightMm), std::abs(tool.toolUpZ - baseZ)) *
					std::clamp(scale, 0.f, 1.f);
	return baseZ + dirUp * h;
}

/**
 * @brief Landing angle read-out for the settings UI side-profile.
 * @details Angles come from the real curve derivative (z = h·(x/L)^p), not the
 * chord atan(h/L). entryDeg is the slope leaving hover (x = L); touchDeg is the
 * slope at the paper (x = 0), which is 0° for p > 1 — the tangential kiss. With
 * smooth leads off both are 90°, i.e. a square plunge.
 */
struct LeadAngleInfo {
	bool smooth = false;
	float L = 0.f;        ///< lead-in length (mm)
	float h = 0.f;        ///< effective hover height (mm)
	float p = 1.f;        ///< curve power
	float upSpan = 0.f;   ///< |toolUpZ − toolDownZ|
	float entryDeg = 90.f;
	float touchDeg = 90.f;
};

inline LeadAngleInfo leadAngleInfo(const ecs::CToolSettings& tool) {
	LeadAngleInfo info;
	info.L = std::max(0.f, tool.leadInMm);
	info.h = leadHoverHeightMm(tool);
	info.p = std::max(1.f, tool.leadCurvePow);
	info.upSpan = std::abs(tool.toolUpZ - tool.toolDownZ);
	info.smooth = leadInEnabled(tool);

	constexpr float kRad2Deg = 180.f / 3.14159265358979323846f;
	if (!info.smooth) {
		info.entryDeg = 90.f;
		info.touchDeg = 90.f;
	} else if (info.h <= 1e-4f || info.L <= 1e-4f) {
		info.entryDeg = 0.f;
		info.touchDeg = 0.f;
	} else {
		info.entryDeg = std::atan2(info.h * info.p, info.L) * kRad2Deg;
		info.touchDeg =
			(info.p > 1.f + 1e-4f) ? 0.f : std::atan2(info.h, info.L) * kRad2Deg;
	}
	return info;
}

// ── Lead overlap ─────────────────────────────────────────────────────────────

/**
 * @brief Shortest a compensated lead may get, as a fraction of its set length.
 * @details The Z ramp still needs XY to happen over: at zero the tool would jerk
 * straight down onto the paper, which is the square plunge Smooth Leads replaces.
 */
constexpr float kLeadHopFloor = 0.25f;

/**
 * @brief Most of a lead-out a hop fillet may trim away.
 * @details The tangential release is the reason Smooth Leads exists. Letting a
 * corner-comfort feature spend all of it turns the lift back into the square
 * retract the lead was there to replace. Matches the cap already applied on the
 * outgoing hop leg.
 */
constexpr float kFilletLeadTrimFrac = 0.45f;

/**
 * @brief Shrink factor for a lead overshoot that fights the hop to its neighbour.
 * @param leadDir Stroke direction the lead follows — at the end for a lead-out,
 * at the start for a lead-in.
 * @param hopDir Previous stroke end toward next stroke start.
 * @details Pointing the same way costs nothing. As the hop doubles back the lead
 * shrinks toward @ref kLeadHopFloor, because overshoot spent in the direction the
 * tool is about to reverse out of is what leaves a hook above the stroke end.
 */
inline float leadHopShrink(const ecs::CToolSettings& tool, glm::vec2 leadDir, glm::vec2 hopDir) {
	const float c = std::clamp(tool.leadHopCompensation, 0.f, 1.f);
	if (c <= 1e-4f) {
		return 1.f;
	}
	const float reversal =
		std::clamp(-glm::dot(unitOrFallback(leadDir), unitOrFallback(hopDir)), 0.f, 1.f);
	return 1.f - c * reversal * (1.f - kLeadHopFloor);
}

/** @brief Overlap on the lift-off side, clamped to leadOutMm and half the stroke. */
inline float leadOverlapOutEffective(const ecs::CToolSettings& tool, float strokeLenMm) {
	if (!leadOutEnabled(tool)) {
		return 0.f;
	}
	const float e = std::clamp(tool.leadOverlapMm, 0.f, std::max(0.f, tool.leadOutMm));
	return std::min(e, std::max(0.f, strokeLenMm) * 0.5f);
}

/** @brief Overlap on the touchdown side, clamped to leadInMm and half the stroke. */
inline float leadOverlapInEffective(const ecs::CToolSettings& tool, float strokeLenMm) {
	if (!leadInEnabled(tool)) {
		return 0.f;
	}
	const float o = std::clamp(tool.leadOverlapMm, 0.f, std::max(0.f, tool.leadInMm));
	return std::min(o, std::max(0.f, strokeLenMm) * 0.5f);
}

/**
 * @brief Z offset of the landing curve @p s mm BEFORE touchdown (0..leadInMm).
 * @details Relative to the stroke's tool-down base @p downZ; tangent at s = 0.
 */
inline float leadInDropOffsetZ(const ecs::CToolSettings& tool, float downZ, float s) {
	const float L = std::max(1e-4f, std::max(0.f, tool.leadInMm));
	const float dirUp = (tool.toolUpZ >= downZ) ? 1.f : -1.f;
	const float h = std::min(std::max(0.f, tool.leadHeightMm), std::abs(tool.toolUpZ - downZ));
	return dirUp * h * leadCurve01(std::clamp(s / L, 0.f, 1.f), std::max(1.f, tool.leadCurvePow));
}

/** @brief Z offset of the lift-off curve @p s mm after the climb start (0..leadOutMm). */
inline float leadOutClimbOffsetZ(const ecs::CToolSettings& tool, float downZ, float s) {
	const float L = std::max(1e-4f, std::max(0.f, tool.leadOutMm));
	const float dirUp = (tool.toolUpZ >= downZ) ? 1.f : -1.f;
	const float h = std::min(std::max(0.f, tool.leadHeightMm), std::abs(tool.toolUpZ - downZ));
	return dirUp * h * leadCurve01(std::clamp(s / L, 0.f, 1.f), std::max(1.f, tool.leadCurvePow));
}

/**
 * @brief Combined overlap Z offset at stroke arc-length @p dist.
 * @details Still descending inside the start zone (dist < landLate) and already
 * climbing inside the end zone (dist > strokeLen − liftEarly).
 */
inline float leadOverlapOffsetZAt(const ecs::CToolSettings& tool, float downZ, float dist,
								  float strokeLen, float landLate, float liftEarly) {
	float off = 0.f;
	if (landLate > 1e-4f && dist < landLate) {
		off += leadInDropOffsetZ(tool, downZ, landLate - dist);
	}
	if (liftEarly > 1e-4f && dist > strokeLen - liftEarly) {
		off += leadOutClimbOffsetZ(tool, downZ, dist - (strokeLen - liftEarly));
	}
	return off;
}

// ── Polyline arc-length helpers (machine mm) ─────────────────────────────────

inline float polylineLength(const std::vector<glm::vec2>& pts) {
	float total = 0.f;
	for (size_t i = 1; i < pts.size(); ++i) {
		total += glm::length(pts[i] - pts[i - 1]);
	}
	return total;
}

/** @brief Point at arc-length @p s along @p pts, clamped to the polyline. */
inline glm::vec2 pointAtArcLength(const std::vector<glm::vec2>& pts, float s) {
	if (pts.empty()) {
		return {};
	}
	if (pts.size() == 1 || s <= 0.f) {
		return pts.front();
	}
	float remaining = s;
	for (size_t i = 1; i < pts.size(); ++i) {
		const glm::vec2 d = pts[i] - pts[i - 1];
		const float seg = glm::length(d);
		if (remaining <= seg || i + 1 == pts.size()) {
			const float t = seg > 1e-9f ? std::clamp(remaining / seg, 0.f, 1.f) : 1.f;
			return pts[i - 1] + d * t;
		}
		remaining -= seg;
	}
	return pts.back();
}

/**
 * @brief The stretch of @p pts between arc-lengths @p s0 and @p s1.
 * @details Endpoints are interpolated, interior vertices kept, so a curved
 * stroke stays curved. Returns fewer than 2 points for an empty range.
 */
inline std::vector<glm::vec2> subPolyline(const std::vector<glm::vec2>& pts, float s0, float s1) {
	std::vector<glm::vec2> out;
	if (pts.size() < 2 || s1 <= s0 + 1e-6f) {
		return out;
	}
	out.push_back(pointAtArcLength(pts, s0));
	float dist = 0.f;
	for (size_t i = 1; i < pts.size(); ++i) {
		dist += glm::length(pts[i] - pts[i - 1]);
		if (dist <= s0 + 1e-4f) {
			continue;
		}
		if (dist >= s1 - 1e-4f) {
			break;
		}
		out.push_back(pts[i]);
	}
	out.push_back(pointAtArcLength(pts, s1));
	return out;
}

/**
 * @brief Travel direction at the START of a stroke, averaged over a short arc.
 * @details Looking ahead keeps a degenerate first segment from sending the
 * lead-in off along a noisy chord.
 */
inline glm::vec2 polylineTangentAtStart(const std::vector<glm::vec2>& pts, float lookMm = 2.f) {
	if (pts.size() < 2) {
		return {1.f, 0.f};
	}
	const float total = polylineLength(pts);
	if (total < 1e-6f) {
		return {1.f, 0.f};
	}
	const glm::vec2 a = pts.front();
	const glm::vec2 b = pointAtArcLength(pts, std::clamp(lookMm, 1e-3f, total));
	glm::vec2 d = b - a;
	if (glm::dot(d, d) < 1e-10f) {
		for (size_t i = 1; i < pts.size(); ++i) {
			d = pts[i] - pts[i - 1];
			if (glm::dot(d, d) >= 1e-10f) {
				break;
			}
		}
	}
	return unitOrFallback(d);
}

/** @brief Travel direction at the END of a stroke, averaged over a short arc back. */
inline glm::vec2 polylineTangentAtEnd(const std::vector<glm::vec2>& pts, float lookMm = 2.f) {
	if (pts.size() < 2) {
		return {1.f, 0.f};
	}
	const float total = polylineLength(pts);
	if (total < 1e-6f) {
		return {1.f, 0.f};
	}
	const float back = std::clamp(lookMm, 1e-3f, total);
	const glm::vec2 a = pointAtArcLength(pts, std::max(0.f, total - back));
	glm::vec2 d = pts.back() - a;
	if (glm::dot(d, d) < 1e-10f) {
		for (size_t i = pts.size(); i-- > 1;) {
			d = pts[i] - pts[i - 1];
			if (glm::dot(d, d) >= 1e-10f) {
				break;
			}
		}
	}
	return unitOrFallback(d);
}

// ── Lead curve sampling ──────────────────────────────────────────────────────

/**
 * @brief Max segments a lead curve may be split into.
 * @details leadSteps remains the feed-easing subdivision count too; for the
 * curve itself it is only a ceiling. Quality comes from leadTolMm.
 */
inline int leadMaxSteps(const ecs::CToolSettings& tool) {
	return std::max(1, tool.leadSteps);
}

inline float leadTolEffective(const ecs::CToolSettings& tool) {
	return std::max(1e-4f, tool.leadTolMm);
}

/**
 * @brief Sample a lead-curve span by remaining-to-touchdown distance x.
 * @details z = h·(x/L)^p. Returns x values from @p xStart down to @p xEnd
 * (inclusive), spaced so consecutive chords stay within @p tol of the curve.
 * A straight ramp (p ≈ 1) collapses to the two endpoints.
 */
inline std::vector<float> sampleLeadX(float L, float h, float p, float xStart, float xEnd,
									  float tol, int maxSteps) {
	std::vector<float> xs;
	if (xStart < xEnd - 1e-6f) {
		return xs;
	}
	L = std::max(1e-4f, L);
	p = std::max(1.f, p);
	tol = std::max(1e-6f, tol);
	maxSteps = std::max(1, maxSteps);

	const auto zAt = [&](float x) {
		return h * leadCurve01(std::clamp(x / L, 0.f, 1.f), p);
	};

	if (p <= 1.f + 1e-4f || std::abs(h) <= 1e-4f || xStart - xEnd <= 1e-4f) {
		xs.push_back(xStart);
		if (xStart - xEnd > 1e-4f) {
			xs.push_back(xEnd);
		}
		return xs;
	}

	const auto chordOk = [&](float xa, float xb) {
		const float za = zAt(xa);
		const float zb = zAt(xb);
		const float xm = 0.5f * (xa + xb);
		const float zm = zAt(xm);
		// Parameterise by arc-along = -x so the span runs forward in time.
		const float alongA = -xa;
		const float alongB = -xb;
		const float alongM = -xm;
		const float dx = alongB - alongA;
		const float dz = zb - za;
		const float len2 = dx * dx + dz * dz;
		if (len2 < 1e-12f) {
			return std::abs(zm - za) <= tol;
		}
		const float t = std::clamp(((alongM - alongA) * dx + (zm - za) * dz) / len2, 0.f, 1.f);
		const float cx = alongA + dx * t;
		const float cz = za + dz * t;
		const float ex = alongM - cx;
		const float ez = zm - cz;
		return (ex * ex + ez * ez) <= tol * tol;
	};

	std::vector<std::pair<float, float>> stack;
	stack.push_back({xStart, xEnd});
	xs.push_back(xStart);
	int segments = 0;
	while (!stack.empty() && segments < maxSteps) {
		const auto [a, b] = stack.back();
		stack.pop_back();
		if (chordOk(a, b) || segments + 1 >= maxSteps || a - b < 1e-4f) {
			xs.push_back(b);
			++segments;
		} else {
			const float m = 0.5f * (a + b);
			stack.push_back({m, b});
			stack.push_back({a, m});
		}
	}
	if (xs.empty() || std::abs(xs.back() - xEnd) > 1e-4f) {
		xs.push_back(xEnd);
	}
	return xs;
}

/**
 * @brief Sample a lead-out span by distance-since-climb-start s (ascending).
 * @details z = h·(s/L)^p — the mirror of sampleLeadX. Same collapse rules.
 */
inline std::vector<float> sampleLeadS(float L, float h, float p, float sStart, float sEnd,
									  float tol, int maxSteps) {
	// Map onto sampleLeadX's descending frame: x = L - s keeps z identical.
	const auto xs = sampleLeadX(L, h, p, L - sStart, L - sEnd, tol, maxSteps);
	std::vector<float> ss;
	ss.reserve(xs.size());
	for (float x : xs) {
		ss.push_back(L - x);
	}
	return ss;
}

/**
 * @brief XY length reserved for the diagonal drop into hover / climb out of it.
 * @details Matches the hover height so a free approach is about 45°, keeping
 * most of a long hop at safe Z (paint jar / obstacles stay cleared).
 */
inline float leadApproachMm(const ecs::CToolSettings& tool) {
	return leadHoverHeightMm(tool);
}

/**
 * @brief Point where the safe-Z hop ends and the diagonal into hover begins.
 * @details When the hop is shorter than the approach budget the whole hop is
 * the diagonal — @p from is returned.
 */
inline glm::vec2 leadApproachPoint(glm::vec2 from, glm::vec2 entry, float approachMm) {
	const glm::vec2 delta = entry - from;
	const float travel = glm::length(delta);
	if (travel <= approachMm + 1e-4f || approachMm <= 1e-4f) {
		return from;
	}
	return entry - (delta / travel) * approachMm;
}

/**
 * @brief Point where the climb out of hover reaches safe Z, aimed at @p toward.
 * @details Mirror of @ref leadApproachPoint on the lift side: the last stretch of
 * the climb already travels toward the next entry. Standing still in XY for that
 * whole climb leaves a spike at the tip of the overshoot which the hop then has
 * to double back from. Falls back to @p lift when the hop is shorter than the
 * budget, so a tight pair of strokes keeps the plain vertical lift.
 */
inline glm::vec2 leadDepartPoint(glm::vec2 lift, glm::vec2 toward, float departMm) {
	const glm::vec2 delta = toward - lift;
	const float travel = glm::length(delta);
	if (travel <= departMm + 1e-4f || departMm <= 1e-4f) {
		return lift;
	}
	return lift + (delta / travel) * departMm;
}

// ── Travel fillet (G17 hop corners) ──────────────────────────────────────────

/**
 * @brief Circular fillet replacing a sharp XY corner at safe Z.
 * @details @ref tin points into the corner, @ref tout points out of it. Both
 * unit. Trim lengths are clamped to the available run on each leg so a fillet
 * never eats a stroke endpoint.
 */
struct TravelFillet {
	bool ok = false;
	glm::vec2 arcStart{0.f};
	glm::vec2 arcEnd{0.f};
	glm::vec2 center{0.f};
	float radius = 0.f;
	bool clockwise = false;
};

inline TravelFillet fitTravelFillet(glm::vec2 corner, glm::vec2 tin, glm::vec2 tout, float radius,
									float maxTrimIn, float maxTrimOut) {
	TravelFillet f;
	const float R = std::max(0.f, radius);
	if (R < 1e-4f) {
		return f;
	}
	tin = unitOrFallback(tin);
	tout = unitOrFallback(tout);
	const float cross = tin.x * tout.y - tin.y * tout.x;
	const float dot = std::clamp(glm::dot(tin, tout), -1.f, 1.f);
	// Nearly straight or a hairpin — skip; the arc would be useless or huge.
	if (std::abs(cross) < 1e-4f || dot > 0.999f || dot < -0.985f) {
		return f;
	}
	const glm::vec2 u = -tin; // leave-corner sense of the incoming leg
	const float alpha = std::acos(std::clamp(glm::dot(u, tout), -1.f, 1.f));
	if (alpha < 1e-3f || alpha > 3.0f) {
		return f;
	}
	const float maxTrim = std::min(maxTrimIn, maxTrimOut);
	if (maxTrim < 1e-4f) {
		return f;
	}
	// Shrink the radius when the hop is too short for the requested R, so a
	// fillet still lands rather than disappearing on tight corners.
	float trim = R / std::tan(0.5f * alpha);
	float useR = R;
	if (trim > maxTrim) {
		useR = maxTrim * std::tan(0.5f * alpha);
		// A hop that doubles back needs many times the radius in run before an
		// arc fits. Shrinking that far is not a rounding any more, so leave the
		// corner sharp instead of spending the legs on a speck of an arc.
		if (useR < 0.2f * R) {
			return f;
		}
		trim = maxTrim;
	}

	f.arcStart = corner + u * trim;
	f.arcEnd = corner + tout * trim;
	f.radius = useR;
	f.clockwise = cross < 0.f;
	// Centre sits on the inside of the turn, perpendicular to the ARRIVAL leg at
	// arcStart: left of tin turning CCW, right turning CW. Mirroring it across
	// that leg leaves arcEnd off the circle, which a controller rejects as a
	// start/end radius mismatch.
	const glm::vec2 perp = f.clockwise ? glm::vec2(tin.y, -tin.x) : glm::vec2(-tin.y, tin.x);
	f.center = f.arcStart + perp * useR;
	f.ok = true;
	return f;
}

/**
 * @brief Append a tessellated hop fillet at height @p z (skips duplicate arcStart).
 * @details Matches the chord count G-code preview uses for Toolpath 3D.
 */
inline void appendFilletPoints3D(std::vector<glm::vec3>& out, const TravelFillet& fillet, float z) {
	if (!fillet.ok) {
		return;
	}
	if (out.empty() || glm::length(glm::vec2(out.back()) - fillet.arcStart) > 1e-4f) {
		out.emplace_back(fillet.arcStart.x, fillet.arcStart.y, z);
	}
	constexpr float kPi = 3.14159265358979323846f;
	const glm::vec2 r0 = fillet.arcStart - fillet.center;
	const glm::vec2 r1 = fillet.arcEnd - fillet.center;
	float delta = std::atan2(r1.y, r1.x) - std::atan2(r0.y, r0.x);
	if (fillet.clockwise) {
		if (delta > 0.f) {
			delta -= 2.f * kPi;
		}
	} else if (delta < 0.f) {
		delta += 2.f * kPi;
	}
	const int steps = std::clamp(static_cast<int>(std::ceil(std::abs(delta) / 0.25f)), 2, 24);
	const float a0 = std::atan2(r0.y, r0.x);
	for (int i = 1; i < steps; ++i) {
		const float a = a0 + delta * static_cast<float>(i) / static_cast<float>(steps);
		out.emplace_back(fillet.center.x + std::cos(a) * fillet.radius,
						 fillet.center.y + std::sin(a) * fillet.radius, z);
	}
	out.emplace_back(fillet.arcEnd.x, fillet.arcEnd.y, z);
}

// ── XYZ preview paths ────────────────────────────────────────────────────────
// Machine-mm XYZ polylines matching the phases the emitter produces, so a 3D
// preview shows exactly what the tool does.

/** @brief Lead XYZ path plus the index range that runs at draw feed. */
struct LeadPreview3D {
	std::vector<glm::vec3> points;
	size_t curveFirst = 0; ///< First point index belonging to the tangential curve
	size_t curveLast = 0;  ///< Last point index belonging to the tangential curve
};

/**
 * @brief Safe-Z spur + hop fillet after a square retract (Smooth Leads off).
 * @details Extends past @p end along @p dir by travelFilletMm so the corner has
 * trim room, then rounds toward @p nextEntry. Points are machine XYZ at toolUpZ.
 * First point is @p end; last is the fillet tip (or @p end when nothing applies).
 */
inline LeadPreview3D previewSquareHopFillet3D(const ecs::CToolSettings& tool, glm::vec2 end,
											  glm::vec2 dir, glm::vec2 nextEntry) {
	LeadPreview3D out;
	const float safeZ = tool.toolUpZ;
	out.points.emplace_back(end.x, end.y, safeZ);
	out.curveFirst = 0;
	out.curveLast = 0;
	if (tool.travelFilletMm <= 1e-4f) {
		return out;
	}
	const glm::vec2 d = unitOrFallback(dir);
	const float spur = tool.travelFilletMm;
	const glm::vec2 lift = end + d * spur;
	const float travelOut = glm::length(nextEntry - lift);
	if (travelOut < 1e-4f) {
		return out;
	}
	const TravelFillet fillet =
		fitTravelFillet(lift, d, unitOrFallback(nextEntry - lift), tool.travelFilletMm, spur,
						travelOut * 0.45f);
	if (!fillet.ok) {
		return out;
	}
	appendFilletPoints3D(out.points, fillet, safeZ);
	return out;
}

/**
 * @brief Lead-in as XYZ: hop at toolUpZ → diagonal into hover → curve to touchdown.
 * @param strokePath Optional stroke polyline so the overlap stretch follows the
 * real curve instead of a straight chord. Touchdown is the LAST point.
 * @param leadScale Hop compensation from @ref leadHopShrink, applied to the set
 * lead length. Everything downstream reads the scaled length, so the curve, the
 * overlap clamp and the entry point stay one consistent shape.
 */
inline LeadPreview3D previewLeadInPath3D(const ecs::CToolSettings& tool, glm::vec2 from,
										 glm::vec2 start, glm::vec2 dir,
										 const std::vector<glm::vec2>* strokePath = nullptr,
										 float leadScale = 1.f) {
	const float safeZ = tool.toolUpZ;
	const float downZ = tool.toolDownZ;
	// Hover height rides the same scale as the length, so a shortened lead keeps
	// the landing angle it was authored with instead of steepening into a drop.
	const float s = std::clamp(leadScale, 0.f, 1.f);
	const float hoverZ = leadHoverZ(tool, downZ, s);
	const float L = std::max(0.f, tool.leadInMm) * s;
	const float p = std::max(1.f, tool.leadCurvePow);
	const float tol = leadTolEffective(tool);
	const int maxSteps = leadMaxSteps(tool);
	const glm::vec2 d = unitOrFallback(dir);
	const float pathLen =
		(strokePath && strokePath->size() >= 2) ? polylineLength(*strokePath) : 1e9f;
	const float o = std::min(leadOverlapInEffective(tool, pathLen), L);
	const float pre = L - o;
	const bool usePath = strokePath && strokePath->size() >= 2 && o > 1e-4f;
	const glm::vec2 touch = usePath ? pointAtArcLength(*strokePath, o) : start + d * o;
	const glm::vec2 entry = start - d * pre;
	// The approach budget spans safe Z down to hover, not the lead: it stays put
	// when the lead shrinks, and it is travel toward the entry either way.
	const glm::vec2 approach = leadApproachPoint(from, entry, leadApproachMm(tool));

	LeadPreview3D out;
	out.points.reserve(static_cast<size_t>(maxSteps) * 2 + 6);

	out.points.emplace_back(from.x, from.y, safeZ);
	if (glm::length(approach - from) > 1e-4f) {
		out.points.emplace_back(approach.x, approach.y, safeZ);
	}
	out.points.emplace_back(entry.x, entry.y, hoverZ);
	// Curve samples start after entry; segments ending at i >= curveFirst are draw feed.
	out.curveFirst = out.points.size();

	const float h = hoverZ - downZ;
	if (pre > 1e-4f) {
		const auto xs = sampleLeadX(L, h, p, L, o, tol, maxSteps);
		for (size_t i = 1; i < xs.size(); ++i) {
			const float xrem = xs[i];
			const glm::vec2 pxy = start - d * (xrem - o);
			out.points.emplace_back(pxy.x, pxy.y, downZ + h * leadCurve01(xrem / L, p));
		}
	}
	if (o > 1e-4f) {
		const auto xs = sampleLeadX(L, h, p, o, 0.f, tol, maxSteps);
		for (size_t i = 1; i < xs.size(); ++i) {
			const float xrem = xs[i];
			const float s = o - xrem;
			const glm::vec2 pxy = usePath ? pointAtArcLength(*strokePath, s) : start + d * s;
			out.points.emplace_back(pxy.x, pxy.y, downZ + h * leadCurve01(xrem / L, p));
		}
	}
	if (pre <= 1e-4f && o <= 1e-4f) {
		out.points.emplace_back(touch.x, touch.y, downZ);
	} else if (!out.points.empty()) {
		out.points.back() = glm::vec3(touch.x, touch.y, downZ);
	}
	out.curveLast = out.points.size() - 1;
	return out;
}

/**
 * @brief Lead-out as XYZ: curve up from the climb start → diagonal climb to toolUpZ.
 * @details Climb start is the FIRST point; it sits leadOverlapMm before @p end.
 * When @p nextEntry is set and travelFilletMm > 0, the path stops short of the
 * geometric lift so a G17 fillet can take the corner at safe Z; without a fillet
 * the climb above hover slants toward @p nextEntry instead of going straight up.
 * @param leadScale Hop compensation from @ref leadHopShrink.
 */
inline LeadPreview3D previewLeadOutPath3D(const ecs::CToolSettings& tool, glm::vec2 end,
										  glm::vec2 dir,
										  const std::vector<glm::vec2>* strokePath = nullptr,
										  const glm::vec2* nextEntry = nullptr,
										  float leadScale = 1.f) {
	const float safeZ = tool.toolUpZ;
	const float downZ = tool.toolDownZ;
	// Hover height rides the same scale as the length — see previewLeadInPath3D.
	const float s = std::clamp(leadScale, 0.f, 1.f);
	const float hoverZ = leadHoverZ(tool, downZ, s);
	const float L = std::max(0.f, tool.leadOutMm) * s;
	const float p = std::max(1.f, tool.leadCurvePow);
	const float tol = leadTolEffective(tool);
	const int maxSteps = leadMaxSteps(tool);
	const glm::vec2 d = unitOrFallback(dir);
	const float pathLen =
		(strokePath && strokePath->size() >= 2) ? polylineLength(*strokePath) : 1e9f;
	const float e = std::min(leadOverlapOutEffective(tool, pathLen), L);
	const float post = L - e;
	const bool usePath = strokePath && strokePath->size() >= 2 && e > 1e-4f;
	const glm::vec2 climbStart =
		usePath ? pointAtArcLength(*strokePath, std::max(0.f, pathLen - e)) : end - d * e;
	const glm::vec2 lift = end + d * post;

	float endTrim = 0.f;
	TravelFillet fillet;
	if (nextEntry && tool.travelFilletMm > 1e-4f) {
		const glm::vec2 tout = unitOrFallback(*nextEntry - lift);
		const float travelOut = glm::length(*nextEntry - lift);
		fillet = fitTravelFillet(lift, d, tout, tool.travelFilletMm, post * kFilletLeadTrimFrac,
								 travelOut * kFilletLeadTrimFrac);
		if (fillet.ok) {
			endTrim = glm::length(lift - fillet.arcStart);
		}
	}
	const glm::vec2 clearAt = lift - d * endTrim;

	LeadPreview3D out;
	out.points.reserve(static_cast<size_t>(maxSteps) * 2 + 4);
	out.points.emplace_back(climbStart.x, climbStart.y, downZ);
	out.curveFirst = 0;

	const float h = hoverZ - downZ;
	if (e > 1e-4f) {
		const auto ss = sampleLeadS(L, h, p, 0.f, e, tol, maxSteps);
		for (size_t i = 1; i < ss.size(); ++i) {
			const float s = ss[i];
			const glm::vec2 pxy =
				usePath ? pointAtArcLength(*strokePath, std::max(0.f, pathLen - e) + s)
						: climbStart + d * s;
			out.points.emplace_back(pxy.x, pxy.y, downZ + h * leadCurve01(s / L, p));
		}
	}
	if (post > 1e-4f) {
		const float sEnd = std::max(e, L - endTrim);
		const auto ss = sampleLeadS(L, h, p, e, sEnd, tol, maxSteps);
		for (size_t i = 1; i < ss.size(); ++i) {
			const float s = ss[i];
			const glm::vec2 pxy = end + d * (s - e);
			out.points.emplace_back(pxy.x, pxy.y, downZ + h * leadCurve01(s / L, p));
		}
	}
	out.curveLast = out.points.size() - 1;
	// A fillet already takes the corner at safe Z, so climb straight up at its
	// start; otherwise slant the climb toward the next entry so the lift arches
	// away instead of spiking over the lift point.
	const glm::vec2 topAt = (!fillet.ok && nextEntry)
								? leadDepartPoint(lift, *nextEntry, leadApproachMm(tool))
								: clearAt;
	out.points.emplace_back(topAt.x, topAt.y, safeZ);
	appendFilletPoints3D(out.points, fillet, safeZ);
	return out;
}

// ── Lead-aware bounds ────────────────────────────────────────────────────────

/** @brief XY length of the lead-in that extends OUTSIDE the stroke start. */
inline float leadInOutsideMm(const ecs::CToolSettings& tool, float strokeLenMm) {
	if (!leadInEnabled(tool)) {
		return 0.f;
	}
	return std::max(0.f, tool.leadInMm - leadOverlapInEffective(tool, strokeLenMm));
}

/** @brief XY length of the lead-out that extends OUTSIDE the stroke end. */
inline float leadOutOutsideMm(const ecs::CToolSettings& tool, float strokeLenMm) {
	if (!leadOutEnabled(tool)) {
		return 0.f;
	}
	return std::max(0.f, tool.leadOutMm - leadOverlapOutEffective(tool, strokeLenMm));
}

} // namespace plot
} // namespace rigkit
