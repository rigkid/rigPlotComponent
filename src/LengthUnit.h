#pragma once

/**
 * @file
 * @brief Display unit for UI length fields, with millimetre conversion and short labels.
 */

#include <cstdint>

namespace rigkit {
namespace ecs {

/**
 * @brief Display unit for length fields in the UI.
 * @details Storage stays millimetres everywhere (machine, G-code, `CBedView`).
 * Convert only at the spinner / label boundary - never in path math.
 */
enum class LengthUnit : uint8_t {
	Millimetre = 0,
	Centimetre = 1,
	Inch = 2,
	Point = 3
};

/** @brief Millimetres per display unit (multiply stored mm to display). */
inline float mmPerUnit(LengthUnit u) {
	switch (u) {
	case LengthUnit::Centimetre:
		return 10.f;
	case LengthUnit::Inch:
		return 25.4f;
	case LengthUnit::Point:
		return 25.4f / 72.f;
	case LengthUnit::Millimetre:
	default:
		return 1.f;
	}
}

/** @brief Short label for UI ("mm", "cm", "in", "pt"). */
inline const char* lengthUnitSuffix(LengthUnit u) {
	switch (u) {
	case LengthUnit::Centimetre:
		return "cm";
	case LengthUnit::Inch:
		return "in";
	case LengthUnit::Point:
		return "pt";
	case LengthUnit::Millimetre:
	default:
		return "mm";
	}
}

inline float mmToDisplay(float mm, LengthUnit u) {
	return mm / mmPerUnit(u);
}

inline float displayToMm(float display, LengthUnit u) {
	return display * mmPerUnit(u);
}

} // namespace ecs
} // namespace rigkit
