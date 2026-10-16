#pragma once

#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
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

/** @brief Copy of @p tool with Travel Fillet set to @p radiusMm for one hop. */
inline ecs::CToolSettings withTravelFilletMm(const ecs::CToolSettings& tool, float radiusMm) {
	ecs::CToolSettings t = tool;
	t.travelFilletMm = std::max(0.f, radiusMm);
	return t;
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
 * to the paper at touchdown - the tool lands moving along the stroke.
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

/** @brief Ease-in / ease-out lengths after the short-stroke shrink. */
inline void easeWindowsMm(const ecs::CToolSettings& tool, float strokeLenMm, float& inMm,
						  float& outMm) {
	inMm = std::max(0.f, tool.easeInMm);
	outMm = std::max(0.f, tool.easeOutMm);
	if (strokeLenMm > 1e-4f && inMm + outMm > strokeLenMm) {
		const float s = strokeLenMm / (inMm + outMm);
		inMm *= s;
		outMm *= s;
	}
}

/**
 * @brief Split points in (fromMm, toMm] so a long G1 does not wear ease-out F
 * for the whole run. Cruise stays one move; only the ease windows are stepped.
 */
inline void appendDrawFeedBreaks(const ecs::CToolSettings& tool, float fromMm, float toMm,
								 float strokeLenMm, std::vector<float>& dists) {
	if (toMm <= fromMm + 1e-6f) {
		return;
	}
	if (!tool.feedEasing) {
		dists.push_back(toMm);
		return;
	}
	float inMm = 0.f;
	float outMm = 0.f;
	easeWindowsMm(tool, strokeLenMm, inMm, outMm);
	const int steps = std::max(2, tool.leadSteps);
	const float out0 = std::max(0.f, strokeLenMm - outMm);

	auto push = [&](float d) {
		d = std::min(d, toMm);
		if (d > fromMm + 1e-6f && (dists.empty() || d > dists.back() + 1e-6f)) {
			dists.push_back(d);
		}
	};
	auto zone = [&](float z0, float z1) {
		const float a = std::max(fromMm, z0);
		const float b = std::min(toMm, z1);
		if (b <= a + 1e-6f) {
			return;
		}
		const float span = std::max(1e-4f, z1 - z0);
		const int n = std::clamp(
			static_cast<int>(std::ceil(static_cast<float>(steps) * (b - a) / span)), 1, steps);
		for (int i = 1; i <= n; ++i) {
			push(a + (b - a) * (static_cast<float>(i) / static_cast<float>(n)));
		}
	};

	zone(0.f, inMm);
	if (toMm > inMm && fromMm < out0) {
		push(std::min(toMm, out0));
	}
	zone(out0, strokeLenMm);
	push(toMm);
}

/**
 * @brief Programmed draw feed (mm/min) with optional sine ease at both ends.
 * @param distFromStart Arc-length along the tool-down path (mm).
 * @param distFromEnd Remaining arc-length to the stroke end (mm).
 * @param strokeLenMm Total stroke length - shrinks the windows on short strokes.
 */
inline float easedDrawFeed(const ecs::CToolSettings& tool, float distFromStart, float distFromEnd,
						   float strokeLenMm) {
	const float drawF = std::max(1.f, tool.drawSpeed);
	if (!tool.feedEasing) {
		return drawF;
	}

	float inMm = 0.f;
	float outMm = 0.f;
	easeWindowsMm(tool, strokeLenMm, inMm, outMm);
	const float minFrac = std::clamp(tool.easeMinFeedFrac, 0.05f, 1.f);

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

	float inMm = 0.f;
	float outMm = 0.f;
	easeWindowsMm(tool, travelLenMm, inMm, outMm);
	const float minFrac = std::clamp(tool.easeMinFeedFrac, 0.05f, 1.f);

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
	return std::max(1, static_cast<int>(std::lround(
						   easedDrawFeed(tool, distFromStart, distFromEnd, strokeLenMm))));
}

inline int easedTravelFeedInt(const ecs::CToolSettings& tool, float distFromStart,
							  float distFromEnd, float travelLenMm) {
	return std::max(1, static_cast<int>(std::lround(
						   easedTravelFeed(tool, distFromStart, distFromEnd, travelLenMm))));
}

/**
 * @brief Plunger step and GRBL F for one drawn move of XY length @p xyLenMm.
 * @details Even keeps paint per mm (`dA` from cruise `drawSpeed`). Steady holds
 * plunger mm/s (`dA` from the local XY feed). F is the combined XYZ+A length
 * per minute so the head still travels at @p fxy. Zero extrude speed returns
 * `dA` 0 and the uncompensated feed.
 */
struct ExtrudeStep {
	float dA = 0.f;
	int feed = 1;
};

/** @brief True when the plunger is on. None or zero speed leaves the axis out of G-code. */
inline bool extrudeEnabled(const ecs::CToolSettings& tool) {
	return tool.extrudeAxis != static_cast<int>(ecs::ExtrudeAxis::None) &&
		   tool.extrudeSpeedMmS != 0.f;
}

/** @brief Clamp a plunger mm/s to Max Speed. 0 Max Speed leaves @p speedMmS. */
inline float clampAxisSpeed(const ecs::CToolSettings& tool, float speedMmS) {
	const float cap = std::max(0.f, tool.axisMaxMmS);
	if (cap == 0.f) {
		return speedMmS;
	}
	return std::clamp(speedMmS, -cap, cap);
}

/** @brief mm before the end where retract begins. */
inline float retractStartBeforeEndMm(const ecs::CToolSettings& tool) {
	return std::max(0.f, tool.retractStartMm);
}

/** @brief mm before the end where retract finishes and coast starts. */
inline float retractFinishBeforeEndMm(const ecs::CToolSettings& tool) {
	return std::clamp(tool.retractFinishMm, 0.f, retractStartBeforeEndMm(tool));
}

/** @brief True when retract runs over a non-zero start-to-finish window. */
inline bool retractEnabled(const ecs::CToolSettings& tool) {
	return extrudeEnabled(tool) && tool.retractMm != 0.f &&
		   retractStartBeforeEndMm(tool) > retractFinishBeforeEndMm(tool);
}

/** @brief Derived plunger mm/s that finishes retractMm between Start and Finish. */
inline float retractRateMmS(const ecs::CToolSettings& tool) {
	const float windowMm = retractStartBeforeEndMm(tool) - retractFinishBeforeEndMm(tool);
	const float windowS = windowMm * 60.f / std::max(1.f, tool.drawSpeed);
	if (windowS <= 1e-6f) {
		return 0.f;
	}
	return clampAxisSpeed(tool, tool.retractMm / windowS);
}

/** @brief Fast plunger mm/s for the kickstart burst. Uses Max Speed when set. */
inline float kickstartRateMmS(const ecs::CToolSettings& tool) {
	if (tool.kickstartMm == 0.f) {
		return 0.f;
	}
	const float sign = (tool.kickstartMm > 0.f) ? 1.f : -1.f;
	const float cap = std::max(0.f, tool.axisMaxMmS);
	if (cap > 0.f) {
		return sign * cap;
	}
	return sign * std::max(5.f, std::abs(tool.extrudeSpeedMmS) * 4.f);
}

/** @brief XY length that consumes @p kickMm at the kickstart rate (Even). */
inline float kickstartXyMm(const ecs::CToolSettings& tool, float kickMm) {
	const float rate = std::abs(kickstartRateMmS(tool));
	if (rate <= 1e-6f || std::abs(kickMm) <= 1e-6f) {
		return 0.f;
	}
	return std::abs(kickMm) * std::max(1.f, tool.drawSpeed) / (rate * 60.f);
}

/** @brief Arc-length where the plunger switches from extrude to retract. */
inline float retractStartDist(const ecs::CToolSettings& tool, float strokeLenMm) {
	return std::max(0.f, strokeLenMm - retractStartBeforeEndMm(tool));
}

/** @brief Arc-length where retract is done and the rest of the stroke coasts. */
inline float retractCoastDist(const ecs::CToolSettings& tool, float strokeLenMm) {
	return std::max(0.f, strokeLenMm - retractFinishBeforeEndMm(tool));
}

inline ExtrudeStep extrudeStepAt(const ecs::CToolSettings& tool, float xyLenMm, float fxy,
								 float speedMmS, bool even) {
	const float Fxy = std::max(1.f, fxy);
	ExtrudeStep out;
	out.feed = std::max(1, static_cast<int>(std::lround(Fxy)));
	if (speedMmS == 0.f || xyLenMm <= 1e-6f) {
		return out;
	}
	const float Va = speedMmS * 60.f;
	out.dA = even ? xyLenMm * Va / std::max(1.f, tool.drawSpeed) : xyLenMm * Va / Fxy;
	out.feed = std::max(
		1, static_cast<int>(std::lround(Fxy * std::hypot(xyLenMm, std::abs(out.dA)) / xyLenMm)));
	return out;
}

inline ExtrudeStep extrudeStep(const ecs::CToolSettings& tool, float xyLenMm, float fxy) {
	return extrudeStepAt(tool, xyLenMm, fxy, clampAxisSpeed(tool, tool.extrudeSpeedMmS),
						 tool.extrudeMode != static_cast<int>(ecs::ExtrudeMode::Steady));
}

/** @brief Retract window: derived mm/s (Steady) so retractMm finishes by Finish. */
inline ExtrudeStep retractStep(const ecs::CToolSettings& tool, float xyLenMm, float fxy) {
	return extrudeStepAt(tool, xyLenMm, fxy, retractRateMmS(tool), false);
}

/** @brief True when corner extrusion ease is on. */
inline bool cornerExtrudeEnabled(const ecs::CToolSettings& tool) {
	return extrudeEnabled(tool) && tool.cornerEnabled && tool.cornerDistanceMm > 0.f;
}

/** @brief Turning angle at a vertex: 0 = straight, 180 = reverse. */
inline float turningAngleDeg(glm::vec2 incoming, glm::vec2 outgoing) {
	const float d =
		std::clamp(glm::dot(unitOrFallback(incoming), unitOrFallback(outgoing)), -1.f, 1.f);
	constexpr float kRad2Deg = 180.f / 3.14159265358979323846f;
	return std::acos(d) * kRad2Deg;
}

/** @brief Extrude scale for a turn: cruise at From, cornerExtrudeMmS / cruise at To. */
inline float cornerAngleScale(const ecs::CToolSettings& tool, float turnDeg) {
	const float cruise = tool.extrudeSpeedMmS;
	if (cruise == 0.f) {
		return 1.f;
	}
	const float from = std::max(0.f, tool.cornerFromDeg);
	const float to = std::max(from, tool.cornerToDeg);
	float t = 0.f;
	if (turnDeg >= to - 1e-4f) {
		t = 1.f;
	} else if (turnDeg > from + 1e-4f) {
		t = (turnDeg - from) / (to - from);
	}
	const float speed = cruise + (tool.cornerExtrudeMmS - cruise) * t;
	return speed / cruise;
}

/** @brief Interior vertex where the plunger eases: arc-length and scale at the kink. */
struct CornerCut {
	float dist = 0.f;
	float scale = 1.f;
};

/** @brief Interior turns of @p stroke that sit at or above Corner From. */
inline std::vector<CornerCut> strokeCornerCuts(const ecs::CToolSettings& tool,
											   const std::vector<glm::vec2>& stroke) {
	std::vector<CornerCut> out;
	if (!cornerExtrudeEnabled(tool) || stroke.size() < 3) {
		return out;
	}
	float dist = 0.f;
	for (size_t i = 1; i + 1 < stroke.size(); ++i) {
		dist += glm::length(stroke[i] - stroke[i - 1]);
		const float turn = turningAngleDeg(stroke[i] - stroke[i - 1], stroke[i + 1] - stroke[i]);
		const float scale = cornerAngleScale(tool, turn);
		if (std::abs(scale - 1.f) > 1e-4f) {
			out.push_back({dist, scale});
		}
	}
	return out;
}

/** @brief Extrude scale at @p distMm: 1 outside every window, fading to the vertex scale. */
inline float cornerExtrudeScale(const ecs::CToolSettings& tool, const std::vector<CornerCut>& cuts,
								float distMm) {
	if (cuts.empty()) {
		return 1.f;
	}
	const float D = tool.cornerDistanceMm;
	float s = 1.f;
	for (const auto& c : cuts) {
		const float d = std::abs(distMm - c.dist);
		if (d >= D) {
			continue;
		}
		const float t = 1.f - d / D;
		s = std::min(s, 1.f + (c.scale - 1.f) * t);
	}
	return s;
}

/** @brief True when a corner window overlaps (fromMm, toMm]. */
inline bool cornerWindowOverlaps(const std::vector<CornerCut>& cuts, float fromMm, float toMm,
								 float distanceMm) {
	const float D = std::max(0.f, distanceMm);
	for (const auto& c : cuts) {
		if (c.dist + D > fromMm + 1e-4f && c.dist - D < toMm - 1e-4f) {
			return true;
		}
	}
	return false;
}

// ── Heights ──────────────────────────────────────────────────────────────────

/** @brief Effective hover height above tool-down (mm), clamped to the up travel. */
inline float leadHoverHeightMm(const ecs::CToolSettings& tool) {
	return std::min(std::max(0.f, tool.leadHeightMm), std::abs(tool.toolUpZ - tool.toolDownZ));
}

/**
 * @brief Absolute hover Z, leadHeightMm above @p baseZ toward the tool-up side.
 * @details Where the delicate part of the landing begins; toolUpZ itself only
 * clears obstacles and the paint reservoir. Hop compensation shortens a lead's
 * LENGTH only - the hover height stays authored, so a shortened lead steepens
 * into a real curve instead of a long square drop onto a flat glide.
 */
inline float leadHoverZ(const ecs::CToolSettings& tool, float baseZ) {
	const float dirUp = (tool.toolUpZ >= baseZ) ? 1.f : -1.f;
	const float h = std::min(std::max(0.f, tool.leadHeightMm), std::abs(tool.toolUpZ - baseZ));
	return baseZ + dirUp * h;
}

/**
 * @brief Landing angle read-out for the settings UI side-profile.
 * @details Angles come from the real curve derivative (z = h·(x/L)^p), not the
 * chord atan(h/L). entryDeg is the slope leaving hover (x = L); touchDeg is the
 * slope at the paper (x = 0), which is 0° for p > 1 - the tangential kiss. With
 * smooth leads off both are 90°, i.e. a square plunge.
 */
struct LeadAngleInfo {
	bool smooth = false;
	float L = 0.f;		///< lead-in length (mm)
	float h = 0.f;		///< effective hover height (mm)
	float p = 1.f;		///< curve power
	float upSpan = 0.f; ///< |toolUpZ − toolDownZ|
	float entryDeg = 90.f;
	float touchDeg = 90.f;
};

inline LeadAngleInfo leadAngleInfo(const ecs::CToolSettings& tool) {
	LeadAngleInfo info;
	info.L = std::max(0.f, tool.leadInMm);
	info.h = leadHoverHeightMm(tool);
	info.p = std::max(1.f, tool.leadInCurvePow);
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
		info.touchDeg = (info.p > 1.f + 1e-4f) ? 0.f : std::atan2(info.h, info.L) * kRad2Deg;
	}
	return info;
}

