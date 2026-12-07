#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Paper bed camera and 2D canvas view preferences - shared by GL preview and Kit overlay.
 * @details Axis direction (`yUp` / `yDown`) comes from the document's `CSpatialFrame` component;
 * pass `CSpatialFrame` into `rigkit::CanvasMap2D` to convert between mm and screen pixels.
 * Persisted on the document entity as `x.rigkit.bed_view`.
 */
struct CBedView {
	enum class CoordSpace : int { Machine = 0, Document = 1, Workzone = 2 };

	float scalePxPerMm = 2.5f;
	glm::vec2 originPx{40.f, 40.f};
	bool fitted = false; ///< True once camera framing has been set/saved (skips auto-fit on open).

	// 2D canvas preview & chrome overlays.
	bool showImages = true;
	bool showFinders = false;
	bool showStamps = false;
	bool showTravels = false;
	bool showToolpath = true;
	bool showPaint = false;
	bool showMargins = true;
	bool showBleed = true;
	bool showSlug = false;
	bool showRulers = true;
	bool showGuides = true;
	CoordSpace coordSpace = CoordSpace::Machine;
	std::string rulerWorkzoneId;

	std::vector<sProp> GetProperties() {
		return {{0, "Scale Px/Mm", EPT_FLOAT, &scalePxPerMm},
				{1, "Origin Px", EPT_VEC2, &originPx}};
	}
};

} // namespace ecs
} // namespace rigkit
