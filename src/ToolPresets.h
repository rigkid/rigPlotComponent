#pragma once

#include <string>
#include <vector>
#include "CToolSettings.h"

namespace rigkit {
namespace plot {

/**
 * @brief Save / load tool settings under user/settings/tools/.
 * @details Also lists shipped `data/settings/tools/` so factory files still
 * appear. Reuses the ToolSettings .rig JSON field shapes. Host catalog.
 */
struct ToolPresets {
	static std::string presetsDirectory();
	static std::vector<std::string> listPresetNames();

	/** @brief Write @p tool to `tools/<name>.json` and set tool.presetName. */
	static bool savePreset(ecs::CToolSettings& tool, const std::string& presetName);

	/** @brief Replace @p tool from `tools/<name>.json` and set tool.presetName. */
	static bool loadPreset(ecs::CToolSettings& tool, const std::string& presetName);

	static bool deletePreset(const std::string& presetName);

	/**
	 * @brief True when tool.presetName is set and differs from (or is missing as)
	 * `tools/<name>.json`. Empty presetName to false.
	 */
	static bool namedPresetDiffers(const ecs::CToolSettings& tool);
};

} // namespace plot
} // namespace rigkit
