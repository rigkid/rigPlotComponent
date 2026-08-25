#pragma once

#include <algorithm>
#include <string>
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
	/// Kept for `.rig` compat; paper / envelope overlays are no longer drawn.
	bool showPaper = false;
	bool showEnvelope = false;

	/// Toolpath line thickness in pixels. GL line width is capped by the driver
	/// (hairline only on many core / GLES parts), so views clamp to what it reports.
	float lineWidth = 1.f;
	/// Colour segments by programmed feed instead of the draw / travel role colours.
	bool speedHeatmap = false;
	/// Workzone ids hidden in Toolpath 3D. Missing from this list = shown.
	std::vector<std::string> hiddenWorkzoneIds;

	bool workzoneShown(const std::string& zoneId) const {
		return std::find(hiddenWorkzoneIds.begin(), hiddenWorkzoneIds.end(), zoneId) ==
			   hiddenWorkzoneIds.end();
	}

	void setWorkzoneShown(const std::string& zoneId, bool shown) {
		auto it = std::find(hiddenWorkzoneIds.begin(), hiddenWorkzoneIds.end(), zoneId);
		if (shown) {
			if (it != hiddenWorkzoneIds.end()) {
				hiddenWorkzoneIds.erase(it);
			}
		} else if (it == hiddenWorkzoneIds.end()) {
			hiddenWorkzoneIds.push_back(zoneId);
		}
	}

	std::vector<sProp> GetProperties() {
		return {{0, "Z Exaggeration", EPT_FLOAT, &zExaggeration},
				{1, "Show Travels", EPT_BOOL, &showTravels},
				{2, "Show Draw", EPT_BOOL, &showDraw},
				{3, "Show Models", EPT_BOOL, &showModels},
				{4, "Line Width", EPT_FLOAT, &lineWidth},
				{5, "Speed Heatmap", EPT_BOOL, &speedHeatmap}};
	}
};

} // namespace ecs
} // namespace rigkit
