#pragma once

/**
 * @file
 * @brief Opt-in FBO composite pass component for a plot layer.
 * @details Blend modes come from `CRenderBlend.h` (`rigComponent`); the bake
 * and blit themselves live in `rigCompositor`, which owns the FBO and texture
 * handles.
 */

#include <entt/entt.hpp>
#include <string>
#include <vector>
#include "CRenderBlend.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Mask input for an FBO composite pass.
 * @details PathIndex is into this layer's CPaths. PaintedFbo and SubtreeAlpha
 * are reserved for later GPU mask sources.
 */
enum class CompositeMaskSource : int { None = 0, PathIndex = 1, PaintedFbo = 2, SubtreeAlpha = 3 };

inline constexpr const char* kCompositeMaskSourceNames[] = {"None", "Path Index", "Painted Fbo",
															"Subtree Alpha"};
inline constexpr int kCompositeMaskSourceCount = 4;

/**
 * @brief Optional FBO composite pass on a plot layer entity.
 * @details Owns mask + blend for the layer (a mask-only layer is still a pass).
 * GPU handles stay in rigCompositor.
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
		return {{0, "Mask Source", EPT_ENUM, &maskSource, kCompositeMaskSourceNames,
				 kCompositeMaskSourceCount},
				{1, "Mask Path", EPT_INT, &maskPathIndex},
				{2, "Blend Mode", EPT_ENUM, &blendMode, kBlendModeNames, kBlendModeCount},
				{3, "Dirty", EPT_BOOL, &dirty},
				{4, "Invert Mask", EPT_BOOL, &invertMask},
				{5, "MSAA", EPT_INT, &samples}};
	}
};

/** @brief Mark @p entity's pass dirty (and any future parent chain). */
void markCompositePassDirty(entt::registry& registry, entt::entity entity);

const char* compositeMaskSourceToString(CompositeMaskSource src);
CompositeMaskSource compositeMaskSourceFromString(const std::string& name);

} // namespace ecs
} // namespace rigkit
