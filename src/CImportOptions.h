#pragma once

/**
 * @file
 * @brief Per-format import/place options and the enums they store.
 */

#include <vector>
#include "ParsedPathDoc.h"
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

inline constexpr const char* kSvgLayerModeNames[] = {"All Layers", "Single Layer",
													 "Colors to Layers"};
inline constexpr int kSvgLayerModeCount = 3;

/**
 * @brief Per-format import/place options on the plot-doc entity - data only.
 * @details Honored by PlotDoc::importSvg / importDxf / importGcode when placing.
 * Mode ints match @ref rigkit::ecs::ImportPlaceMode and @ref plot::PathImportMode.
 */
struct CImportOptions {
	int svgPlaceMode = static_cast<int>(ImportPlaceMode::Replace);
	int dxfPlaceMode = static_cast<int>(ImportPlaceMode::Replace);
	int gcodePlaceMode = static_cast<int>(ImportPlaceMode::Replace);
	/// SVG only - how groups / colours become plot layers (@ref plot::PathImportMode).
	int svgLayerMode = static_cast<int>(plot::PathImportMode::AllLayers);
	/// Convert SVG / Corel Y-down onto the Y-up host bed at import (and back on export).
	/// svgEditor leaves this false and draws the page Y-down instead.
	bool svgFlipY = true;

	bool clearExisting(int mode) const { return mode != static_cast<int>(ImportPlaceMode::Append); }

	plot::PathImportMode svgLayers() const {
		const int v = svgLayerMode;
		if (v == static_cast<int>(plot::PathImportMode::SingleLayer)) {
			return plot::PathImportMode::SingleLayer;
		}
		if (v == static_cast<int>(plot::PathImportMode::ColorsToLayers)) {
			return plot::PathImportMode::ColorsToLayers;
		}
		return plot::PathImportMode::AllLayers;
	}

	std::vector<sProp> GetProperties() {
		return {{0, "SVG Place Mode", EPT_ENUM, &svgPlaceMode, kImportPlaceModeNames,
				 kImportPlaceModeCount},
				{1, "SVG Layers", EPT_ENUM, &svgLayerMode, kSvgLayerModeNames, kSvgLayerModeCount},
				{2, "DXF Place Mode", EPT_ENUM, &dxfPlaceMode, kImportPlaceModeNames,
				 kImportPlaceModeCount},
				{3, "G-code Place Mode", EPT_ENUM, &gcodePlaceMode, kImportPlaceModeNames,
				 kImportPlaceModeCount},
				{4, "SVG Flip Y", EPT_BOOL, &svgFlipY}};
	}
};

} // namespace ecs
} // namespace rigkit
