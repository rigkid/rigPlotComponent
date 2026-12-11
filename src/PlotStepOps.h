#pragma once

/**
 * @file
 * @brief ECS helpers for creating, querying, reordering, and cloning plot step entities.
 * @details Steps live as child entities linked via `CRelationship` (`parent` + `order`)
 * carrying `CPlotStep` and one `CStep*` parameter component.
 */

#include <entt/entt.hpp>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "CPlotStep.h"
#include "CRelationship.h"
#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

/** @brief Child step entities of @p parent for @p slot, sorted by `CRelationship::order`. */
std::vector<entt::entity> stepEntities(const MEcs& ecs, entt::entity parent,
									   ecs::PlotStepSlot slot);

/** @brief Next `CRelationship::order` value after existing steps of @p parent / @p slot. */
int nextStepOrder(const MEcs& ecs, entt::entity parent, ecs::PlotStepSlot slot);

/**
 * @brief Create a step entity under @p parent by registered step id (defaults attached).
 * @return New step entity, or `entt::null` if @p id is unregistered.
 */
entt::entity addPlotStepById(MEcs& ecs, entt::entity parent, std::string_view id,
							 ecs::PlotStepSlot slot = ecs::PlotStepSlot::Pipeline,
							 bool enabled = true, std::string zoneId = {});

/**
 * @brief Reorder step at @p fromIdx to post-removal index @p toInsert (ChainEditor convention).
 */
void moveStep(MEcs& ecs, entt::entity parent, ecs::PlotStepSlot slot, int fromIdx, int toInsert);

/** @brief Destroy one step entity. */
void removeStep(MEcs& ecs, entt::entity stepEntity);

/** @brief Destroy every child `CPlotStep` entity parented to @p parent. */
void destroyChildSteps(MEcs& ecs, entt::entity parent);

/** @brief Destroy every child `CPlotStep` entity parented to @p parent matching @p slot. */
void destroyChildSteps(MEcs& ecs, entt::entity parent, ecs::PlotStepSlot slot);

/** @brief Clone all child `CPlotStep` entities from @p srcParent onto @p dstParent. */
void cloneChildSteps(MEcs& ecs, entt::entity srcParent, entt::entity dstParent);

/** @brief Value-type snapshot of one child step entity (for New from Current Project / undo). */
struct PlotStepSnapshot {
	std::string id;
	ecs::CPlotStep header;
	std::function<void(entt::registry&, entt::entity)> attachParams;
};

/** @brief Snapshot all child steps for @p parent / @p slot into value-type records. */
std::vector<PlotStepSnapshot> captureChildSteps(const MEcs& ecs, entt::entity parent,
												ecs::PlotStepSlot slot);

/** @brief Replace @p parent's child steps for @p slot from @p snapshot. */
void restoreChildSteps(MEcs& ecs, entt::entity parent, ecs::PlotStepSlot slot,
					   const std::vector<PlotStepSnapshot>& snapshot);

/** @brief Install default merge / sort / simplify pipeline steps when @p docEntity has none. */
void ensureDefaultPipelineSteps(MEcs& ecs, entt::entity docEntity);

/** @brief Replace @p docEntity's pipeline steps with default merge / sort / simplify steps. */
void resetDefaultPipelineSteps(MEcs& ecs, entt::entity docEntity);

} // namespace plot
} // namespace rigkit

namespace rig {

/**
 * @brief Create a typed plot pipeline or layer-effect step entity under @p parent.
 * @details Author-friendly creator: sets `CRelationship`, `CPlotStep`, and @p params.
 */
template <typename T>
entt::entity addPlotStep(rigkit::MEcs& ecs, entt::entity parent, T params,
						 rigkit::ecs::PlotStepSlot slot = rigkit::ecs::PlotStepSlot::Pipeline,
						 bool enabled = true, std::string zoneId = {}) {
	const int order = rigkit::plot::nextStepOrder(ecs, parent, slot);
	const entt::entity e = ecs.createEntity("plot-step");
	ecs.addComponent<rigkit::ecs::CRelationship>(e, rigkit::ecs::CRelationship{parent, order});
	ecs.addComponent<rigkit::ecs::CPlotStep>(
		e, rigkit::ecs::CPlotStep{enabled, slot, std::move(zoneId)});
	ecs.addComponent<T>(e, std::move(params));
	return e;
}

} // namespace rig
