#pragma once

#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Source artwork placement on the bed (offset / scale / rotate).
 */
struct CSourcePlacement {
	float offsetX = 0.f;
	float offsetY = 0.f;
	float scale = 1.f;
	float rotateDeg = 0.f;
	bool flipX = false;
	bool flipY = false;

	std::vector<sProp> GetProperties() {
		return {{0, "Offset X", EPT_FLOAT, &offsetX}, {1, "Offset Y", EPT_FLOAT, &offsetY},
				{2, "Scale", EPT_FLOAT, &scale},	  {3, "Rotate (deg)", EPT_FLOAT, &rotateDeg},
				{4, "Flip X", EPT_BOOL, &flipX},	  {5, "Flip Y", EPT_BOOL, &flipY}};
	}
};

} // namespace ecs
} // namespace rigkit
