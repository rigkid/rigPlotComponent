#pragma once

/**
 * @file
 * @brief Plot layer POD — order, visibility, colour, and mask selection.
 * @details Data only. Mask evaluation and compositing run in the code packs that
 * read this component.
 */

#include <cstdint>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief Soft layer mask source. */
enum class PlotMaskSource : int { None = 0, PathIndex = 1 };

inline constexpr const char* kPlotMaskSourceNames[] = {"None", "Path Index"};
inline constexpr int kPlotMaskSourceCount = 2;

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
	/** @brief Host tool preset stem; empty = document CToolSettings. */
	std::string toolPreset;

	std::vector<sProp> GetProperties() {
		return {{0, "Name", EPT_STRING, &name},
				{1, "Index", EPT_INT, &index},
				{2, "Visible", EPT_BOOL, &visible},
				{3, "Locked", EPT_BOOL, &locked},
				{4, "Color", EPT_COLOR, &color},
				{5, "Mask Source", EPT_ENUM, &maskSource, kPlotMaskSourceNames,
				 kPlotMaskSourceCount},
				{6, "Mask Path", EPT_INT, &maskPathIndex},
				{7, "Invert Mask", EPT_BOOL, &invertMask},
				{8, "Tool Preset", EPT_STRING, &toolPreset}};
	}
};

} // namespace ecs
} // namespace rigkit
