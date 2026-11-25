#pragma once

/**
 * @file
 * @brief Enum naming the image-to-stroke finder algorithms.
 * @details The selection only - finder code lives in rigPlotFinders.
 */

#include <cstdint>

namespace rigkit {
namespace ecs {

/**
 * @brief Image-to-stroke algorithm selection (plot finder).
 * @details Ordinals stay stable so `.rig` and settings bags do not shift.
 * Fulfillments live in rigPlotFinders.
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
	CompositeFinder,
	PaintStrokes, ///< full-coverage brush-stroke daubs along the edge-tangent field
	CurveFit,	  ///< threshold contours + Schneider cubic fit (constrained handles)
	StampGrid	  ///< resize/process cells then map to CStamp.gradation (one pad colour)
};

} // namespace ecs
} // namespace rigkit
