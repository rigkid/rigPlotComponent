#pragma once

/**
 * @file
 * @brief Read and write `CFinderSettings` as JSON, using the same keys a `.rig` document uses.
 */

#include "CFinderSettings.h"
#include "core/json.h"

namespace rigkit {
namespace plot {

/** @brief Write CFinderSettings fields into @p j (same keys as .rig FinderSettings). */
void finderSettingsToJson(const ecs::CFinderSettings& s, json& j);

/** @brief Read CFinderSettings fields from @p j. */
void finderSettingsFromJson(const json& j, ecs::CFinderSettings& s);

} // namespace plot
} // namespace rigkit
