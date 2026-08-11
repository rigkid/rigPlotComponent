#pragma once

#include <glm/glm.hpp>
#include <cstdint>
#include <string>
#include <vector>
#include "DocEdgeInsets.h"
#include "LengthUnit.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Plot-document metadata on the singleton doc entity.
 * @details `sizeMM` / margins / bleed / slug mirror the primary page
 * `CArtboard` + `CArtboardPage` on this entity (synthesized on load when
 * absent). Placement is dual-mode:
 * - `workspaceId` empty: `offsetX/Y` are **machine mm** of the Doc Origin corner.
 * - workzone set: `offsetX/Y` are **zone-local mm**; the document rides with the zone.
 * `workspaceId` resolves against `CArtboard::id` (former `zoneId`).
 */
struct CPlotDoc {
	std::string name = "Untitled";
	glm::vec2 sizeMM{210.f, 297.f}; // document frame W/H mm (mirrors page artboard)
	DocEdgeInsets margins{10.f, 10.f, 10.f, 10.f};
	DocEdgeInsets bleed{3.f, 3.f, 3.f, 3.f};
	DocEdgeInsets slug{};
	LengthUnit displayUnit = LengthUnit::Millimetre;
	std::string sourcePath;
	std::string workingSvgPath;
	uint32_t docId = 0;
	int activeLayerIndex = 0;

	/// Artboard id (`CArtboard::id`) this document is placed on; empty = machine frame.
	std::string workspaceId;
	/// Document anchor corner: 0 TopLeft, 1 TopRight, 2 BottomLeft, 3 BottomRight.
	int originCorner = 0;
	/// Place X/Y: machine mm of Doc Origin when unattached; zone-local mm when attached.
	float offsetX = 0.f;
	float offsetY = 0.f;
	float offsetZ = 0.f;

	std::vector<sProp> GetProperties() {
		static const char* const kOriginCorners[] = {"Top Left", "Top Right", "Bottom Left",
													 "Bottom Right"};
		return {{0, "Name", EPT_STRING, &name},
				{1, "Document W (mm)", EPT_FLOAT, &sizeMM.x},
				{2, "Document H (mm)", EPT_FLOAT, &sizeMM.y},
				{3, "Margin Top", EPT_FLOAT, &margins.top},
				{4, "Margin Right", EPT_FLOAT, &margins.right},
				{5, "Margin Bottom", EPT_FLOAT, &margins.bottom},
				{6, "Margin Left", EPT_FLOAT, &margins.left},
				{7, "Bleed Top", EPT_FLOAT, &bleed.top},
				{8, "Bleed Right", EPT_FLOAT, &bleed.right},
				{9, "Bleed Bottom", EPT_FLOAT, &bleed.bottom},
				{10, "Bleed Left", EPT_FLOAT, &bleed.left},
				{11, "Slug Top", EPT_FLOAT, &slug.top},
				{12, "Slug Right", EPT_FLOAT, &slug.right},
				{13, "Slug Bottom", EPT_FLOAT, &slug.bottom},
				{14, "Slug Left", EPT_FLOAT, &slug.left},
				{15, "Source Path", EPT_STRING, &sourcePath},
				{16, "Working SVG", EPT_STRING, &workingSvgPath},
				{17, "Active Layer", EPT_INT, &activeLayerIndex},
				{18, "Workzone Id", EPT_STRING, &workspaceId},
				{19, "Origin Corner", EPT_INT, &originCorner, kOriginCorners, 4},
				{20, "Place X (mm)", EPT_FLOAT, &offsetX},
				{21, "Place Y (mm)", EPT_FLOAT, &offsetY}};
	}
};

/** @brief Scopes a layer (or other entity) to a plot document id. */
struct CPlotDocRef {
	uint32_t docId = 0;
};

} // namespace ecs
} // namespace rigkit
