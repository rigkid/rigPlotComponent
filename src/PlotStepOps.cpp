#include "PlotStepOps.h"

#include "PlotStepComponents.h"
#include "PlotStepRegistry.h"

#include <algorithm>
#include <utility>

namespace rigkit {
namespace plot {

std::vector<entt::entity> stepEntities(const MEcs& ecs, entt::entity parent,
									   ecs::PlotStepSlot slot) {
	std::vector<entt::entity> out;
	if (parent == entt::null) {
		return out;
	}
	const auto& reg = ecs.registry();
	for (auto e : reg.view<ecs::CRelationship, ecs::CPlotStep>()) {
		const auto& rel = reg.get<ecs::CRelationship>(e);
		const auto& step = reg.get<ecs::CPlotStep>(e);
		if (rel.parent == parent && step.slot == slot) {
			out.push_back(e);
		}
	}
	std::sort(out.begin(), out.end(), [&](entt::entity a, entt::entity b) {
		const int oa = reg.get<ecs::CRelationship>(a).order;
		const int ob = reg.get<ecs::CRelationship>(b).order;
		if (oa != ob) {
			return oa < ob;
		}
		return entt::to_integral(a) < entt::to_integral(b);
	});
	return out;
}

int nextStepOrder(const MEcs& ecs, entt::entity parent, ecs::PlotStepSlot slot) {
	const auto steps = stepEntities(ecs, parent, slot);
	if (steps.empty()) {
		return 0;
	}
	return ecs.registry().get<ecs::CRelationship>(steps.back()).order + 1;
}

entt::entity addPlotStepById(MEcs& ecs, entt::entity parent, std::string_view id,
							 ecs::PlotStepSlot slot, bool enabled, std::string zoneId) {
	const auto* desc = stepRegistry(ecs).find(id);
	if (!desc || !desc->attachDefault) {
		return entt::null;
	}
	const int order = nextStepOrder(ecs, parent, slot);
	const entt::entity e = ecs.createEntity("plot-step:" + desc->id);
	ecs.addComponent<ecs::CRelationship>(e, ecs::CRelationship{parent, order});
	ecs.addComponent<ecs::CPlotStep>(e, ecs::CPlotStep{enabled, slot, std::move(zoneId)});
	desc->attachDefault(ecs.registry(), e);
	return e;
}

void moveStep(MEcs& ecs, entt::entity parent, ecs::PlotStepSlot slot, int fromIdx, int toInsert) {
	auto steps = stepEntities(ecs, parent, slot);
	if (fromIdx < 0 || fromIdx >= static_cast<int>(steps.size())) {
		return;
	}
	const entt::entity moved = steps[static_cast<size_t>(fromIdx)];
	steps.erase(steps.begin() + fromIdx);
	toInsert = std::clamp(toInsert, 0, static_cast<int>(steps.size()));
	steps.insert(steps.begin() + toInsert, moved);
	auto& reg = ecs.registry();
	for (size_t i = 0; i < steps.size(); ++i) {
		reg.get<ecs::CRelationship>(steps[i]).order = static_cast<int>(i);
	}
}

void removeStep(MEcs& ecs, entt::entity stepEntity) {
	if (stepEntity == entt::null || !ecs.registry().valid(stepEntity)) {
		return;
	}
	ecs.destroyEntity(stepEntity);
}

void destroyChildSteps(MEcs& ecs, entt::entity parent) {
	if (parent == entt::null) {
		return;
	}
	std::vector<entt::entity> doomed;
	auto& reg = ecs.registry();
	for (auto e : reg.view<ecs::CRelationship, ecs::CPlotStep>()) {
		if (reg.get<ecs::CRelationship>(e).parent == parent) {
			doomed.push_back(e);
		}
	}
	for (entt::entity e : doomed) {
		ecs.destroyEntity(e);
	}
}

void destroyChildSteps(MEcs& ecs, entt::entity parent, ecs::PlotStepSlot slot) {
	for (entt::entity e : stepEntities(ecs, parent, slot)) {
		ecs.destroyEntity(e);
	}
}

void cloneChildSteps(MEcs& ecs, entt::entity srcParent, entt::entity dstParent) {
	if (srcParent == entt::null || dstParent == entt::null) {
		return;
	}
	const auto& stepReg = stepRegistry(ecs);
	for (const auto slot : {ecs::PlotStepSlot::Pipeline, ecs::PlotStepSlot::LayerEffect}) {
		const auto srcSteps = stepEntities(ecs, srcParent, slot);
		for (entt::entity srcE : srcSteps) {
			const auto* desc = stepReg.findForEntity(ecs.registry(), srcE);
			if (!desc || !desc->clone) {
				continue;
			}
			const auto srcHeader = ecs.registry().get<ecs::CPlotStep>(srcE);
			const int order = nextStepOrder(ecs, dstParent, slot);
			const entt::entity dstE = ecs.createEntity("plot-step:" + desc->id);
			ecs.addComponent<ecs::CRelationship>(dstE, ecs::CRelationship{dstParent, order});
			ecs.addComponent<ecs::CPlotStep>(dstE, srcHeader);
			desc->clone(ecs.registry(), srcE, ecs.registry(), dstE);
		}
	}
}

std::vector<PlotStepSnapshot> captureChildSteps(const MEcs& ecs, entt::entity parent,
												ecs::PlotStepSlot slot) {
	std::vector<PlotStepSnapshot> out;
	if (parent == entt::null) {
		return out;
	}
	const auto& reg = ecs.registry();
	const auto& stepReg = stepRegistry(ecs);
	for (entt::entity e : stepEntities(ecs, parent, slot)) {
		const auto* desc = stepReg.findForEntity(reg, e);
		if (!desc || !desc->capture) {
			continue;
		}
		PlotStepSnapshot snap;
		snap.id = desc->id;
		snap.header = reg.get<ecs::CPlotStep>(e);
		snap.attachParams = desc->capture(reg, e);
		if (snap.attachParams) {
			out.push_back(std::move(snap));
		}
	}
	return out;
}

void restoreChildSteps(MEcs& ecs, entt::entity parent, ecs::PlotStepSlot slot,
					   const std::vector<PlotStepSnapshot>& snapshot) {
	if (parent == entt::null || !ecs.registry().valid(parent)) {
		return;
	}
	destroyChildSteps(ecs, parent, slot);
	int order = 0;
	for (const auto& snap : snapshot) {
		if (!snap.attachParams) {
			continue;
		}
		const entt::entity e = ecs.createEntity("plot-step:" + snap.id);
		ecs.addComponent<ecs::CRelationship>(e, ecs::CRelationship{parent, order++});
		ecs::CPlotStep header = snap.header;
		header.slot = slot;
		ecs.addComponent<ecs::CPlotStep>(e, std::move(header));
		snap.attachParams(ecs.registry(), e);
	}
}

void ensureDefaultPipelineSteps(MEcs& ecs, entt::entity docEntity) {
	if (docEntity == entt::null || !ecs.registry().valid(docEntity)) {
		return;
	}
	if (!stepEntities(ecs, docEntity, ecs::PlotStepSlot::Pipeline).empty()) {
		return;
	}
	rig::addPlotStep(ecs, docEntity, ecs::CStepLineMerge{});
	rig::addPlotStep(ecs, docEntity, ecs::CStepLineSort{});
	rig::addPlotStep(ecs, docEntity, ecs::CStepSimplify{});
}

void resetDefaultPipelineSteps(MEcs& ecs, entt::entity docEntity) {
	destroyChildSteps(ecs, docEntity, ecs::PlotStepSlot::Pipeline);
	ensureDefaultPipelineSteps(ecs, docEntity);
}

} // namespace plot
} // namespace rigkit
