#pragma once

/**
 * @file
 * @brief Doc-owned fill-style library that path fill-style indices point into.
 */

#include <cstdint>
#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "CPlotPipeline.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief How a fill style turns a closed shape into toolpath strokes. */
enum class FillType : int {
	SFill = 0, ///< Connected serpentine (alternate-direction scanlines)
	Hatch = 1, ///< Separate parallel lines
	Inset = 2, ///< Concentric rings offset inward by the interval
	Flow = 3   ///< Streamlines along swiped direction guides
};

inline constexpr const char* kFillTypeNames[] = {"S Fill", "Hatch", "Inset", "Flow"};
inline constexpr int kFillTypeCount = 4;

/** @brief Where Inset rings start so travel hops stack or walk a pattern. */
enum class FillSeam : int {
	Source = 0, ///< First point of the source contour (all rings)
	Offset = 1, ///< Walk `seamOffsetMm` further along the source on each ring
	Random = 2	///< One shared random distance per generate
};

inline constexpr const char* kFillSeamNames[] = {"Source", "Offset", "Random"};
inline constexpr int kFillSeamCount = 3;

/**
 * @brief One named fill recipe - nested type of `CFillLibrary`.
 * @details `angleDeg` / `intervalMm` are shared by S Fill and Hatch; Inset uses
 * only `intervalMm` as the ring spacing. `roundMm` fillets S Fill joins (0 =
 * sharp); Hatch and Inset ignore it. `roundOutside` / `roundInside` choose
 * which boundary a join follows (outer ring vs hole). `offsetOutsideMm` /
 * `offsetInsideMm` shift the fill from those boundaries before scan / inset
 * (negative = inset, positive = outset) so the mark can sit inside a brush
 * width. `keepOutline` is emit-only: the bed still draws the source path so
 * it stays selectable. `cleanOutline` (needs `keepOutline`) emits one extra
 * outline pass after the whole fill, flat at Tool Down Z, tagged so interval
 * paint pickups skip it - a final smoothing stroke on whatever paint is left.
 * `seam` / `seamOffsetMm` are Inset-only. Source and
 * Random pick one outline point for every ring. Offset walks
 * `seamOffsetMm` further along the source on each successive ring so hops
 * form a pattern (S Fill and Hatch ignore them). Flow traces evenly spaced
 * streamlines along `flowGuides` (swipe direction = travel). `flowFalloff`
 * is the IDW power (higher hugs a guide tighter). `flowMaxLenMm` 0 keeps
 * streamlines whole; >0 splits them into brush-length strokes. `flowStepMm`
 * is the integration step. `angleDeg` is the fallback direction where no
 * guide is near. `steps` is an optional per-style prepare pipeline (dash,
 * tick, ...) run on the generated fill strokes before they join the document
 * pipeline. `clipToOutline` cuts those strokes at the source shape so long
 * Tick marks can stay inside a tight edge. `clipOffsetOutsideMm` /
 * `clipOffsetInsideMm` shift that clip boundary (same sign as the generate
 * offsets: negative insets, positive expands). `presetName` is the last
 * loaded or saved fill-preset stem (empty when the style is untitled).
 */
struct FillStyle {
	std::string name = "S Fill";
	std::string presetName;
	FillType type = FillType::SFill;
	float angleDeg = 0.f;
	float intervalMm = 2.f;
	float roundMm = 0.f;
	bool roundOutside = true;
	bool roundInside = true;
	float offsetOutsideMm = 0.f;
	float offsetInsideMm = 0.f;
	bool keepOutline = true;
	bool cleanOutline = false;
	bool clipToOutline = false;
	float clipOffsetOutsideMm = 0.f;
	float clipOffsetInsideMm = 0.f;
	FillSeam seam = FillSeam::Source;
	float seamOffsetMm = 0.f;
	std::vector<std::vector<glm::vec2>> flowGuides;
	float flowFalloff = 2.f;
	float flowMaxLenMm = 0.f;
	float flowStepMm = 1.f;
	std::vector<CPipelineStep> steps;

	std::vector<sProp> GetProperties() {
		return {{0, "Name", EPT_STRING, &name},
				{1, "Type", EPT_ENUM, &type, kFillTypeNames, kFillTypeCount},
				{2, "Angle (deg)", EPT_FLOAT, &angleDeg},
				{3, "Interval (mm)", EPT_FLOAT, &intervalMm},
				{4, "Round (mm)", EPT_FLOAT, &roundMm},
				{5, "Round Outside", EPT_BOOL, &roundOutside},
				{6, "Round Inside", EPT_BOOL, &roundInside},
				{7, "Offset Outside (mm)", EPT_FLOAT, &offsetOutsideMm},
				{8, "Offset Inside (mm)", EPT_FLOAT, &offsetInsideMm},
				{9, "Keep Outline", EPT_BOOL, &keepOutline},
				{10, "Clean Outline", EPT_BOOL, &cleanOutline},
				{11, "Clip to Outline", EPT_BOOL, &clipToOutline},
				{12, "Clip Offset Outside (mm)", EPT_FLOAT, &clipOffsetOutsideMm},
				{13, "Clip Offset Inside (mm)", EPT_FLOAT, &clipOffsetInsideMm},
				{14, "Seam", EPT_ENUM, &seam, kFillSeamNames, kFillSeamCount},
				{15, "Seam Offset (mm)", EPT_FLOAT, &seamOffsetMm},
				{16, "Flow Falloff", EPT_FLOAT, &flowFalloff},
				{17, "Flow Max Length (mm)", EPT_FLOAT, &flowMaxLenMm},
				{18, "Flow Step (mm)", EPT_FLOAT, &flowStepMm},
				{19, "Preset", EPT_STRING, &presetName}};
	}
};

/**
 * @brief Doc-owned fill library for path fill-style indices.
 * @details Lives on the plot-doc entity. `CPaths::pathFillStyle` indexes
 * `styles` (−1 = no fill).
 */
struct CFillLibrary {
	std::vector<FillStyle> styles;

	bool empty() const { return styles.empty(); }
	void clear() { styles.clear(); }

	/** @brief No scalar fields; styles edit via the Fills panel. */
	std::vector<sProp> GetProperties() { return {}; }
};

/** @brief Sentinel: path has no assigned fill style. */
inline constexpr int32_t kFillStyleNone = -1;

} // namespace ecs
} // namespace rigkit
