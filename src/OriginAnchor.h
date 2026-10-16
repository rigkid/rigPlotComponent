#pragma once

/**
 * @file OriginAnchor.h
 * @brief 3×3 face (+ optional Z height) cuboid cell = local origin.
 * @details Matches `rig.spatial.anchor` `point` / `height` (`CAnchor` is the
 * ECS type). Origin is an offset into the bounds - axes stay +X +Y +Z. Never
 * encode origin as axis invert.
 */

#include <glm/glm.hpp>
#include <string>

namespace rigkit {
namespace plot {

/// 3×3 face cells - same order / ids as RigWorks `rig.spatial.anchor.point`.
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
	"Top Left",		"Top Center",  "Top Right",		"Middle Left", "Center",
	"Middle Right", "Bottom Left", "Bottom Center", "Bottom Right"};

inline constexpr const char* kOriginAnchorIds[kOriginAnchorCount] = {
	"top-left",		"top-center",  "top-right",		"middle-left", "center",
	"middle-right", "bottom-left", "bottom-center", "bottom-right"};

/// Z slice of the cuboid - RigWorks `rig.spatial.anchor.height`.
inline constexpr int kAnchorHeightMin = 0;
inline constexpr int kAnchorHeightCenter = 1;
inline constexpr int kAnchorHeightMax = 2;
inline constexpr int kOriginAnchorHeightCount = 3;

inline constexpr const char* kOriginAnchorHeightLabels[kOriginAnchorHeightCount] = {
	"Min Z", "Center Z", "Max Z"};

inline constexpr const char* kOriginAnchorHeightIds[kOriginAnchorHeightCount] = {"min", "center",
																				 "max"};

/**
 * @brief Offset from AABB min (x,y) to the named face cell (mm).
 * @details Host axes are RigWorks Space: +X right, +Y up. `bottom*` = min Y,
 * `top*` = max Y. Interior from top-left is +X −Y. Optional Z is
 * @ref rigkit::plot::anchorOffsetZ
 * (`rig.spatial.anchor` `height`). SVG/PDF Y-down converts at import/export.
 */
inline glm::vec2 anchorOffsetMm(int anchor, const glm::vec2& size) {
	const float hx = size.x * 0.5f;
	const float hy = size.y * 0.5f;
	switch (anchor) {
	case kAnchorTopLeft:
		return {0.f, size.y};
	case kAnchorTopCenter:
		return {hx, size.y};
	case kAnchorTopRight:
		return {size.x, size.y};
	case kAnchorMiddleLeft:
		return {0.f, hy};
	case kAnchorCenter:
		return {hx, hy};
	case kAnchorMiddleRight:
		return {size.x, hy};
	case kAnchorBottomCenter:
		return {hx, 0.f};
	case kAnchorBottomRight:
		return {size.x, 0.f};
	case kAnchorBottomLeft:
	default:
		return {0.f, 0.f};
	}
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

/** @brief Parse a wire id; unknown strings become top-left. */
inline int originAnchorFromId(const std::string& id) {
	for (int i = 0; i < kOriginAnchorCount; ++i) {
		if (id == kOriginAnchorIds[i]) {
			return i;
		}
	}
	return kAnchorTopLeft;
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

/** @brief Face 0..8 to axis signs (-1 / 0 / +1). Out of range to 99 (ignore). */
inline void originAnchorToAxes(int face, int& axisX, int& axisY) {
	if (face < 0 || face >= kOriginAnchorCount) {
		axisX = 99;
		axisY = 99;
		return;
	}
	axisX = (face % 3) - 1;
	axisY = 1 - (face / 3);
}

/** @brief Axis signs to face 0..8, or -1 if either axis is not -1/0/+1. */
inline int originAnchorFromAxes(int axisX, int axisY) {
	if (axisX < -1 || axisX > 1 || axisY < -1 || axisY > 1) {
		return -1;
	}
	return (1 - axisY) * 3 + (axisX + 1);
}

/** @brief Height 0..2 to axisZ (-1 min / 0 center / +1 max). Else 99. */
inline int originHeightToAxis(int height) {
	if (height < 0 || height >= kOriginAnchorHeightCount) {
		return 99;
	}
	return height - 1;
}

} // namespace plot
} // namespace rigkit
