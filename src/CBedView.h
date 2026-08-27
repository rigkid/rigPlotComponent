#pragma once

#include <glm/glm.hpp>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Paper bed camera in screen pixels - shared by GL preview and Kit overlay.
 * @details Default is Y-down (`screen = originPx + mm * scale`). Plotter sets
 * @ref yUp so machine +Y is screen-up (origin at the bottom of the envelope).
 */
struct CBedView {
	float scalePxPerMm = 2.5f;
	glm::vec2 originPx{40.f, 40.f};
	bool yUp = false; ///< True: machine / bed Y-up. False: page / SVG Y-down.

	glm::vec2 mmToPx(const glm::vec2& mm) const {
		const float sy = yUp ? -scalePxPerMm : scalePxPerMm;
		return {originPx.x + mm.x * scalePxPerMm, originPx.y + mm.y * sy};
	}

	glm::vec2 pxToMm(const glm::vec2& px) const {
		if (scalePxPerMm <= 0.f) {
			return {};
		}
		const float sy = yUp ? -scalePxPerMm : scalePxPerMm;
		return {(px.x - originPx.x) / scalePxPerMm, (px.y - originPx.y) / sy};
	}

	std::vector<sProp> GetProperties() {
		return {{0, "Scale Px/Mm", EPT_FLOAT, &scalePxPerMm},
				{1, "Origin Px", EPT_VEC2, &originPx},
				{2, "Y Up", EPT_BOOL, &yUp}};
	}
};

} // namespace ecs
} // namespace rigkit
