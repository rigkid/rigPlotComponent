#pragma once

/**
 * @file
 * @brief Built-in ISO paper sizes, plus apply-by-index and match-by-size lookups (mm).
 */

#include <cstddef>
#include <string>
#include <vector>
#include <glm/glm.hpp>

namespace rigkit {
namespace plot {

struct PaperPreset {
	const char* name = nullptr;
	float w = 210.f;
	float h = 297.f;
};

/** @brief Built-in ISO document sizes (W/H mm). */
const std::vector<PaperPreset>& builtinPaperPresets();

/** @brief Apply document size preset by index. */
bool applyPaperPreset(std::size_t index, glm::vec2& sizeMM);

/** @brief Index of matching document size preset, or npos. */
std::size_t findPaperPresetIndex(const glm::vec2& sizeMM);

} // namespace plot
} // namespace rigkit
