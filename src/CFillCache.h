#pragma once

/**
 * @file
 * @brief Per-layer derived hatch bag + dirty flag for persistent shape fills.
 * @details Data only. Regeneration lives in VectorDoc / rigPlotGenerators.
 * Not serialized - rebuild from `CPaths::pathFillStyle` + `CFillLibrary`.
 */

#include "CPaths.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Generated fill strokes for a layer, plus a dirty flag.
 * @details `paths` is the hatch / S-fill bag. Mark `dirty` when source geometry
 * or assigned styles change; VectorDoc regenerates on the next update / prepare.
 */
struct CFillCache {
	CPaths paths;
	bool dirty = true;

	std::vector<sProp> GetProperties() { return {{0, "Dirty", EPT_BOOL, &dirty}}; }
};

} // namespace ecs
} // namespace rigkit
