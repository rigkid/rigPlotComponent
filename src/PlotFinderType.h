#pragma once

/**
 * @file
 * @brief Enum naming the image-to-stroke finder algorithms.
 * @details The selection only — finder code lives in rigPlotFinders.
 */

#include <cstdint>

namespace rigkit {
namespace ecs {

/**
 * @brief Image-to-stroke algorithm selection (plot finder).
 * @details Ordinals match the ofx plotter port surface so `.rig` and settings
 * bags stay stable as fulfillments land in rigPlotFinders. UI and
 * `finderImplemented` only expose algorithms that run today.
 */
enum class PlotFinderType : uint8_t {
	SketchLines = 0,
	CrossHatch,
	Spiral,
	Stippling,
	Contours,
	Potrace,
	SketchCurves,
	SketchFlowField,
	SketchSobelEdges,
	ParallelHatch,
	StreamlineHatch,
	AdaptiveHatch,
	ArchimedeanSpiral,
	LogarithmicSpiral,
	AdaptiveSpiral,
	VoronoiStippling,
	GridFinder,
	MazeFinder,
	VoronoiFill,
	CompositeFinder
};

} // namespace ecs
} // namespace rigkit
