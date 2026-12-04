#include "ToolEmitFingerprint.h"

#include <bit>

namespace rigkit {
namespace plot {

uint32_t toolEmitFingerprint(const ecs::CToolSettings& t)
{
	uint32_t h = 0;
	auto mix = [&h](uint32_t bits) { h ^= bits + 0x9e3779b9u + (h << 6) + (h >> 2); };
	auto mixF = [&](float v) { mix(std::bit_cast<uint32_t>(v)); };
	mixF(t.toolDownZ);
	mixF(t.toolUpZ);
	mixF(t.toolContactZ);
	mixF(t.drawSpeed);
	mixF(t.travelSpeed);
	mixF(t.extrudeSpeedMmS);
	mix(static_cast<uint32_t>(t.extrudeMode));
	mix(static_cast<uint32_t>(t.extrudeAxis));
	mixF(t.axisMaxMmS);
	mixF(t.kickstartMm);
	mixF(t.retractStartMm);
	mixF(t.retractFinishMm);
	mixF(t.retractMm);
	mix(static_cast<uint32_t>(t.primeMode));
	mixF(t.primeMm);
	mixF(t.cornerFromDeg);
	mixF(t.cornerToDeg);
	mixF(t.cornerExtrudeMmS);
	mixF(t.cornerDistanceMm);
	mix(t.cornerEnabled);
	mixF(t.leadInMm);
	mixF(t.leadOutMm);
	mixF(t.leadOverlapMm);
	mixF(t.leadHeightMm);
	mixF(t.leadInCurvePow);
	mixF(t.leadOutCurvePow);
	mixF(t.leadTolMm);
	mixF(t.leadHopCompensation);
	mixF(t.travelFilletMm);
	mixF(t.arcTolMm);
	mixF(t.easeInMm);
	mixF(t.easeOutMm);
	mixF(t.easeMinFeedFrac);
	mixF(t.strokeDropMm);
	mixF(t.strokeDropDistanceMm);
	mix(t.smoothLeads);
	mix(t.feedEasing);
	mix(t.slowTravels);
	mix(t.arcOutput);
	mix(t.visibleLayersOnly);
	mix(t.backToBack);
	mix(t.lagCompensation);
	mixF(t.brush.lagTipMm);
	mixF(t.brush.lagMaxMm);
	mixF(t.brush.lagP1.x);
	mixF(t.brush.lagP1.y);
	mixF(t.brush.lagP2.x);
	mixF(t.brush.lagP2.y);
	mixF(t.brush.gapMaxMm);
	mix(static_cast<uint32_t>(t.leadSteps));
	return h;
}

} // namespace plot
} // namespace rigkit
