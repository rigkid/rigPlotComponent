#pragma once

/**
 * @file
 * @brief Per-MEcs registry of finder / processor / generator pipeline ops.
 * @details Leaf packs (rigPlotFinders, rigPlotProcessors, rigPlotGenerators)
 * fill function slots in setup(). VectorDoc calls through this table so
 * rigPlotter never hard-links those leaves. Not an ECS Update/Draw system.
 */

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
	std::function<int(const ecs::CWorkingRaster&, const ecs::CFinderSettings&, ecs::CPaths&,
					  const ecs::CStamp*)>
		runFinder;
};

/** @brief Pipeline registry for @p ecs (created on first use). */
PlotPipelineRegistry& pipelineRegistry(MEcs& ecs);
const PlotPipelineRegistry& pipelineRegistry(const MEcs& ecs);

} // namespace plot
} // namespace rigkit
