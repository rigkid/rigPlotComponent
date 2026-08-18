#pragma once

#include "CMachineSettings.h"
#include "MachinePrefs.h"
#include "core/json.h"

namespace rigkit {
namespace plot {

/** @brief Write CMachineSettings fields into @p j (same keys as .rig MachineSettings). */
void machineSettingsToJson(const ecs::CMachineSettings& m, json& j);

/** @brief Read CMachineSettings fields from @p j (`name` accepted as presetName alias). */
void machineSettingsFromJson(const json& j, ecs::CMachineSettings& m);

/** @brief Snapshot host prefs geometry into a document-scoped POD (no serial/baud). */
ecs::CMachineSettings machineSettingsFromPrefs(const MachinePrefs& prefs);

/**
 * @brief Apply document snapshot into host prefs.
 * @details Keeps @p prefs.serialDevicePath and baudRate. Copies envelope and
 * artwork origin (offset + cuboid cell) — no axis signs.
 */
void applyMachineSettingsToPrefs(const ecs::CMachineSettings& m, MachinePrefs& prefs);

/** @brief True when @p a and @p b serialize to the same JSON. */
bool machineSettingsEqual(const ecs::CMachineSettings& a, const ecs::CMachineSettings& b);

/**
 * @brief True when prefs.name is set and differs from (or is missing as) machines/<name>.json.
 * @details Empty name → false (nothing to mark dirty against).
 */
bool machineNamedPresetDiffers(const MachinePrefs& prefs);

} // namespace plot
} // namespace rigkit
