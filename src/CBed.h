#pragma once

#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Bed singleton metadata — data only.
 * @details One entity per project. Workzones and snippets are bed-scoped (no
 * CPlotDocRef). `presetName` tracks the last loaded/saved bed preset stem.
 */
struct CBed {
	std::string presetName;

	std::vector<sProp> GetProperties() {
		return {{0, "Preset Name", EPT_STRING, &presetName}};
	}
};

} // namespace ecs
} // namespace rigkit
