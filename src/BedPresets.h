#pragma once

#include <string>
#include <vector>
#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

/** @brief Ensure a singleton `CBed` entity exists; create when missing. */
entt::entity ensureBedEntity(MEcs& ecs);

/**
 * @brief Save / load bed setups (zones + snippets) under data/settings/beds/.
 * @details Zone JSON matches the Artboard + ArtboardFixture / Snippet .rig
 * field shapes so the two formats cannot drift. File to Save also writes a
 * last-session copy to settings (and OS config, so a clean rebuild keeps it).
 */
struct BedPresets {
	static std::string presetsDirectory();
	static std::vector<std::string> listPresetNames();

	/** @brief Write all bed zones + snippets from @p ecs to `beds/<name>.json`. */
	static bool savePreset(MEcs& ecs, const std::string& presetName);

	/** @brief Replace bed zones + snippets from `beds/<name>.json`. Keeps documents. */
	static bool loadPreset(MEcs& ecs, const std::string& presetName);

	static bool deletePreset(const std::string& presetName);

	/** @brief Persist the current bed (zones + snippets) as the last session. */
	static bool saveSession(MEcs& ecs);

	/** @brief Restore the last session if one was saved. No-op when missing. */
	static bool loadSession(MEcs& ecs);
};

} // namespace plot
} // namespace rigkit
