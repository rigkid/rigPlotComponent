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

inline constexpr const char* kDxfExportVersionNames[] = {"R12", "R2000"};
inline constexpr int kDxfExportVersionCount = 2;

/**
 * @brief Per-format import/place options on the plot-doc entity - data only.
 * @details Honored by VectorDoc::importFile / exportFile via PlotFormatRegistry codecs.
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

	/// DXF export AutoCAD version (0 = R12, 1 = R2000).
	int dxfExportVersion = 1;
	/// DXF export: emit cubic/quad Bezier runs as native SPLINE entities (R2000).
	bool dxfExportSplinesAsSplines = true;
	/// DXF export: flatten arcs and curves to straight polylines (off keeps arcs/bulges/splines).
	bool dxfExportCurvesAsPolylines = false;
	/// DXF export: stitch connected straight segments before writing.
	bool dxfExportMergeEndpoints = false;
	/// DXF export: endpoint join tolerance in mm.
	float dxfExportMergeTolMm = 0.02f;
	/// DXF export: include hidden layers.
	bool dxfExportHiddenLayers = false;
	/// DXF export: uniform scale factor applied on save.
	float dxfExportScale = 1.f;
	/// DXF export: promote regular polygon chains to native CIRCLE entities.
	bool dxfExportPromoteCircles = false;
	/// DXF export: promote faceted arc spans to native ARC / bulge entities.
	bool dxfExportPromoteArcs = false;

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
				{12, "DXF Dimensions Own Layer", EPT_BOOL, &dxfDimensionsOwnLayer},
				{13, "DXF Export Version", EPT_ENUM, &dxfExportVersion, kDxfExportVersionNames,
				 kDxfExportVersionCount},
				{14, "DXF Export Splines", EPT_BOOL, &dxfExportSplinesAsSplines},
				{15, "DXF Export Curves as Polylines", EPT_BOOL, &dxfExportCurvesAsPolylines},
				{16, "DXF Export Merge Endpoints", EPT_BOOL, &dxfExportMergeEndpoints},
				{17, "DXF Export Merge Tol (mm)", EPT_FLOAT, &dxfExportMergeTolMm},
				{18, "DXF Export Hidden Layers", EPT_BOOL, &dxfExportHiddenLayers},
				{19, "DXF Export Scale", EPT_FLOAT, &dxfExportScale},
				{20, "DXF Export Promote Circles", EPT_BOOL, &dxfExportPromoteCircles},
				{21, "DXF Export Promote Arcs", EPT_BOOL, &dxfExportPromoteArcs}};
	}
};

} // namespace ecs
} // namespace rigkit
