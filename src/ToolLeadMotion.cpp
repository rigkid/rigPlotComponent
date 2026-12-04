#include "ToolLeadMotion.h"

#include <algorithm>
#include <cmath>

namespace rigkit {
namespace plot {

bool leadInEnabled(const ecs::CToolSettings& tool)
{
	return tool.smoothLeads && tool.leadInMm > 1e-4f;
}

bool leadOutEnabled(const ecs::CToolSettings& tool)
{
	return tool.smoothLeads && tool.leadOutMm > 1e-4f;
}

ecs::CToolSettings withTravelFilletMm(const ecs::CToolSettings& tool, float radiusMm)
{
	ecs::CToolSettings t = tool;
	t.travelFilletMm = std::max(0.f, radiusMm);
	return t;
}

float sineEase01(float t)
{
	t = std::clamp(t, 0.f, 1.f);
	constexpr float kPi = 3.14159265358979323846f;
	return 0.5f - 0.5f * std::cos(t * kPi);
}

float leadCurve01(float t, float p)
{
	t = std::clamp(t, 0.f, 1.f);
	return std::pow(t, std::max(1.f, p));
}

glm::vec2 unitOrFallback(glm::vec2 d)
{
	const float len = glm::length(d);
	if (len < 1e-6f) {
		return {1.f, 0.f};
	}
	return d / len;
}

void easeWindowsMm(const ecs::CToolSettings& tool, float strokeLenMm, float& inMm,
						  float& outMm)
{
	inMm = std::max(0.f, tool.easeInMm);
	outMm = std::max(0.f, tool.easeOutMm);
	if (strokeLenMm > 1e-4f && inMm + outMm > strokeLenMm) {
		const float s = strokeLenMm / (inMm + outMm);
		inMm *= s;
		outMm *= s;
	}
}

void appendDrawFeedBreaks(const ecs::CToolSettings& tool, float fromMm, float toMm,
								 float strokeLenMm, std::vector<float>& dists)
{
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

float easedDrawFeed(const ecs::CToolSettings& tool, float distFromStart, float distFromEnd,
						   float strokeLenMm)
{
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

float easedTravelFeed(const ecs::CToolSettings& tool, float distFromStart, float distFromEnd,
							 float travelLenMm)
{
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

int easedDrawFeedInt(const ecs::CToolSettings& tool, float distFromStart, float distFromEnd,
							float strokeLenMm)
{
	return std::max(1, static_cast<int>(std::lround(
						   easedDrawFeed(tool, distFromStart, distFromEnd, strokeLenMm))));
}

int easedTravelFeedInt(const ecs::CToolSettings& tool, float distFromStart,
							  float distFromEnd, float travelLenMm)
{
	return std::max(1, static_cast<int>(std::lround(
						   easedTravelFeed(tool, distFromStart, distFromEnd, travelLenMm))));
}

bool extrudeEnabled(const ecs::CToolSettings& tool)
{
	return tool.extrudeAxis != static_cast<int>(ecs::ExtrudeAxis::None) &&
		   tool.extrudeSpeedMmS != 0.f;
}

float clampAxisSpeed(const ecs::CToolSettings& tool, float speedMmS)
{
	const float cap = std::max(0.f, tool.axisMaxMmS);
	if (cap == 0.f) {
		return speedMmS;
	}
	return std::clamp(speedMmS, -cap, cap);
}

float retractStartBeforeEndMm(const ecs::CToolSettings& tool)
{
	return std::max(0.f, tool.retractStartMm);
}

float retractFinishBeforeEndMm(const ecs::CToolSettings& tool)
{
	return std::clamp(tool.retractFinishMm, 0.f, retractStartBeforeEndMm(tool));
}

bool retractEnabled(const ecs::CToolSettings& tool)
{
	return extrudeEnabled(tool) && tool.retractMm != 0.f &&
		   retractStartBeforeEndMm(tool) > retractFinishBeforeEndMm(tool);
}

float retractRateMmS(const ecs::CToolSettings& tool)
{
	const float windowMm = retractStartBeforeEndMm(tool) - retractFinishBeforeEndMm(tool);
	const float windowS = windowMm * 60.f / std::max(1.f, tool.drawSpeed);
	if (windowS <= 1e-6f) {
		return 0.f;
	}
	return clampAxisSpeed(tool, tool.retractMm / windowS);
}

float kickstartRateMmS(const ecs::CToolSettings& tool)
{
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

float kickstartXyMm(const ecs::CToolSettings& tool, float kickMm)
{
	const float rate = std::abs(kickstartRateMmS(tool));
	if (rate <= 1e-6f || std::abs(kickMm) <= 1e-6f) {
		return 0.f;
	}
	return std::abs(kickMm) * std::max(1.f, tool.drawSpeed) / (rate * 60.f);
}

float retractStartDist(const ecs::CToolSettings& tool, float strokeLenMm)
{
	return std::max(0.f, strokeLenMm - retractStartBeforeEndMm(tool));
}

float retractCoastDist(const ecs::CToolSettings& tool, float strokeLenMm)
{
	return std::max(0.f, strokeLenMm - retractFinishBeforeEndMm(tool));
}

ExtrudeStep extrudeStepAt(const ecs::CToolSettings& tool, float xyLenMm, float fxy,
								 float speedMmS, bool even)
{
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

ExtrudeStep extrudeStep(const ecs::CToolSettings& tool, float xyLenMm, float fxy)
{
	return extrudeStepAt(tool, xyLenMm, fxy, clampAxisSpeed(tool, tool.extrudeSpeedMmS),
						 tool.extrudeMode != static_cast<int>(ecs::ExtrudeMode::Steady));
}

ExtrudeStep retractStep(const ecs::CToolSettings& tool, float xyLenMm, float fxy)
{
	return extrudeStepAt(tool, xyLenMm, fxy, retractRateMmS(tool), false);
}

bool cornerExtrudeEnabled(const ecs::CToolSettings& tool)
{
	return extrudeEnabled(tool) && tool.cornerEnabled && tool.cornerDistanceMm > 0.f;
}

float turningAngleDeg(glm::vec2 incoming, glm::vec2 outgoing)
{
	const float d =
		std::clamp(glm::dot(unitOrFallback(incoming), unitOrFallback(outgoing)), -1.f, 1.f);
	constexpr float kRad2Deg = 180.f / 3.14159265358979323846f;
	return std::acos(d) * kRad2Deg;
}

float cornerAngleScale(const ecs::CToolSettings& tool, float turnDeg)
{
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

std::vector<CornerCut> strokeCornerCuts(const ecs::CToolSettings& tool,
											   const std::vector<glm::vec2>& stroke)
{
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

float cornerExtrudeScale(const ecs::CToolSettings& tool, const std::vector<CornerCut>& cuts,
								float distMm)
{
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

bool cornerWindowOverlaps(const std::vector<CornerCut>& cuts, float fromMm, float toMm,
								 float distanceMm)
{
	const float D = std::max(0.f, distanceMm);
	for (const auto& c : cuts) {
		if (c.dist + D > fromMm + 1e-4f && c.dist - D < toMm - 1e-4f) {
			return true;
		}
	}
	return false;
}

float leadHoverHeightMm(const ecs::CToolSettings& tool)
{
	return std::min(std::max(0.f, tool.leadHeightMm), std::abs(tool.toolUpZ - tool.toolDownZ));
}

float leadHoverZ(const ecs::CToolSettings& tool, float baseZ)
{
	const float dirUp = (tool.toolUpZ >= baseZ) ? 1.f : -1.f;
	const float h = std::min(std::max(0.f, tool.leadHeightMm), std::abs(tool.toolUpZ - baseZ));
	return baseZ + dirUp * h;
}

LeadAngleInfo leadAngleInfo(const ecs::CToolSettings& tool)
{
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

float leadHopShrink(const ecs::CToolSettings& tool, glm::vec2 leadDir, glm::vec2 hopDir)
{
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

float leadOverlapOutEffective(const ecs::CToolSettings& tool, float strokeLenMm)
{
	if (!leadOutEnabled(tool)) {
		return 0.f;
	}
	const float e = std::clamp(tool.leadOverlapMm, 0.f, std::max(0.f, tool.leadOutMm));
	return std::min(e, std::max(0.f, strokeLenMm) * 0.5f);
}

float leadOverlapInEffective(const ecs::CToolSettings& tool, float strokeLenMm)
{
	if (!leadInEnabled(tool)) {
		return 0.f;
	}
	const float o = std::clamp(tool.leadOverlapMm, 0.f, std::max(0.f, tool.leadInMm));
	return std::min(o, std::max(0.f, strokeLenMm) * 0.5f);
}

float leadOverlapExtendMm(const ecs::CToolSettings& tool, float strokeLenMm)
{
	if (!tool.smoothLeads || tool.leadOverlapMm >= -1e-4f) {
		return 0.f;
	}
	return std::min(-tool.leadOverlapMm, std::max(0.f, strokeLenMm) * 0.5f);
}

float leadOverlapOutScaledMm(const ecs::CToolSettings& tool, float scale,
									float strokeLenMm)
{
	return leadOverlapOutEffective(tool, strokeLenMm) * std::clamp(scale, 0.f, 1.f);
}

float leadOverlapInScaledMm(const ecs::CToolSettings& tool, float scale, float strokeLenMm)
{
	return leadOverlapInEffective(tool, strokeLenMm) * std::clamp(scale, 0.f, 1.f);
}

float leadOutStandoffMm(const ecs::CToolSettings& tool, float scale, float strokeLenMm)
{
	if (!leadOutEnabled(tool)) {
		return 0.f;
	}
	const float outside =
		std::max(0.f, tool.leadOutMm) - leadOverlapOutEffective(tool, strokeLenMm);
	return std::max(0.f, outside) * std::clamp(scale, 0.f, 1.f);
}

float leadInStandoffMm(const ecs::CToolSettings& tool, float scale, float strokeLenMm)
{
	if (!leadInEnabled(tool)) {
		return 0.f;
	}
	const float outside = std::max(0.f, tool.leadInMm) - leadOverlapInEffective(tool, strokeLenMm);
	return std::max(0.f, outside) * std::clamp(scale, 0.f, 1.f);
}

HopLeads settleHopLeads(const ecs::CToolSettings& tool, glm::vec2 end, glm::vec2 dirOut,
							   float outStrokeLenMm, glm::vec2 start, glm::vec2 dirIn,
							   float inStrokeLenMm, bool startTakesLead)
{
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

float settleLeadInScale(const ecs::CToolSettings& tool, glm::vec2 from, glm::vec2 start,
							   glm::vec2 dirIn, float strokeLenMm)
{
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

float strokeDropOffsetZ(const ecs::CToolSettings& tool, float downZ, float dist)
{
	if (tool.strokeDropMm <= 0.f || tool.strokeDropDistanceMm <= 0.f) {
		return 0.f;
	}
	const float dirUp = (tool.toolUpZ >= downZ) ? 1.f : -1.f;
	const float t = 1.f - std::clamp(dist / tool.strokeDropDistanceMm, 0.f, 1.f);
	return dirUp * tool.strokeDropMm * t;
}

float strokeLandingZ(const ecs::CToolSettings& tool, float downZ)
{
	return downZ + strokeDropOffsetZ(tool, downZ, 0.f);
}

float leadInDropOffsetZ(const ecs::CToolSettings& tool, float downZ, float s, float curveL)
{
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

float leadOutClimbOffsetZ(const ecs::CToolSettings& tool, float downZ, float s,
								 float curveL)
{
	const float Lfull = std::max(1e-4f, std::max(0.f, tool.leadOutMm));
	const float L = curveL > 1e-4f ? curveL : Lfull;
	const float dirUp = (tool.toolUpZ >= downZ) ? 1.f : -1.f;
	const float h = std::min(std::max(0.f, tool.leadHeightMm), std::abs(tool.toolUpZ - downZ));
	return dirUp * h *
		   leadCurve01(std::clamp(s / L, 0.f, 1.f), std::max(1.f, tool.leadOutCurvePow));
}

float leadOverlapOffsetZAt(const ecs::CToolSettings& tool, float downZ, float dist,
								  float strokeLen, float landLate, float liftEarly,
								  float leadInCurveL, float leadOutCurveL)
{
	float off = 0.f;
	if (landLate > 1e-4f && dist < landLate) {
		off += leadInDropOffsetZ(tool, downZ, landLate - dist, leadInCurveL);
	}
	if (liftEarly > 1e-4f && dist > strokeLen - liftEarly) {
		off += leadOutClimbOffsetZ(tool, downZ, dist - (strokeLen - liftEarly), leadOutCurveL);
	}
	return off;
}

float polylineLength(const std::vector<glm::vec2>& pts)
{
	float total = 0.f;
	for (size_t i = 1; i < pts.size(); ++i) {
		total += glm::length(pts[i] - pts[i - 1]);
	}
	return total;
}

bool extendClosedStrokeForLeads(std::vector<glm::vec2>& poly,
									   const ecs::CToolSettings& tool)
{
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

glm::vec2 pointAtArcLength(const std::vector<glm::vec2>& pts, float s)
{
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

std::vector<glm::vec2> subPolyline(const std::vector<glm::vec2>& pts, float s0, float s1)
{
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

glm::vec2 polylineTangentAtStart(const std::vector<glm::vec2>& pts, float lookMm)
{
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

glm::vec2 polylineTangentAtEnd(const std::vector<glm::vec2>& pts, float lookMm)
{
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

PolylineCurvatureTrend polylineCurvatureTrendAtEnd(const std::vector<glm::vec2>& pts,
														  float lookMm)
{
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

void appendArcExtension(std::vector<glm::vec2>& out, glm::vec2 at, glm::vec2 dir, float k,
							   float extra, float kRate)
{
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

std::vector<glm::vec2> strokeContinuation(const std::vector<glm::vec2>& poly, bool atStart,
												 float lengthMm)
{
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

bool extendOpenStrokeForLeads(std::vector<glm::vec2>& poly, const ecs::CToolSettings& tool)
{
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

bool extendStrokeForLeads(std::vector<glm::vec2>& poly, const ecs::CToolSettings& tool)
{
	if (extendClosedStrokeForLeads(poly, tool)) {
		return true;
	}
	return extendOpenStrokeForLeads(poly, tool);
}

int leadMaxSteps(const ecs::CToolSettings& tool)
{
	return std::max(1, tool.leadSteps);
}

float leadTolEffective(const ecs::CToolSettings& tool)
{
	return std::max(1e-4f, tool.leadTolMm);
}

std::vector<float> sampleLeadX(float L, float h, float p, float xStart, float xEnd,
									  float tol, int maxSteps)
{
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

std::vector<float> sampleLeadS(float L, float h, float p, float sStart, float sEnd,
									  float tol, int maxSteps)
{
	// Map onto sampleLeadX's descending frame: x = L - s keeps z identical.
	const auto xs = sampleLeadX(L, h, p, L - sStart, L - sEnd, tol, maxSteps);
	std::vector<float> ss;
	ss.reserve(xs.size());
	for (float x : xs) {
		ss.push_back(L - x);
	}
	return ss;
}

bool onWayTo(glm::vec2 from, glm::vec2 mid, glm::vec2 to)
{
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

glm::vec2 travelAimPoint(const ecs::CToolSettings& tool, glm::vec2 from,
								const std::vector<glm::vec2>& poly)
{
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

float hopHandoffMm(const ecs::CToolSettings& tool)
{
	// Same leftover as travelAimPoint (1e-3). A flat +1 mm slop is larger than
	// a 0.6 mm fillet and hopAlreadyPassed then eats the whole corner.
	return leadOutStandoffMm(tool, 1.f, 1e9f) + leadInStandoffMm(tool, 1.f, 1e9f) +
		   std::max(0.f, tool.travelFilletMm) + 1e-3f;
}

bool hopAlreadyPassed(glm::vec2 origin, glm::vec2 here, glm::vec2 p, float besideMm)
{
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

float hopRoundRadiusMm(const ecs::CToolSettings& tool, float riseMm, float runMm)
{
	const float R = std::max(0.f, tool.travelFilletMm);
	return std::min(std::min(R, std::max(0.f, riseMm)), std::max(0.f, runMm));
}

int hopArcSteps(float radius, float tol)
{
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

std::vector<glm::vec3> climbRoundedPoints(const ecs::CToolSettings& tool, glm::vec2 at,
												 float fromZ, float safeZ, glm::vec2 toward,
												 float tol)
{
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

std::vector<glm::vec3> climbFromHoverPoints(const ecs::CToolSettings& tool, glm::vec2 at,
												   float fromZ, float safeZ, glm::vec2 toward,
												   glm::vec2 /*fromDir*/, float tol)
{
	return climbRoundedPoints(tool, at, fromZ, safeZ, toward, tol);
}

std::vector<glm::vec3> descendRoundedPoints(const ecs::CToolSettings& tool, glm::vec2 at,
												   float toZ, float safeZ, glm::vec2 fromPt,
												   float tol)
{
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

LeadPreview3D previewLeadInPath3D(const ecs::CToolSettings& tool, glm::vec2 from,
										 glm::vec2 start, glm::vec2 dir,
										 const std::vector<glm::vec2>* strokePath,
										 float leadScale)
{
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

LeadPreview3D previewLeadOutPath3D(const ecs::CToolSettings& tool, glm::vec2 end,
										  glm::vec2 dir,
										  const std::vector<glm::vec2>* strokePath,
										  const glm::vec2* nextEntry,
										  float leadScale,
										  float fromZ)
{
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

float leadInOutsideMm(const ecs::CToolSettings& tool, float strokeLenMm)
{
	if (!leadInEnabled(tool)) {
		return 0.f;
	}
	return std::max(0.f, tool.leadInMm - leadOverlapInEffective(tool, strokeLenMm));
}

float leadOutOutsideMm(const ecs::CToolSettings& tool, float strokeLenMm)
{
	if (!leadOutEnabled(tool)) {
		return 0.f;
	}
	return std::max(0.f, tool.leadOutMm - leadOverlapOutEffective(tool, strokeLenMm));
}

} // namespace plot
} // namespace rigkit
