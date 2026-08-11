#pragma once

#include <string>
#include <vector>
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
 * @brief Machine-fixture extras on an artboard (dip / wipe / dish).
 * @details Pair with `CArtboard` on the same entity. `.rig` still uses the
 * type string `"MachineZone"`; the loader fills `CArtboard` + this component,
 * with the former `zoneId` stored as `CArtboard::id`.
 */
struct CArtboardFixture {
	float height = 0.f; ///< Z extent mm; 0 → Toolpath3D falls back to tool-up Z
	std::vector<ZonePosition> positions;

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
		return {{0, "Height (Z)", EPT_FLOAT, &height},
				{1, "Model Path", EPT_STRING, &modelPath},
				{2, "Model Visible", EPT_BOOL, &modelVisible},
				{3, "Model Scale", EPT_FLOAT, &modelScale}};
	}
};

} // namespace ecs
} // namespace rigkit
