#pragma once

#include "CBed.h"

#include <string>

namespace rigkit {
namespace plot {

/**
 * @brief Write `axes` as `[{id, sign}, ...]`.
 */
template <typename Json> Json axesToJson(const std::vector<ecs::MachineAxis>& axes) {
	Json a = Json::array();
	for (const auto& ax : axes) {
		a.push_back(Json{{"id", ax.id}, {"sign", ax.sign >= 0 ? 1 : -1}});
	}
	return a;
}

/**
 * @brief Read an axes array, or the retired `{signX, signY}` object.
 */
template <typename Json> void axesFromJson(const Json& j, std::vector<ecs::MachineAxis>& axes) {
	axes.clear();
	if (j.is_array()) {
		for (const auto& ax : j) {
			if (!ax.is_object()) {
				continue;
			}
			ecs::MachineAxis row;
			row.id = ax.value("id", std::string{});
			const int s = ax.value("sign", 1);
			row.sign = s >= 0 ? 1 : -1;
			if (!row.id.empty()) {
				axes.push_back(std::move(row));
			}
		}
	} else if (j.is_object()) {
		axes = ecs::CBed::defaultAxes();
		const int sx = j.value("signX", 1.0) >= 0.0 ? 1 : -1;
		const int sy = j.value("signY", 1.0) >= 0.0 ? 1 : -1;
		for (auto& ax : axes) {
			if (ax.id == "X") {
				ax.sign = sx;
			} else if (ax.id == "Y") {
				ax.sign = sy;
			}
		}
	}
	if (axes.empty()) {
		axes = ecs::CBed::defaultAxes();
	}
}

} // namespace plot
} // namespace rigkit
