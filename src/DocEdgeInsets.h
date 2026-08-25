#pragma once

namespace rigkit {
namespace ecs {

/** @brief Per-edge XY insets in mm (CSS order: TRBL). */
struct DocEdgeInsets {
	float top = 0.f;
	float right = 0.f;
	float bottom = 0.f;
	float left = 0.f;

	void setUniform(float v) { top = right = bottom = left = v; }
};

/**
 * @brief Six face insets on a local AABB (Host Space +X +Y +Z).
 * @details Same channels as RigWorks page margins: top, right, bottom, left,
 * floor (min-Z), ceiling (max-Z). Each value is an inset from that face.
 */
struct BoxInsets {
	float top = 0.f;
	float right = 0.f;
	float bottom = 0.f;
	float left = 0.f;
	float floor = 0.f;
	float ceiling = 0.f;

	void setUniformXy(float v) { top = right = bottom = left = v; }
	void setUniformZ(float v) { floor = ceiling = v; }
	void setUniform(float v) {
		setUniformXy(v);
		setUniformZ(v);
	}

	DocEdgeInsets xy() const { return {top, right, bottom, left}; }

	static BoxInsets fromXy(const DocEdgeInsets& xy, float zFloor = 0.f, float zCeiling = 0.f) {
		return {xy.top, xy.right, xy.bottom, xy.left, zFloor, zCeiling};
	}
};

} // namespace ecs
} // namespace rigkit
