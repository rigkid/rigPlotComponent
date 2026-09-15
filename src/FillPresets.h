#pragma once

#include <string>
#include <vector>
#include "CFillLibrary.h"

namespace rigkit {
namespace plot {

/**
 * @brief Save / load fill-style recipes under user/settings/fills/.
 * @details Also lists shipped `data/settings/fills/` and built-in factory
 * recipes (bare types plus ZigZag / Wavy / Dashed). Reuses the FillStyle
 * `.rig` JSON field shapes. User files shadow factory names of the same stem.
 */
struct FillPresets {
	static std::string presetsDirectory();
	static std::vector<std::string> listPresetNames();

	/** @brief Write @p style to `fills/<name>.json` and set style.presetName. */
	static bool savePreset(ecs::FillStyle& style, const std::string& presetName);

	/** @brief Replace @p style from factory, shipped, or user `fills/<name>.json`. */
	static bool loadPreset(ecs::FillStyle& style, const std::string& presetName);

	static bool deletePreset(const std::string& presetName);

	/**
	 * @brief True when style.presetName is set and the recipe differs from
	 * that named preset. Empty presetName is false. Display `name` is ignored.
	 */
	static bool namedPresetDiffers(const ecs::FillStyle& style);
};

} // namespace plot
} // namespace rigkit
