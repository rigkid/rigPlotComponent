#pragma once

#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Host-only Toolpath 3D preview prefs (layer toggles + Z exaggeration).
 * @details Does not speak a Rig schema. Orbit / projection live on a linked
 * `CCamera` + `CTransform` entity (see PlotDoc::ensureToolpathScene).
 */
struct CToolpath3DPreview {
	float zExaggeration = 1.f;
	bool showTravels = true;
	bool showDraw = true;
	bool showZones = true;
	bool showModels = true;
	bool showPaper = true;
	bool showEnvelope = true;

	/// Toolpath line thickness in pixels. GL line width is capped by the driver
	/// (hairline only on many core / GLES parts), so views clamp to what it reports.
	float lineWidth = 1.f;
	/// Colour segments by programmed feed instead of the draw / travel role colours.
	bool speedHeatmap = false;

	std::vector<sProp> GetProperties() {
		return {{0, "Z Exaggeration", EPT_FLOAT, &zExaggeration},
				{1, "Show Travels", EPT_BOOL, &showTravels},
				{2, "Show Draw", EPT_BOOL, &showDraw},
				{3, "Show Zones", EPT_BOOL, &showZones},
				{4, "Show Models", EPT_BOOL, &showModels},
				{5, "Show Paper", EPT_BOOL, &showPaper},
				{6, "Show Envelope", EPT_BOOL, &showEnvelope},
				{7, "Line Width", EPT_FLOAT, &lineWidth},
				{8, "Speed Heatmap", EPT_BOOL, &speedHeatmap}};
	}
};

} // namespace ecs
} // namespace rigkit
