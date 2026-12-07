#pragma once

/**
 * @file
 * @brief Per-MEcs registry of side-format import/export codecs for plot sessions.
 * @details Leaf packs (rigSvg, rigDxf, rigGCode) register handlers in setup().
 * VectorDoc dispatches by file extension. Not an ECS Update/Draw system and not
 * a `.rig` document codec - those stay on the ECS Update/Draw table and
 * rigProject.
 */

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>

#include "CImportOptions.h"
#include "CSpatialFrame.h"
#include "ParsedPathDoc.h"

namespace rigkit {

class MEcs;

namespace plot {

/**
 * @brief Options for VectorDoc::exportFile that travel with the format codec.
 * @details authoredPaint true keeps fill/stroke as edited (SVG WYSIWYG).
 * False asks pen-plotter stroke flattening where the codec supports it.
 */
struct FormatExportOptions {
	bool authoredPaint = false;
};

/** @brief Inputs a format importer needs from the live plot session. */
struct FormatImportContext {
	const ecs::CImportOptions& options;
	float flattenTolMm = 0.05f;
	glm::vec2 pageSize{0.f, 0.f};
	ecs::CSpatialFrame spatialFrame = ecs::CSpatialFrame::pdf2D("mm");
};

/**
 * @brief Result of a successful format import before VectorDoc commits layers.
 * @details clearExisting matches ImportPlaceMode for that format.
 */
struct FormatImportResult {
	bool ok = false;
	bool clearExisting = true;
};

/** @brief Inputs a format exporter needs from the live plot session. */
struct FormatExportContext {
	const ecs::CImportOptions& options;
	glm::vec2 pageSize{0.f, 0.f};
	FormatExportOptions exportOptions;
	ecs::CSpatialFrame spatialFrame = ecs::CSpatialFrame::pdf2D("mm");
};

/**
 * @brief One side-format codec (SVG / DXF / G-code import, ...).
 * @details importFn fills ParsedPathDoc. exportFn may be empty for import-only.
 */
struct PlotFormatCodec {
	std::string label;
	std::vector<std::string> extensions;
	std::function<FormatImportResult(const std::string& path, const FormatImportContext& ctx,
									 ParsedPathDoc& out)>
		importFn;
	std::function<bool(const std::string& path, const ParsedPathDoc& doc,
					   const FormatExportContext& ctx)>
		exportFn;
};

/**
 * @brief Extension-keyed side-format codecs for one MEcs host.
 * @details Stored on ecs.hostCtx() so codecs survive MEcs::exchangeDocument().
 * Leaf packs call registerFormat; VectorDoc looks up by path extension.
 * Case-insensitive keys (".svg").
 */
class PlotFormatRegistry {
  public:
	void registerFormat(PlotFormatCodec codec);

	const PlotFormatCodec* findImporter(const std::string& ext) const;
	const PlotFormatCodec* findExporter(const std::string& ext) const;

	bool canImport(const std::string& ext) const;
	bool canExport(const std::string& ext) const;

	std::vector<std::string> importExtensions() const;
	std::vector<std::string> exportExtensions() const;

  private:
	std::string normalizeExt(const std::string& ext) const;

	std::unordered_map<std::string, PlotFormatCodec> m_byExt;
};

/** @brief Format registry for @p ecs (created on first use). */
PlotFormatRegistry& formatRegistry(MEcs& ecs);
const PlotFormatRegistry& formatRegistry(const MEcs& ecs);

/** @brief Lowercase extension including the leading dot, or empty. */
std::string formatExtensionOf(const std::string& path);

} // namespace plot
} // namespace rigkit
