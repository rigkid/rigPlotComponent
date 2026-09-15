#pragma once

/**
 * @file
 * @brief Physical paint-brush POD - measured tip facts, not machine motion.
 * @details Maps 1:1 to the `rig.paint.brush` proposal (hosts write
 * `x.rigkit.paint_brush` until that id is accepted). Contact Z, feeds, leads,
 * and dip stations stay on `CToolSettings` / the bed. Live paint level is
 * runtime and is not stored here.
 */

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief Art-supply tip shape. Not a worn splay (that is a stamp, not a brush). */
enum class BrushShape : int { Round = 0, Flat = 1, Filbert = 2, Fan = 3, Rigger = 4, Mop = 5 };

inline constexpr const char* kBrushShapeNames[] = {"Round", "Flat",	  "Filbert",
												   "Fan",	"Rigger", "Mop"};
inline constexpr const char* kBrushShapeIds[] = {"round", "flat",	"filbert",
												 "fan",	  "rigger", "mop"};
inline constexpr int kBrushShapeCount = 6;

/**
 * @brief Measured facts about the brush in the holder.
 * @details `ferruleWidthMm` / `bristleLengthMm` at 0 mean "not stated" - they
 * do not clamp the taper until you measure them.
 */
struct CBrush {
	int shape = static_cast<int>(BrushShape::Round);
	float ferruleWidthMm = 0.f;
	float bristleLengthMm = 0.f;
	float tipWidthMm = 0.3f;
	float maxWidthMm = 2.0f;
	float taperHeightMm = 4.0f;
	glm::vec2 taperP1{1.f / 3.f, 1.f / 3.f};
	glm::vec2 taperP2{2.f / 3.f, 2.f / 3.f};
	float loadCapacityMm = 400.f;
	/// Contact-patch lag (mm) at zero penetration. 0 = rigid pen.
	float lagTipMm = 0.f;
	/// Contact-patch lag (mm) at full taper depth. Matches lag tip when unset.
	float lagMaxMm = 0.f;
	glm::vec2 lagP1{1.f / 3.f, 1.f / 3.f};
	glm::vec2 lagP2{2.f / 3.f, 2.f / 3.f};
	/// Tip-to-patch-center gap (mm) at full taper depth. 0 at touch.
	float gapMaxMm = 0.f;

	std::vector<sProp> GetProperties() {
		return {{0, "Shape", EPT_ENUM, &shape, kBrushShapeNames, kBrushShapeCount},
				{1, "Ferrule Width", EPT_FLOAT, &ferruleWidthMm},
				{2, "Bristle Length", EPT_FLOAT, &bristleLengthMm},
				{3, "Tip Width", EPT_FLOAT, &tipWidthMm},
				{4, "Max Width", EPT_FLOAT, &maxWidthMm},
				{5, "Taper Height", EPT_FLOAT, &taperHeightMm},
				{6, "Taper P1", EPT_VEC2, &taperP1},
				{7, "Taper P2", EPT_VEC2, &taperP2},
				{8, "Load Capacity", EPT_FLOAT, &loadCapacityMm},
				{9, "Lag Tip", EPT_FLOAT, &lagTipMm},
				{10, "Lag Max", EPT_FLOAT, &lagMaxMm},
				{11, "Lag P1", EPT_VEC2, &lagP1},
				{12, "Lag P2", EPT_VEC2, &lagP2},
				{13, "Gap Max", EPT_FLOAT, &gapMaxMm}};
	}
};

/** @brief Schema / JSON literal for @p shape; falls back to `round`. */
inline const char* brushShapeId(int shape) {
	if (shape < 0 || shape >= kBrushShapeCount) {
		return kBrushShapeIds[0];
	}
	return kBrushShapeIds[shape];
}

/** @brief Parse a kebab-case shape id; unknown values become Round. */
inline int brushShapeFromId(const std::string& id) {
	for (int i = 0; i < kBrushShapeCount; ++i) {
		if (id == kBrushShapeIds[i]) {
			return i;
		}
	}
	return static_cast<int>(BrushShape::Round);
}

/**
 * @brief True when stated ferrule / bristle bounds cover the taper.
 * @details A zero ferrule or bristle length means "not measured" and is skipped.
 */
inline bool brushPhysicalOk(const CBrush& b) {
	if (b.ferruleWidthMm > 0.f && b.maxWidthMm > b.ferruleWidthMm + 1e-4f) {
		return false;
	}
	if (b.bristleLengthMm > 0.f && b.taperHeightMm > b.bristleLengthMm + 1e-4f) {
		return false;
	}
	return true;
}

} // namespace ecs
} // namespace rigkit
