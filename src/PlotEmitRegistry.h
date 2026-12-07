#pragma once

/**
 * @file
 * @brief Per-MEcs registry of G-code emit / snippet-preview codecs for plot sessions.
 * @details Leaf pack rigGCode registers handlers in setup(). VectorDoc and
 * PlotInjections dispatch through this table so rigPlotter never hard-links
 * emit. Not an ECS Update/Draw system and not a `.rig` document codec.
 */

#include <functional>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "CPaths.h"
#include "CToolSettings.h"

namespace rigkit {

class MEcs;

namespace plot {

/**
 * @brief Options for PlotEmitRegistry::emitPaths.
 * @details Mirrors gcode::EmitOptions fields the session needs without
 * including GCodeEmitter.h in the data pack.
 */
struct PlotEmitOptions {
	float flattenTolMm = 0.25f;
	bool arcs = false;
	float arcTolMm = 0.05f;
	const std::vector<std::string>* codeAfterPath = nullptr;
};

/**
 * @brief Optional emit / snippet-preview slots for one MEcs world.
 * @details Unset slots mean rigGCode was not registered. Callers log and
 * return cleanly - no fake stubs that pretend to work.
 */
struct PlotEmitRegistry {
	std::function<std::string(const ecs::CPaths&, const ecs::CToolSettings&,
							  const PlotEmitOptions&)>
		emitPaths;
	std::function<glm::vec3(const std::string& gcode, const glm::vec3& startMm)> endPoseFromGcode;
	std::function<void(ecs::CPaths& bag, std::vector<std::string>& codes, const std::string& gcode,
					   const glm::vec3& startMm)>
		appendPreviewFromGcode;
	/// Called when VectorDoc clears / loads / switches the active ECS world.
	std::function<void(MEcs&)> onDocumentRebound;
};

/** @brief Emit registry for @p ecs (created on first use). */
PlotEmitRegistry& emitRegistry(MEcs& ecs);
const PlotEmitRegistry& emitRegistry(const MEcs& ecs);

/** @brief True when emitPaths is registered. */
bool canEmitGCode(const MEcs& ecs);

} // namespace plot
} // namespace rigkit
