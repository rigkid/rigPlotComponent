#pragma once

#include <glm/glm.hpp>

namespace rigkit {
namespace ecs {

/**
 * @brief Derived document to machine pose (cache) - data only.
 * @details `origin*` is machine mm of document (0,0). Axes stay +X +Y.
 * Authority is Place on `CVectorDoc` (`workspaceId`, `offsetX/Y/Z`) plus
 * `CAnchor` on the doc entity. Fill with `syncDocToMachineFromPlacement`; do not
 * edit this component. No GetProperties - inspector edits would be stale.
 */
struct CDocToMachine {
	static constexpr bool kNoProperties = true;

	float originX = 0.f;
	float originY = 0.f;
	/// Machine Z of the sheet plane. Unattached: Place `offsetZ`. Attached: zone
	/// origin Z + `offsetZ`. Added to tool Z at emit.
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
