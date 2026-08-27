#pragma once

/**
 * @file
 * @brief Read and write `CToolSettings` as JSON, using the same keys a `.rig` document uses.
 */

#include "core/json.h"
#include "CToolSettings.h"

namespace rigkit {
namespace plot {

/** @brief Write CToolSettings fields into @p j (same keys as .rig ToolSettings). */
void toolSettingsToJson(const ecs::CToolSettings& t, json& j);

/** @brief Read CToolSettings fields from @p j. */
void toolSettingsFromJson(const json& j, ecs::CToolSettings& t);

} // namespace plot
} // namespace rigkit
