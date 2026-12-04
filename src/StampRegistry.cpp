#include "StampRegistry.h"

#include "ecs/MEcs.h"

#include <algorithm>
#include <cmath>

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

void fillStampExcessBrightness(StampExcessGrid& grid, const ecs::CStampPreview& preview) {
	const int cap = grid.capacity();
	if (cap <= 0 || preview.empty() || preview.cellW <= 0.f || preview.cellH <= 0.f) {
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
		if (x < preview.drawX || y < preview.drawY || x > preview.drawX + preview.drawW ||
			y > preview.drawY + preview.drawH) {
			continue;
		}
		const int px = static_cast<int>(std::floor((x - preview.drawX) / preview.cellW));
		const int py = static_cast<int>(std::floor((y - preview.drawY) / preview.cellH));
		grid.bright[static_cast<size_t>(i)] = std::clamp(preview.sample(px, py), 0.f, 1.f);
	}
}

StampRegistry& stampRegistry(MEcs& ecs) {
	return ecs.hostCtx().emplace<StampRegistry>();
}

const StampRegistry& stampRegistry(const MEcs& ecs) {
	return const_cast<MEcs&>(ecs).hostCtx().emplace<StampRegistry>();
}

} // namespace plot
} // namespace rigkit