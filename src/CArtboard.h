#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "DocEdgeInsets.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief A named rect on the bed — artwork board or machine fixture.
 * @details Storage is millimetres. Display unit lives on `CPlotDoc`.
 * Role-specific data is separate: `CArtboardPage` (bleed/slug) and
 * `CArtboardFixture` (height, snippet positions, OBJ prop). A workzone's
 * former `zoneId` is this `id`.
 */
struct CArtboard {
	std::string id;
	std::string name = "Artboard 1";
	int sortOrder = 0;
	glm::vec2 pos{0.f, 0.f};	  ///< mm (document or machine space per role)
	glm::vec2 size{210.f, 297.f}; ///< mm W/H
	int originCorner = 0;		  ///< 0 TL, 1 TR, 2 BL, 3 BR
	DocEdgeInsets margins{10.f, 10.f, 10.f, 10.f};
	glm::vec4 color{1.f, 1.f, 1.f, 0.35f};
	bool visible = true;
	bool showGrid = false;
	bool showMargins = false;
	float gridStepMm = 10.f; ///< mm spacing when showGrid is on

	/** @brief Origin corner position in the board's coordinate space (mm). */
	glm::vec2 originMm() const {
		return {pos.x + ((originCorner == 1 || originCorner == 3) ? size.x : 0.f),
				pos.y + ((originCorner == 2 || originCorner == 3) ? size.y : 0.f)};
	}

	/** @brief Axis signs so local X/Y grow into the board (Y-down space). */
	glm::vec2 axisSigns() const {
		return {(originCorner == 1 || originCorner == 3) ? -1.f : 1.f,
				(originCorner == 2 || originCorner == 3) ? -1.f : 1.f};
	}

	/** @brief World/machine mm → board-local mm. */
	glm::vec2 toLocal(const glm::vec2& worldMm) const {
		const glm::vec2 o = originMm();
		const glm::vec2 s = axisSigns();
		return {(worldMm.x - o.x) * s.x, (worldMm.y - o.y) * s.y};
	}

	/** @brief Board-local mm → world/machine mm. */
	glm::vec2 fromLocal(const glm::vec2& localMm) const {
		const glm::vec2 o = originMm();
		const glm::vec2 s = axisSigns();
		return {o.x + s.x * localMm.x, o.y + s.y * localMm.y};
	}

	std::vector<sProp> GetProperties() {
		static const char* const kOriginCorners[] = {"Top Left", "Top Right", "Bottom Left",
													 "Bottom Right"};
		return {{0, "Name", EPT_STRING, &name},
				{1, "Id", EPT_STRING, &id},
				{2, "X (mm)", EPT_FLOAT, &pos.x},
				{3, "Y (mm)", EPT_FLOAT, &pos.y},
				{4, "W (mm)", EPT_FLOAT, &size.x},
				{5, "H (mm)", EPT_FLOAT, &size.y},
				{6, "Origin Corner", EPT_INT, &originCorner, kOriginCorners, 4},
				{7, "Visible", EPT_BOOL, &visible}};
	}
};

} // namespace ecs
} // namespace rigkit
