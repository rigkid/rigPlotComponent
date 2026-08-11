#pragma once

#include <vector>
#include "DocEdgeInsets.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Page extras on an artboard that holds artwork.
 * @details Pair with `CArtboard` on the same entity (typically the plot-doc
 * entity). Bleed and slug are per-board; `CPlotDoc` mirrors the primary page
 * board for legacy call sites.
 */
struct CArtboardPage {
	DocEdgeInsets bleed{3.f, 3.f, 3.f, 3.f};
	DocEdgeInsets slug{};

	std::vector<sProp> GetProperties() {
		return {{0, "Bleed Top", EPT_FLOAT, &bleed.top},
				{1, "Bleed Right", EPT_FLOAT, &bleed.right},
				{2, "Bleed Bottom", EPT_FLOAT, &bleed.bottom},
				{3, "Bleed Left", EPT_FLOAT, &bleed.left},
				{4, "Slug Top", EPT_FLOAT, &slug.top},
				{5, "Slug Right", EPT_FLOAT, &slug.right},
				{6, "Slug Bottom", EPT_FLOAT, &slug.bottom},
				{7, "Slug Left", EPT_FLOAT, &slug.left}};
	}
};

} // namespace ecs
} // namespace rigkit
