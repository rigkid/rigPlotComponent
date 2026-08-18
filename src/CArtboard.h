#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "DocEdgeInsets.h"
#include "OriginAnchor.h"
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
	int originAnchor = 0;		  ///< 3×3 face cell — see OriginAnchor.h
	DocEdgeInsets margins{10.f, 10.f, 10.f, 10.f};
	glm::vec4 color{1.f, 1.f, 1.f, 0.35f};
	bool visible = true;
	bool showGrid = false;
	bool showMargins = false;
	float gridStepMm = 10.f; ///< mm spacing when showGrid is on

	/** @brief Origin anchor position in the board's coordinate space (mm). */
	glm::vec2 originMm() const {
		return pos + plot::anchorOffsetMm(originAnchor, size);
	}

	/** @brief World/machine mm → board-local mm (axes stay +X +Y). */
	glm::vec2 toLocal(const glm::vec2& worldMm) const {
		return worldMm - originMm();
	}

	/** @brief Board-local mm → world/machine mm. */
	glm::vec2 fromLocal(const glm::vec2& localMm) const {
		return originMm() + localMm;
	}

	std::vector<sProp> GetProperties() {
		return {{0, "Name", EPT_STRING, &name},
				{1, "Id", EPT_STRING, &id},
				{2, "X (mm)", EPT_FLOAT, &pos.x},
				{3, "Y (mm)", EPT_FLOAT, &pos.y},
				{4, "W (mm)", EPT_FLOAT, &size.x},
				{5, "H (mm)", EPT_FLOAT, &size.y},
				{6, "Origin", EPT_INT, &originAnchor, plot::kOriginAnchorLabels,
				 plot::kOriginAnchorCount},
				{7, "Visible", EPT_BOOL, &visible}};
	}
};

} // namespace ecs
} // namespace rigkit
