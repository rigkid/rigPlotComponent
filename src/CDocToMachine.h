#pragma once

#include <glm/glm.hpp>

namespace rigkit {
namespace ecs {

/**
 * @brief Document → machine transform on the plot-doc entity — data only.
 * @details `origin*` is machine mm of document (0,0). Axes stay +X +Y — origin
 * is an offset, never a sign flip. Derived from placement on every sync — no
 * GetProperties on purpose: hand edits would be overwritten.
 */
struct CDocToMachine {
	static constexpr bool kNoProperties = true;

	float originX = 0.f;
	float originY = 0.f;
	/// Machine Z of the artboard plane (origin-height cell + offsetZ). Added to tool Z at emit.
	float originZ = 0.f;

	glm::vec2 documentToMachine(const glm::vec2& docMm) const {
		return {originX + docMm.x, originY + docMm.y};
	}

	glm::vec2 machineToDocument(const glm::vec2& machineMm) const {
		return {machineMm.x - originX, machineMm.y - originY};
	}
};

} // namespace ecs
} // namespace rigkit
