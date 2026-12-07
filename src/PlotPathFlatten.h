#pragma once

/**
 * @file
 * @brief Flatten and measure `CPaths` layer stroke bags (plotter helpers over `rigComponent/PathFlatten.h`).
 */

#include <glm/glm.hpp>
#include <vector>

#include "CPaths.h"
#include "PathFlatten.h"

namespace rigkit {
namespace plot {

/** @brief Flatten every stroke in a CPaths bag. */
std::vector<std::vector<glm::vec2>> flattenPaths(const ecs::CPaths& paths, float tolMm = 0.25f);

/** @brief Rough draw / pen-up travel lengths for prepare UI. */
struct PathTravelStats {
	int pathCount = 0;
	int drawPathCount = 0;
	float drawMm = 0.f;
	float travelMm = 0.f;
};

/**
 * @brief Sum flattened stroke lengths + gaps between consecutive path ends/starts.
 * @details Travel-marked paths count toward travelMm only (not drawMm).
 */
PathTravelStats measurePaths(const ecs::CPaths& paths, float flattenTolMm = 0.25f);

} // namespace plot
} // namespace rigkit
