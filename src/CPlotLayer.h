#pragma once

#include <glm/glm.hpp>
#include <cstdint>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief Soft layer mask source (SvgKit PathEntity mask lane). */
enum class PlotMaskSource : int { None = 0, PathIndex = 1 };

/**
 * @brief Plot layer metadata (POD colour + optional path mask).
 * @details Soft/CPU masks use maskSource + maskPathIndex. GPU bake+blit opts in
 * via CCompositePass (rigCompositor) — keep both in sync with LayerMaskOps.
 */
struct CPlotLayer {
	int index = 0;
	bool visible = true;
	bool locked = false;
	glm::vec4 color{0.f, 0.f, 0.f, 1.f};
	std::string name = "Layer";
	int maskSource = static_cast<int>(PlotMaskSource::None);
	int maskPathIndex = -1; ///< Into this layer's CPaths when maskSource == PathIndex
	bool invertMask = false;

	std::vector<sProp> GetProperties() {
		return {{0, "Name", EPT_STRING, &name},
				{1, "Index", EPT_INT, &index},
				{2, "Visible", EPT_BOOL, &visible},
				{3, "Locked", EPT_BOOL, &locked},
				{4, "Mask Source", EPT_INT, &maskSource},
				{5, "Mask Path", EPT_INT, &maskPathIndex},
				{6, "Invert Mask", EPT_BOOL, &invertMask}};
	}
};

} // namespace ecs
} // namespace rigkit
