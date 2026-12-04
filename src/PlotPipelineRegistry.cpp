#include "PlotPipelineRegistry.h"

#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

PlotPipelineRegistry& pipelineRegistry(MEcs& ecs) {
	return ecs.registry().ctx().emplace<PlotPipelineRegistry>();
}

const PlotPipelineRegistry& pipelineRegistry(const MEcs& ecs) {
	return const_cast<MEcs&>(ecs).registry().ctx().emplace<PlotPipelineRegistry>();
}

} // namespace plot
} // namespace rigkit
