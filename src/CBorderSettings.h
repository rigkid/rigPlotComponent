#pragma once

#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Border generator tuning on the plot doc entity - data only.
 */
struct CBorderSettings {
	bool enabled = true;
	float insetMm = 5.f;
	int loopCount = 1;
	float loopSpacingMm = 2.f;

	std::vector<sProp> GetProperties() {
		return {{0, "Enabled", EPT_BOOL, &enabled},
				{1, "Inset (mm)", EPT_FLOAT, &insetMm},
				{2, "Loop Count", EPT_INT, &loopCount},
				{3, "Loop Spacing", EPT_FLOAT, &loopSpacingMm}};
	}
};

} // namespace ecs
} // namespace rigkit
