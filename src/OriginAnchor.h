#pragma once

/**
 * @file OriginAnchor.h
 * @brief 3×3 face (+ optional Z height) cuboid cell = local origin.
 * @details Matches `rig.spatial.anchor` `point` / `height`. Origin is an offset
 * into the bounds — axes stay +X +Y +Z. Never encode origin as axis invert.
 */

#include <glm/glm.hpp>
#include <string>

namespace rigkit {
namespace plot {

/// 3×3 face cells — same order / ids as RigWorks `rig.spatial.anchor.point`.
inline constexpr int kAnchorTopLeft = 0;
inline constexpr int kAnchorTopCenter = 1;
inline constexpr int kAnchorTopRight = 2;
inline constexpr int kAnchorMiddleLeft = 3;
inline constexpr int kAnchorCenter = 4;
inline constexpr int kAnchorMiddleRight = 5;
inline constexpr int kAnchorBottomLeft = 6;
inline constexpr int kAnchorBottomCenter = 7;
inline constexpr int kAnchorBottomRight = 8;
inline constexpr int kOriginAnchorCount = 9;

inline constexpr const char* kOriginAnchorLabels[kOriginAnchorCount] = {
	"Top Left",	  "Top Center",	  "Top Right",	 "Middle Left",	  "Center",
	"Middle Right", "Bottom Left", "Bottom Center", "Bottom Right"};

inline constexpr const char* kOriginAnchorIds[kOriginAnchorCount] = {
	"top-left",	   "top-center",	  "top-right",	 "middle-left",	 "center",
	"middle-right", "bottom-left", "bottom-center", "bottom-right"};

/// Z slice of the cuboid — RigWorks `rig.spatial.anchor.height`.
inline constexpr int kAnchorHeightMin = 0;
inline constexpr int kAnchorHeightCenter = 1;
inline constexpr int kAnchorHeightMax = 2;
inline constexpr int kOriginAnchorHeightCount = 3;

inline constexpr const char* kOriginAnchorHeightLabels[kOriginAnchorHeightCount] = {
	"Min Z", "Center Z", "Max Z"};

inline constexpr const char* kOriginAnchorHeightIds[kOriginAnchorHeightCount] = {"min", "center",
																				 "max"};

/**
 * @brief Offset from the rect's min corner (x,y) to the chosen face cell (mm).
 * @details Y-down (page / SVG): `top*` is min Y. Machine beds use
 * @ref anchorOffsetMmYUp so `bottom*` is min Y (GRBL home).
 */
inline glm::vec2 anchorOffsetMm(int anchor, const glm::vec2& size) {
	const float hx = size.x * 0.5f;
	const float hy = size.y * 0.5f;
	switch (anchor) {
	case kAnchorTopCenter:
		return {hx, 0.f};
	case kAnchorTopRight:
		return {size.x, 0.f};
	case kAnchorMiddleLeft:
		return {0.f, hy};
	case kAnchorCenter:
		return {hx, hy};
	case kAnchorMiddleRight:
		return {size.x, hy};
	case kAnchorBottomLeft:
		return {0.f, size.y};
	case kAnchorBottomCenter:
		return {hx, size.y};
	case kAnchorBottomRight:
		return {size.x, size.y};
	case kAnchorTopLeft:
	default:
		return {0.f, 0.f};
	}
}

/**
 * @brief Face-cell offset on a Y-up rect (machine envelope, bed).
 * @details Visual `bottom-left` is (minX, minY); `top-left` is (minX, maxY).
 */
inline glm::vec2 anchorOffsetMmYUp(int anchor, const glm::vec2& size) {
	const glm::vec2 d = anchorOffsetMm(anchor, size);
	return {d.x, size.y - d.y};
}

/** @brief Z of the cuboid cell between @p minZ and @p maxZ. Absent height = min. */
inline float anchorOffsetZ(int height, float minZ, float maxZ) {
	switch (height) {
	case kAnchorHeightCenter:
		return (minZ + maxZ) * 0.5f;
	case kAnchorHeightMax:
		return maxZ;
	case kAnchorHeightMin:
	default:
		return minZ;
	}
}

/** @brief Wire id for @p anchor, or "top-left" when out of range. */
inline const char* originAnchorToId(int anchor) {
	if (anchor >= 0 && anchor < kOriginAnchorCount) {
		return kOriginAnchorIds[anchor];
	}
	return kOriginAnchorIds[kAnchorTopLeft];
}

/**
 * @brief Parse a wire id; unknown strings become top-left.
 * @details Also accepts the retired 5-value order names (same strings).
 */
inline int originAnchorFromId(const std::string& id) {
	for (int i = 0; i < kOriginAnchorCount; ++i) {
		if (id == kOriginAnchorIds[i]) {
			return i;
		}
	}
	return kAnchorTopLeft;
}

/** @brief Map a pre-3×3 stored int (0 TL, 1 TR, 2 BL, 3 BR, 4 center) to 9-cell. */
inline int migrateLegacyOriginAnchor(int legacy) {
	switch (legacy) {
	case 1:
		return kAnchorTopRight;
	case 2:
		return kAnchorBottomLeft;
	case 3:
		return kAnchorBottomRight;
	case 4:
		return kAnchorCenter;
	case 0:
	default:
		if (legacy >= 0 && legacy < kOriginAnchorCount) {
			// Already a 9-cell value written after the cut-over.
			return legacy;
		}
		return kAnchorTopLeft;
	}
}

inline const char* originAnchorHeightToId(int height) {
	if (height >= 0 && height < kOriginAnchorHeightCount) {
		return kOriginAnchorHeightIds[height];
	}
	return kOriginAnchorHeightIds[kAnchorHeightMin];
}

inline int originAnchorHeightFromId(const std::string& id) {
	for (int i = 0; i < kOriginAnchorHeightCount; ++i) {
		if (id == kOriginAnchorHeightIds[i]) {
			return i;
		}
	}
	return kAnchorHeightMin;
}

} // namespace plot
} // namespace rigkit
