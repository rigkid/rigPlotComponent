#pragma once

/**
 * @file
 * @brief Per-MEcs registry of finder / processor / generator pipeline ops.
 * @details Leaf packs (rigPlotFinders, rigPotrace, rigPainty, rigPlotProcessors,
 * rigPlotGenerators) fill slots in setup(). VectorDoc calls through this table
 * so rigPlotter never hard-links those leaves. Not an ECS Update/Draw system.
 */

#include <cstdint>
#include <entt/entt.hpp>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>

#include "CBorderSettings.h"
#include "CCropmarkSettings.h"
#include "CFillLibrary.h"
#include "CFinderSettings.h"
#include "CGridSettings.h"
#include "CPaths.h"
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
 * @details Unset slots mean the leaf pack was not registered. Callers check
 * availability and return cleanly - no fake stubs that pretend to work.
 */
struct PlotPipelineRegistry {
	using FinderFn = std::function<int(const ecs::CWorkingRaster&, const ecs::CFinderSettings&,
									   ecs::CPaths&, const ecs::CStamp*)>;

	// Processors (read child CPlotStep + CStep* entities on ownerEntity / layerEntity)
	std::function<int(const MEcs&, entt::entity, ecs::CPaths&, const ecs::CToolSettings&, float)>
		runPipeline;
	std::function<int(const MEcs&, entt::entity, ecs::CPaths&, const std::vector<LayerEffectZone>&,
					  std::vector<std::string>*, float)>
		runLayerEffects;
	std::function<int(const std::vector<ecs::FillStep>&, ecs::CPaths&, const ecs::CToolSettings&,
					  float)>
		runFillSteps;

	// Generators
	std::function<int(ecs::CPaths&, float, float, const ecs::CCropmarkSettings&)> appendCropmarks;
	std::function<int(ecs::CPaths&, float, float, const ecs::CBorderSettings&)> appendBorder;
	std::function<int(ecs::CPaths&, float, float, const ecs::CGridSettings&)> appendGrid;
	std::function<int(ecs::CPaths&, const ecs::CPath&, const ecs::FillStyle&, bool, bool, float)>
		appendShapeFill;
	std::function<int(ecs::CPaths&, const ecs::CPath&, bool, float, float, float)> clipPathsToShape;

	// Raster loaders + per-finder dispatch table
	std::function<bool(const std::string&, int&, int&)> probeImageSize;
	std::function<bool(const std::string&, ecs::CWorkingRaster&, float, float)> loadGreyscaleFile;
	std::unordered_map<int, FinderFn> finders;

	/** @brief Register a finder leaf implementation for @p type. */
	void registerFinder(ecs::PlotFinderType type, FinderFn fn);

	/** @brief True when a pack registered an algorithm for @p type. */
	bool hasFinder(ecs::PlotFinderType type) const;

	/**
	 * @brief Run the registered finder for `settings.plotFinderType` into @p out.
	 * @details Clears @p out first. Returns 0 when no pack registered that type.
	 */
	int runFinder(const ecs::CWorkingRaster& raster, const ecs::CFinderSettings& settings,
				  ecs::CPaths& out, const ecs::CStamp* stamp = nullptr) const;
};

/** @brief Pipeline registry for @p ecs (created on first use). */
PlotPipelineRegistry& pipelineRegistry(MEcs& ecs);
const PlotPipelineRegistry& pipelineRegistry(const MEcs& ecs);

} // namespace plot
} // namespace rigkit
