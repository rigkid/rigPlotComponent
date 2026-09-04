#pragma once

#include <glm/glm.hpp>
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
 * defaults to mm. Page space is Y-down, like `CPaths`.
 */
struct ImageItem {
	std::string href;
	glm::vec2 pos{0.f, 0.f};  ///< Top-left corner (document units)
	glm::vec2 size{0.f, 0.f}; ///< Display width/height (document units)
	float opacity = 1.f;	  ///< 0..1 multiplies the image alpha
};

/**
 * @brief Placed images on a layer entity (beside CPaths / CTexts).
 */
struct CImages {
	std::vector<ImageItem> items;

	std::vector<sProp> GetProperties() {
		return {}; // Items edited via Place / selection, not flat props.
	}
};

} // namespace ecs
} // namespace rigkit
