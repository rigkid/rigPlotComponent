#pragma once

/**
 * @file
 * @brief Read and write `CToolSettings` as JSON, using the same keys a `.rig` document uses.
 */

#include "core/json.h"
#include "CBrush.h"
#include "CKnife.h"
#include "CStamp.h"
#include "CToolSettings.h"

namespace rigkit {
namespace plot {

/** @brief Write CBrush fields (schema names) into @p j. */
void brushToJson(const ecs::CBrush& b, json& j);

/** @brief Read CBrush fields from @p j. */
void brushFromJson(const json& j, ecs::CBrush& b);

/** @brief Write CStamp fields into @p j. */
void stampToJson(const ecs::CStamp& s, json& j);

/** @brief Read CStamp fields from @p j. */
void stampFromJson(const json& j, ecs::CStamp& s);

/** @brief Write CKnife fields into @p j. */
void knifeToJson(const ecs::CKnife& k, json& j);

/** @brief Read CKnife fields from @p j. */
void knifeFromJson(const json& j, ecs::CKnife& k);

/** @brief Write CToolSettings fields into @p j (same keys as .rig ToolSettings). */
void toolSettingsToJson(const ecs::CToolSettings& t, json& j);

/** @brief Read CToolSettings fields from @p j. */
void toolSettingsFromJson(const json& j, ecs::CToolSettings& t);

} // namespace plot
} // namespace rigkit
