#pragma once

#include <cstddef>
#include <string>
#include <vector>
#include "CPlotDoc.h"
#include "MachinePrefs.h"

namespace rigkit {
namespace plot {

struct PaperPreset {
	const char* name = nullptr;
	float w = 210.f;
	float h = 297.f;
};

/** @brief Built-in ISO document sizes (W/H mm). */
const std::vector<PaperPreset>& builtinPaperPresets();

/** @brief Apply document size preset by index; writes CPlotDoc only. */
bool applyPaperPreset(std::size_t index, ecs::CPlotDoc& meta);

/** @brief Index of matching document size preset, or npos. */
std::size_t findPaperPresetIndex(const ecs::CPlotDoc& meta);

} // namespace plot
} // namespace rigkit
