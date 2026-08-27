#pragma once

#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Cropmark generator tuning on the plot doc entity - data only.
 * @details Algorithms live in rigPlotGenerators. Frame defaults to paper size.
 */
struct CCropmarkSettings {
	bool enabled = true;
	float lengthMm = 10.f;
	/** @brief Positive = inward from paper edge; negative = outward. */
	float insetMm = 5.f;
	/** @brief True = L arms bleed off the paper; false = inward L (stays on paper). */
	bool outward = true;

	std::vector<sProp> GetProperties() {
		return {{0, "Enabled", EPT_BOOL, &enabled},
				{1, "Length (mm)", EPT_FLOAT, &lengthMm},
				{2, "Inset (mm)", EPT_FLOAT, &insetMm},
				{3, "Outward", EPT_BOOL, &outward}};
	}
};

} // namespace ecs
} // namespace rigkit
