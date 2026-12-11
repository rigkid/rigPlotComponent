#pragma once

/**
 * @file
 * @brief Step header component for document pipeline and per-layer effect entities.
 * @details Each step is a child entity linked to its owner (`docEntity` or a
 * `CPlotLayer` entity) via `CRelationship` (`parent` + `order`). Parameter data
 * lives on a sibling `CStep*` component on the same entity.
 */

#include <cstdint>
#include <string>
#include <vector>

#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief Which modifier stack a `CPlotStep` child entity belongs to. */
enum class PlotStepSlot : int {
	Pipeline = 0,	 ///< Document prepare pipeline (parent = docEntity)
	LayerEffect = 1, ///< Per-layer path effect (parent = layerEntity)
};

inline constexpr const char* kPlotStepSlotNames[] = {"Pipeline", "Layer Effect"};
inline constexpr const char* kPlotStepSlotIds[] = {"pipeline", "layer_effect"};
inline constexpr int kPlotStepSlotCount = 2;

/**
 * @brief Header component shared by every plot pipeline and layer-effect step entity.
 * @details Ordering lives on `CRelationship::order`; parameters live on a
 * sibling `CStep*` component. `zoneId` limits a `LayerEffect` step to paths
 * whose bounds intersect that workzone (empty = all paths).
 */
struct CPlotStep {
	bool enabled = true;
	PlotStepSlot slot = PlotStepSlot::Pipeline;
	std::string zoneId;

	std::vector<sProp> GetProperties() {
		return {{0, "Enabled", EPT_BOOL, &enabled},
				{1, "Slot", EPT_ENUM, &slot, kPlotStepSlotNames, kPlotStepSlotCount},
				{2, "Zone Id", EPT_STRING, &zoneId}};
	}
};

} // namespace ecs
} // namespace rigkit
