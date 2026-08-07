#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

struct ZoneMarginsMM {
	float left = 5.f;
	float right = 5.f;
	float top = 5.f;
	float bottom = 5.f;
};

struct ZonePosition {
	float x = 0.f; ///< Machine mm
	float y = 0.f; ///< Machine mm
	int positionIndex = 0;
	std::string label;
};

/**
 * @brief Machine bed workzone (paper / dish / wipe target) — data only.
 * @details ECS type string remains "MachineZone" for .rig compat. `x/y/w/h` and
 * positions are **machine mm**. `height` is canvas / fixture Z extent (mm); 0
 * means Toolpath 3D falls back to tool-up Z. Bed-scoped (no CPlotDocRef).
 */
struct CMachineZone {
	int sortOrder = 0;
	std::string zoneId;
	std::string name = "Workzone";
	float x = 0.f; ///< Machine mm (zone AABB min corner in machine XY)
	float y = 0.f;
	float w = 40.f;
	float h = 40.f;
	float height = 0.f;
	/// Zone-local origin corner: 0 TopLeft, 1 TopRight, 2 BottomLeft, 3 BottomRight
	/// (same order as plot::OriginCorner). Axes grow into the zone from this corner.
	int originCorner = 0;
	ZoneMarginsMM margins;
	bool showGrid = false;
	bool showMargins = false;
	glm::vec4 color{1.f, 1.f, 1.f, 0.35f};
	std::vector<ZonePosition> positions;

	/// Optional 3D prop (Wavefront OBJ path). No Assimp handles in POD.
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

	/** @brief Origin corner position in machine mm (per originCorner). */
	glm::vec2 originMm() const {
		return {x + ((originCorner == 1 || originCorner == 3) ? w : 0.f),
				y + ((originCorner == 2 || originCorner == 3) ? h : 0.f)};
	}

	/** @brief Axis signs so zone-local X/Y grow into the zone (machine bed Y-down). */
	glm::vec2 axisSigns() const {
		return {(originCorner == 1 || originCorner == 3) ? -1.f : 1.f,
				(originCorner == 2 || originCorner == 3) ? -1.f : 1.f};
	}

	/** @brief Machine mm → zone-local mm honoring the origin corner. */
	glm::vec2 toLocal(const glm::vec2& machineMm) const {
		const glm::vec2 o = originMm();
		const glm::vec2 s = axisSigns();
		return {(machineMm.x - o.x) * s.x, (machineMm.y - o.y) * s.y};
	}

	/** @brief Zone-local mm → machine mm honoring the origin corner. */
	glm::vec2 fromLocal(const glm::vec2& localMm) const {
		const glm::vec2 o = originMm();
		const glm::vec2 s = axisSigns();
		return {o.x + s.x * localMm.x, o.y + s.y * localMm.y};
	}

	std::vector<sProp> GetProperties() {
		static const char* const kOriginCorners[] = {"Top Left", "Top Right", "Bottom Left",
													 "Bottom Right"};
		return {{0, "Name", EPT_STRING, &name},
				{1, "Workzone Id", EPT_STRING, &zoneId},
				{2, "Machine X", EPT_FLOAT, &x},
				{3, "Machine Y", EPT_FLOAT, &y},
				{4, "W", EPT_FLOAT, &w},
				{5, "H", EPT_FLOAT, &h},
				{6, "Height (Z)", EPT_FLOAT, &height},
				{7, "Origin Corner", EPT_INT, &originCorner, kOriginCorners, 4},
				{8, "Model Path", EPT_STRING, &modelPath},
				{9, "Model Visible", EPT_BOOL, &modelVisible},
				{10, "Model Scale", EPT_FLOAT, &modelScale}};
	}
};

} // namespace ecs
} // namespace rigkit
