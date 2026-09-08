#pragma once

/**
 * @file
 * @brief Doc-owned fill-style library that path fill-style indices point into.
 */

#include <cstdint>
#include <string>
#include <vector>

#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief How a fill style turns a closed shape into toolpath strokes. */
enum class FillType : int {
	SFill = 0, ///< Connected serpentine (alternate-direction scanlines)
	Hatch = 1, ///< Separate parallel lines
	Inset = 2  ///< Concentric rings offset inward by the interval
};

inline constexpr const char* kFillTypeNames[] = {"S Fill", "Hatch", "Inset"};
inline constexpr int kFillTypeCount = 3;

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
 * form a pattern (S Fill and Hatch ignore them).
 */
struct FillStyle {
	std::string name = "S Fill";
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
	FillSeam seam = FillSeam::Source;
	float seamOffsetMm = 0.f;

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
				{11, "Seam", EPT_ENUM, &seam, kFillSeamNames, kFillSeamCount},
				{12, "Seam Offset (mm)", EPT_FLOAT, &seamOffsetMm}};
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
