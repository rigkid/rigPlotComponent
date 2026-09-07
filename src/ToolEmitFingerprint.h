#pragma once

/**
 * @file
 * @brief Hash the `CToolSettings` fields that change an emitted toolpath.
 * @details One hash for Output dirty tracking and the 3D preview, so the two cannot drift
 * apart about whether a tool change matters.
 */

#include <cstdint>
#include <cstring>
#include "CToolSettings.h"

namespace rigkit {
namespace plot {

/**
 * @brief Fingerprint of CToolSettings fields that change emitted G-code / Toolpath 3D.
 * @details Shared so Output dirty tracking and the 3D preview cannot drift. Mixes every
 * field that changes emitted G-code / Toolpath 3D (leads, fillet, feeds, arcs,
 * back-to-back). Brush-width fields stay out - they only affect the bed strip.
 */
inline uint32_t toolEmitFingerprint(const ecs::CToolSettings& t) {
	auto mix = [](uint32_t h, float v) {
		uint32_t bits = 0;
		static_assert(sizeof(bits) == sizeof(v), "float size");
		std::memcpy(&bits, &v, sizeof(bits));
		h ^= bits + 0x9e3779b9u + (h << 6) + (h >> 2);
		return h;
	};
	uint32_t h = 0;
	h = mix(h, t.toolDownZ);
	h = mix(h, t.toolUpZ);
	h = mix(h, t.drawSpeed);
	h = mix(h, t.travelSpeed);
	h = mix(h, t.leadInMm);
	h = mix(h, t.leadOutMm);
	h = mix(h, t.leadOverlapMm);
	h = mix(h, t.leadHeightMm);
	h = mix(h, t.leadInCurvePow);
	h = mix(h, t.leadOutCurvePow);
	h = mix(h, t.leadTolMm);
	h = mix(h, t.leadHopCompensation);
	h = mix(h, t.travelFilletMm);
	h = mix(h, t.arcTolMm);
	h = mix(h, t.easeInMm);
	h = mix(h, t.easeOutMm);
	h = mix(h, t.easeMinFeedFrac);
	h = mix(h, t.strokeDropMm);
	h = mix(h, t.strokeDropDistanceMm);
	h ^= t.smoothLeads ? 1u : 0u;
	h ^= t.feedEasing ? 2u : 0u;
	h ^= t.slowTravels ? 4u : 0u;
	h ^= t.arcOutput ? 8u : 0u;
	h ^= t.visibleLayersOnly ? 16u : 0u;
	h ^= t.backToBack ? 32u : 0u;
	h ^= static_cast<uint32_t>(t.leadSteps) * 0x85ebca6bu;
	return h;
}

} // namespace plot
} // namespace rigkit
