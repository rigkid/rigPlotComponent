#include "DocRevision.h"

namespace rigkit {
namespace plot {

void bumpDocRevision(MEcs& ecs) {
	auto& rev = ecs.registry().ctx().emplace<DocRevision>();
	++rev.value;
}

uint32_t docRevision(const MEcs& ecs) {
	const auto* rev = ecs.registry().ctx().find<DocRevision>();
	return rev ? rev->value : 0u;
}

void markPlotJobStale(MEcs& ecs) {
	ecs.registry().ctx().emplace<PlotJobStale>().value = true;
}

void clearPlotJobStale(MEcs& ecs) {
	if (auto* st = ecs.registry().ctx().find<PlotJobStale>()) {
		st->value = false;
	}
}

bool plotJobStale(const MEcs& ecs) {
	const auto* st = ecs.registry().ctx().find<PlotJobStale>();
	return st && st->value;
}

} // namespace plot
} // namespace rigkit
