#pragma once

#include <glm/glm.hpp>
#include <string>
#include "CPath.h"
#include "CPaths.h"
#include "CToolSettings.h"
#include "MachinePrefs.h"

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
 * @brief Soft check: paper-space bounds mapped into machine XY via prefs.
 * @return Empty string when inside (or empty paths); otherwise a warning.
 */
std::string machineEnvelopeWarning(const PathBounds& docBounds, const MachinePrefs& prefs);

/**
 * @brief Soft check: tool up / down Z against the machine envelope Z span.
 * @details Emitted Z is authored tool / machine Z (no axis invert on export).
 * Lead curves never rise above toolUpZ, so the job Z span is just
 * [min(toolDownZ, toolUpZ), max(toolDownZ, toolUpZ)].
 * @return Empty string when inside; otherwise a warning.
 */
std::string toolZEnvelopeWarning(const ecs::CToolSettings& tool, const MachinePrefs& prefs);

} // namespace plot
} // namespace rigkit
