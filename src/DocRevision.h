#pragma once

#include <cstdint>

#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

struct DocRevision {
	uint32_t value = 0;
};

void bumpDocRevision(MEcs& ecs);
uint32_t docRevision(const MEcs& ecs);

/** @brief Set when plot artwork changes; rigGCode publish job reads this. */
struct PlotJobStale {
	bool value = false;
};

void markPlotJobStale(MEcs& ecs);
void clearPlotJobStale(MEcs& ecs);
bool plotJobStale(const MEcs& ecs);

} // namespace plot
} // namespace rigkit
