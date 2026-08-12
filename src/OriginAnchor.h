#pragma once

#include <glm/glm.hpp>
#include <string>

namespace rigkit {
namespace plot {

/// Which point of a board/zone/doc rect is local (0,0).
/// 0 topLeft, 1 topRight, 2 bottomLeft, 3 bottomRight, 4 center.
inline constexpr int kAnchorTopLeft = 0;
inline constexpr int kAnchorTopRight = 1;
inline constexpr int kAnchorBottomLeft = 2;
inline constexpr int kAnchorBottomRight = 3;
inline constexpr int kAnchorCenter = 4;
inline constexpr int kOriginAnchorCount = 5;

inline constexpr const char* kOriginAnchorLabels[kOriginAnchorCount] = {
	"Top Left", "Top Right", "Bottom Left", "Bottom Right", "Center"};

inline constexpr const char* kOriginAnchorIds[kOriginAnchorCount] = {
	"topLeft", "topRight", "bottomLeft", "bottomRight", "center"};

/** @brief Offset from the rect's min corner to the chosen anchor (mm). */
inline glm::vec2 anchorOffsetMm(int anchor, const glm::vec2& size) {
	switch (anchor) {
	case kAnchorTopRight:
		return {size.x, 0.f};
	case kAnchorBottomLeft:
		return {0.f, size.y};
	case kAnchorBottomRight:
		return {size.x, size.y};
	case kAnchorCenter:
		return {size.x * 0.5f, size.y * 0.5f};
	case kAnchorTopLeft:
	default:
		return {0.f, 0.f};
	}
}

/**
 * @brief Axis signs so local X/Y grow into the rect (Y-down space).
 * @details Center keeps (+1,+1); local coords then run -W/2..+W/2, -H/2..+H/2.
 */
inline glm::vec2 anchorSigns(int anchor) {
	switch (anchor) {
	case kAnchorTopRight:
		return {-1.f, 1.f};
	case kAnchorBottomLeft:
		return {1.f, -1.f};
	case kAnchorBottomRight:
		return {-1.f, -1.f};
	case kAnchorCenter:
	case kAnchorTopLeft:
	default:
		return {1.f, 1.f};
	}
}

/** @brief Wire id for @p anchor, or "topLeft" when out of range. */
inline const char* originAnchorToId(int anchor) {
	if (anchor >= 0 && anchor < kOriginAnchorCount) {
		return kOriginAnchorIds[anchor];
	}
	return kOriginAnchorIds[kAnchorTopLeft];
}

/** @brief Parse a wire id; unknown strings become topLeft. */
inline int originAnchorFromId(const std::string& id) {
	for (int i = 0; i < kOriginAnchorCount; ++i) {
		if (id == kOriginAnchorIds[i]) {
			return i;
		}
	}
	return kAnchorTopLeft;
}

} // namespace plot
} // namespace rigkit
