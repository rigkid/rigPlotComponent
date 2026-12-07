#include "PlotPipelineRegistry.h"

#include "ecs/MEcs.h"

#include <spdlog/spdlog.h>

namespace rigkit {
namespace plot {

void PlotPipelineRegistry::registerFinder(ecs::PlotFinderType type, FinderFn fn) {
	if (!fn) {
		finders.erase(static_cast<int>(type));
		return;
	}
	finders[static_cast<int>(type)] = std::move(fn);
}

bool PlotPipelineRegistry::hasFinder(ecs::PlotFinderType type) const {
	return finders.find(static_cast<int>(type)) != finders.end();
}

int PlotPipelineRegistry::runFinder(const ecs::CWorkingRaster& raster,
									const ecs::CFinderSettings& settings, ecs::CPaths& out,
									const ecs::CStamp* stamp) const {
	out.clear();
	auto it = finders.find(static_cast<int>(settings.plotFinderType));
	if (it == finders.end() || !it->second) {
		spdlog::warn("[PlotPipelineRegistry] no finder registered for PlotFinderType {}",
					 static_cast<int>(settings.plotFinderType));
		return 0;
	}
	return it->second(raster, settings, out, stamp);
}

PlotPipelineRegistry& pipelineRegistry(MEcs& ecs) {
	return ecs.hostCtx().emplace<PlotPipelineRegistry>();
}

const PlotPipelineRegistry& pipelineRegistry(const MEcs& ecs) {
	return const_cast<MEcs&>(ecs).hostCtx().emplace<PlotPipelineRegistry>();
}

} // namespace plot
} // namespace rigkit
