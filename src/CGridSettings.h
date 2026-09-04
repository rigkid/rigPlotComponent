#pragma once

#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Grid generator tuning on the plot doc entity - data only.
 * @details Algorithms live in rigPlotGenerators. Frame defaults to paper size.
 */
struct CGridSettings {
	bool enabled = true;
	/** @brief Emit horizontal lines (rows along Y). */
	bool horizontal = true;
	/** @brief Emit vertical lines (columns along X). */
	bool vertical = true;
	/** @brief Inward margin from the paper edge on all sides. */
	float insetMm = 5.f;
	/** @brief Spacing between vertical lines along X. */
	float spacingXMm = 10.f;
	/** @brief Spacing between horizontal lines along Y. */
	float spacingYMm = 10.f;
	/** @brief True = closed rectangles per cell / band instead of full-length lines. */
	bool asRects = false;

	std::vector<sProp> GetProperties() {
		return {{0, "Enabled", EPT_BOOL, &enabled},
				{1, "Horizontal", EPT_BOOL, &horizontal},
				{2, "Vertical", EPT_BOOL, &vertical},
				{3, "Inset (mm)", EPT_FLOAT, &insetMm},
				{4, "Spacing X (mm)", EPT_FLOAT, &spacingXMm},
				{5, "Spacing Y (mm)", EPT_FLOAT, &spacingYMm},
				{6, "As Rectangles", EPT_BOOL, &asRects}};
	}
};

} // namespace ecs
} // namespace rigkit
