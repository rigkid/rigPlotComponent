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

/**
 * @brief Default overstamp makeup for a 10-step gradient (darkest first).
 * @details Entries are 0-based base-stamp indices into @ref CStamp::gradation
 * (shown 1-based in the tool panel and in JSON). With the default 6 base
 * stamps: Gradient 1 = Stamp 1+1+1, 2 = 1+1, 3 = 1+5, 4 = 1+6, 5 = 1,
 * 6 = 2+4, 7 = 2, 8 = 3, 9 = 4, 10 = 6. Counts are not fixed: a different
 * ink or die may use more or fewer base stamps, gradient steps, or presses
 * per step - edit `gradation` and `gradientMakeup`, nothing is hardcoded.
 */
inline std::vector<std::vector<int>> defaultStampGradientMakeup() {
	return {{0, 0, 0}, {0, 0}, {0, 4}, {0, 5}, {0}, {1, 3}, {1}, {2}, {3}, {5}};
}

/** @brief Closed unit rectangle so a Custom die always has a preview shape. */
inline std::vector<glm::vec2> defaultStampOutline() {
	return {{0.f, 0.f}, {1.f, 0.f}, {1.f, 1.f}, {0.f, 1.f}, {0.f, 0.f}};
}

/**
 * @brief Measured facts about the stamp in the holder.
 * @details `gradation` length is how many stamps one pad load sustains
 * (the base stamps). Values are opacity 0..1 per stamp in that load.
 * `gradientMakeup` builds the printable gradient steps (darkest first) by
 * overstamping base stamps on one cell; Gradient 1 is darkest and the last
 * gradient is lightest. A makeup entry may repeat a base stamp - each repeat
 * is one press in a later pad load. Re-ink pad size lives on the bed
 * workzone (detour fixture), not here.
 *
 * Pressure is measured from Tool Down toward Tool Up. `pressureFullMm` is
 * signed (0 = Tool Down; positive = lighter lift; negative = harder plunge
 * past Tool Down - useful for paper-slip calibration). `pressureLightMm` is
 * Max offset: ≥ 0 abs lift for the lightest press, and must be ≥ Full.
 * Machine axis sign comes from Tool Up vs Tool Down. Each load step has a
 * `pressureMix` 0..1 (0 = full, 1 = light). Missing mix slots are 0.
 */
struct CStamp {
	/// Active stamp-preset stem (`stamps/<name>.json`); empty = none.
	std::string presetName;
	int shape = static_cast<int>(StampShape::Round);
	float widthMm = 10.f;
	float heightMm = 10.f;
	/// Closed polyline in a 0-1 box. Used when shape is Custom.
	std::vector<glm::vec2> outline = defaultStampOutline();
	/// Opacity per base stamp in one load. Length = stamps before a pad trip.
	std::vector<float> gradation = defaultStampGradation();
	/// Overstamp makeup per gradient step (darkest first), 0-based into
	/// `gradation`. Length = gradient steps; each entry is 1+ presses.
	std::vector<std::vector<int>> gradientMakeup = defaultStampGradientMakeup();
	/// Hardest press from Tool Down (mm). 0 = Tool Down; negative = plunge.
	float pressureFullMm = 0.f;
	/// Lightest press lift from Tool Down (mm). ≥ 0 and ≥ Full (Max offset).
	float pressureLightMm = 0.f;
	/// 0..1 per load step: 0 = full pressure, 1 = light. Missing = 0.
	std::vector<float> pressureMix;

	std::vector<sProp> GetProperties() {
		return {{0, "Shape", EPT_ENUM, &shape, kStampShapeNames, kStampShapeCount},
				{1, "Width", EPT_FLOAT, &widthMm},
				{2, "Height", EPT_FLOAT, &heightMm},
				{3, "Pressure Full", EPT_FLOAT, &pressureFullMm},
				{4, "Pressure Light", EPT_FLOAT, &pressureLightMm}};
	}
};

} // namespace ecs
} // namespace rigkit
