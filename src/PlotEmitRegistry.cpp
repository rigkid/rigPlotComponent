#include "PlotEmitRegistry.h"

#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

PlotEmitRegistry& emitRegistry(MEcs& ecs) {
	return ecs.registry().ctx().emplace<PlotEmitRegistry>();
}

const PlotEmitRegistry& emitRegistry(const MEcs& ecs) {
	return const_cast<MEcs&>(ecs).registry().ctx().emplace<PlotEmitRegistry>();
}

bool canEmitGCode(const MEcs& ecs) {
	return static_cast<bool>(emitRegistry(ecs).emitPaths);
}

} // namespace plot
} // namespace rigkit
