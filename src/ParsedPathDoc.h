#pragma once

/**
 * @file
 * @brief Vector import IR - layers of `CPaths` before they reach the ECS.
 * @details Plain data. Format packs (rigSvg, rigDxf, rigGCode) fill it through
 * PlotFormatRegistry; VectorDoc::importFile commits it into ECS. No parser lives here.
 */

#include <glm/glm.hpp>
#include <cstdint>
#include <string>
#include <vector>

#include "CImages.h"
#include "CPaintLibrary.h"
#include "CPaths.h"
#include "CTexts.h"

namespace rigkit {
namespace plot {

/**
 * @brief How an imported drawing is split into plot layers.
 * @details SVG Place options: All Layers (groups), Single Layer, Colors to Layers.
 */
enum class PathImportMode : uint8_t {
	AllLayers = 0,		///< Keep loader groups / layers as-is.
	SingleLayer = 1,	///< Merge every path onto one layer.
	ColorsToLayers = 2, ///< One layer per distinct stroke/fill colour.
};

/** @brief One imported layer before ECS commit (SvgKit ParsedPathDocument lane). */
struct PathSourceLayer {
	std::string name;
	glm::vec4 layerColor{0.f, 0.f, 0.f, 1.f};
	bool visible = true;
	ecs::CPaths paths;
	ecs::CTexts texts;
	std::vector<ecs::ImageItem> images; ///< SVG `<image>` placements (document units)
};

/**
 * @brief Shared vector parse IR for SVG/DXF/G-code to layers of CPaths.
 * @details Owned as plain data; filled by rigSvg / rigDxf / rigGCode; consumed by rigPlotter.
 * Gradients collected during SVG import live in `paints` (indices on each bag).
 */
struct ParsedPathDoc {
	std::vector<PathSourceLayer> layers;
	ecs::CPaintLibrary paints;
	struct Clip {
		std::string id;
		ecs::CPath path;
	};
	std::vector<Clip> clips;
	struct FontFace {
		std::string family;
		std::string href;
	};
	std::vector<FontFace> fontFaces;
	float minX = 0.f;
	float minY = 0.f;
	float contentW = 0.f;
	float contentH = 0.f;

	bool empty() const { return layers.empty(); }
};

/**
 * @brief Remap @p doc.layers for Place options (in place).
 * @details AllLayers is a no-op. SingleLayer merges bags. ColorsToLayers regroups
 * by stroke colour when stroked, else fill colour.
 */
void applyPathImportMode(ParsedPathDoc& doc, PathImportMode mode);

} // namespace plot
} // namespace rigkit
