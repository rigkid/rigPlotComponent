#include "PlotPipelineRegistry.h"

#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

PlotPipelineRegistry& pipelineRegistry(MEcs& ecs) {
	return ecs.hostCtx().emplace<PlotPipelineRegistry>();
}

const PlotPipelineRegistry& pipelineRegistry(const MEcs& ecs) {
	return const_cast<MEcs&>(ecs).hostCtx().emplace<PlotPipelineRegistry>();
}

} // namespace plot
} // namespace rigkit