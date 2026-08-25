#pragma once

/**
 * @file
 * @brief Per-layer dirty flag that tells the bed presenter when to re-bake a path bag.
 * @details Data only: the CPU flatten and the vertex buffer live in `BedPathGpuPresenter`.
 * Call `markPathGpuCacheDirty` after any path edit, import, or generate.
 */

#include <entt/entt.hpp>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Dirty flag for GPU bed present of a layer's CPaths.
 * @details CPU flatten + VBO upload live in BedPathGpuPresenter; this component
 * only tracks invalidation. Mark dirty on path edit / import / generate.
 */
struct CPathGpuCache {
	bool dirty = true;
	/// Flatten tolerance (mm) used for the last successful bake; 0 = never baked.
	float flattenTolMm = 0.f;
	int propVertexCount = 0;
	int propSegmentCount = 0;

	std::vector<sProp> GetProperties() {
		return {{0, "Dirty", EPT_BOOL, &dirty},
				{1, "Flatten Tol Mm", EPT_FLOAT, &flattenTolMm},
				{2, "Vertices", EPT_INT, &propVertexCount},
				{3, "Segments", EPT_INT, &propSegmentCount}};
	}
};

/** @brief Mark @p entity's path GPU cache dirty (no parent walk). */
void markPathGpuCacheDirty(entt::registry& registry, entt::entity entity);

} // namespace ecs
} // namespace rigkit
