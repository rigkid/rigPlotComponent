#pragma once

/**
 * @file
 * @brief Per-MEcs registry of finder / processor / generator pipeline ops.
 * @details Leaf packs (rigPlotFinders, rigPlotProcessors, rigPlotGenerators)
 * fill function slots in setup(). VectorDoc calls through this table so
 * rigPlotter never hard-links those leaves. Not an ECS Update/Draw system.
 */

#include <algorithm>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "CBorderSettings.h"
#include "CCropmarkSettings.h"
#include "CFillLibrary.h"
#include "CFinderSettings.h"
#include "CGridSettings.h"
#include "CLayerEffects.h"
#include "CPaths.h"
#include "CPlotPipeline.h"
#include "CStamp.h"
#include "CStampPreview.h"
#include "CToolSettings.h"
#include "CWorkingRaster.h"

namespace rigkit {

class MEcs;

namespace plot {

/**
 * @brief Workzone XY rect for optional layer-effect geometric filters.
 * @details Host resolves artboards into document space; processors consume it.
 */
struct LayerEffectZone {
	std::string id;
	float minX = 0.f;
	float minY = 0.f;
	float maxX = 0.f;
	float maxY = 0.f;
};

/**
 * @brief Excess burn grid in the same space as stamp preview path centres.
 * @details Host resolves the workzone rect and cell pitch. cols/rows 0
 * disables burns. bright is optional SecondaryPlate tone (0 = black, 1 =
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

	int capacity() const { return (cols > 0 && rows > 0) ? cols * rows : 0; }

	bool hasBrightness() const {
		return static_cast<int>(bright.size()) == capacity() && capacity() > 0;
	}
};

/**
 * @brief Sample @p raster into @p grid.bright (cell centres, 0 = black).
 * @details Outside the raster draw rect stays white (1). Cleared when empty.
 */
inline void fillStampExcessBrightness(StampExcessGrid& grid, const ecs::CWorkingRaster& raster) {
	const int cap = grid.capacity();
	if (cap <= 0 || raster.empty()) {
		grid.bright.clear();
		return;
	}
	grid.bright.assign(static_cast<size_t>(cap), 1.f);
	const float cellW = std::max(0.2f, grid.cellW);
	const float cellH = std::max(0.2f, grid.cellH);
	for (int i = 0; i < cap; ++i) {
		const int cx = i % grid.cols;
		const int cy = i / grid.cols;
		const float x = grid.originX + (static_cast<float>(cx) + 0.5f) * cellW;
		const float y = grid.originY + (static_cast<float>(cy) + 0.5f) * cellH;
		grid.bright[static_cast<size_t>(i)] =
			static_cast<float>(raster.sampleMm(x, y)) / 255.f;
	}
}

/**
 * @brief Optional finder / processor / generator slots for one MEcs world.
 * @details Unset slots mean the leaf pack was not registered. Callers log and
 * return cleanly - no fake stubs that pretend to work.
 */
struct PlotPipelineRegistry {
	// Processors
	std::function<int(ecs::CPaths&, const ecs::CPlotPipeline&, const ecs::CToolSettings&, float)>
		runPipeline;
	std::function<int(ecs::CPaths&, const ecs::CLayerEffects&, const std::vector<LayerEffectZone>&,
					  std::vector<std::string>*, float)>
		runLayerEffects;

	// Generators
	std::function<int(ecs::CPaths&, float, float, const ecs::CCropmarkSettings&)> appendCropmarks;
	std::function<int(ecs::CPaths&, float, float, const ecs::CBorderSettings&)> appendBorder;
	std::function<int(ecs::CPaths&, float, float, const ecs::CGridSettings&)> appendGrid;
	std::function<int(ecs::CPaths&, const ecs::CPath&, const ecs::FillStyle&, bool, bool, float)>
		appendShapeFill;
	std::function<int(ecs::CPaths&, const ecs::CPath&, bool, float, float, float)> clipPathsToShape;

	// Finders / raster
	std::function<bool(const std::string&, int&, int&)> probeImageSize;
	std::function<bool(const std::string&, ecs::CWorkingRaster&, float, float)> loadGreyscaleFile;
	std::function<bool(const std::string&, const ecs::StampProcessSettings&, float, float, float,
					   float, const std::string&, ecs::CWorkingRaster&)>
		separateImageToWorkingRaster;
	std::function<glm::vec3(const ecs::StampProcessSettings&)> stampSeparationPreviewRgb;
	std::function<int(const ecs::CWorkingRaster&, const ecs::CFinderSettings&, ecs::CPaths&,
					  const ecs::CStamp*)>
		runFinder;
	std::function<int(const ecs::CWorkingRaster&, const ecs::StampProcessSettings&,
					  const ecs::CStamp&, ecs::CPaths&, ecs::CStampPreview&, const StampExcessGrid&)>
		runStampGrid;
	std::function<uint64_t(const ecs::CWorkingRaster&, const ecs::StampProcessSettings&,
						   const ecs::CStamp&)>
		stampPreviewInputKey;
	std::function<ecs::CStampPreview(const ecs::CWorkingRaster&, const ecs::StampProcessSettings&,
									 const ecs::CStamp&)>
		buildStampPreview;
	std::function<int(const ecs::CStamp&, ecs::CPaths&, int, int)> emitPressureTestGrid;
	std::function<int(const ecs::CStamp&, ecs::CPaths&)> emitOverstampTestGrid;
	std::function<int(const ecs::CStamp&, ecs::CPaths&)> emitOverstampMixTestGrid;
	std::function<int(const ecs::CStamp&, ecs::CPaths&)> emitOverstampStackTestGrid;
	std::function<int(const ecs::CStamp&, ecs::CPaths&)> emitGradientTestGrid;
};

/** @brief Pipeline registry for @p ecs (created on first use). */
PlotPipelineRegistry& pipelineRegistry(MEcs& ecs);
const PlotPipelineRegistry& pipelineRegistry(const MEcs& ecs);

} // namespace plot
} // namespace rigkit
