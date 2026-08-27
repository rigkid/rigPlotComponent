#pragma once

/**
 * @file
 * @brief Flatten `CPath` curves to polyline samples, then measure, cut, or dash them.
 * @details Present, G-code emit, and dash spans share these samples so a stroke plots the
 * way it looked on screen. Pure helpers over POD - no GPU upload and no ImGui here.
 */

#include <glm/glm.hpp>
#include <utility>
#include <vector>

#include "CPath.h"
#include "CPaths.h"

namespace rigkit {
namespace plot {

/**
 * @brief Flatten a CPath to polyline samples (present / G-code).
 * @param path Source commands.
 * @param tolMm Chord error for curves (mm or document units).
 * @details Compound paths (multiple MoveTo) concatenate contours - prefer
 * flattenPathContours when stroking so subpaths are not joined.
 */
std::vector<glm::vec2> flattenPath(const ecs::CPath& path, float tolMm = 0.25f);

/**
 * @brief Flatten depth offsets in lockstep with flattenPath.
 * @param zOffsets One value per non-Close command anchor (pathZOffsets semantics).
 * Empty to returns empty (caller treats as flat toolDownZ).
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

/** @brief One piece of a polyline after a distance cut, with optional depth. */
struct PolylineSplit {
	std::vector<glm::vec2> pts;
	std::vector<float> z;
	float startMm = 0.f;
	float endMm = 0.f;
};

/**
 * @brief Cut a polyline at arclength distances (mm from the start).
 * @param zOffsets Parallel to @p poly, or empty. Interpolated at each cut.
 * @param distances Unsorted cut points; values outside [0, length] are ignored.
 */
std::vector<PolylineSplit> splitPolylineAtDistances(const std::vector<glm::vec2>& poly,
													 const std::vector<float>& zOffsets,
													 const std::vector<float>& distances);

/**
 * @brief Extract the [startMm, endMm] span of a polyline (interpolated ends).
 */
PolylineSplit extractPolylineSpan(const std::vector<glm::vec2>& poly,
								  const std::vector<float>& zOffsets, float startMm, float endMm);

/**
 * @brief On-spans for a dash pattern along a path of @p pathLenMm.
 * @details Odd-count patterns repeat doubled. Empty / zero-period to no spans.
 */
std::vector<std::pair<float, float>> dashOnSpans(float pathLenMm,
												 const std::vector<float>& pattern,
												 float offsetMm);

} // namespace plot
} // namespace rigkit
