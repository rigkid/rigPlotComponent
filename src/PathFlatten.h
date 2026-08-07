#pragma once

#include <glm/glm.hpp>
#include <vector>
#include "CPath.h"
#include "CPaths.h"

namespace rigkit {
namespace plot {

/**
 * @brief Flatten a CPath to polyline samples (present / G-code).
 * @param path Source commands.
 * @param tolMm Chord error for curves (mm or document units).
 * @details Compound paths (multiple MoveTo) concatenate contours — prefer
 * flattenPathContours when stroking so subpaths are not joined.
 */
std::vector<glm::vec2> flattenPath(const ecs::CPath& path, float tolMm = 0.25f);

/**
 * @brief Flatten depth offsets in lockstep with flattenPath.
 * @param zOffsets One value per non-Close command anchor (pathZOffsets semantics).
 * Empty → returns empty (caller treats as flat toolDownZ).
 * @return Parallel to flattenPath output; Z linearly interpolated along each
 * command segment so depth stays stable across flatten tolerances.
 */
std::vector<float> flattenPathWithDepth(const ecs::CPath& path,
										const std::vector<float>& zOffsets,
										float tolMm = 0.25f);

/**
 * @brief Flatten a CPath into separate contour polylines (split on MoveTo).
 * @details Use for present/stroke of compound paths (letter holes, etc.).
 */
std::vector<std::vector<glm::vec2>> flattenPathContours(const ecs::CPath& path,
													   float tolMm = 0.25f);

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
