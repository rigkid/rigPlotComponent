#pragma once

/**
 * @file
 * @brief Per-MEcs registry of stamp grid / separation / calibration emit ops.
 * @details Leaf pack rigPlotStamp fills function slots in setup(). VectorDoc
 * and rigPlotterUi dispatch through this table so GPL finders never own
 * MIT stamp fulfillment. Not an ECS Update/Draw system.
 */

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "CFinderSettings.h"
#include "CPaths.h"
#include "CStamp.h"
#include "CStampPreview.h"
#include "CWorkingRaster.h"

namespace rigkit {

class MEcs;

namespace plot {

/**
 * @brief Excess burn grid in the same space as stamp preview path centres.
 * @details Host resolves the workzone rect and cell pitch. cols/rows 0
 * disables burns. bright is optional SecondaryPlate density (0 = black, 1 =
 * white); size must equal cols * rows when set.
 */
struct StampExcessGrid {
	float originX = 0.f;
	float originY = 0.f;
	float cellW = 10.f;
	float cellH = 10.f;
	int cols = 0;
	int rows = 0;
	std::vector<float> bright;
	/// Optional SecondaryPlate white cutoff (< 0 falls back to main process.skipWhite).
	float skipWhite = -1.f;

	int capacity() const { return (cols > 0 && rows > 0) ? cols * rows : 0; }

	bool hasBrightness() const {
		return static_cast<int>(bright.size()) == capacity() && capacity() > 0;
	}
};

/**
 * @brief Sample @p raster into @p grid.bright (cell centres, 0 = black).
 * @details Outside the raster draw rect stays white (1). Cleared when empty.
 */
void fillStampExcessBrightness(StampExcessGrid& grid, const ecs::CWorkingRaster& raster);

/**
 * @brief Sample processed @p preview into @p grid.bright (cell centres, 0 = black).
 * @details Preserves the excess layer's own tone / dither / separation settings.
 * Outside the preview draw rect stays white (1). Cleared when empty.
 */
void fillStampExcessBrightness(StampExcessGrid& grid, const ecs::CStampPreview& preview);

/**
 * @brief Optional stamp grid / separation / generator slots for one MEcs world.
 * @details Unset slots mean rigPlotStamp was not registered. Callers log and
 * return cleanly - no fake stubs that pretend to work.
 */
struct StampRegistry {
	std::function<bool(const std::string&, const ecs::StampProcessSettings&, float, float, float,
					   float, const std::string&, ecs::CWorkingRaster&)>
		separateImageToWorkingRaster;
	std::function<glm::vec3(const ecs::StampProcessSettings&)> stampSeparationPreviewRgb;
	std::function<int(const ecs::CWorkingRaster&, const ecs::StampProcessSettings&,
					  const ecs::CStamp&, ecs::CPaths&, ecs::CStampPreview&,
					  const StampExcessGrid&)>
		runStampGrid;
	std::function<uint64_t(const ecs::CWorkingRaster&, const ecs::StampProcessSettings&,
						   const ecs::CStamp&)>
		stampPreviewInputKey;
	std::function<ecs::CStampPreview(const ecs::CWorkingRaster&, const ecs::StampProcessSettings&,
									 const ecs::CStamp&)>
		buildStampPreview;
	std::function<int(ecs::CPaths&, const ecs::CStamp&, const std::vector<glm::vec4>&)>
		appendStampCorners;
	std::function<int(const ecs::CStamp&, ecs::CPaths&, int, int)> emitPressureTestGrid;
	std::function<int(const ecs::CStamp&, ecs::CPaths&, const StampExcessGrid&)>
		emitOverstampTestGrid;
	std::function<int(const ecs::CStamp&, ecs::CPaths&, const StampExcessGrid&)>
		emitOverstampMixTestGrid;
	std::function<int(const ecs::CStamp&, ecs::CPaths&, const StampExcessGrid&)>
		emitOverstampStackTestGrid;
	std::function<int(const ecs::CStamp&, ecs::CPaths&, const StampExcessGrid&)>
		emitGradientTestGrid;

	bool available() const { return runStampGrid && buildStampPreview; }
};

/** @brief Stamp registry for @p ecs (created on first use). */
StampRegistry& stampRegistry(MEcs& ecs);
const StampRegistry& stampRegistry(const MEcs& ecs);

} // namespace plot
} // namespace rigkit