// ── Lead overlap ─────────────────────────────────────────────────────────────

/**
 * @brief Shortest a compensated lead may get, as a fraction of its set length.
 * @details Only meaningful while a Travel Fillet can still turn a leftover
 * overshoot onto a hop that mostly continues the lead. The floor is unused when
 * the hop turns away - that overshoot would need a wide XY arc, which loops.
 */
constexpr float kLeadHopFloor = 0.25f;

/**
 * @brief Shrink factor for a lead overshoot that fights the hop to its neighbour.
 * @param leadDir Stroke direction the lead follows - at the end for a lead-out,
 * at the start for a lead-in.
 * @param hopDir Previous stroke end toward next stroke start.
 * @details Keep overshoot only while the hop continues the lead. A hop that
 * turns 90° or more (along = 0) collapses the overshoot fully whenever Hop
 * Compensation is on - c shapes how early that shrink kicks in on partial
 * turns, not a leftover stub on reverse. That leftover was the hook / extra
 * vertex on serpentine hatches. `kLeadHopFloor` is a soft residual only when
 * a fillet is on and the hop still has a forward component.
 */
inline float leadHopShrink(const ecs::CToolSettings& tool, glm::vec2 leadDir, glm::vec2 hopDir) {
	const float c = std::clamp(tool.leadHopCompensation, 0.f, 1.f);
	if (c <= 1e-4f) {
		return 1.f;
	}
	const float along =
		std::clamp(glm::dot(unitOrFallback(leadDir), unitOrFallback(hopDir)), 0.f, 1.f);
	// along^c is 0 on reverse / 90° hops and 1 when the hop continues the lead.
	// Higher c drops faster on partial turns.
	const float shaped = std::pow(along, std::max(1e-3f, c));
	const float floor =
		(tool.travelFilletMm > 1e-4f && along > 1e-4f) ? kLeadHopFloor * along : 0.f;
	return floor + (1.f - floor) * shaped;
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
 * @brief How far a negative Lead Overlap extends the painted run past each end.
 * @details Positive overlap slides the lead curves onto the stroke; negative
 * overlap does the opposite - the mark continues past the authored endpoints
 * so neighbouring strokes meet in the gap. Capped at half the stroke per side.
 */
inline float leadOverlapExtendMm(const ecs::CToolSettings& tool, float strokeLenMm) {
	if (!tool.smoothLeads || tool.leadOverlapMm >= -1e-4f) {
		return 0.f;
	}
	return std::min(-tool.leadOverlapMm, std::max(0.f, strokeLenMm) * 0.5f);
}

// Hop compensation scales the lead's whole XY footprint - standoff AND overlap
// - so a shrunken lead is the authored shape drawn smaller, not a lead whose
// pre-touchdown run got eaten first. Eating the standoff alone turns a heavily
// compensated lead into pure overlap, which rides every wiggle of the stroke
// body while still metres in the air.

/** @brief Overlap the lift-off actually keeps at @p scale. */
inline float leadOverlapOutScaledMm(const ecs::CToolSettings& tool, float scale,
									float strokeLenMm) {
	return leadOverlapOutEffective(tool, strokeLenMm) * std::clamp(scale, 0.f, 1.f);
}

/** @brief Overlap the touchdown actually keeps at @p scale. */
inline float leadOverlapInScaledMm(const ecs::CToolSettings& tool, float scale, float strokeLenMm) {
	return leadOverlapInEffective(tool, strokeLenMm) * std::clamp(scale, 0.f, 1.f);
}

/** @brief How far past the stroke end a lead-out at @p scale leaves the tool. */
inline float leadOutStandoffMm(const ecs::CToolSettings& tool, float scale, float strokeLenMm) {
	if (!leadOutEnabled(tool)) {
		return 0.f;
	}
	const float outside =
		std::max(0.f, tool.leadOutMm) - leadOverlapOutEffective(tool, strokeLenMm);
	return std::max(0.f, outside) * std::clamp(scale, 0.f, 1.f);
}

/** @brief How far before the stroke start a lead-in at @p scale takes the tool. */
inline float leadInStandoffMm(const ecs::CToolSettings& tool, float scale, float strokeLenMm) {
	if (!leadInEnabled(tool)) {
		return 0.f;
	}
	const float outside = std::max(0.f, tool.leadInMm) - leadOverlapInEffective(tool, strokeLenMm);
	return std::max(0.f, outside) * std::clamp(scale, 0.f, 1.f);
}

/** @brief The two leads either side of one hop, and the points they leave behind. */
struct HopLeads {
	float outScale = 1.f; ///< Lead-out scale for the stroke the hop leaves
	float inScale = 1.f;  ///< Lead-in scale for the stroke the hop reaches
	glm::vec2 exit{0.f};  ///< Where the lead-out tops out - the real hop origin
	glm::vec2 entry{0.f}; ///< Where the lead-in starts down - the real hop target
};

/**
 * @brief Settle both leads of a hop against the points the leads themselves make.
 * @details A lead-out ends past its stroke and a lead-in starts before the next,
 * so the hop the tool really flies runs exit to entry, not end to start. Judging
 * the overshoot against the raw endpoints reads the wrong direction and leaves a
 * lead pointing into a hop that turns straight back out of it. Each scale needs
 * the hop and the hop needs both scales, so the pair is settled by iteration.
 *
 * The step is halved each pass because the two fight: a lead that grows swings
 * the hop further away from it, which shrinks it again. Taken whole, that seesaw
 * never lands and the answer depends on how many passes were run.
 * @param dirOut Stroke direction at the end the hop leaves from.
 * @param dirIn Stroke direction at the start the hop arrives at.
 * @param startTakesLead False when the hop ends somewhere no lead-in runs - a
 * plain travel path, which the tool flies to as authored.
 */
inline HopLeads settleHopLeads(const ecs::CToolSettings& tool, glm::vec2 end, glm::vec2 dirOut,
							   float outStrokeLenMm, glm::vec2 start, glm::vec2 dirIn,
							   float inStrokeLenMm, bool startTakesLead = true) {
	HopLeads h;
	h.exit = end;
	h.entry = start;
	const glm::vec2 dOut = unitOrFallback(dirOut);
	const glm::vec2 dIn = unitOrFallback(dirIn);
	const bool wantsIn = startTakesLead && leadInEnabled(tool);
	for (int pass = 0; pass < 8; ++pass) {
		const glm::vec2 hop = unitOrFallback(h.entry - h.exit);
		const float wantOut = leadOutEnabled(tool) ? leadHopShrink(tool, dOut, hop) : 1.f;
		const float wantIn = wantsIn ? leadHopShrink(tool, dIn, hop) : 1.f;
		h.outScale = pass == 0 ? wantOut : 0.5f * (h.outScale + wantOut);
		h.inScale = pass == 0 ? wantIn : 0.5f * (h.inScale + wantIn);
		h.exit = end + dOut * leadOutStandoffMm(tool, h.outScale, outStrokeLenMm);
		h.entry = wantsIn ? start - dIn * leadInStandoffMm(tool, h.inScale, inStrokeLenMm) : start;
	}
	// Two in-line strokes closer than their leads make the exit fly PAST the
	// entry: the hop reverses every pass, the seesaw never lands, and the tool
	// flies forward, doubles back, then forward again - a huge loop. Cap what
	// the two standoffs claim along the end-to-start chord to the gap itself,
	// so the leads may meet but never cross. Standoff is linear in the scale,
	// so capping it is one multiply; the overlap shrinks along with it and the
	// lead stays the authored shape drawn smaller.
	const glm::vec2 chord = start - end;
	const float gap = glm::length(chord);
	const glm::vec2 g = unitOrFallback(chord);
	const float outFrac = std::max(0.f, glm::dot(dOut, g));
	const float inFrac = wantsIn ? std::max(0.f, glm::dot(dIn, g)) : 0.f;
	const float outStand = leadOutStandoffMm(tool, h.outScale, outStrokeLenMm);
	const float inStand = leadInStandoffMm(tool, h.inScale, inStrokeLenMm);
	const float used = outFrac * outStand + inFrac * inStand;
	if (used > gap) {
		const float f = gap / std::max(1e-4f, used);
		if (outFrac > 1e-3f) {
			h.outScale *= f;
		}
		if (inFrac > 1e-3f) {
			h.inScale *= f;
		}
		h.exit = end + dOut * leadOutStandoffMm(tool, h.outScale, outStrokeLenMm);
		h.entry = wantsIn ? start - dIn * leadInStandoffMm(tool, h.inScale, inStrokeLenMm) : start;
	}
	return h;
}

/**
 * @brief Lead-in scale when nothing leads out of the far end of the hop.
 * @details The case after an authored travel path: the tool arrives from wherever
 * the travel left it, so only this lead has a say in the hop. Damped for the same
 * reason as @ref rigkit::plot::settleHopLeads - the lead swings the hop it is
 * judged against.
 */
inline float settleLeadInScale(const ecs::CToolSettings& tool, glm::vec2 from, glm::vec2 start,
							   glm::vec2 dirIn, float strokeLenMm) {
	if (!leadInEnabled(tool)) {
		return 1.f;
	}
	const glm::vec2 dIn = unitOrFallback(dirIn);
	glm::vec2 entry = start;
	float scale = 1.f;
	for (int pass = 0; pass < 8; ++pass) {
		const float want = leadHopShrink(tool, dIn, unitOrFallback(entry - from));
		scale = pass == 0 ? want : 0.5f * (scale + want);
		entry = start - dIn * leadInStandoffMm(tool, scale, strokeLenMm);
	}
	// Same crossing cap as settleHopLeads: an entry behind the arrival point
	// sends the tool backward past where it already stands, then forward again.
	// Standoff is linear in the scale, so the cap is one multiply.
	const glm::vec2 chord = start - from;
	const float gap = glm::length(chord);
	const float inFrac = std::max(0.f, glm::dot(dIn, unitOrFallback(chord)));
	const float used = inFrac * leadInStandoffMm(tool, scale, strokeLenMm);
	if (used > gap) {
		scale *= gap / std::max(1e-4f, used);
	}
	return scale;
}

/**
 * @brief Extra Z above Tool Down at stroke arc-length @p dist.
 * @details Lead-in lands at dist 0 (full Drop). The extra height ramps linearly
 * to 0 over Distance, then holds. Drop or Distance <= 0 is a no-op.
 */
inline float strokeDropOffsetZ(const ecs::CToolSettings& tool, float downZ, float dist) {
	if (tool.strokeDropMm <= 0.f || tool.strokeDropDistanceMm <= 0.f) {
		return 0.f;
	}
	const float dirUp = (tool.toolUpZ >= downZ) ? 1.f : -1.f;
	const float t = 1.f - std::clamp(dist / tool.strokeDropDistanceMm, 0.f, 1.f);
	return dirUp * tool.strokeDropMm * t;
}

/** @brief Landing Z: Tool Down plus the drop at the start of the stroke. */
inline float strokeLandingZ(const ecs::CToolSettings& tool, float downZ) {
	return downZ + strokeDropOffsetZ(tool, downZ, 0.f);
}

/**
 * @brief Z offset of the landing curve @p s mm BEFORE touchdown.
 * @param curveL Lead length the approach used (`leadInMm * inScale`). The
 *        overlap zone may be shorter; @p s is still mm before touchdown.
 * @details Must match emitLeadIn / previewLeadInPath3D: the curve length is
 *        the scaled @p curveL but the hover height stays authored. Evaluating
 *        against full `leadInMm` after a shortened hop dumps the first body
 *        chord several mm below hover at draw feed.
 */
inline float leadInDropOffsetZ(const ecs::CToolSettings& tool, float downZ, float s, float curveL) {
	const float Lfull = std::max(1e-4f, std::max(0.f, tool.leadInMm));
	const float L = curveL > 1e-4f ? curveL : Lfull;
	// Same span emitLeadIn / previewLeadInPath3D use: hover down to the Drop
	// landing, not to Tool Down. Adding strokeDropOffsetZ on top then matches
	// the kiss instead of sitting a Drop below the yellow tip.
	const float hoverZ = leadHoverZ(tool, downZ);
	const float landZ = strokeLandingZ(tool, downZ);
	return (hoverZ - landZ) *
		   leadCurve01(std::clamp(s / L, 0.f, 1.f), std::max(1.f, tool.leadInCurvePow));
}

/** @brief Z offset of the lift-off curve @p s mm after the climb start. */
inline float leadOutClimbOffsetZ(const ecs::CToolSettings& tool, float downZ, float s,
								 float curveL) {
	const float Lfull = std::max(1e-4f, std::max(0.f, tool.leadOutMm));
	const float L = curveL > 1e-4f ? curveL : Lfull;
	const float dirUp = (tool.toolUpZ >= downZ) ? 1.f : -1.f;
	const float h = std::min(std::max(0.f, tool.leadHeightMm), std::abs(tool.toolUpZ - downZ));
	return dirUp * h *
		   leadCurve01(std::clamp(s / L, 0.f, 1.f), std::max(1.f, tool.leadOutCurvePow));
}

/**
 * @brief Combined overlap Z offset at stroke arc-length @p dist.
 * @param leadInCurveL / leadOutCurveL Same scaled lengths emitLeadIn / emitLeadOut
 *        used (`lead*Mm * scale`). Defaults to the unscaled leads.
 */
inline float leadOverlapOffsetZAt(const ecs::CToolSettings& tool, float downZ, float dist,
								  float strokeLen, float landLate, float liftEarly,
								  float leadInCurveL = -1.f, float leadOutCurveL = -1.f) {
	float off = 0.f;
	if (landLate > 1e-4f && dist < landLate) {
		off += leadInDropOffsetZ(tool, downZ, landLate - dist, leadInCurveL);
	}
	if (liftEarly > 1e-4f && dist > strokeLen - liftEarly) {
		off += leadOutClimbOffsetZ(tool, downZ, dist - (strokeLen - liftEarly), leadOutCurveL);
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

/**
 * @brief Continue a closed stroke past the seam along its own wrap.
 * @details Positive overlap: lead-in thins the start and lead-out thins the end.
 * On a closed path those two ends are the same point, so the mark pinches.
 * Extending by `landLate + liftEarly` moves the lift-off window onto the wrap,
 * where the first pass already painted full width. Negative overlap: the mark
 * keeps painting past the seam by that amount, following the ring, so the end
 * overlaps the start at full width. Open strokes and zero overlap are left
 * unchanged.
 * @return true when points were appended.
 */
inline bool extendClosedStrokeForLeads(std::vector<glm::vec2>& poly,
									   const ecs::CToolSettings& tool) {
	if (poly.size() < 3) {
		return false;
	}
	if (glm::length(poly.front() - poly.back()) >= 1e-4f) {
		return false;
	}
	const float strokeLen = polylineLength(poly);
	if (strokeLen < 1e-3f) {
		return false;
	}
	const float overlapExtra =
		leadOverlapInEffective(tool, strokeLen) + leadOverlapOutEffective(tool, strokeLen);
	const float extra = overlapExtra > 1e-4f ? overlapExtra : leadOverlapExtendMm(tool, strokeLen);
	if (extra < 1e-4f) {
		return false;
	}
	const size_t n = poly.size();
	float remaining = extra;
	glm::vec2 prev = poly[0];
	for (size_t i = 1; i < n && remaining > 1e-6f; ++i) {
		const glm::vec2 b = poly[i];
		const float seg = glm::length(b - prev);
		if (seg < 1e-8f) {
			prev = b;
			continue;
		}
		if (remaining <= seg) {
			poly.push_back(prev + (b - prev) * (remaining / seg));
			return true;
		}
		poly.push_back(b);
		remaining -= seg;
		prev = b;
	}
	return poly.size() != n;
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

/** @brief Curvature where a stroke ends, and how fast it is changing. */
struct PolylineCurvatureTrend {
	float k = 0.f;	  ///< signed curvature (1/mm) at the last point; left turn positive
	float rate = 0.f; ///< change in k per mm of further travel
};

/**
 * @brief Curvature and its trend at the END of @p pts, for continuing the stroke.
 * @details Menger circles through VERTICES: flattening emits vertices on the
 * source curve, while arc-length interpolated probe points sit on chords below
 * it, which biases the read at coarse tolerances. Each window spans ~@p lookMm
 * of arc; a second window further back gives the trend, so an ellipse ring or
 * a spiral turn keeps tightening through the continuation. Extend off the
 * START by probing the reversed polyline. Short or straight tails return 0s.
 */
inline PolylineCurvatureTrend polylineCurvatureTrendAtEnd(const std::vector<glm::vec2>& pts,
														  float lookMm) {
	PolylineCurvatureTrend out;
	const int n = static_cast<int>(pts.size());
	if (n < 3) {
		return out;
	}
	std::vector<float> acc(pts.size(), 0.f);
	for (int i = 1; i < n; ++i) {
		acc[i] = acc[i - 1] + glm::length(pts[i] - pts[i - 1]);
	}
	const float total = acc.back();
	if (total < 1e-3f) {
		return out;
	}
	const float look = std::clamp(lookMm, 1e-3f, total);
	// Last vertex at arc position <= s, never past cap; walking (not bisecting)
	// is fine - windows only cover a few trailing vertices.
	const auto vertexAtOrBefore = [&](float s, int cap) {
		int i = cap;
		while (i > 0 && acc[i] > s) {
			--i;
		}
		return i;
	};
	const auto menger = [&](int a, int b, int c) {
		const glm::vec2 ab = pts[b] - pts[a];
		const glm::vec2 bc = pts[c] - pts[b];
		const float lab = glm::length(ab);
		const float lbc = glm::length(bc);
		const float lac = glm::length(pts[c] - pts[a]);
		if (lab < 1e-5f || lbc < 1e-5f || lac < 1e-5f) {
			return 0.f;
		}
		return 2.f * (ab.x * bc.y - ab.y * bc.x) / (lab * lbc * lac);
	};
	// Window A ends on the last vertex. Distinct indices even when one chord
	// swallows the whole window.
	const int ic = n - 1;
	int ib = std::min(ic - 1, vertexAtOrBefore(acc[ic] - 0.5f * look, ic - 1));
	int ia = std::min(ib - 1, vertexAtOrBefore(acc[ic] - look, ib - 1));
	if (ia < 0) {
		return out;
	}
	const float kA = menger(ia, ib, ic);
	out.k = kA;
	// Window B ends where window A starts. No room for it = no trend to read.
	const int jc = ia;
	int jb = std::min(jc - 1, vertexAtOrBefore(acc[jc] - 0.5f * look, jc - 1));
	int ja = std::min(jb - 1, vertexAtOrBefore(acc[jc] - look, jb - 1));
	if (ja < 0) {
		return out;
	}
	const float kB = menger(ja, jb, jc);
	const float centerA = 0.5f * (acc[ia] + acc[ic]);
	const float centerB = 0.5f * (acc[ja] + acc[jc]);
	if (centerA - centerB > 1e-3f) {
		out.rate = (kA - kB) / (centerA - centerB);
		out.k = kA + out.rate * (total - centerA);
	}
	return out;
}

/**
 * @brief Continue past @p at along a clothoid: curvature @p k, changing @p kRate per mm.
 * @details Appends @p extra mm to @p out (excluding @p at itself). @p kRate = 0
 * sweeps a plain circular arc; a non-zero rate keeps tracking shapes whose
 * curvature drifts, like an ellipse ring or a spiral turn. The total turn is
 * capped at a half circle so a long overlap on a tight curl cannot loop back
 * over the stroke.
 */
inline void appendArcExtension(std::vector<glm::vec2>& out, glm::vec2 at, glm::vec2 dir, float k,
							   float extra, float kRate = 0.f) {
	const glm::vec2 d = unitOrFallback(dir);
	constexpr float kPi = 3.14159265358979323846f;
	// Heading swept so far: th(s) = k*s + kRate*s^2/2. Cap its peak at a half
	// circle; the peak sits at the far end or at the interior sign flip.
	float peak = std::abs(k * extra + 0.5f * kRate * extra * extra);
	if (std::abs(kRate) > 1e-8f) {
		const float sv = -k / kRate;
		if (sv > 0.f && sv < extra) {
			peak = std::max(peak, std::abs(0.5f * k * sv));
		}
	}
	if (peak > kPi) {
		const float scale = kPi / peak;
		k *= scale;
		kRate *= scale;
	}
	const float turnBudget = std::abs(k) * extra + 0.5f * std::abs(kRate) * extra * extra;
	if (turnBudget < 1e-4f) { // radius beyond 10 m everywhere - straight is exact enough
		out.push_back(at + d * extra);
		return;
	}
	const glm::vec2 n{-d.y, d.x};
	// Keep every chord within ~0.15 rad of turn so the sweep stays smooth.
	const int steps = std::clamp(static_cast<int>(std::ceil(turnBudget / 0.15f)), 1, 96);
	const float ds = extra / static_cast<float>(steps);
	glm::vec2 p = at;
	for (int i = 1; i <= steps; ++i) {
		// Midpoint heading keeps the chord centred on the true sweep.
		const float sm = ds * (static_cast<float>(i) - 0.5f);
		const float th = k * sm + 0.5f * kRate * sm * sm;
		p += (d * std::cos(th) + n * std::sin(th)) * ds;
		out.push_back(p);
	}
}

/**
 * @brief Continuation of a stroke past one end, following its own curvature.
 * @details Returns a polyline that STARTS at the endpoint and sweeps
 * @p lengthMm outward along the clothoid the end curvature and its trend
 * describe - the same shape the negative-overlap extension draws. The probe
 * spans the continuation length, not a fixed few mm: flattened chords on a
 * large ring run well past 5 mm, and a shorter probe sits inside one straight
 * chord, reads zero, and degrades to the straight tangent this replaces. The
 * departure tangent is rotated back by half the end chord's turn, or the
 * continuation leaves skewed and drifts off the curve. Empty when @p poly is
 * degenerate or @p lengthMm is nothing.
 */
inline std::vector<glm::vec2> strokeContinuation(const std::vector<glm::vec2>& poly, bool atStart,
												 float lengthMm) {
	std::vector<glm::vec2> out;
	if (poly.size() < 2 || lengthMm < 1e-4f) {
		return out;
	}
	const float look = std::max(5.f, lengthMm);
	const auto rot = [](glm::vec2 v, float ang) {
		const float c = std::cos(ang);
		const float s = std::sin(ang);
		return glm::vec2{v.x * c - v.y * s, v.x * s + v.y * c};
	};
	const auto halfTurn = [](float k, float chordLen) {
		return std::clamp(0.5f * k * chordLen, -0.5f, 0.5f);
	};
	if (atStart) {
		// The run BEFORE the start is the reversed stroke continued past ITS end.
		const std::vector<glm::vec2> rev(poly.rbegin(), poly.rend());
		const PolylineCurvatureTrend t = polylineCurvatureTrendAtEnd(rev, look);
		const glm::vec2 d =
			rot(polylineTangentAtEnd(rev), halfTurn(t.k, glm::length(poly[1] - poly[0])));
		out.push_back(poly.front());
		appendArcExtension(out, poly.front(), d, t.k, lengthMm, t.rate);
	} else {
		const PolylineCurvatureTrend t = polylineCurvatureTrendAtEnd(poly, look);
		const glm::vec2 d = rot(polylineTangentAtEnd(poly),
								halfTurn(t.k, glm::length(poly.back() - poly[poly.size() - 2])));
		out.push_back(poly.back());
		appendArcExtension(out, poly.back(), d, t.k, lengthMm, t.rate);
	}
	return out;
}

/**
 * @brief Extend an open stroke past both ends when Lead Overlap is negative.
 * @details The extra run is real polyline, drawn at tool-down, so the lead
 * curves attach at the new ends with effective (positive) overlap 0. Each
 * extension continues the stroke's own end curvature AND its trend (a
 * clothoid, not a straight tangent), so a curved stroke keeps curving through
 * the overlap and an ellipse or spiral keeps tightening. Closed strokes use
 * @ref extendClosedStrokeForLeads instead.
 * @return true when points were prepended or appended.
 */
inline bool extendOpenStrokeForLeads(std::vector<glm::vec2>& poly, const ecs::CToolSettings& tool) {
	if (poly.size() < 2) {
		return false;
	}
	if (glm::length(poly.front() - poly.back()) < 1e-4f) {
		return false;
	}
	const float extra = leadOverlapExtendMm(tool, polylineLength(poly));
	if (extra < 1e-4f) {
		return false;
	}
	std::vector<glm::vec2> pre = strokeContinuation(poly, true, extra);
	std::vector<glm::vec2> post = strokeContinuation(poly, false, extra);
	pre.erase(pre.begin()); // both start with the endpoint itself
	post.erase(post.begin());
	std::reverse(pre.begin(), pre.end());
	poly.insert(poly.begin(), pre.begin(), pre.end());
	poly.insert(poly.end(), post.begin(), post.end());
	return true;
}

/** @brief Closed wrap or open extension, whichever the stroke and overlap ask for. */
inline bool extendStrokeForLeads(std::vector<glm::vec2>& poly, const ecs::CToolSettings& tool) {
	if (extendClosedStrokeForLeads(poly, tool)) {
		return true;
	}
	return extendOpenStrokeForLeads(poly, tool);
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

	const auto zAt = [&](float x) { return h * leadCurve01(std::clamp(x / L, 0.f, 1.f), p); };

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
 * @details z = h·(s/L)^p - the mirror of sampleLeadX. Same collapse rules.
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

/** @brief Does @p mid sit on the straight run from @p from to @p to? */
inline bool onWayTo(glm::vec2 from, glm::vec2 mid, glm::vec2 to) {
	const glm::vec2 run = to - from;
	const float len = glm::length(run);
	if (len <= 1e-4f) {
		return false;
	}
	const glm::vec2 u = run / len;
	const glm::vec2 d = mid - from;
	const float along = glm::dot(d, u);
	if (along < -1e-3f || along > len + 1e-3f) {
		return false;
	}
	return std::abs(d.x * u.y - d.y * u.x) <= 1e-3f;
}

/**
 * @brief First point of a travel the hop should head for.
 * @details A snippet detour starts on the lead-out / fillet handover, which sits
 * a standoff away from the stroke end. Aiming there makes the hop the standoff
 * itself - often zero once the lead has already left - so the way out of the
 * stroke stays square while the return still has a real landing to descend
 * into. Skip anything within a lead+fillet of @p from, and anything already on
 * the way to the point after it, so the climb leans at the zone (or the first
 * real waypoint) instead.
 * @param tool Must carry the hop's fillet radius - pass the per-travel override
 * tool, not the base tool, or a wide zone fillet stops short of its handover.
 */
inline glm::vec2 travelAimPoint(const ecs::CToolSettings& tool, glm::vec2 from,
								const std::vector<glm::vec2>& poly) {
	if (poly.empty()) {
		return from;
	}
	const float handoff = leadOutStandoffMm(tool, 1.f, 1e9f) + leadInStandoffMm(tool, 1.f, 1e9f) +
						  std::max(0.f, tool.travelFilletMm) + 1e-3f;
	size_t k = 0;
	while (k + 1 < poly.size()) {
		if (onWayTo(from, poly[k], poly[k + 1]) || glm::length(poly[k] - from) <= handoff) {
			++k;
			continue;
		}
		break;
	}
	return poly[k];
}

/** @brief Lead + fillet span a handover may sit beside the flown hop. */
inline float hopHandoffMm(const ecs::CToolSettings& tool) {
	// Same leftover as travelAimPoint (1e-3). A flat +1 mm slop is larger than
	// a 0.6 mm fillet and hopAlreadyPassed then eats the whole corner.
	return leadOutStandoffMm(tool, 1.f, 1e9f) + leadInStandoffMm(tool, 1.f, 1e9f) +
		   std::max(0.f, tool.travelFilletMm) + 1e-3f;
}

/**
 * @brief Is @p p on the hop already flown from @p origin to @p here?
 * @details The climb ends a radius along the run. The detour travel still
 * starts on that handover, and replaying it jogs back then forward - a little
 * Z at the top of the fillet. Anything on the flown span, or within a handoff
 * of it, has already been covered.
 */
inline bool hopAlreadyPassed(glm::vec2 origin, glm::vec2 here, glm::vec2 p, float besideMm) {
	if (glm::length(p - here) <= 1e-3f) {
		return true;
	}
	const glm::vec2 run = here - origin;
	const float len = glm::length(run);
	const float tol = std::max(1e-3f, besideMm);
	if (len <= 1e-4f) {
		return glm::length(p - origin) <= tol;
	}
	const glm::vec2 u = run / len;
	const float along = glm::dot(p - origin, u);
	if (along < -1e-3f || along > len + 1e-3f) {
		return false;
	}
	const glm::vec2 closest = origin + u * std::clamp(along, 0.f, len);
	return glm::length(p - closest) <= tol;
}

// ── Hop corner rounding (vertical plane) ─────────────────────────────────────
// A hop is a rise, a run at safe Z, and a drop. Its corners live in the VERTICAL
// plane through the hop, not in XY, so no G17 arc describes them - they are
// chorded, the way the lead curve is. G18/G19 would only serve a hop that ran
// along X or Y exactly.

/**
 * @brief Radius a hop corner can take, cut down to what the rise and run host.
 * @details Needs @p radius of vertical below safe Z and @p radius of horizontal
 * along the hop, so @p runMm is the horizontal the corner may claim. The rise
 * comes first and leaves half the hop for the drop; the drop then measures what
 * is left and may claim all of it, so both ends round by the same amount.
 */
inline float hopRoundRadiusMm(const ecs::CToolSettings& tool, float riseMm, float runMm) {
	const float R = std::max(0.f, tool.travelFilletMm);
	return std::min(std::min(R, std::max(0.f, riseMm)), std::max(0.f, runMm));
}

/** @brief Chords for a quarter turn of @p radius held within @p tol of the arc. */
inline int hopArcSteps(float radius, float tol) {
	if (radius <= 1e-4f) {
		return 1;
	}
	// Sagitta budget cannot be a large fraction of R or a 0.6 mm fillet with
	// the default 0.05 mm lead tol collapses to two chords - a chamfer.
	const float useTol = std::min(std::max(1e-4f, tol), radius * 0.02f);
	constexpr float kQuarter = 1.57079632679f;
	const float maxStep = 2.f * std::acos(std::clamp(1.f - useTol / radius, -1.f, 1.f));
	return std::clamp(static_cast<int>(std::ceil(kQuarter / std::max(1e-3f, maxStep))), 8, 32);
}

/**
 * @brief Rise from @p at / @p fromZ to @p safeZ, rounding over into the hop.
 * @details Climbs to a radius short of safe Z, then turns through a quarter of a
 * circle in the vertical plane so the tool leaves level, pointed at @p toward.
 * Excludes the point at @p at; the last point sits one radius along the hop.
 *
 * Use after a square (vertical) leave. After a smooth lead-out the tool is already
 * level at hover - @ref rigkit::plot::climbFromHoverPoints keeps that flat
 * tangent.
 */
inline std::vector<glm::vec3> climbRoundedPoints(const ecs::CToolSettings& tool, glm::vec2 at,
												 float fromZ, float safeZ, glm::vec2 toward,
												 float tol) {
	std::vector<glm::vec3> pts;
	const float rise = safeZ - fromZ;
	const glm::vec2 delta = toward - at;
	const float hop = glm::length(delta);
	const float R = hopRoundRadiusMm(tool, std::abs(rise), hop * 0.5f);
	if (R <= 1e-4f || hop <= 1e-4f) {
		pts.emplace_back(at.x, at.y, safeZ);
		return pts;
	}
	constexpr float kPi = 3.14159265358979323846f;
	const glm::vec2 u = delta / hop;
	const float sign = rise >= 0.f ? 1.f : -1.f;
	const float zc = safeZ - sign * R;
	pts.emplace_back(at.x, at.y, zc);
	const int steps = hopArcSteps(R, tol);
	for (int i = 1; i <= steps; ++i) {
		const float a = kPi - 0.5f * kPi * static_cast<float>(i) / static_cast<float>(steps);
		const glm::vec2 pxy = at + u * (R + R * std::cos(a));
		pts.emplace_back(pxy.x, pxy.y, zc + sign * R * std::sin(a));
	}
	return pts;
}

/**
 * @brief Rise from hover onto the hop after a smooth lead-out.
 * @details Same vertical-plane quarter-circle as
 * @ref rigkit::plot::climbRoundedPoints - the
 * Travel Fillet shape with Smooth Leads off. The lead already left the tool
 * level at @p fromZ; a straight rise to the fillet height then the same top
 * rounding into @p toward keeps the corner a C, not an S. @p fromDir is unused
 * (kept so call sites stay stable); hop compensation collapses overshoot when
 * the hop turns, so this rise does not need an XY turn at hover.
 */
inline std::vector<glm::vec3> climbFromHoverPoints(const ecs::CToolSettings& tool, glm::vec2 at,
												   float fromZ, float safeZ, glm::vec2 toward,
												   glm::vec2 /*fromDir*/, float tol) {
	return climbRoundedPoints(tool, at, fromZ, safeZ, toward, tol);
}

/**
 * @brief Drop to @p at / @p toZ from @p safeZ, rounding out of the hop from @p fromPt.
 * @details Mirror of @ref rigkit::plot::climbRoundedPoints - the tool leaves the
 * run level, turns
 * a quarter circle in the vertical plane, and finishes falling straight. The first
 * point is where the arc begins, one radius short of @p at - travel to it first.
 */
inline std::vector<glm::vec3> descendRoundedPoints(const ecs::CToolSettings& tool, glm::vec2 at,
												   float toZ, float safeZ, glm::vec2 fromPt,
												   float tol) {
	std::vector<glm::vec3> pts;
	const float drop = safeZ - toZ;
	const glm::vec2 delta = at - fromPt;
	const float hop = glm::length(delta);
	const float R = hopRoundRadiusMm(tool, std::abs(drop), hop);
	if (R <= 1e-4f || hop <= 1e-4f) {
		pts.emplace_back(at.x, at.y, safeZ);
		pts.emplace_back(at.x, at.y, toZ);
		return pts;
	}
	constexpr float kPi = 3.14159265358979323846f;
	const glm::vec2 u = delta / hop;
	const float sign = drop >= 0.f ? 1.f : -1.f;
	const float zc = safeZ - sign * R;
	pts.emplace_back(at.x - u.x * R, at.y - u.y * R, safeZ);
	const int steps = hopArcSteps(R, tol);
	for (int i = 1; i <= steps; ++i) {
		const float a = 0.5f * kPi * (1.f - static_cast<float>(i) / static_cast<float>(steps));
		const glm::vec2 pxy = at + u * (R * (std::cos(a) - 1.f));
		pts.emplace_back(pxy.x, pxy.y, zc + sign * R * std::sin(a));
	}
	pts.emplace_back(at.x, at.y, toZ);
	return pts;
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
 * @brief Lead-in as XYZ: cross at safe Z, drop into hover, then curve down.
 * @details Mirror of the emitter's lead-in, so the preview shows the same motion.
 * Touchdown is the LAST point.
 * @param strokePath Optional stroke polyline so the overlap stretch follows the
 * real curve and the airborne stretch follows the stroke's continuation
 * (@ref rigkit::plot::strokeContinuation) instead of a straight tangent.
 * @param leadScale Hop compensation from @ref rigkit::plot::leadHopShrink,
 * applied to the set
 * lead length. Everything downstream reads the scaled length, so the curve, the
 * overlap clamp and the entry point stay one consistent shape.
 */
inline LeadPreview3D previewLeadInPath3D(const ecs::CToolSettings& tool, glm::vec2 from,
										 glm::vec2 start, glm::vec2 dir,
										 const std::vector<glm::vec2>* strokePath = nullptr,
										 float leadScale = 1.f) {
	const float safeZ = tool.toolUpZ;
	const float downZ = tool.toolDownZ;
	const float landZ = strokeLandingZ(tool, downZ);
	// Hover and fillet stay relative to Tool Down so Travel Fillet XY does not
	// shift when Drop is on. The kiss itself stops at landZ.
	const float s = std::clamp(leadScale, 0.f, 1.f);
	const float hoverZ = leadHoverZ(tool, downZ);
	const float L = std::max(0.f, tool.leadInMm) * s;
	const float p = std::max(1.f, tool.leadInCurvePow);
	const float tol = leadTolEffective(tool);
	const int maxSteps = leadMaxSteps(tool);
	const glm::vec2 d = unitOrFallback(dir);
	const float pathLen =
		(strokePath && strokePath->size() >= 2) ? polylineLength(*strokePath) : 1e9f;
	// The overlap rides the compensation scale with the rest of the lead, so
	// the airborne part stays on the straight approach instead of tracing the
	// stroke body's wiggles at height.
	const float o = std::min(leadOverlapInScaledMm(tool, s, pathLen), L);
	const float pre = L - o;
	const bool usePath = strokePath && strokePath->size() >= 2 && o > 1e-4f;
	const glm::vec2 touch = usePath ? pointAtArcLength(*strokePath, o) : start + d * o;
	// The airborne approach follows the stroke's own continuation past the
	// start (same clothoid the negative-overlap extension draws), so the whole
	// lead stays on the shape instead of leaving on a straight tangent.
	std::vector<glm::vec2> approach;
	if (strokePath && strokePath->size() >= 2 && pre > 1e-4f &&
		glm::length(start - strokePath->front()) < 1e-3f) {
		approach = strokeContinuation(*strokePath, true, pre);
	}
	const auto outward = [&](float dist) {
		return approach.size() >= 2 ? pointAtArcLength(approach, dist) : start - d * dist;
	};
	const glm::vec2 entry = outward(pre);

	LeadPreview3D out;
	out.points.reserve(static_cast<size_t>(maxSteps) * 2 + 6);

	// Mirror of the lift: cross at safe Z to the entry and drop straight in, with
	// Travel Fillet rounding the corner out of the run. A slanted arrival leans on
	// where the tool came from, which on a hairpin hop puts the descent back over
	// the stroke it is about to draw.
	out.points.emplace_back(from.x, from.y, safeZ);
	const auto arrive = descendRoundedPoints(tool, entry, hoverZ, safeZ, from, tol);
	for (const auto& pt : arrive) {
		if (glm::length(glm::vec2(pt) - from) > 1e-4f || std::abs(pt.z - safeZ) > 1e-4f) {
			out.points.push_back(pt);
		}
	}
	// Curve samples start after entry; segments ending at i >= curveFirst are draw feed.
	out.curveFirst = out.points.size();

	const float h = hoverZ - downZ;
	const float span = hoverZ - landZ;
	if (pre > 1e-4f) {
		// Union of the Z-curve subdivision and the continuation's own vertices,
		// outward distance descending (entry in to the start).
		const auto xs = sampleLeadX(L, h, p, L, o, tol, maxSteps);
		std::vector<float> dists;
		dists.reserve(xs.size() + approach.size());
		for (size_t i = 1; i < xs.size(); ++i) {
			dists.push_back(xs[i] - o);
		}
		if (approach.size() >= 2) {
			float acc = 0.f;
			for (size_t i = 1; i + 1 < approach.size(); ++i) {
				acc += glm::length(approach[i] - approach[i - 1]);
				if (acc >= pre - 1e-4f) {
					break;
				}
				dists.push_back(acc);
			}
			std::sort(dists.begin(), dists.end(), [](float a, float b) { return a > b; });
		}
		float prevD = pre + 1.f;
		for (const float dist : dists) {
			if (prevD - dist < 1e-4f) {
				continue;
			}
			prevD = dist;
			const glm::vec2 pxy = outward(dist);
			out.points.emplace_back(pxy.x, pxy.y, landZ + span * leadCurve01((dist + o) / L, p));
		}
	}
	if (o > 1e-4f) {
		// Union of the Z-curve subdivision and the stroke's own vertices. The Z
		// tolerance alone spreads samples where the curve flattens, and straight
		// chords between them cut across a curved stroke - the emitter follows
		// the body vertices through this zone, so the preview must too.
		const auto xs = sampleLeadX(L, h, p, o, 0.f, tol, maxSteps);
		std::vector<float> along;
		along.reserve(xs.size() + 8);
		for (size_t i = 1; i < xs.size(); ++i) {
			along.push_back(o - xs[i]);
		}
		if (usePath) {
			float acc = 0.f;
			for (size_t i = 1; i + 1 < strokePath->size(); ++i) {
				acc += glm::length((*strokePath)[i] - (*strokePath)[i - 1]);
				if (acc >= o - 1e-4f) {
					break;
				}
				along.push_back(acc);
			}
			std::sort(along.begin(), along.end());
		}
		float prev = -1.f;
		for (const float sAlong : along) {
			if (sAlong - prev < 1e-4f) {
				continue;
			}
			prev = sAlong;
			const float xrem = o - sAlong;
			const glm::vec2 pxy =
				usePath ? pointAtArcLength(*strokePath, sAlong) : start + d * sAlong;
			out.points.emplace_back(pxy.x, pxy.y, landZ + span * leadCurve01(xrem / L, p));
		}
	}
	if (pre <= 1e-4f && o <= 1e-4f) {
		out.points.emplace_back(touch.x, touch.y, landZ);
	} else if (!out.points.empty()) {
		out.points.back() = glm::vec3(touch.x, touch.y, landZ);
	}
	out.curveLast = out.points.size() - 1;
	return out;
}

/**
 * @brief Lead-out as XYZ: curve up from the climb start, then rise at the exit.
 * @details Climb start is the FIRST point; it sits leadOverlapMm before @p end.
 * Travel Fillet after the lead uses the same vertical-plane quarter circle as a
 * square leave (@ref rigkit::plot::climbRoundedPoints), so Smooth Leads does not
 * turn fillets
 * into S-curves.
 * @param nextEntry Aims the rounding; without it the rise ends square at safe Z.
 * @param leadScale Hop compensation from @ref rigkit::plot::leadHopShrink.
 * @param fromZ Stroke-end Z including leftover Drop. NaN uses Tool Down.
 */
inline LeadPreview3D previewLeadOutPath3D(const ecs::CToolSettings& tool, glm::vec2 end,
										  glm::vec2 dir,
										  const std::vector<glm::vec2>* strokePath = nullptr,
										  const glm::vec2* nextEntry = nullptr,
										  float leadScale = 1.f,
										  float fromZ = std::numeric_limits<float>::quiet_NaN()) {
	const float safeZ = tool.toolUpZ;
	const float downZ = tool.toolDownZ;
	// Hover / fillet stay on Tool Down so leftover Drop does not shrink Travel
	// Fillet and shift the hop. The curve itself starts at the real leave Z.
	const float startZ = std::isfinite(fromZ) ? fromZ : downZ;
	// Only the length rides the compensation scale - see previewLeadInPath3D.
	const float s = std::clamp(leadScale, 0.f, 1.f);
	const float hoverZ = leadHoverZ(tool, downZ);
	const float L = std::max(0.f, tool.leadOutMm) * s;
	const float p = std::max(1.f, tool.leadOutCurvePow);
	const float tol = leadTolEffective(tool);
	const int maxSteps = leadMaxSteps(tool);
	const glm::vec2 d = unitOrFallback(dir);
	const float pathLen =
		(strokePath && strokePath->size() >= 2) ? polylineLength(*strokePath) : 1e9f;
	const float e = std::min(leadOverlapOutScaledMm(tool, s, pathLen), L);
	const float post = L - e;
	const bool usePath = strokePath && strokePath->size() >= 2 && e > 1e-4f;
	const glm::vec2 climbStart =
		usePath ? pointAtArcLength(*strokePath, std::max(0.f, pathLen - e)) : end - d * e;
	// Airborne release follows the stroke's continuation past the end - see
	// previewLeadInPath3D.
	std::vector<glm::vec2> release;
	if (strokePath && strokePath->size() >= 2 && post > 1e-4f &&
		glm::length(end - strokePath->back()) < 1e-3f) {
		release = strokeContinuation(*strokePath, false, post);
	}
	const auto outward = [&](float dist) {
		return release.size() >= 2 ? pointAtArcLength(release, dist) : end + d * dist;
	};
	const glm::vec2 lift = outward(post);

	LeadPreview3D out;
	out.points.reserve(static_cast<size_t>(maxSteps) * 2 + 4);
	out.points.emplace_back(climbStart.x, climbStart.y, startZ);
	out.curveFirst = 0;

	const float h = hoverZ - downZ;
	const float span = hoverZ - startZ;
	if (e > 1e-4f) {
		// Same vertex union as the lead-in overlap: keep the climb on the
		// stroke's real shape between Z-tolerance samples.
		const auto ss = sampleLeadS(L, h, p, 0.f, e, tol, maxSteps);
		std::vector<float> along;
		along.reserve(ss.size() + 8);
		for (size_t i = 1; i < ss.size(); ++i) {
			along.push_back(ss[i]);
		}
		if (usePath) {
			const float s0 = std::max(0.f, pathLen - e);
			float acc = 0.f;
			for (size_t i = 1; i + 1 < strokePath->size(); ++i) {
				acc += glm::length((*strokePath)[i] - (*strokePath)[i - 1]);
				if (acc <= s0 + 1e-4f) {
					continue;
				}
				if (acc >= pathLen - 1e-4f) {
					break;
				}
				along.push_back(acc - s0);
			}
			std::sort(along.begin(), along.end());
		}
		float prev = 0.f;
		for (const float s : along) {
			if (s - prev < 1e-4f) {
				continue;
			}
			prev = s;
			const glm::vec2 pxy =
				usePath ? pointAtArcLength(*strokePath, std::max(0.f, pathLen - e) + s)
						: climbStart + d * s;
			out.points.emplace_back(pxy.x, pxy.y, startZ + span * leadCurve01(s / L, p));
		}
	}
	if (post > 1e-4f) {
		// Union of the Z-curve subdivision and the continuation's own vertices,
		// outward distance ascending (end out to the lift).
		const auto ss = sampleLeadS(L, h, p, e, L, tol, maxSteps);
		std::vector<float> dists;
		dists.reserve(ss.size() + release.size());
		for (size_t i = 1; i < ss.size(); ++i) {
			dists.push_back(ss[i] - e);
		}
		if (release.size() >= 2) {
			float acc = 0.f;
			for (size_t i = 1; i + 1 < release.size(); ++i) {
				acc += glm::length(release[i] - release[i - 1]);
				if (acc >= post - 1e-4f) {
					break;
				}
				dists.push_back(acc);
			}
			std::sort(dists.begin(), dists.end());
		}
		float prevD = 0.f;
		for (const float dist : dists) {
			if (dist - prevD < 1e-4f) {
				continue;
			}
			prevD = dist;
			const glm::vec2 pxy = outward(dist);
			out.points.emplace_back(pxy.x, pxy.y, startZ + span * leadCurve01((dist + e) / L, p));
		}
	}
	out.curveLast = out.points.size() - 1;
	if (!nextEntry) {
		out.points.emplace_back(lift.x, lift.y, safeZ);
		return out;
	}
	// A curved release leaves along the continuation's tangent at the lift.
	const glm::vec2 dLeave =
		release.size() >= 2 ? unitOrFallback(release.back() - release[release.size() - 2]) : d;
	for (const auto& pt :
		 climbFromHoverPoints(tool, lift, hoverZ, safeZ, *nextEntry, dLeave, tol)) {
		out.points.push_back(pt);
	}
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
