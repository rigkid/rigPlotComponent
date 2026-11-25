#pragma once

/**
 * @file
 * @brief Physical knife / cutter POD - kerf and blade geometry.
 * @details Contact Z, feeds, and leads stay on `CToolSettings`. Drag offset
 * is a measured fact; hosts may later warp the cut path with it.
 */

#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Measured facts about the blade in the holder.
 * @details `offsetMm` is swivel-to-tip. It does not move G-code XY until a
 * cutter-compensation pass consumes it.
 */
struct CKnife {
	float kerfMm = 0.5f;
	float offsetMm = 0.f;
	float angleDeg = 45.f;

	std::vector<sProp> GetProperties() {
		return {{0, "Kerf", EPT_FLOAT, &kerfMm},
				{1, "Offset", EPT_FLOAT, &offsetMm},
				{2, "Angle", EPT_FLOAT, &angleDeg}};
	}
};

} // namespace ecs
} // namespace rigkit
