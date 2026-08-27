#pragma once

/**
 * @file
 * @brief Measure path bounds in millimetres and warn when a job leaves paper or machine.
 * @details `boundsWithLeads` is the footprint the head really travels, so use that one for
 * envelope checks — artwork can sit inside the bed while a lead drives past a limit.
 */

#include <glm/glm.hpp>
#include <string>

#include "CPath.h"
#include "CPaths.h"
#include "CToolSettings.h"
#include "Envelope.h"

namespace rigkit {
namespace plot {

struct PathBounds {
	float minX = 0.f;
	float minY = 0.f;
	float maxX = 0.f;
	float maxY = 0.f;
	bool empty = true;
};

/** @brief Axis-aligned bounds of one flattened stroke (mm). */
PathBounds boundsOfPath(const ecs::CPath& path, float flattenTolMm = 0.5f);

/** @brief Axis-aligned bounds of flattened strokes (mm). */
PathBounds boundsOfPaths(const ecs::CPaths& paths, float flattenTolMm = 0.5f);

/**
 * @brief Bounds including the lead in / out overshoot the tool actually travels.
 * @details Each draw stroke is extended along its own start and end tangents by
 * the part of the lead that falls OUTSIDE the stroke, so this is the real job
 * footprint. Use it for the machine envelope check: the artwork can sit inside
 * the bed while the leads drive the head past a limit. Identical to
 * boundsOfPaths when smooth leads are off.
 */
PathBounds boundsWithLeads(const ecs::CPaths& paths, const ecs::CToolSettings& tool,
						   float flattenTolMm = 0.5f);

/**
 * @brief Soft envelope check against paper [0, paperW] x [0, paperH].
 * @return Empty string when inside (or empty paths); otherwise a warning.
 */
std::string docEnvelopeWarning(const PathBounds& b, const glm::vec2& sizeMM);

/**
 * @brief Soft check: paper-space bounds mapped into machine XY.
 * @param origin Machine mm of document (0,0).
 */
std::string machineEnvelopeWarning(const PathBounds& docBounds, const Envelope& env,
								   glm::vec2 origin);

/**
 * @brief Soft check: tool up / down Z (+ artboard originZ) against envelope Z.
 */
std::string toolZEnvelopeWarning(const ecs::CToolSettings& tool, const Envelope& env,
								 float originZ = 0.f);

} // namespace plot
} // namespace rigkit
