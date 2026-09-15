#pragma once

/**
 * @file
 * @brief Read and write `FillStyle` as JSON, using the same keys a `.rig` document uses.
 */

#include "CFillLibrary.h"
#include "core/json.h"

namespace rigkit {
namespace plot {

/** @brief Write FillStyle fields (schema names) into @p j. */
void fillStyleToJson(const ecs::FillStyle& s, json& j);

/** @brief Read FillStyle fields from @p j. */
void fillStyleFromJson(const json& j, ecs::FillStyle& s);

} // namespace plot
} // namespace rigkit
