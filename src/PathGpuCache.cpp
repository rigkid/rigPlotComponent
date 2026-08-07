#include "CPathGpuCache.h"

namespace rigkit {
namespace ecs {

void markPathGpuCacheDirty(entt::registry& registry, entt::entity entity) {
	if (entity == entt::null || !registry.valid(entity)) {
		return;
	}
	if (auto* cache = registry.try_get<CPathGpuCache>(entity)) {
		cache->dirty = true;
	} else {
		registry.emplace<CPathGpuCache>(entity);
	}
}

} // namespace ecs
} // namespace rigkit
