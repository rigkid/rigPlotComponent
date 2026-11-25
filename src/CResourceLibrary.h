#pragma once

/**
 * @file
 * @brief Doc-owned resource library POD - the file rows an app imports from.
 * @details Data only: kind, path, and display name. No loaded geometry, no
 * thumbnails.
 */

#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/// Source file type a library entry points at.
enum class ResourceKind { Svg = 0, Dxf = 1, Gcode = 2, Obj = 3, Image = 4 };

/** @brief One library row - path + display name; no GPU thumbs in POD. */
struct ResourceEntry {
	ResourceKind kind = ResourceKind::Svg;
	std::string path;
	std::string name;
};

/**
 * @brief Doc-owned Resources library (SVG / DXF / G-code / OBJ / Image).
 * @details Lives on the plot-doc entity. Snippets are bed-scoped (`CSnippet`).
 * OBJ rows pair with `scene-prop:` mesh entities in Toolpath 3D.
 */
struct CResourceLibrary {
	std::vector<ResourceEntry> entries;

	bool empty() const { return entries.empty(); }
	void clear() { entries.clear(); }

	std::vector<sProp> GetProperties() {
		return {};
	}
};

} // namespace ecs
} // namespace rigkit
