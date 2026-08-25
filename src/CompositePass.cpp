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

const char* blendModeToString(BlendMode mode) {
	const int i = static_cast<int>(mode);
	if (i < 0 || i >= kBlendModeCount) {
		return kBlendModeNames[0];
	}
	return kBlendModeNames[i];
}

BlendMode blendModeFromString(const std::string& name) {
	for (int i = 0; i < kBlendModeCount; ++i) {
		if (name == kBlendModeNames[i]) {
			return static_cast<BlendMode>(i);
		}
	}
	return BlendMode::Normal;
}

std::string blendModeGlslDefines() {
	std::string s;
	s.reserve(static_cast<size_t>(kBlendModeCount) * 28u);
	for (int i = 0; i < kBlendModeCount; ++i) {
		s += "#define ";
		s += kBlendModeGlslNames[i];
		s += ' ';
		s += std::to_string(i);
		s += '\n';
	}
	return s;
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
	if (name == "pathIndex" || name == "pathEntity")
		return CompositeMaskSource::PathIndex;
	if (name == "paintedFbo")
		return CompositeMaskSource::PaintedFbo;
	if (name == "subtreeAlpha")
		return CompositeMaskSource::SubtreeAlpha;
	return CompositeMaskSource::None;
}

} // namespace ecs
} // namespace rigkit

