#pragma once

#include <string>
#include <vector>

#include "DocEdgeInsets.h"
#include "OriginAnchor.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief Named point on a fixture artboard (snippet target), machine mm. */
struct ZonePosition {
	float x = 0.f;
	float y = 0.f;
	int positionIndex = 0;
	std::string label;
};

/**
 * @brief What a snippet detour into this workzone does to the live stamp tool.
 * @details Colour stays on `CToolSettings`; the zone only names an action.
 * Emit / preview apply this when the detour fires - the zone itself holds no
 * behaviour code.
 */
enum class ZoneToolAction : int {
	None = 0,	  ///< Geometry only.
	LoadTool = 1, ///< Load `toolPreset` and reset stamp load step to 0.
	ResetLoad = 2, ///< Keep tool / colour; reset stamp load step to 0.
	Clean = 3,	  ///< Clear the load (empty ink) without changing colour.
};

inline constexpr const char* kZoneToolActionNames[] = {"None", "Load Tool", "Reset Load", "Clean"};
inline constexpr const char* kZoneToolActionIds[] = {"none", "load_tool", "reset_load", "clean"};
inline constexpr int kZoneToolActionCount = 4;

inline const char* zoneToolActionId(int action) {
	if (action < 0 || action >= kZoneToolActionCount) {
		return kZoneToolActionIds[0];
	}
	return kZoneToolActionIds[action];
}

inline int zoneToolActionFromId(const std::string& id) {
	for (int i = 0; i < kZoneToolActionCount; ++i) {
		if (id == kZoneToolActionIds[i]) {
			return i;
		}
	}
	return static_cast<int>(ZoneToolAction::None);
}

/**
 * @brief Machine-fixture extras on an artboard (dip / wipe / dish).
 * @details Pair with `CArtboard` on the same entity. Presence of this component
 * is what makes a board a fixture rather than a page. A workzone id lives on
 * `CArtboard::id`. `margins` are six face insets (safe volume) inside the
 * outer envelope - same channels as RigWorks page margins.
 */
struct CArtboardFixture {
	float zMin = 0.f;	///< Floor of the volume (machine Z)
	float height = 0.f; ///< Z extent mm; 0 = flat floor (preview draws an outline, not a box)
	/// RigWorks `rig.spatial.anchor.height` cell over [zMin, zMin+height] - the
	/// Z the tool arrives at on a snippet detour. Max (fixture top) by default;
	/// height 0 keeps the travel Z (no arrival move).
	int originHeight = plot::kAnchorHeightMax;
	BoxInsets margins{5.f, 5.f, 5.f, 5.f, 0.f, 0.f};
	std::vector<ZonePosition> positions;
	/// On-visit tool mutation for stamp pads / cleaning dishes.
	int toolAction = static_cast<int>(ZoneToolAction::None);
	/// Preset stem under `tools/` when @ref toolAction is LoadTool.
	std::string toolPreset;

	/** @brief Z of local 0 (machine mm) - the anchor height cell over [zMin, zMin+height]. */
	float originZ() const { return plot::anchorOffsetZ(originHeight, zMin, zMin + height); }

	/**
	 * @brief Move the volume so local 0 sits at @p z (keeps Height).
	 * @details Height 0: floor and local 0 are the same value.
	 */
	void setOriginZ(float z) {
		if (height <= 0.f) {
			zMin = z;
			return;
		}
		zMin = z - plot::anchorOffsetZ(originHeight, 0.f, height);
	}

	std::string modelPath;
	bool modelVisible = true;
	bool modelFitToZone = true;
	float modelScale = 1.f;
	float modelOffsetX = 0.f;
	float modelOffsetY = 0.f;
	float modelOffsetZ = 0.f;
	float modelRotX = -90.f;
	float modelRotY = 0.f;
	float modelRotZ = 0.f;

	std::vector<sProp> GetProperties() {
		return {{0, "Min Z", EPT_FLOAT, &zMin},
				{1, "Height (Z)", EPT_FLOAT, &height},
				{2, "Origin Height", EPT_ENUM, &originHeight, plot::kOriginAnchorHeightLabels,
				 plot::kOriginAnchorHeightCount},
				{3, "Model Path", EPT_STRING, &modelPath},
				{4, "Model Visible", EPT_BOOL, &modelVisible},
				{5, "Model Scale", EPT_FLOAT, &modelScale},
				{6, "Tool Action", EPT_ENUM, &toolAction, kZoneToolActionNames,
				 kZoneToolActionCount},
				{7, "Tool Preset", EPT_STRING, &toolPreset}};
	}
};

} // namespace ecs
} // namespace rigkit
