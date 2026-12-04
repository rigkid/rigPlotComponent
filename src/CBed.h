#pragma once

#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief One machine letter and the sign it travels. */
struct MachineAxis {
	std::string id;
	int sign = 1;
};

/**
 * @brief Bed singleton metadata - data only.
 * @details One entity per project. Workzones and snippets are bed-scoped (no
 * CVectorDocRef). `presetName` tracks the last loaded/saved bed preset stem.
 * `axes` is one record per G-code letter; `sign` is +1 or -1 (travel
 * direction, not the origin cell).
 */
struct CBed {
	std::string presetName;
	std::vector<MachineAxis> axes{{"X", 1}, {"Y", 1}, {"Z", 1}, {"A", 1}};

	static std::vector<MachineAxis> defaultAxes() {
		return {{"X", 1}, {"Y", 1}, {"Z", 1}, {"A", 1}};
	}

	void ensureAxes() {
		if (axes.empty()) {
			axes = defaultAxes();
		}
	}

	int axisSign(const std::string& id) const {
		for (const auto& ax : axes) {
			if (ax.id == id) {
				return ax.sign >= 0 ? 1 : -1;
			}
		}
		return 1;
	}

	std::vector<sProp> GetProperties() { return {{0, "Preset Name", EPT_STRING, &presetName}}; }
};

} // namespace ecs
} // namespace rigkit
