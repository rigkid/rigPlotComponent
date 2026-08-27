#pragma once

/**
 * @file
 * @brief Blend modes and the opt-in FBO composite pass component for a plot layer.
 * @details Data plus name and GLSL string helpers; the bake and blit themselves live in
 * rigCompositor, which also owns the FBO and texture handles.
 */

#include <cstdint>
#include <entt/entt.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Mask input for an FBO composite pass.
 * @details PathIndex matches CPlotLayer / SoftMaskOps. PaintedFbo and SubtreeAlpha
 * are reserved for later GPU mask sources.
 */
enum class CompositeMaskSource : int { None = 0, PathIndex = 1, PaintedFbo = 2, SubtreeAlpha = 3 };

inline constexpr const char* kCompositeMaskSourceNames[] = {"None", "Path Index", "Painted Fbo",
															 "Subtree Alpha"};
inline constexpr int kCompositeMaskSourceCount = 4;

/**
 * @brief `rig.render.blend` modes. Integer values are shader uniforms - do not reorder.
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

/// Wire names - same order as BlendMode / `rig.render.blend.blendMode`.
inline constexpr const char* kBlendModeNames[] = {
	"normal",		"multiply",		"screen",	   "overlay",	 "darken",
	"lighten",		"color-dodge",	"color-burn",  "hard-light", "soft-light",
	"difference",	"exclusion",	"hue",		   "saturation", "color",
	"luminosity",	"add",			"subtract",	   "disabled"};

/// GLSL `#define` identifiers - same order as kBlendModeNames.
inline constexpr const char* kBlendModeGlslNames[] = {
	"BLEND_NORMAL",		 "BLEND_MULTIPLY",	   "BLEND_SCREEN",		"BLEND_OVERLAY",
	"BLEND_DARKEN",		 "BLEND_LIGHTEN",	   "BLEND_COLOR_DODGE", "BLEND_COLOR_BURN",
	"BLEND_HARD_LIGHT",	 "BLEND_SOFT_LIGHT",   "BLEND_DIFFERENCE",	"BLEND_EXCLUSION",
	"BLEND_HUE",		 "BLEND_SATURATION",   "BLEND_COLOR",		"BLEND_LUMINOSITY",
	"BLEND_ADD",		 "BLEND_SUBTRACT",	   "BLEND_DISABLED"};

inline constexpr int kBlendModeCount =
	static_cast<int>(sizeof(kBlendModeNames) / sizeof(kBlendModeNames[0]));

static_assert(kBlendModeCount == static_cast<int>(BlendMode::Disabled) + 1);
static_assert(kBlendModeCount ==
			  static_cast<int>(sizeof(kBlendModeGlslNames) / sizeof(kBlendModeGlslNames[0])));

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
			{0, "Mask Source", EPT_ENUM, &maskSource, kCompositeMaskSourceNames,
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

const char* blendModeToString(BlendMode mode);
BlendMode blendModeFromString(const std::string& name);

/** @brief GLSL `#define` lines for BlendMode ordinals (insert after `#version`). */
std::string blendModeGlslDefines();

const char* compositeMaskSourceToString(CompositeMaskSource src);
CompositeMaskSource compositeMaskSourceFromString(const std::string& name);

} // namespace ecs
} // namespace rigkit

