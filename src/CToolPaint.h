#pragma once

#include <algorithm>
#include <cstdint>
#include <glm/glm.hpp>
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

	glm::vec4 fill{1.f, 0.824f, 0.275f, 1.f}; ///< Default fill
	glm::vec4 stroke{0.f, 0.f, 0.f, 1.f};
	int active = static_cast<int>(Slot::Stroke);
	bool filled = true;
	bool stroked = true;
	float strokeWidthMm = 1.5f;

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
				{5, "Stroke Width", EPT_FLOAT, &strokeWidthMm}};
	}
};

} // namespace ecs
} // namespace rigkit
