#pragma once

#include <string>
#include <vector>
#include "CFinderSettings.h"

namespace rigkit {
namespace plot {

/**
 * @brief Save / load finder settings under user/settings/finders/.
 * @details Also lists shipped `data/settings/finders/` so factory files still
 * appear. Reuses the FinderSettings .rig JSON field shapes. Host catalog.
 */
struct FinderPresets {
	static std::string presetsDirectory();
	static std::vector<std::string> listPresetNames();

	/** @brief Write @p settings to `finders/<name>.json` and set settings.presetName. */
	static bool savePreset(ecs::CFinderSettings& settings, const std::string& presetName);

	/** @brief Replace @p settings from `finders/<name>.json` and set settings.presetName. */
	static bool loadPreset(ecs::CFinderSettings& settings, const std::string& presetName);

	static bool deletePreset(const std::string& presetName);

	/**
	 * @brief True when settings.presetName is set and differs from (or is missing as)
	 * `finders/<name>.json`. Empty presetName to false.
	 */
	static bool namedPresetDiffers(const ecs::CFinderSettings& settings);
};

} // namespace plot
} // namespace rigkit
