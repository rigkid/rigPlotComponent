#include "PlotPipelineRegistry.h"

#include "ecs/MEcs.h"

#include <algorithm>

namespace rigkit {
namespace plot {

void fillStampExcessBrightness(StampExcessGrid& grid, const ecs::CWorkingRaster& raster) {
	const int cap = grid.capacity();
	if (cap <= 0 || raster.empty()) {
		grid.bright.clear();
		return;
	}
	grid.bright.assign(static_cast<size_t>(cap), 1.f);
	const float cellW = std::max(0.2f, grid.cellW);
	const float cellH = std::max(0.2f, grid.cellH);
	for (int i = 0; i < cap; ++i) {
		const int cx = i % grid.cols;
		const int cy = i / grid.cols;
		const float x = grid.originX + (static_cast<float>(cx) + 0.5f) * cellW;
		const float y = grid.originY + (static_cast<float>(cy) + 0.5f) * cellH;
		grid.bright[static_cast<size_t>(i)] =
			static_cast<float>(raster.sampleMm(x, y)) / 255.f;
	}
}

PlotPipelineRegistry& pipelineRegistry(MEcs& ecs) {
	return ecs.registry().ctx().emplace<PlotPipelineRegistry>();
}

const PlotPipelineRegistry& pipelineRegistry(const MEcs& ecs) {
	return const_cast<MEcs&>(ecs).registry().ctx().emplace<PlotPipelineRegistry>();
}

} // namespace plot
} // namespace rigkit
