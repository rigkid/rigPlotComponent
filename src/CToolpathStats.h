#pragma once

#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief Cached layer toolpath stats (recomputed after generate / import). */
struct CToolpathStats {
	int totalPaths = 0;
	int totalPoints = 0;
	float totalDistance = 0.f;
	float estimatedTime = 0.f;

	std::vector<sProp> GetProperties() {
		return {{0, "Paths", EPT_INT, &totalPaths},
				{1, "Points", EPT_INT, &totalPoints},
				{2, "Distance", EPT_FLOAT, &totalDistance},
				{3, "Est. Time", EPT_FLOAT, &estimatedTime}};
	}
};

} // namespace ecs
} // namespace rigkit
