#include "CPathGpuCache.h"
#include "CFillCache.h"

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
	if (auto* fills = registry.try_get<CFillCache>(entity)) {
		fills->dirty = true;
	}
}

} // namespace ecs
} // namespace rigkit
