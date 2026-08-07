#pragma once

#include <string>
#include <vector>
#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

/**
 * @brief Save / load bed setups (zones + snippets) under data/settings/beds/.
 * @details Reuses the same JSON field shapes as the MachineZone / Snippet .rig
 * codecs so the two formats cannot drift. Not part of MachinePrefs.
 */
struct BedPresets {
	static std::string presetsDirectory();
	static std::vector<std::string> listPresetNames();

	/** @brief Write all bed zones + snippets from @p ecs to beds/<name>.json. */
	static bool savePreset(MEcs& ecs, const std::string& presetName);

	/** @brief Replace bed zones + snippets from beds/<name>.json. Keeps documents. */
	static bool loadPreset(MEcs& ecs, const std::string& presetName);

	static bool deletePreset(const std::string& presetName);
};

} // namespace plot
} // namespace rigkit
