#pragma once

/**
 * @file
 * @brief Doc-owned resource library - one entity per imported file row.
 * @details Data only: kind, path, and display name. No loaded geometry, no
 * thumbnails. The on-disk record stays the `entries` array on
 * `CResourceLibrary`. Each row is a `CResource` entity so Properties can
 * select that row. `CResource` has no schema of its own; saving the library
 * writes the rows, and loading creates the entities again.
 */

#include <entt/entt.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/// Source file type a library entry points at.
enum class ResourceKind { Svg = 0, Dxf = 1, Gcode = 2, Obj = 3, Image = 4 };

/**
 * @brief One library row - path + display name; no GPU thumbs in POD.
 * @details Lives on its own entity. The library component holds those entities
 * in order.
 */
struct CResource {
	ResourceKind kind = ResourceKind::Svg;
	std::string path;
	std::string name;

	std::vector<sProp> GetProperties() {
		static constexpr const char* kKindNames[] = {"SVG", "DXF", "G-code", "OBJ", "Image"};
		return {{0, "Name", EPT_STRING, &name},
				{1, "Kind", EPT_ENUM, reinterpret_cast<int*>(&kind), kKindNames, 5},
				{2, "Path", EPT_STRING, &path}};
	}
};

/**
 * @brief Ordered file rows for one plot document.
 * @details Lives on the plot-doc entity. Snippets are bed-scoped (`CSnippet`).
 * OBJ rows pair with `scene-prop:` mesh entities in Toolpath 3D.
 * `items` is runtime only. The file stores kind / path / name, not entity ids.
 */
struct CResourceLibrary {
	std::vector<entt::entity> items;

	bool empty() const { return items.empty(); }

	static constexpr bool kNoProperties = true;
};

} // namespace ecs
} // namespace rigkit
