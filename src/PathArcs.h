#pragma once

#include <glm/glm.hpp>
#include <vector>
#include "CPath.h"

namespace rigkit {
namespace plot {

/**
 * @file PathArcs.h
 * @brief CPath curves to circular arcs, the sibling of PathFlatten.
 * @details Where flattenPath answers "which chords approximate this curve",
 * this answers "which circles do". Controllers interpolate an arc in firmware,
 * so one arc replaces the dozens of short moves a chord run needs for the same
 * accuracy, and the machine holds feed through it instead of decelerating into
 * every vertex. Pure geometry: no G-code, no rendering.
 */

/**
 * @brief One circular arc, or a straight run when @ref isLine is true.
 * @details Units follow the source path (mm for machine paths). @ref center is
 * absolute — G-code I/J offsets are `center - start`.
 */
struct PathArc {
	glm::vec2 start{0.f, 0.f};
	glm::vec2 end{0.f, 0.f};
	glm::vec2 center{0.f, 0.f};
	float radius = 0.f;
	bool clockwise = false;

	/// Straight runs carry radius 0: collinear fits and anything too flat to
	/// survive a controller's arc-radius check (see kMaxArcRadiusMm).
	bool isLine() const { return radius < 1e-3f; }
};

/// Beyond this the two radii a controller computes from start and end drift
/// apart in float and the arc is rejected (GRBL error 33). Emit a line instead.
inline constexpr float kMaxArcRadiusMm = 1.0e4f;

/** @brief Swept angle in radians, always positive; 0 for a line. */
float arcSweep(const PathArc& arc);

/** @brief Travelled length: the chord for a line, radius * sweep for an arc. */
float arcLength(const PathArc& arc);

/** @brief Summed @ref arcLength over a run. */
float arcsLength(const std::vector<PathArc>& arcs);

/**
 * @brief Approximate one cubic Bezier by a chain of circular arcs.
 * @param tolMm Maximum deviation from the true curve.
 * @param maxDepth Subdivision ceiling; exhausting it falls back to a line.
 * @details Biarc method after D. Lacko: fit a pair of arcs meeting tangentially
 * at the incenter of the triangle (p0, p1, tangent intersection), measure the
 * Hausdorff distance to the real curve, and split at t = 0.5 until it fits.
 * The pair shares a tangent at the join, so the whole chain is G1 continuous
 * and the machine never sees a corner.
 */
std::vector<PathArc> cubicToBiArcs(glm::vec2 p0, glm::vec2 c1, glm::vec2 c2, glm::vec2 p1,
								   float tolMm = 0.05f, int maxDepth = 8);

/**
 * @brief Whole path as arcs and lines.
 * @details Contours concatenate exactly like flattenPath: a jump to the next
 * MoveTo becomes a straight run, so the traversal order matches chord output.
 */
std::vector<PathArc> pathToArcs(const ecs::CPath& path, float tolMm = 0.05f);

/**
 * @brief Sample an arc run back to a polyline within @p tolMm.
 * @details For preview, bounds, and anywhere a chord run is still wanted. The
 * first point is `arcs.front().start`.
 */
std::vector<glm::vec2> arcsToPolyline(const std::vector<PathArc>& arcs, float tolMm = 0.05f);

} // namespace plot
} // namespace rigkit
