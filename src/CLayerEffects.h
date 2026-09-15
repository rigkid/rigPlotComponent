#pragma once

#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief One per-layer path effect (`z_wave`, `wave`, `dash`, `tick`, `stroke_lift`, `filter`).
 * @details `optionsJson` is a small JSON object read by rigPlotProcessors;
 * missing keys fall back to that effect's catalog defaults, so a partial object
 * is valid. When `zoneId` is set, only paths whose bounds intersect that
 * workzone run - the rest pass through untouched.
 */
struct CLayerEffectStep {
	std::string effectId;
	bool enabled = true;
	std::string optionsJson;
	std::string zoneId;
};

/**
 * @brief Ordered path effects on a plot layer - data only.
 * @details Runs after the document path-planning pipeline, so effects modulate
 * strokes that are already merged and ordered, and before bed snippets, so a
 * paint-pickup detour never inherits artwork modulation.
 */
struct CLayerEffects {
	std::vector<CLayerEffectStep> steps;

	std::vector<sProp> GetProperties() {
		return {};
	}
};

} // namespace ecs
} // namespace rigkit
