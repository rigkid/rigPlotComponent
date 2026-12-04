#include "CCompositePass.h"
#include "CRelationship.h"

namespace rigkit {
namespace ecs {

void markCompositePassDirty(entt::registry& registry, entt::entity entity) {
	entt::entity e = entity;
	while (e != entt::null && registry.valid(e)) {
		if (auto* pass = registry.try_get<CCompositePass>(e)) {
			pass->dirty = true;
		}
		if (!registry.all_of<CRelationship>(e)) {
			break;
		}
		e = registry.get<CRelationship>(e).parent;
	}
}

const char* compositeMaskSourceToString(CompositeMaskSource src) {
	switch (src) {
	case CompositeMaskSource::None:
		return "none";
	case CompositeMaskSource::PathIndex:
		return "pathIndex";
	case CompositeMaskSource::PaintedFbo:
		return "paintedFbo";
	case CompositeMaskSource::SubtreeAlpha:
		return "subtreeAlpha";
	}
	return "none";
}

CompositeMaskSource compositeMaskSourceFromString(const std::string& name) {
	if (name == "pathIndex" || name == "pathEntity") {
		return CompositeMaskSource::PathIndex;
	}
	if (name == "paintedFbo") {
		return CompositeMaskSource::PaintedFbo;
	}
	if (name == "subtreeAlpha") {
		return CompositeMaskSource::SubtreeAlpha;
	}
	return CompositeMaskSource::None;
}

} // namespace ecs
} // namespace rigkit
