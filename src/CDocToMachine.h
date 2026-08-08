#pragma once

#include <glm/glm.hpp>

namespace rigkit {
namespace ecs {

/**
 * @brief Document → machine transform on the plot-doc entity — data only.
 * @details `origin*` is machine mm of document (0,0). `sign*` come from the
 * artwork origin corner (document Y-down). Derived from placement on every
 * sync — no GetProperties on purpose: hand edits would be overwritten.
 */
struct CDocToMachine {
	static constexpr bool kNoProperties = true;

	float originX = 0.f;
	float originY = 0.f;
	float signX = 1.f;
	float signY = 1.f;

	void normalize() {
		signX = (signX < 0.f) ? -1.f : 1.f;
		signY = (signY < 0.f) ? -1.f : 1.f;
	}

	glm::vec2 documentToMachine(const glm::vec2& docMm) const {
		return {originX + signX * docMm.x, originY + signY * docMm.y};
	}

	glm::vec2 machineToDocument(const glm::vec2& machineMm) const {
		const float sx = signX != 0.f ? signX : 1.f;
		const float sy = signY != 0.f ? signY : 1.f;
		return {(machineMm.x - originX) / sx, (machineMm.y - originY) / sy};
	}
};

} // namespace ecs
} // namespace rigkit
