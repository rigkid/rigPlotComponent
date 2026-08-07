#pragma once

#include <glm/glm.hpp>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Paper bed camera in screen pixels — shared by GL preview and Kit overlay.
 * @details `screen = originPx + mm * scalePxPerMm` (Y-down, matches host ortho).
 */
struct CBedView {
	float scalePxPerMm = 2.5f;
	glm::vec2 originPx{40.f, 40.f};

	glm::vec2 mmToPx(const glm::vec2& mm) const {
		return originPx + mm * scalePxPerMm;
	}

	glm::vec2 pxToMm(const glm::vec2& px) const {
		if (scalePxPerMm <= 0.f) {
			return {};
		}
		return (px - originPx) / scalePxPerMm;
	}

	std::vector<sProp> GetProperties() {
		return {{0, "Scale Px/Mm", EPT_FLOAT, &scalePxPerMm},
				{1, "Origin Px", EPT_VEC2, &originPx}};
	}
};

} // namespace ecs
} // namespace rigkit
