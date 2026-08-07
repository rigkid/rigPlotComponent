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
	switch (mode) {
	case BlendMode::Normal:
		return "normal";
	case BlendMode::Multiply:
		return "multiply";
	case BlendMode::Screen:
		return "screen";
	case BlendMode::Overlay:
		return "overlay";
	case BlendMode::Darken:
		return "darken";
	case BlendMode::Lighten:
		return "lighten";
	case BlendMode::ColorDodge:
		return "color-dodge";
	case BlendMode::ColorBurn:
		return "color-burn";
	case BlendMode::HardLight:
		return "hard-light";
	case BlendMode::SoftLight:
		return "soft-light";
	case BlendMode::Difference:
		return "difference";
	case BlendMode::Exclusion:
		return "exclusion";
	case BlendMode::Hue:
		return "hue";
	case BlendMode::Saturation:
		return "saturation";
	case BlendMode::Color:
		return "color";
	case BlendMode::Luminosity:
		return "luminosity";
	case BlendMode::Add:
		return "add";
	case BlendMode::Subtract:
		return "subtract";
	case BlendMode::Disabled:
		return "disabled";
	}
	return "normal";
}

BlendMode blendModeFromString(const std::string& name) {
	if (name == "multiply")
		return BlendMode::Multiply;
	if (name == "screen")
		return BlendMode::Screen;
	if (name == "overlay")
		return BlendMode::Overlay;
	if (name == "darken")
		return BlendMode::Darken;
	if (name == "lighten")
		return BlendMode::Lighten;
	if (name == "color-dodge")
		return BlendMode::ColorDodge;
	if (name == "color-burn")
		return BlendMode::ColorBurn;
	if (name == "hard-light")
		return BlendMode::HardLight;
	if (name == "soft-light")
		return BlendMode::SoftLight;
	if (name == "difference")
		return BlendMode::Difference;
	if (name == "exclusion")
		return BlendMode::Exclusion;
	if (name == "hue")
		return BlendMode::Hue;
	if (name == "saturation")
		return BlendMode::Saturation;
	if (name == "color")
		return BlendMode::Color;
	if (name == "luminosity")
		return BlendMode::Luminosity;
	if (name == "add")
		return BlendMode::Add;
	if (name == "subtract")
		return BlendMode::Subtract;
	if (name == "disabled")
		return BlendMode::Disabled;
	return BlendMode::Normal;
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
