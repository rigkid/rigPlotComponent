#pragma once

#include <string>
#include <vector>
#include "CStamp.h"

namespace rigkit {
namespace plot {

/**
 * @brief Save / load stamp die recipes under user/settings/stamps/.
 * @details Shape, size, outline, base gradation, gradient makeup, and
 * pressure. Independent of the full tool preset (feeds / Z stay on the
 * tool). Also lists shipped `data/settings/stamps/`.
 */
struct StampPresets {
	static std::string presetsDirectory();
	static std::vector<std::string> listPresetNames();

	/** @brief Write @p stamp to `stamps/<name>.json` and set stamp.presetName. */
	static bool savePreset(ecs::CStamp& stamp, const std::string& presetName);

	/** @brief Replace @p stamp from `stamps/<name>.json` and set stamp.presetName. */
	static bool loadPreset(ecs::CStamp& stamp, const std::string& presetName);

	static bool deletePreset(const std::string& presetName);

	/**
	 * @brief True when stamp.presetName is set and differs from (or is missing
	 * as) `stamps/<name>.json`. Empty presetName is false.
	 */
	static bool namedPresetDiffers(const ecs::CStamp& stamp);
};

} // namespace plot
} // namespace rigkit
