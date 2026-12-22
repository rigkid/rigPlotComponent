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
 * `CCamera` + `CTransform` entity (see VectorDoc::ensureToolpathScene).
 */
struct CToolpath3DPreview {
	float zExaggeration = 1.f;
	bool showTravels = true;
	bool showDraw = true;
	bool showZones = true;
	bool showModels = true;
	bool showPaper = false;
	bool showEnvelope = false;
	/// Die footprints at sheet Z (reference only - the tool presses at the centre).
	bool showStampMarks = true;

	/// Toolpath stroke thickness in screen pixels. Does not change with window
	/// size or zoom. The present adds one pixel so a hairline still covers a
	/// pixel center.
	float lineWidth = 1.f;
	/// Canvas MSAA for the preview: 0 off, else the sample count. Lines smooth
	/// themselves in the shader, so this only softens imported model silhouettes
	/// and costs framebuffer memory (Pi). Off by default.
	int msaaSamples = 0;
	/// Colour segments by programmed feed instead of the draw / travel role colours.
	bool speedHeatmap = false;
	/// Colour touching segments by mark width from the brush taper profile, so a
	/// depth-modulated stroke and the lead touch fades read as a gradient. Speed
	/// heatmap wins when both are on. Airborne travels keep the travel colour.
	bool brushTouch = false;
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
				{5, "Speed Heatmap", EPT_BOOL, &speedHeatmap},
				{6, "Brush Touch", EPT_BOOL, &brushTouch},
				{7, "Show Stamp Marks", EPT_BOOL, &showStampMarks},
				{8, "Show Workzones", EPT_BOOL, &showZones},
				{9, "MSAA Samples", EPT_INT, &msaaSamples}};
	}
};

} // namespace ecs
} // namespace rigkit
