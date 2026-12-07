#pragma once

#include <glm/glm.hpp>
#include <algorithm>
#include <cstdint>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Working Fill / Stroke for the vector editor.
 * @details Lives on the plot-doc entity. New shapes / pen / text read these colors.
 * Chip UI edits this POD; selection sync copies path  <->  tool paint.
 */
struct CToolPaint {
	enum class Slot : uint8_t { Fill = 0, Stroke = 1 };

	static constexpr const char* kSlotNames[] = {"Fill", "Stroke"};
	static constexpr int kSlotCount = 2;
	static constexpr const char* kCapNames[] = {"Butt", "Square", "Round"};
	static constexpr int kCapCount = 3;
	static constexpr const char* kJoinNames[] = {"Miter", "Bevel", "Round"};
	static constexpr int kJoinCount = 3;

	glm::vec4 fill{1.f, 0.824f, 0.275f, 1.f}; ///< Default fill
	glm::vec4 stroke{0.f, 0.f, 0.f, 1.f};
	int active = static_cast<int>(Slot::Stroke);
	bool filled = true;
	bool stroked = true;
	float strokeWidthMm = 1.5f;
	int strokeCap = 0;				///< 0 = butt, 1 = square, 2 = round
	int strokeJoin = 0;				///< 0 = miter, 1 = bevel, 2 = round
	float miterLimit = 4.f;			///< SVG default miter limit
	std::vector<float> dashPattern; ///< On/off dash lengths (mm); empty = solid
	float dashOffsetMm = 0.f;		///< Dash pattern start offset (mm)

	bool fillActive() const { return active == static_cast<int>(Slot::Fill); }
	glm::vec4& activeColor() { return fillActive() ? fill : stroke; }
	const glm::vec4& activeColor() const { return fillActive() ? fill : stroke; }

	void swapSlots() {
		std::swap(fill, stroke);
		std::swap(filled, stroked);
	}

	std::vector<sProp> GetProperties() {
		return {{0, "Fill", EPT_COLOR, &fill},
				{1, "Stroke", EPT_COLOR, &stroke},
				{2, "Active", EPT_ENUM, &active, kSlotNames, kSlotCount},
				{3, "Filled", EPT_BOOL, &filled},
				{4, "Stroked", EPT_BOOL, &stroked},
				{5, "Stroke Width", EPT_FLOAT, &strokeWidthMm},
				{6, "Stroke Cap", EPT_ENUM, &strokeCap, kCapNames, kCapCount},
				{7, "Stroke Join", EPT_ENUM, &strokeJoin, kJoinNames, kJoinCount},
				{8, "Miter Limit", EPT_FLOAT, &miterLimit},
				{9, "Dash Offset", EPT_FLOAT, &dashOffsetMm}};
	}
};

} // namespace ecs
} // namespace rigkit
