#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "CPaths.h"
#include "CToolSettings.h"
#include "CSourcePlacement.h"
#include <entt/entt.hpp>

#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

struct PreparedBag {
	ecs::CPaths paths;
	ecs::CToolSettings emitTool;
	std::string layerName;
	std::string padZoneId;
	bool pauseBefore = false;
};

ecs::CToolSettings resolveLayerEmitTool(const MEcs& ecs, entt::entity docEntity,
										entt::entity layerEntity, const ecs::CToolSettings& docTool);

std::vector<PreparedBag> buildPreparedBags(const MEcs& ecs, uint32_t docId, entt::entity docEntity,
											 const ecs::CSourcePlacement& place, const ecs::CToolSettings& docTool,
											 bool visibleLayersOnly,
											 const std::vector<entt::entity>* onlyLayers, float flattenTolMm);

ecs::CPaths mergePreparedBags(const std::vector<PreparedBag>& bags);

int regenerateLayerFills(MEcs& ecs, entt::entity layer, const ecs::CFillLibrary& lib,
						 entt::entity docEntity, const ecs::CToolSettings& docTool);

int regenerateDirtyLayerFills(MEcs& ecs, uint32_t docId, entt::entity docEntity,
								const ecs::CFillLibrary& lib, const ecs::CToolSettings& docTool);

void markGpuDirtyOnly(entt::registry& reg, entt::entity e);

} // namespace plot
} // namespace rigkit

