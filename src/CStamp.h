#pragma once

/**
 * @file
 * @brief Physical stamp-die POD - fixed footprint and load gradation.
 * @details Contact Z, feeds, leads, and pad trips stay on `CToolSettings` /
 * the bed. Live ink level is runtime and is not stored here.
 */

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief Die outline family. Custom uses @ref CStamp::outline in a 0-1 box. */
enum class StampShape : int { Round = 0, Square = 1, Custom = 2 };

inline constexpr const char* kStampShapeNames[] = {"Round", "Square", "Custom"};
inline constexpr const char* kStampShapeIds[] = {"round", "square", "custom"};
inline constexpr int kStampShapeCount = 3;

inline const char* stampShapeId(int shape) {
	if (shape < 0 || shape >= kStampShapeCount) {
		return kStampShapeIds[0];
	}
	return kStampShapeIds[shape];
}

inline int stampShapeFromId(const std::string& id) {
	for (int i = 0; i < kStampShapeCount; ++i) {
		if (id == kStampShapeIds[i]) {
			return i;
		}
	}
	return static_cast<int>(StampShape::Round);
}

/** @brief Default opacity steps for one pad load (newest first). */
inline std::vector<float> defaultStampGradation() {
	return {0.90f, 0.70f, 0.30f, 0.20f, 0.18f, 0.15f};
}

/** @brief Closed unit rectangle so a Custom die always has a preview shape. */
inline std::vector<glm::vec2> defaultStampOutline() {
	return {{0.f, 0.f}, {1.f, 0.f}, {1.f, 1.f}, {0.f, 1.f}, {0.f, 0.f}};
}

/**
 * @brief Measured facts about the stamp in the holder.
 * @details `gradation` length is how many stamps one pad load sustains.
 * Values are opacity 0..1 per stamp in that load. Re-ink pad size lives on
 * the bed workzone (detour fixture), not here.
 */
struct CStamp {
	int shape = static_cast<int>(StampShape::Round);
	float widthMm = 10.f;
	float heightMm = 10.f;
	/// Closed polyline in a 0-1 box. Used when shape is Custom.
	std::vector<glm::vec2> outline = defaultStampOutline();
	/// Opacity per stamp in one load. Length = stamps before a pad trip.
	std::vector<float> gradation = defaultStampGradation();

	std::vector<sProp> GetProperties() {
		return {{0, "Shape", EPT_ENUM, &shape, kStampShapeNames, kStampShapeCount},
				{1, "Width", EPT_FLOAT, &widthMm},
				{2, "Height", EPT_FLOAT, &heightMm}};
	}
};

} // namespace ecs
} // namespace rigkit
