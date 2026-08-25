#pragma once

/**
 * @file
 * @brief Doc-owned gradient library POD that path paint indices point into.
 */

#include <vector>
#include "CGradient.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Doc-owned paint library for path fill/stroke gradient indices.
 * @details Lives on the plot-doc entity. CPaths::pathFillPaint / pathStrokePaint
 * index into `gradients` (−1 = solid from pathColors / pathStrokeColors).
 */
struct CPaintLibrary {
	std::vector<CGradient> gradients;

	bool empty() const { return gradients.empty(); }
	void clear() { gradients.clear(); }

	/** @brief No scalar fields; gradients edit via the Paints panel. */
	std::vector<sProp> GetProperties() { return {}; }
};

/** @brief Sentinel: path uses solid colour arrays, not a library gradient. */
inline constexpr int32_t kPaintSolid = -1;

} // namespace ecs
} // namespace rigkit
