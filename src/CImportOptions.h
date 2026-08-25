#pragma once

/**
 * @file
 * @brief Per-format import/place options and the place-mode enum they store.
 */

#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief How Place/import commits layers for a format. */
enum class ImportPlaceMode : int {
	Replace = 0, ///< Clear existing layers, then commit.
	Append = 1,	 ///< Keep existing layers, append new ones.
};

inline constexpr const char* kImportPlaceModeNames[] = {"Replace", "Append"};
inline constexpr int kImportPlaceModeCount = 2;

/**
 * @brief Per-format import/place options on the plot-doc entity — data only.
 * @details Honored by PlotDoc::importSvg / importDxf / importGcode when placing.
 * Mode ints match @ref rigkit::ecs::ImportPlaceMode.
 */
struct CImportOptions {
	int svgPlaceMode = static_cast<int>(ImportPlaceMode::Replace);
	int dxfPlaceMode = static_cast<int>(ImportPlaceMode::Replace);
	int gcodePlaceMode = static_cast<int>(ImportPlaceMode::Replace);

	bool clearExisting(int mode) const {
		return mode != static_cast<int>(ImportPlaceMode::Append);
	}

	std::vector<sProp> GetProperties() {
		return {{0, "SVG Place Mode", EPT_ENUM, &svgPlaceMode, kImportPlaceModeNames,
				 kImportPlaceModeCount},
				{1, "DXF Place Mode", EPT_ENUM, &dxfPlaceMode, kImportPlaceModeNames,
				 kImportPlaceModeCount},
				{2, "G-code Place Mode", EPT_ENUM, &gcodePlaceMode, kImportPlaceModeNames,
				 kImportPlaceModeCount}};
	}
};

} // namespace ecs
} // namespace rigkit
