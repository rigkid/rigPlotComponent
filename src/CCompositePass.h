#pragma once

#include <cstdint>
#include <entt/entt.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Mask input for an FBO composite pass (ofxCompositorKit MaskSource).
 * @details PathIndex matches CPlotLayer / SoftMaskOps. PaintedFbo and SubtreeAlpha
 * are reserved for later GPU mask sources.
 */
enum class CompositeMaskSource : int { None = 0, PathIndex = 1, PaintedFbo = 2, SubtreeAlpha = 3 };

/**
 * @brief SVG/CSS Compositing and Blending Level 1 modes + OF extras.
 * @details Integer values are shader uniforms — do not reorder.
 */
enum class BlendMode : int {
	Normal = 0,
	Multiply,
	Screen,
	Overlay,
	Darken,
	Lighten,
	ColorDodge,
	ColorBurn,
	HardLight,
	SoftLight,
	Difference,
	Exclusion,
	Hue,
	Saturation,
	Color,
	Luminosity,
	Add,
	Subtract,
	Disabled
};

/**
 * @brief Optional FBO composite pass on a plot layer entity.
 * @details Soft/CPU masks keep living on CPlotLayer. This component opts the layer
 * into bake+blit (blend + optional path mask). GPU handles stay in rigCompositor.
 */
struct CCompositePass {
	int maskSource = static_cast<int>(CompositeMaskSource::None);
	int maskPathIndex = -1; ///< Into this layer's CPaths when maskSource == PathIndex
	int blendMode = static_cast<int>(BlendMode::Normal);
	bool dirty = true;
	bool invertMask = false;
	/// Bake FBO MSAA. -1 inherits Compositor / `window().samples`. 0 is off.
	int samples = -1;

	std::vector<sProp> GetProperties() {
		return {
			{0, "Mask Source", EPT_INT, &maskSource},  {1, "Mask Path", EPT_INT, &maskPathIndex},
			{2, "Blend Mode", EPT_INT, &blendMode},	   {3, "Dirty", EPT_BOOL, &dirty},
			{4, "Invert Mask", EPT_BOOL, &invertMask}, {5, "MSAA", EPT_INT, &samples}};
	}
};

/** @brief Mark @p entity's pass dirty (and any future parent chain). */
void markCompositePassDirty(entt::registry& registry, entt::entity entity);

const char* blendModeToString(BlendMode mode);
BlendMode blendModeFromString(const std::string& name);

const char* compositeMaskSourceToString(CompositeMaskSource src);
CompositeMaskSource compositeMaskSourceFromString(const std::string& name);

} // namespace ecs
} // namespace rigkit
