#pragma once

#include <glm/glm.hpp>
#include <cstdint>
#include <string>
#include <vector>

#include "LengthUnit.h"
#include "OriginAnchor.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Vector-document session fields on the singleton doc entity.
 * @details Page trim lives on `CPage` (`rig.layout.page`) - same type
 * Relay uses. Workzones stay on separate entities (`CArtboard` +
 * `CArtboardFixture`). Placement is dual-mode - the envelope is a limit box,
 * not a scene parent:
 * - `workspaceId` empty (or leftover `"machine"`): unattached; `offsetX/Y/Z`
 *   are **machine mm** of the Doc Origin corner. Z is the sheet plane.
 * - workzone set: `offsetX/Y/Z` are **zone-local mm** from the zone origin
 *   cell; the document rides with that zone. `originHeight` is the zone
 *   envelope cell (min / center / max Z) that local 0 sits on; `offsetZ` is
 *   extra from there.
 * `workspaceId` matches `CArtboard::id`. Empty does not become the first root.
 */
struct CVectorDoc {
	std::string name = "Untitled";
	LengthUnit displayUnit = LengthUnit::Millimetre;
	std::string sourcePath;
	std::string workingSvgPath;
	uint32_t docId = 0;
	int activeLayerIndex = 0;

	/// Artboard id this document is placed on. Empty = unattached (machine mm).
	std::string workspaceId;
	/// Place X/Y/Z: machine mm of Doc Origin when unattached; zone-local mm from
	/// the origin cell when attached. Unattached Z is the sheet plane. Attached
	/// Z is extra from the `originHeight` envelope cell.
	float offsetX = 0.f;
	float offsetY = 0.f;
	float offsetZ = 0.f;
	int originHeight = plot::kAnchorHeightMin;
	/// Chord error (mm) when approximating curves with line segments.
	/// Smaller is smoother. Present, Pathfinder, G-code, the pipeline, and fill insets read this.
	float flattenTolMm = 0.05f;

	std::vector<sProp> GetProperties() {
		return {{0, "Name", EPT_STRING, &name},
				{1, "Source Path", EPT_STRING, &sourcePath},
				{2, "Working SVG", EPT_STRING, &workingSvgPath},
				{3, "Active Layer", EPT_INT, &activeLayerIndex},
				{4, "Workzone Id", EPT_STRING, &workspaceId},
				{5, "Place X (mm)", EPT_FLOAT, &offsetX},
				{6, "Place Y (mm)", EPT_FLOAT, &offsetY},
				{7, "Place Z (mm)", EPT_FLOAT, &offsetZ},
				{8, "Origin Height", EPT_ENUM, &originHeight, plot::kOriginAnchorHeightLabels,
				 plot::kOriginAnchorHeightCount},
				{9, "Flatten Tol (mm)", EPT_FLOAT, &flattenTolMm}};
	}
};

/** @brief Scopes a layer (or other entity) to a vector document id. */
struct CVectorDocRef {
	static constexpr bool kNoProperties = true;

	uint32_t docId = 0;
};

} // namespace ecs
} // namespace rigkit
