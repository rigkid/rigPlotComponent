#pragma once

namespace rigkit {
namespace ecs {

/** @brief Per-edge insets in mm (margins / bleed / slug). CSS order: TRBL. */
struct DocEdgeInsets {
	float top = 0.f;
	float right = 0.f;
	float bottom = 0.f;
	float left = 0.f;

	void setUniform(float v) { top = right = bottom = left = v; }
};

} // namespace ecs
} // namespace rigkit
