#pragma once

#include "CToolSettings.h"
#include "core/json.h"

namespace rigkit {
namespace plot {

/** @brief Write CToolSettings fields into @p j (same keys as .rig ToolSettings). */
void toolSettingsToJson(const ecs::CToolSettings& t, json& j);

/** @brief Read CToolSettings fields from @p j (legacy pen/toolWidth aliases ok). */
void toolSettingsFromJson(const json& j, ecs::CToolSettings& t);

} // namespace plot
} // namespace rigkit
