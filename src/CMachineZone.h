#pragma once

/**
 * @file CMachineZone.h
 * @brief Flattened view of `CArtboard` + `CArtboardFixture`.
 * @details The composed components are the storage and what `.rig` carries.
 * This POD is a runtime convenience for workzone UI and bed-preset JSON, which
 * want every zone field in one struct. `ArtboardSync.h` keeps the two in step.
 */

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "DocEdgeInsets.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief LRTB margins as bed-preset JSON writes them; `DocEdgeInsets` is TRBL. */
struct ZoneMarginsMM {
	float left = 5.f;
	float right = 5.f;
	float top = 5.f;
	float bottom = 5.f;

	DocEdgeInsets toInsets() const {
		return DocEdgeInsets{top, right, bottom, left};
	}

	static ZoneMarginsMM fromInsets(const DocEdgeInsets& i) {
		return ZoneMarginsMM{i.left, i.right, i.top, i.bottom};
	}
};

/**
 * @brief Every workzone field in one struct.
 * @details Storage is `CArtboard` + `CArtboardFixture` on the same entity;
 * this mirrors them. Not serialized to `.rig`.
 */
struct CMachineZone {
	int sortOrder = 0;
	std::string zoneId;
	std::string name = "Workzone";
	float x = 0.f;
	float y = 0.f;
	float w = 40.f;
	float h = 40.f;
	float height = 0.f;
	int originCorner = 0;
	ZoneMarginsMM margins;
	bool showGrid = false;
	bool showMargins = false;
	float gridStepMm = 10.f;
	glm::vec4 color{1.f, 1.f, 1.f, 0.35f};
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

	glm::vec2 originMm() const {
		return {x + ((originCorner == 1 || originCorner == 3) ? w : 0.f),
				y + ((originCorner == 2 || originCorner == 3) ? h : 0.f)};
	}

	glm::vec2 axisSigns() const {
		return {(originCorner == 1 || originCorner == 3) ? -1.f : 1.f,
				(originCorner == 2 || originCorner == 3) ? -1.f : 1.f};
	}

	glm::vec2 toLocal(const glm::vec2& machineMm) const {
		const glm::vec2 o = originMm();
		const glm::vec2 s = axisSigns();
		return {(machineMm.x - o.x) * s.x, (machineMm.y - o.y) * s.y};
	}

	glm::vec2 fromLocal(const glm::vec2& localMm) const {
		const glm::vec2 o = originMm();
		const glm::vec2 s = axisSigns();
		return {o.x + s.x * localMm.x, o.y + s.y * localMm.y};
	}

	CArtboard toArtboard() const {
		CArtboard a;
		a.id = zoneId;
		a.name = name;
		a.sortOrder = sortOrder;
		a.pos = {x, y};
		a.size = {w, h};
		a.originCorner = originCorner;
		a.margins = margins.toInsets();
		a.color = color;
		a.visible = true;
		a.showGrid = showGrid;
		a.showMargins = showMargins;
		a.gridStepMm = gridStepMm;
		return a;
	}

	CArtboardFixture toFixture() const {
		CArtboardFixture f;
		f.height = height;
		f.positions = positions;
		f.modelPath = modelPath;
		f.modelVisible = modelVisible;
		f.modelFitToZone = modelFitToZone;
		f.modelScale = modelScale;
		f.modelOffsetX = modelOffsetX;
		f.modelOffsetY = modelOffsetY;
		f.modelOffsetZ = modelOffsetZ;
		f.modelRotX = modelRotX;
		f.modelRotY = modelRotY;
		f.modelRotZ = modelRotZ;
		return f;
	}

	static CMachineZone fromComponents(const CArtboard& a, const CArtboardFixture& f) {
		CMachineZone z;
		z.zoneId = a.id;
		z.name = a.name;
		z.sortOrder = a.sortOrder;
		z.x = a.pos.x;
		z.y = a.pos.y;
		z.w = a.size.x;
		z.h = a.size.y;
		z.originCorner = a.originCorner;
		z.margins = ZoneMarginsMM::fromInsets(a.margins);
		z.color = a.color;
		z.showGrid = a.showGrid;
		z.showMargins = a.showMargins;
		z.gridStepMm = a.gridStepMm;
		z.height = f.height;
		z.positions = f.positions;
		z.modelPath = f.modelPath;
		z.modelVisible = f.modelVisible;
		z.modelFitToZone = f.modelFitToZone;
		z.modelScale = f.modelScale;
		z.modelOffsetX = f.modelOffsetX;
		z.modelOffsetY = f.modelOffsetY;
		z.modelOffsetZ = f.modelOffsetZ;
		z.modelRotX = f.modelRotX;
		z.modelRotY = f.modelRotY;
		z.modelRotZ = f.modelRotZ;
		return z;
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
