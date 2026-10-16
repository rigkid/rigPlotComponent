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
	/// Recover a regular n-gon as a circle after DXF load. Off keeps the polyline.
	bool dxfPromoteFacetedCircles = false;
	/// Recover an open circular polyline as an arc after DXF load. Off keeps the polyline.
	bool dxfPromoteFacetedArcs = false;
	/// DXF is Y-up. Set when the host page is Y-down (svgEditor).
	bool dxfFlipY = false;
	/// Shift the drawing so the bbox min sits at the page origin.
	bool dxfOriginToPage = true;
	/// Stitch exploded LINE entities that share endpoints into polylines.
	bool dxfJoinConnected = true;
	/// Import DXF TEXT / MTEXT / ATTRIB as live text items.
	bool dxfImportText = false;
	/// Import DIMENSION graphics (*D blocks) and their measurement text.
	bool dxfImportDimensions = false;
	/// Put imported dimension entities on a layer named Dimensions.
	bool dxfDimensionsOwnLayer = true;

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
				{4, "SVG Flip Y", EPT_BOOL, &svgFlipY},
				{5, "DXF Promote Circles", EPT_BOOL, &dxfPromoteFacetedCircles},
				{6, "DXF Promote Arcs", EPT_BOOL, &dxfPromoteFacetedArcs},
				{7, "DXF Flip Y", EPT_BOOL, &dxfFlipY},
				{8, "DXF Origin to Page", EPT_BOOL, &dxfOriginToPage},
				{9, "DXF Join Connected", EPT_BOOL, &dxfJoinConnected},
				{10, "DXF Import Text", EPT_BOOL, &dxfImportText},
				{11, "DXF Import Dimensions", EPT_BOOL, &dxfImportDimensions},
				{12, "DXF Dimensions Own Layer", EPT_BOOL, &dxfDimensionsOwnLayer}};
	}
};

} // namespace ecs
} // namespace rigkit
