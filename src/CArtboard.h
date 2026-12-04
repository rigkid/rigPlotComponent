#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "ecs/PropertyReflection.h"
#include "DocEdgeInsets.h"
#include "OriginAnchor.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Axis-aligned box in stored millimetres.
 * @details Host Space is +X right, +Y up: minY is the visual bottom, maxY the top.
 */
struct BoardBoxMm {
	float minX = 0.f;
	float minY = 0.f;
	float maxX = 0.f;
	float maxY = 0.f;
};

/**
 * @brief A named rect on the bed - artwork board or machine fixture.
 * @details Storage is millimetres. Display unit lives on `CVectorDoc`.
 * Role-specific data is separate: `CArtboardFixture` (height, snippet
 * positions, OBJ prop). A workzone is this board plus `CArtboardFixture`
 * on the same entity; `id` is the workzone id snippets and documents attach
 * to. Page trim lives on `CPage`, not here.
 */
struct CArtboard {
	std::string id;
	/// Parent workzone `id`; empty = root.
	std::string parentId;
	std::string name = "Artboard 1";
	int sortOrder = 0;
	glm::vec2 pos{0.f, 0.f};	  ///< mm (document or machine space per role)
	glm::vec2 size{210.f, 297.f}; ///< mm W/H
	int originAnchor = 0;		  ///< 3×3 face cell - see OriginAnchor.h
	glm::vec4 color{1.f, 1.f, 1.f, 0.35f};
	bool visible = true;
	bool showGrid = false;
	bool showMargins = false;
	float gridStepMm = 10.f; ///< mm spacing when showGrid is on

	/** @brief Origin cell in host Space (+Y up). */
	glm::vec2 originMm() const {
		return pos + plot::anchorOffsetMm(originAnchor, size);
	}

	/** @brief Move the box so the Origin cell sits at @p origin (min-corner storage). */
	void setOriginMm(const glm::vec2& origin) {
		pos = origin - plot::anchorOffsetMm(originAnchor, size);
	}

	/** @brief Outer AABB. `pos` is the min corner (bottom-left when +Y is up). */
	BoardBoxMm bounds() const {
		return {pos.x, pos.y, pos.x + size.x, pos.y + size.y};
	}

	/**
	 * @brief Inner AABB after LRTB face insets.
	 * @details Top insets from max Y, bottom from min Y - same as OriginAnchor.
	 */
	BoardBoxMm marginBounds(const BoxInsets& insets) const {
		return {pos.x + insets.left, pos.y + insets.bottom, pos.x + size.x - insets.right,
				pos.y + size.y - insets.top};
	}

	/** @brief World/machine mm to board-local mm (axes stay +X +Y). */
	glm::vec2 toLocal(const glm::vec2& worldMm) const {
		return worldMm - originMm();
	}

	/** @brief Board-local mm to world/machine mm. */
	glm::vec2 fromLocal(const glm::vec2& localMm) const {
		return originMm() + localMm;
	}

	std::vector<sProp> GetProperties() {
		return {{0, "Name", EPT_STRING, &name},
				{1, "Id", EPT_STRING, &id},
				{2, "Parent Id", EPT_STRING, &parentId},
				{3, "X (mm)", EPT_FLOAT, &pos.x},
				{4, "Y (mm)", EPT_FLOAT, &pos.y},
				{5, "W (mm)", EPT_FLOAT, &size.x},
				{6, "H (mm)", EPT_FLOAT, &size.y},
				{7, "Origin", EPT_ENUM, &originAnchor, plot::kOriginAnchorLabels,
				 plot::kOriginAnchorCount},
				{8, "Visible", EPT_BOOL, &visible},
				{9, "Color", EPT_COLOR, &color},
				{10, "Show Grid", EPT_BOOL, &showGrid},
				{11, "Show Margins", EPT_BOOL, &showMargins},
				{12, "Grid Step", EPT_FLOAT, &gridStepMm}};
	}
};

} // namespace ecs
} // namespace rigkit
