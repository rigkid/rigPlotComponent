#pragma once

#include <glm/glm.hpp>
#include <cstdint>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief One placed raster image on a plot layer - data only.
 * @details `href` is the file reference exactly as SVG `<image href>` carries
 * it (relative paths resolve against the document folder). Pixels and GPU
 * textures are host caches, never stored here. Lengths are unit-agnostic
 * document units (`CPage.unit`, RigWorks measurements rule) - the plot lane
 * defaults to mm. `pos` is the minimum corner. On the plot bed +Y is up, so
 * that corner is the bottom-left and `size` extends toward +X and +Y. File
 * row 0 is the top of the bitmap and sits at `pos.y + size.y`.
 * `zoneId` tags which workzone this image belongs to (empty = page / sheet).
 * Place / assign fit the frame into that zone; stamp SecondaryPlate leftovers
 * look up the image whose `zoneId` matches the excess workzone.
 */
struct ImageItem {
	std::string href;
	glm::vec2 pos{0.f, 0.f};  ///< Minimum corner (bottom-left on a Y-up bed)
	glm::vec2 size{0.f, 0.f}; ///< Display width/height (document units)
	float opacity = 1.f;	  ///< 0..1 multiplies the image alpha
	/// Nearest-pixel sampling. Off blends texels (smooth when scaled up).
	bool sharp = true;
	/// Workzone `CArtboard::id`. Empty = page placement (not zone-bound).
	std::string zoneId;
};

/**
 * @brief Placed images on a layer entity (beside CPaths / CTexts).
 */
struct CImages {
	std::vector<ImageItem> items;

	/**
	 * @brief Inspector rows for each placed image.
	 * @details Pointers address `items` elements. The inspector calls this
	 * every frame and edits in place, so the vector must not reallocate
	 * during that draw.
	 */
	std::vector<sProp> GetProperties() {
		std::vector<sProp> props;
		props.reserve(items.size() * 6);
		uint32_t id = 0;
		for (size_t i = 0; i < items.size(); ++i) {
			auto& img = items[i];
			const std::string prefix =
				items.size() > 1 ? ("Image " + std::to_string(i + 1) + " ") : "";
			props.push_back({id++, prefix + "File", EPT_STRING, &img.href});
			props.push_back({id++, prefix + "Position", EPT_VEC2, &img.pos});
			props.push_back({id++, prefix + "Size", EPT_VEC2, &img.size});
			props.push_back({id++, prefix + "Opacity", EPT_FLOAT, &img.opacity});
			props.push_back({id++, prefix + "Sharp pixels", EPT_BOOL, &img.sharp});
			props.push_back({id++, prefix + "Workzone", EPT_STRING, &img.zoneId});
		}
		return props;
	}
};

} // namespace ecs
} // namespace rigkit
