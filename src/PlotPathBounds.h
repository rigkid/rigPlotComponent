#pragma once

/**
 * @file
 * @brief Measure `CPaths` bag bounds in millimetres and warn when a job leaves paper or machine.
 * @details Pure `CPath` bounds live in `rigComponent/src/PathBounds.h` (`rigkit::path::PathBounds`).
 */

#include <glm/glm.hpp>
#include <string>

#include "CPaths.h"
#include "CToolSettings.h"
#include "Envelope.h"
#include "PathBounds.h"

namespace rigkit {
namespace plot {

/** @brief Axis-aligned bounds of flattened strokes in a `CPaths` bag (mm). */
path::PathBounds boundsOfPaths(const ecs::CPaths& paths, float flattenTolMm = 0.5f);

/**
 * @brief Bounds including the lead in / out overshoot the tool actually travels.
 * @details Identical to boundsOfPaths when smooth leads are off.
 */
path::PathBounds boundsWithLeads(const ecs::CPaths& paths, const ecs::CToolSettings& tool,
								 float flattenTolMm = 0.5f);

/**
 * @brief Soft envelope check against paper [0, paperW] x [0, paperH].
 * @return Empty string when inside (or empty paths); otherwise a warning.
 */
std::string docEnvelopeWarning(const path::PathBounds& b, const glm::vec2& sizeMM);

/**
 * @brief Soft check: paper-space bounds mapped into machine XY.
 * @param origin Machine mm of document (0,0).
 */
std::string machineEnvelopeWarning(const path::PathBounds& docBounds, const Envelope& env,
								   glm::vec2 origin);

/**
 * @brief Soft check: tool up / down Z (+ artboard originZ) against envelope Z.
 */
std::string toolZEnvelopeWarning(const ecs::CToolSettings& tool, const Envelope& env,
								 float originZ = 0.f);

} // namespace plot
} // namespace rigkit
