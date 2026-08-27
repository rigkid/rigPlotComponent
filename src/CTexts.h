#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief One live text run on a plot layer - data only.
 * @details Field names align with `rig.media.text` / `CText` where cheap
 * (`text`, `fontPath`, `rgba`). `sizeMm` / `baselineMm` are plot-local.
 * Outlines are derived by TextOutlineOps (rigVectorEditor); never store font
 * handles or cached glyphs here. Convert to Outlines bakes into `CPaths`
 * (commands are general `CPath` from rigComponent).
 */
struct TextItem {
	std::string text;
	std::string fontPath = "Roboto-Regular"; ///< Filename under AppPaths fonts (no .ttf)
	float sizeMm = 24.f;					 ///< Em height in document mm (plot-local)
	glm::vec2 baselineMm{0.f, 0.f};			 ///< Left end of baseline (plot-local)
	glm::vec4 rgba{0.f, 0.f, 0.f, 1.f};
};

/**
 * @brief Live text items on a layer entity (beside CPaths).
 */
struct CTexts {
	std::vector<TextItem> items;

	std::vector<sProp> GetProperties() {
		return {}; // Items edited via Text tool / Properties selection, not flat props.
	}
};

} // namespace ecs
} // namespace rigkit
