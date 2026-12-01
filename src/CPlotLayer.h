#pragma once

/**
 * @file
 * @brief Plot layer identity - order, visibility, colour, name, tool, generator.
 * @details Layer identity only. Mask + blend live on CCompositePass.
 */

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Plot layer identity (POD).
 * @details Mask + blend live on CCompositePass.
 */
struct CPlotLayer {
	int index = 0;
	bool visible = true;
	bool locked = false;
	glm::vec4 color{0.f, 0.f, 0.f, 1.f};
	std::string name = "Layer";
	/** @brief Last catalog stem copied onto this layer; empty = document tool. */
	std::string toolPreset;
	/** @brief Generator that owns this layer (`grid` / `border` / `cropmarks`); empty = user. */
	std::string generator;
	/**
	 * @brief Stamp re-ink workzone id for this plate.
	 * @details Empty = use the stamp Interval snippet's `zoneId` (single-pad
	 * fallback). Set to a pad zone so multi-colour jobs re-ink per layer.
	 */
	std::string padZoneId;
	/**
	 * @brief Emit an operator pause before this layer in a multi-plate job.
	 * @details Lets a single pad be swapped / re-inked between colour plates.
	 */
	bool pauseBefore = false;

	std::vector<sProp> GetProperties() {
		return {{0, "Name", EPT_STRING, &name},
				{1, "Index", EPT_INT, &index},
				{2, "Visible", EPT_BOOL, &visible},
				{3, "Locked", EPT_BOOL, &locked},
				{4, "Color", EPT_COLOR, &color},
				{5, "Pad Zone", EPT_STRING, &padZoneId},
				{6, "Pause Before", EPT_BOOL, &pauseBefore}};
	}
};

} // namespace ecs
} // namespace rigkit
